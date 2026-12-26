#include "CICCos.h"
#include "CCObjCharacter.h"               // the character model (m_pAnimation)
#include "AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "CEntityManager.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <d3d9.h>                               // D3DTSS_* / D3DTOP_* / D3DTA_* / D3DRS_FOGENABLE
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // MultiToWide, MultiToLWString
#include "STimerEntry.h"                        // CObjChild::s_pCurrentTimer->dwLastFireTime
#include "CCObjAnimation.h"                     // m_pAnimation
#include "CCOSDataMgr.h"                        // the local character's COS records
#include "CICPlayer.h"                          // g_pLocalPlayer, CICUser::GetGuild
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "Data/CCharacterData.h"                // SCharacterRecord (m_pCharRecord, the owner's record)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "SGuildRecord.h"
#include "CCharacterDependentData.h"
#include "Data/CSkillData.h"
#include "CGame.h"                      // g_Game (its options / settings / pack files)
#include "CGEffSoundBody.h"                  // g_pSoundBody
#include "EquipGearByLevel.h"                   // EquipGearByLevelImpl
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "TypeID.h"                             // STypeID: the COS type predicates
#include "CIDecoDisappear.h"
#include "CIDecoSkill.h"

// 0x00EC4C3C: the auto-link flag of the list is 1 in the client, so every object links itself in its constructor.
template <> BOOL CClassLink<CICCos>::ms_bAutoLink = TRUE;

// The runtime-class record and class id of CICCos (data of the class registration).
// 0x00EEF6F0 (registered at 0xD76400): "CICCos", sizeof 0x838, base CICNonuser.
SGWndRuntimeClass g_CICCosRuntimeClass("CICCos", CICCos::CreateObject, CICCos::DestroyObject,
                                       &g_CICNonuserRuntimeClass, sizeof(CICCos), 0);
extern SGWndRuntimeClass g_CICUserRuntimeClass;   // 0x00EF1BC0  CICUser
extern SGWndRuntimeClass g_CICPlayerRuntimeClass;   // 0x00EF1B44  CICPlayer
extern SGWndRuntimeClass g_CICharactorRuntimeClass;   // 0x00EF1A5C  CICharactor

extern BYTE  g_bHideSiegeAllies;         // 0x00EEF5F6  no COS of owners of relation 201 / 203 are drawn
extern BYTE  g_bHideSiegeEnemies;        // 0x00EEF5F7  no COS of owners of relation 202 / 204 are drawn

// The text table lookups (free; receiver = the table).

namespace
{
    const char    s_szCosFile[]       = "D:\\vss-od\\Silkroad\\Client\\client\\ICCos.cpp";
    const wchar_t s_szSummonSound[]   = L"snd_cos_summon";
    const wchar_t s_szNewCosTitle[]   = L"UIIT_STT_COSNEWUI_TITLE";   // off_DA4744

    // Guild relations of CCharacterDependentData::GetGuildRelationshipCode.
    enum
    {
        RELATION_201 = 201,
        RELATION_202 = 202,
        RELATION_203 = 203,
        RELATION_204 = 204,
    };
    // CICharactor::SetMotionMode values and states.
    enum
    {
        MOTION_WALK    = 2,
        MOTION_RUN     = 3,
        STATE_MOVE     = 3,
        STATE_STALL    = 15,
    };
    const WORD   kStateDeadBit        = 0x0002;   // m_wActiveStates bit of state 1
    const WORD   kStateMovingBit      = 0x0200;   // state 9
    const WORD   kStateStallBit       = 0x8000;   // state 15
    const DWORD  kAbnormalSlowBit     = 0x0002;   // m_dwAbnormalMask: half animation speed
    const BYTE   kSpawnSummoned       = 1;        // m_bySpawnType of a newly summoned COS
    const BYTE   kObjectKindNoStar    = 4;        // GetObjectKind: no "*" before the owner name
    const BYTE   kCustomName          = 0x01;     // ReadCustomData flag byte: a custom name follows
    const BYTE   kCustomFlags         = 0x02;     //                            custom flag bytes follow
    const BYTE   kInitialCustomFlag   = 5;        // the ctor's single custom flag
    const DWORD  kSummonEffectId      = 0x80000021;
    const DWORD  kKind6EffectId       = 0x80000020;
    const DWORD  kOwnerColorNone      = 0xFFFFFFFF;
    const DWORD  kNameColorCos        = 0xFFFFFF55;   // -171
    const DWORD  kOwnerStallTimerMs   = 3000;
    const DWORD  kCooldownTimerMs     = 1000;
    const int    kStallAnimIndex      = 80;
    const int    kUnscaledPercent     = 100;
    const double kPercent             = 100.0;
    const double kWalkSpeedLimit      = 20.0;     // above: run animation
    const double kAnimSpeedDivisor    = 50.0;     // dbl_D8F0B0
    const double kSlowAnimFactor      = 0.5;      // dbl_E1B7D0
    const float  kMaxAnimSpeed        = 1.5f;     // flt_D819EC
    const float  kDespawnFadeSeconds  = 1.5f;     // flt_D819EC
    const double kOwnerLabelRaise     = 20.0;     // dbl_E1B830
    const int    kLabelAlpha          = 255;
    const D3DRENDERSTATETYPE    kFogEnable           = D3DRS_FOGENABLE;
    // EquipGearByLevelImpl weapon kinds / gear classes of a fellow.
    const DWORD  kWeaponNoSkillOwner  = 255;      // the local character stands in for the owner
    const BYTE   kCountryEurope       = 1;


}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9C6910
CICCos::CICCos()
{
    // m_cosLink (0x9C5C80) and m_strOwnerName are constructed; m_byUnknown7AC stays unset.
    m_customFlags.clear();
    m_customFlags.insert(kInitialCustomFlag);
    m_dwOwnerGID = 0;

    // A COS animates a character model (equipment of a fellow) instead of CICNonuser's plain one.
    delete m_pAnimation;
    m_pAnimation = new CCObjCharacter(NULL);
}

// 0x9C5D90; scalar deleting dtor 0x9C5E80.
CICCos::~CICCos()
{
    KillTimer(TIMER_OWNER_STALL);
    KillTimer(TIMER_COOLDOWNS);
    // m_strOwnerName, m_cosLink (unlink 0x9C5650), then ~CICNonuser (0x9D4330).
}

// 0x9C6E10
CICCos* CICCos::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICCos));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICCos();
}

// 0x9C5560
void CICCos::DestroyObject(CICCos* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICCos();
        MemCacheFree(pObject);
    }
}

// 0x9C5E60 (slot 0)
void* CICCos::GetClassMetadataAddress()
{
    return &g_CICCosRuntimeClass;
}

// 0x9C5E70 (slot 1)
INT_PTR CICCos::GetClassMetadataValue()
{
    return (INT_PTR)g_CICCosRuntimeClass.pParent;
}

// --- queries -----------------------------------------------------------------------------------------

int CICCos::GetCosKind() const
{
    const SObjectDefinition* pRecord = m_pCharRecord;
    if (!pRecord->Bionic() || pRecord->GetTID1() != 1 || pRecord->GetTID2() != 2 || pRecord->GetTID3() != 3)
        return COS_NONE;
    return pRecord->GetTID4();
}

// 0x9C5580
bool CICCos::IsOwnerPartyMember()
{
    CIGIDObject* pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
    return pOwner && pOwner->IsKindOf(&g_CICUserRuntimeClass)
        && g_charDependentData.HasPartyMemberNamed(pOwner->m_strName);
}

// 0x9C56C0
bool CICCos::ShouldDisplay()
{
    CIGIDObject* pOwner;
    if (GetCosKind() == COS_RIDE)
        pOwner = GetRiderObject();
    else
        pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
    if (!pOwner || pOwner->IsKindOf(&g_CICPlayerRuntimeClass))
        return true;

    // In a siege fortress the options hide the COS of the owners of the hidden guild relations.
    if (g_GlobalDataManager.IsFortressWarActive(g_pLocalPlayer->QuerySiegeFortress())
        && pOwner->IsKindOf(&g_CICUserRuntimeClass))
    {
        SGuildRecord* pGuild = static_cast<CICUser*>(pOwner)->GetGuild();
        if (pGuild)
        {
            int nRelation = g_charDependentData.GetGuildRelationshipCode(pGuild->dwGuildId);
            if (g_bHideSiegeAllies && (nRelation == RELATION_201 || nRelation == RELATION_203))
                return false;
            if (g_bHideSiegeEnemies && (nRelation == RELATION_202 || nRelation == RELATION_204))
                return false;
        }
    }
    if (STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_4() && g_Game.m_gameOptions.bHidePickPets)
        return false;
    return true;
}

// 0x9C5810 (slot 41)
bool CICCos::IsFriendly()
{
    int nKind = GetCosKind();
    if (nKind == COS_RIDE)
    {
        CICharactor* pRider = GetRiderObject();
        if (pRider)
            return pRider->IsFriendly();
    }
    else if (nKind == COS_TRANSPORT)
    {
        return CICharactor::IsFriendly();
    }
    return false;
}

// 0x9C58B0 (slot 42)
bool CICCos::CanAttack(int nUnused)
{
    int nKind = GetCosKind();
    if (nKind == COS_RIDE)
    {
        CICharactor* pRider = GetRiderObject();
        return pRider ? pRider->CanAttack(nUnused) : false;
    }
    if (nKind != COS_TRANSPORT)
    {
        if (!STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_3() && !STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_5())
        {
            STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_4();   // result unused in the original
            return false;
        }
        CIGIDObject* pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
        if (pOwner && pOwner->IsKindOf(&g_CICUserRuntimeClass))
            return static_cast<CICharactor*>(pOwner)->CanAttack(nUnused);
    }
    if (nUnused)
        return true;
    return CICharactor::CanAttack(0);
}

// --- per-frame ---------------------------------------------------------------------------------------

// 0x9C59C0 (slot 9)
void CICCos::Update()
{
    // Pets walk at the run speed scaled by the movement speed factor.
    float fSpeed = 0.0f;
    int nKind = GetCosKind();
    if (nKind == COS_ATTACK || nKind == COS_PICK)
    {
        fSpeed = m_movement.fSpeedScale * m_movement.afSpeed[1];
        m_movement.afSpeed[0] = fSpeed;
    }

    CICharactor::Update();

    nKind = GetCosKind();
    if (nKind == COS_ATTACK || nKind == COS_PICK)
    {
        float fAnimSpeed = 1.0f;
        if (fSpeed <= kWalkSpeedLimit && m_movement.bRun)
        {
            SetMotionMode(MOTION_WALK);
        }
        else if (fSpeed > kWalkSpeedLimit)
        {
            if (m_wActiveStates & kStateMovingBit)
                fAnimSpeed = (float)(fSpeed / kAnimSpeedDivisor);
            if (m_movement.bRun != 1)
                SetMotionMode(MOTION_RUN);
        }
        if (m_dwAbnormalMask & kAbnormalSlowBit)
            fAnimSpeed = (float)(fAnimSpeed * kSlowAnimFactor);
        if (fAnimSpeed > kMaxAnimSpeed)
            fAnimSpeed = kMaxAnimSpeed;
        m_fAnimSpeed = fAnimSpeed;
    }

    // The local COS record forgets a GID that no longer names a living character.
    if (g_pLocalPlayer)
    {
        SCOSInfo* pInfo = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID);
        if (pInfo && pInfo->dwField163CC)
        {
            CIGIDObject* pObject = CIGIDObject::GetGidObject(pInfo->dwField163CC);
            if (!pObject || !pObject->IsKindOf(&g_CICharactorRuntimeClass)
                || (static_cast<CICharactor*>(pObject)->m_wActiveStates & kStateDeadBit))
                pInfo->dwField163CC = 0;
        }
    }

    // The owner label takes the owner's name colour (a fellow: its guild label's colour).
    CIGIDObject* pOwner = CIGIDObject::GetGidObject(m_dwOwnerGID);
    if (pOwner)
    {
        m_ownerFont.SetAllColorSlots(pOwner->m_nameFont.m_dwDefaultColor);
        if (GetCosKind() == COS_FELLOW)
        {
            SGuildRecord* pGuild = static_cast<CICUser*>(pOwner)->GetGuild();
            if (pGuild)
                m_ownerFont.SetAllColorSlots(pGuild->pNameLabel->m_dwDefaultColor);
        }
    }
    else if (GetCosKind() != COS_FELLOW)
    {
        m_ownerFont.SetAllColorSlots(kOwnerColorNone);
    }
}

// 0x9C57D0 (slot 10)
void CICCos::Render()
{
    if (ShouldDisplay())
        CICharactor::Render();
}

// 0x9C57F0 (slot 20, CanSelect)
bool CICCos::IsVisible()
{
    if (!ShouldDisplay())
        return false;
    return CICharactor::IsVisible();
}

// 0x9C6820 (slot 15)
void CICCos::OnTransformChanged(int nKind, INT_PTR nParam)
{
    if (nKind == TRANSFORM_STATUS && ShouldDrawName() && !m_strOwnerName.empty()
        && g_Game.m_gameOptions.bShowMonsterNames)
    {
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        DWORD dwFog = 0;
        g_RStateMgr.GetRenderState(kFogEnable, &dwFog);
        if (dwFog)
            g_RStateMgr.SetRenderState(kFogEnable, 0);
        if (!m_strOwnerName.empty())
        {
            m_vLabelPos.y = (float)(m_vLabelPos.y - kOwnerLabelRaise);
            m_ownerFont.RenderBackground(&m_vLabelPos, kLabelAlpha);
        }
        if (dwFog)
            g_RStateMgr.SetRenderState(kFogEnable, 1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    }
    CICharactor::OnTransformChanged(nKind, nParam);
}

// 0x9C6540 (slot 5)
void CICCos::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId == TIMER_OWNER_STALL)
    {
        // Sit down with an owner who opened a stall; get up when the stall closes.
        CIGIDObject* pOwner = m_dwOwnerGID ? CIGIDObject::GetGidObject(m_dwOwnerGID) : NULL;
        if (pOwner)
        {
            bool bOwnerStall = (static_cast<CICharactor*>(pOwner)->m_wActiveStates & kStateStallBit) != 0;
            bool bOwnStall = (m_wActiveStates & kStateStallBit) != 0;
            if (bOwnerStall && !bOwnStall)
            {
                if (m_pAnimation->HasAnimation(&g_aAnimationSetNames[ANIMSET_DEFAULT], kStallAnimIndex, 1))
                    TryEnterState(STATE_STALL, 0);
            }
            else if (!bOwnerStall && bOwnStall)
            {
                TryEnterState(STATE_MOVE, 0);
            }
        }
    }
    else if (dwTimerId == TIMER_COOLDOWNS)
    {
        // Without a local character there are no cooldowns (the original reads through NULL).
        SCOSInfo* pInfo = g_pLocalPlayer ? g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID) : NULL;
        if (pInfo)
        {
            DWORD dwElapsed = g_dwFrameTime - CObjChild::s_pCurrentTimer->dwLastFireTime;
            if (pInfo->byType == COS_TRANSPORT && !pInfo->m_mapCooldown.empty())
            {
                for (LMap<BYTE, SCosCooldown*>::Type::iterator it = pInfo->m_mapCooldown.begin();
                     it != pInfo->m_mapCooldown.end(); ++it)
                    pInfo->UpdateTimedEntry(it->second->byField4, dwElapsed);
            }
            if (!pInfo->m_mapSkillCooldown.empty())
                pInfo->UpdateCooldowns(dwElapsed);
        }
    }
    CICharactor::OnTimer(dwTimerId);
}

// --- spawn / despawn ---------------------------------------------------------------------------------

// 0x9C55D0 (slot 22)
void CICCos::LoadReferenceData(CMsgStreamBuffer* pMsg)
{
    CICharactor::LoadReferenceData(pMsg);
}

// 0x9C5D20 (slot 26)
void CICCos::ReadSpawnType(CMsgStreamBuffer* pMsg)
{
    CIGIDObject::ReadSpawnType(pMsg);
    if (m_bySpawnType != kSpawnSummoned || !STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_Tier34())
        return;
    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    pDeco->StartSkillActionById(0, this, kSummonEffectId, 0, 1, 0);
    AddAttachedEntity(pDeco);
    g_pSoundBody->PlayDispatchedSound(s_szSummonSound, this, 0);   // slot 9
}

// 0x9C60B0 (slot 25)
void CICCos::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    LoadReferenceData(pMsg);                    // slot 22
    ReadSpawnPosition(pMsg);                    // slot 23
    ReadCustomData(pMsg);                       // slot 34

    SCharacterRecord* pRecord = m_pCharRecord;
    float fScale = 1.0f;
    m_byUnknown7AC = 0;
    DWORD dwModelVariant = 0;
    switch (pRecord->byExt260)
    {
    case 1:
        dwModelVariant = 1;
        break;
    case 3:
        dwModelVariant = 3;
        break;
    default:
        break;
    }

    if (GetCosKind() == COS_FELLOW)
    {
        // A fellow looks like its owner (the local character when the packet names none), with the
        // gear of its skill's weapon kind at its level.
        // After a failed assert a missing skill counts as no weapon kind (as for the local
        // character) and a missing owner record as the fellow's own record (the original reads
        // through the NULL records).
        SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(pRecord->adwItemList[0]);
        if (!pSkill && !BSAssertDialog(345, s_szCosFile, "pSkill"))
            __debugbreak();
        DWORD dwWeaponType = pSkill ? pSkill->adwReqCastWeapon[0] : kWeaponNoSkillOwner;
        int nLevel = (int)pRecord->dwExt1C0;
        DWORD dwOwnerRefObjId = 0;
        pMsg->ReadBytes(&dwOwnerRefObjId, sizeof(dwOwnerRefObjId));
        if (!dwOwnerRefObjId)
        {
            dwOwnerRefObjId = g_pLocalPlayer ? g_pLocalPlayer->m_dwRefObjId : 0;
            dwWeaponType = kWeaponNoSkillOwner;
        }
        SCharacterRecord* pOwnerData = g_GlobalDataManager.GetCharacterData(dwOwnerRefObjId);
        if (!pOwnerData && !BSAssertDialog(364, s_szCosFile, "pObjOwnerData"))
            __debugbreak();
        if (!pOwnerData)
            pOwnerData = pRecord;
        LString* pModelFile = &pOwnerData->strModelFile;
        if (pModelFile->empty() && pOwnerData->dwOrgObjID)
        {
            SCharacterRecord* pOrgData = g_GlobalDataManager.GetCharacterData(pOwnerData->dwOrgObjID);
            if (pOrgData)
                pModelFile = &pOrgData->strModelFile;
        }
        BYTE byCountry = pOwnerData->byCountryCopy;
        int nGender = (int)pOwnerData->dwExt1C4;
        LoadModelWithFallback(pModelFile, 1);

        int nGearClass = 3;
        if (byCountry == kCountryEurope)
        {
            switch (dwWeaponType)
            {
            case 10: case 11: case 14: case 15:
                nGearClass = 1;
                break;
            case 12: case 13:
                nGearClass = 2;
                break;
            default:
                break;
            }
        }
        else if (dwWeaponType == 1 || dwWeaponType == kWeaponNoSkillOwner)
        {
            nGearClass = 1;
        }
        EquipGearByLevelImpl(this, byCountry, nGender, nLevel, nGearClass, (int)dwWeaponType, 0);
    }
    else
    {
        // The record's model, or the origin record's when the first is empty.
        m_pAnimation->m_dwResKey = dwModelVariant;
        LString* pModelFile = &m_pRefObj->strModelFile;
        if (pModelFile->empty() && m_pOrgRefObj)
            pModelFile = &m_pOrgRefObj->strModelFile;
        LoadModelWithFallback(pModelFile, 1);
    }

    int nScalePercent = (int)m_pCharRecord->dwScale;
    if (nScalePercent != kUnscaledPercent)
        fScale = (float)(nScalePercent / kPercent);
    SetScale(fScale);
    UpdateModelHeight();                        // slot 28

    LWString strName(m_strName);
    SetName(&strName, 0);                       // slot 29
    m_nameFont.SetAllColorSlots(kNameColorCos);
    SetOwnerName(&m_strOwnerName, 1);
    ApplySpawnPosition();                       // slot 27

    if (GetCosKind() != COS_RIDE)
        pMsg->ReadBytes(&m_dwOwnerGID, sizeof(m_dwOwnerGID));
    if (GetCosKind() == COS_KIND6)
        SetAttachedEffect((int)kKind6EffectId);

    AddTimer(TIMER_OWNER_STALL, kOwnerStallTimerMs);
    // Without a local character there are no cooldowns (the original reads through NULL).
    SCOSInfo* pInfo = g_pLocalPlayer ? g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID) : NULL;
    if (pInfo && (pInfo->byType == COS_TRANSPORT || !pInfo->m_mapSkillCooldown.empty()
                  || !pInfo->m_mapCooldown.empty()))
    {
        // Count the time the COS was away off its cooldowns, then keep counting every second.
        if (pInfo->dwField163F0)
            pInfo->UpdateCooldowns(g_dwFrameTime - pInfo->dwField163F0);
        AddTimer(TIMER_COOLDOWNS, kCooldownTimerMs);
    }
}

// 0x9C6A40 (slot 34)
void CICCos::ReadCustomData(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_byUnknown4FC, sizeof(m_byUnknown4FC));
    if (m_byUnknown4FC & kCustomName)
    {
        LString strNarrow;
        *pMsg >> strNarrow;     // 0x4F7A70
        MultiToWide(strNarrow.c_str(), &m_strName);
    }
    if (m_byUnknown4FC & kCustomFlags)
    {
        BYTE byCount = 0;
        pMsg->ReadBytes(&byCount, sizeof(byCount));
        for (; byCount; --byCount)
        {
            BYTE byFlag = 0;
            pMsg->ReadBytes(&byFlag, sizeof(byFlag));
            m_customFlags.insert(byFlag);
        }
    }

    int nKind = GetCosKind();
    if (nKind != COS_TRANSPORT && nKind != COS_ATTACK && nKind != COS_PICK && nKind != COS_KIND6
        && !STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_5())
        return;

    // Pets carry their own name.
    if (nKind == COS_ATTACK || nKind == COS_PICK)
    {
        LString strNarrow;
        *pMsg >> strNarrow;     // 0x4F7A70
        m_strName = MultiToLWString(strNarrow);
    }
    *pMsg >> m_strOwnerName;     // 0x4F7A70
    if (GetCosKind() == COS_KIND6)
        return;

    BYTE byObjectKind = 0;
    pMsg->ReadBytes(&byObjectKind, sizeof(byObjectKind));
    SetObjectKind(byObjectKind);                // slot 44
    if (m_strName.empty())
    {
        if (byObjectKind == KIND_DEFAULT)
            m_strName = *g_TextStringManager.GetText(s_szNewCosTitle);
        else
            m_strName = *g_TextStringManager.GetText(m_pCharRecord->strNameStrID);
    }
    if (GetCosKind() != COS_PICK)
    {
        BYTE byPkState = 0;
        pMsg->ReadBytes(&byPkState, sizeof(byPkState));
        SetPkState(byPkState);
    }
}

// 0x9C5EA0
void CICCos::SetOwnerName(const LString* pName, int bRebuildLabel)
{
    m_strOwnerName.assign(*pName, 0, LString::npos);
    if (!bRebuildLabel)
        return;

    LWString strLabel;
    if (!m_strOwnerName.empty())
    {
        MultiToWide(m_strOwnerName.c_str(), &strLabel);
        if (GetObjectKind() != kObjectKindNoStar && !STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_5())
            strLabel = L"*" + strLabel;
    }
    if (GetCosKind() == COS_FELLOW)
        strLabel = L"[" + strLabel + L"]";
    m_ownerFont.SetTextWithDefaultFont(&strLabel);
}

// 0x9C66E0 (slot 19)
void CICCos::Despawn(int bImmediate)
{
    // The local COS record keeps the last server position and, with cooldowns running, the time.
    if (g_pLocalPlayer)
    {
        SCOSInfo* pInfo = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID);
        if (pInfo)
        {
            const NavPlace& place = m_movement.serverPos.place;
            pInfo->wLastRegionId = place.wRegionID;
            pInfo->afLastPos[0] = place.pos.x;
            pInfo->afLastPos[1] = place.pos.y;
            pInfo->afLastPos[2] = place.pos.z;
            if (!pInfo->m_mapSkillCooldown.empty() || !pInfo->m_mapCooldown.empty())
                pInfo->dwField163F0 = g_dwFrameTime;
        }
    }

    OnTransformChanged(TRANSFORM_REMOVED, 0);   // slot 15
    UnregisterGid();

    if (!bImmediate && m_pAnimation && m_pAnimation->m_pAnim)
    {
        // Leave a fading copy of the model behind (and of the ride shown under it). While the
        // entity manager is locked there is no fade-out and the object goes the deferred way, and
        // a ride that is gone gets none (the original writes through the NULL pointers).
        CIEntity* pDisappear = g_pEntityManager->CreateEntity(&g_CIDecoDisappearRuntimeClass, NULL);
        if (pDisappear)
        {
            static_cast<CIDecoDisappear*>(pDisappear)->SetFadeFromFull(m_dwEntityId, kDespawnFadeSeconds);
            if (m_pLodData->pRideModelFile)
            {
                CICharactor* pRide = GetRideObject();
                CIEntity* pRideDisappear = pRide
                    ? g_pEntityManager->CreateEntity(&g_CIDecoDisappearRuntimeClass, NULL) : NULL;
                if (pRideDisappear)
                    static_cast<CIDecoDisappear*>(pRideDisappear)->SetFadeFromFull(pRide->m_dwEntityId, kDespawnFadeSeconds);
            }
            return;
        }
    }

    if (g_pEntityManager->FindEntity(m_dwEntityId))
        g_pEntityManager->DeferEntityRemoval(this);
}
