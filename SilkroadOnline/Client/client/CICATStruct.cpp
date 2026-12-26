#include "NavMesh_new/RegionManagerBody.h"   // SNavCallBack (winsock2.h before windows.h)
#include "AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CICATStruct.h"
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "CEntityManager.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // _wcslwr_s
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "StringConvert.h"                      // MultiToWide
#include "CCObjAnimation.h"                     // m_pAnimation
#include "ICompoundObj.h"                       // the model's palette modifiers
#include "Data/CCharacterData.h"                // SCharacterRecord (m_pCharRecord)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "SGuildRecord.h"
#include "CGuildManager.h"
#include "CGInterface.h"
#include "CGame.h"                      // g_Game (its options / settings / pack files)
#include "CGEffSoundBody.h"                  // g_pSoundBody
#include "SEventZoneRecord.h"
#include "SStructNameRecord.h"
#include "SStructureStageEffect.h"
#include "SStructureVisual.h"                   // the structure visual table / registry (below)
#include "SBoundControl.h"                      // FindBoundControl (the gates of UpdateStructureAnimation)
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW (ParseStructureVisualRecord)
#include "CIDecoAppear.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CICATStruct (data of the class registration).
// 0x00EE774C (registered at 0xD65580): "CICATStruct", sizeof 0x7F8, base CICNonuser.
SGWndRuntimeClass g_CICATStructRuntimeClass("CICATStruct", CICATStruct::CreateObject, CICATStruct::DestroyObject,
                                            &g_CICNonuserRuntimeClass, sizeof(CICATStruct), 0);




// The text table (unported).

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
// The text table lookup (free; receiver = the table).
// CGInterface members (unported; receiver = g_pCGInterface).


namespace
{
    const char   s_szATStructFile[]   = "D:\\vss-od\\Silkroad\\Client\\client\\ICATStruct.cpp";
    const int    kLineCompoundObj     = 657;

    const float  kSpawnFadeSeconds    = 2.0f;        // flt_D86ECC
    const DWORD  kLocalTimerOnSpawn   = 13;          // the local character's timer a plain spawn starts
    const double kGuildLabelRaise     = 20.0;        // dbl_E1B830
    const int    kLabelAlpha          = 255;
    const int    kModelStageLast      = 2;
    const int    kEffectStageNone     = -1;
    const int    kEffectStageLast     = 5;
    const float  kBrokenRatio         = 0.6f;        // at most 60 % HP: model stage 1
    const double kEffectStageCount    = 5.0;         // dbl_D81950
    const int    kCameraShakeKind     = 0;
    const int    kCameraShakeRange    = 50;
    const int    kCameraShakeMs       = 500;
    const int    kCameraShakeStepMs   = 20;
    const DWORD  kHealthTimerMs       = 1000;
    const int    kAnimationClosed     = 0;
    const int    kAnimationOpen       = 61;
    const int    kAnimationClosing    = 81;
    const int    kAnimationOpening    = 122;
    const DWORD  kAnimationParam      = 200;
    const int    kDebugBufferChars    = 128;
    const int    kPaletteChannel      = 1;

    // The record type of a guild-owned structure: bionic, TypeID 1/2/5/5.
    bool IsGuildStructureRecord(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2
            && pRecord->GetTID3() == 5 && pRecord->GetTID4() == 5;
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x52E970
CICATStruct::CICATStruct()
{
    m_dwUnknown464 |= 1;
    m_dwStructId = 0;
    m_wStructFlags = 0;
    m_dwStageFlags = 0;
    m_bStructureActive = 0;
    m_pGuild = NULL;
    m_dwFortressId = 0;
    m_nEffectStage = kEffectStageNone;
    m_nVisualStage = -1;
    // m_dwGuildId is not initialised by the original.
}

// 0x52EA90; scalar deleting dtor 0x52ECF0.
CICATStruct::~CICATStruct()
{
    // m_strModelName, m_strGuildName, then ~CICNonuser (0x9D4330). The guild record is released by
    // Despawn only.
}

// 0x52EC00
CICATStruct* CICATStruct::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICATStruct));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICATStruct();
}

// 0x52D430
void CICATStruct::DestroyObject(CICATStruct* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICATStruct();
        MemCacheFree(pObject);
    }
}

// 0x52EA60 (slot 0)
void* CICATStruct::GetClassMetadataAddress()
{
    return &g_CICATStructRuntimeClass;
}

// 0x52EA80 (slot 1)
INT_PTR CICATStruct::GetClassMetadataValue()
{
    return (INT_PTR)g_CICATStructRuntimeClass.pParent;
}

// --- the visual stages -----------------------------------------------------------------------------------

// 0x52D570
BOOL CICATStruct::HasVisualTransitions()
{
    return (m_dwStageFlags & (STAGE_MODELS | STAGE_EFFECTS)) != 0;
}

// 0x52DC70
void CICATStruct::InitializeVisual(int bFadeIn)
{
    m_movement.SetSpeed(0, walkSpeed, 1.0f, 1.0f);
    m_movement.SetSpeed(1, runSpeed, 1.0f, 1.0f);

    // Snap to the spawn place (no cell / mesh object).
    NavPlace place;
    place.dw00      = 0;
    place.dw04      = 0;
    place.wRegionID = m_wSpawnRegionId;
    place.w0A       = 0;           // not written by the original (stack residue)
    place.x         = m_vSpawnPos.x;
    place.y         = m_vSpawnPos.y;
    place.z         = m_vSpawnPos.z;
    m_movement.ApplyMovementPacket(&place);
    SetAngle(m_fSpawnAngle);
    m_movement.bRun = moveDest.runFlag;

    ApplyMovementState();
    CreatePendingSkillEffects();
    SetVisibilityMode(m_bySpawnVisibility, 1, 0);
    if (!m_strName.empty())
        SetName(&m_strName, 1);                     // slot 29

    if (bFadeIn)
    {
        // No fade-in while the entity manager is locked (the original writes through NULL).
        CIEntity* pAppear = g_pEntityManager->CreateEntity(&g_CIDecoAppearRuntimeClass, NULL);
        if (pAppear)
            static_cast<CIDecoAppear*>(pAppear)->SetFadeFromZero(m_dwEntityId, kSpawnFadeSeconds);
    }
    else if (g_pLocalPlayer)
    {
        g_pLocalPlayer->OnTimer(kLocalTimerOnSpawn);  // slot 5
    }
}

// 0x52F320
void CICATStruct::SetModel(LString* pModelFile)
{
    if (m_strModelName == *pModelFile)
        return;
    LoadModelWithFallback(pModelFile, 1);
    UpdateModelHeight();                            // slot 28
    InitializeVisual(m_strModelName.empty() && !m_bStructureActive);
    m_strModelName.assign(*pModelFile);
}

// 0x531A10
int CICATStruct::SetVisualStage(int nStage)
{
    if (nStage < 0)
        nStage = 0;
    else if (nStage >= kModelStageLast)
        nStage = kModelStageLast;
    if (nStage == m_nVisualStage)
        return 0;

    // The stage model, else the record's model, else the original record's.
    LString* pModel = FindStageModel(m_dwRefObjId, nStage);
    if (!pModel || pModel->empty())
    {
        pModel = &m_pRefObj->strModelFile;
        if (pModel->empty() && m_pOrgRefObj)
            pModel = &m_pOrgRefObj->strModelFile;
    }
    if (pModel && !pModel->empty())
        SetModel(pModel);

    // A growing stage (not the first one) plays its sound and shakes the camera.
    if (m_nVisualStage >= 0 && nStage > m_nVisualStage)
    {
        LWString* pSound = FindStageSound(m_dwRefObjId, nStage);
        if (pSound && !pSound->empty())
            g_pSoundBody->PlayDispatchedSound(pSound->c_str(), this, 0);   // slot 9
        if (GetStageSoundParam(m_dwRefObjId, nStage) > 0)
            g_pCGInterface->StartCameraTween(kCameraShakeKind, kCameraShakeRange, kCameraShakeMs,
                                         kCameraShakeStepMs);
    }
    m_nVisualStage = nStage;
    return 1;
}

// 0x531B10
int CICATStruct::SetEffectStage(int nStage, int bForce)
{
    if (nStage < kEffectStageNone)
        nStage = kEffectStageNone;
    else if (nStage >= kEffectStageLast)
        nStage = kEffectStageLast;
    if (!bForce && nStage == m_nEffectStage)
        return 0;

    ICompoundObj* pModel = GetCompoundObj();
    if (!pModel)
        return 0;
    pModel->ClearPaletteModifiers();                // ICompoundObj slot 52
    LVector<SStructureStageEffect>::Type* pEffects = FindStageEffects(m_dwRefObjId, nStage);
    if (!pEffects)
        return 0;

    int nTransition = SStructureStageEffect::TRANSITION_RISING;
    if (m_nEffectStage < 0)
        nTransition = SStructureStageEffect::TRANSITION_FIRST;
    else if (nStage < m_nEffectStage)
        nTransition = SStructureStageEffect::TRANSITION_FALLING;

    LString strNone;
    for (LVector<SStructureStageEffect>::Type::iterator it = pEffects->begin(); it != pEffects->end(); ++it)
    {
        if (it->nTransition != SStructureStageEffect::TRANSITION_ANY && it->nTransition != nTransition)
            continue;
        // ICompoundObj slot 51 takes its object arguments as integers.
        pModel->ConfigurePaletteModifier(kPaletteChannel, reinterpret_cast<INT_PTR>(&it->strEffectName),
                                         reinterpret_cast<INT_PTR>(&strNone), reinterpret_cast<INT_PTR>(it->afParam00),
                                         (int)it->dwParam2C, 1.0f, (int)it->dwParam28);
    }
    m_nEffectStage = nStage;
    return 1;
}

// 0x531D60
void CICATStruct::SetStructFlags(WORD wFlags)
{
    if (wFlags & STRUCT_OPEN)
    {
        if (!(m_wStructFlags & STRUCT_OPEN))
        {
            ResetAnimation();                                                                // slot 50
            PlayAnimation(kAnimationOpening, 0, kAnimationParam, 0, 1.0f, 1.0f);              // slot 47
            PlayAnimation(kAnimationOpen, 0, kAnimationParam, 0, 1.0f, 1.0f);
        }
    }
    else if (m_wStructFlags & STRUCT_OPEN)
    {
        ResetAnimation();
        PlayAnimation(kAnimationClosing, 0, kAnimationParam, 0, 1.0f, 1.0f);
        PlayAnimation(kAnimationClosed, 0, kAnimationParam, 0, 1.0f, 1.0f);
    }
    m_wStructFlags = wFlags;
    UpdateHealthVisuals();
}

// 0x531CA0
void CICATStruct::UpdateHealthVisuals()
{
    int nVisualStage;
    int nEffectStage;
    DWORD dwMax = m_dwMaxHealth;
    if (!dwMax || (m_wStructFlags & STRUCT_BROKEN))
    {
        nVisualStage = kModelStageLast;
        nEffectStage = kEffectStageLast;
    }
    else if (GetClampedHealth() == dwMax)
    {
        nVisualStage = 0;
        nEffectStage = kEffectStageNone;
    }
    else
    {
        float fRatio = (float)((double)GetClampedHealth() / (double)dwMax);
        nVisualStage = fRatio <= kBrokenRatio ? 1 : 0;
        nEffectStage = (int)(kEffectStageCount - fRatio * kEffectStageCount);
    }
    SetEffectStage(nEffectStage, SetVisualStage(nVisualStage));
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x531E30 (slot 5)
void CICATStruct::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId == TIMER_HEALTH_VISUALS)
        UpdateHealthVisuals();
    CICharactor::OnTimer(dwTimerId);
}

// 0x52F3A0 (slot 15)
void CICATStruct::OnTransformChanged(int nKind, INT_PTR /*nParam*/)
{
    if (nKind != TRANSFORM_STATUS)
        return;

    m_vLabelPos.y = (float)(m_vLabelPos.y - kGuildLabelRaise);
    if (!IsGuildStructureRecord(m_pCharRecord) || m_strGuildName.empty() || !m_dwGuildId || !m_pGuild)
        return;

    LWString strLabel(L"[");
    strLabel.append(m_pGuild->strName, 0, LWString::npos);
    strLabel.append(L"]");
    m_pGuild->pNameLabel->SetTextWithDefaultFont(&strLabel);
    m_pGuild->pNameLabel->RenderBackground(&m_vLabelPos, kLabelAlpha);
}

// 0x5319B0 (slot 19)
void CICATStruct::Despawn(int /*bImmediate*/)
{
    UnregisterStructure(this);
    UpdateStructureAnimation(m_dwFortressId, m_dwStructId, 1, m_wStructFlags);
    if (m_pGuild)
    {
        g_guildManager.ReleaseGuild(m_pGuild);
        m_pGuild = NULL;
    }
    // The base despawn gets the spawn's animation result, not bImmediate.
    CIGIDObject::Despawn(m_bStructureActive);
}

// 0x532370 (slot 24)
void CICATStruct::LoadReferenceModel(int nFlags)
{
    if (FindStageModel(m_dwRefObjId, 0))
        m_dwStageFlags |= STAGE_MODELS;
    else
        CIGIDObject::LoadReferenceModel(nFlags);
    if (FindStageEffects(m_dwRefObjId, 0))
        m_dwStageFlags |= STAGE_EFFECTS;

    UpdateHealthVisuals();
    if (HasVisualTransitions())
    {
        KillTimer(TIMER_HEALTH_VISUALS);
        AddTimer(TIMER_HEALTH_VISUALS, kHealthTimerMs);
    }
}

// 0x534220 (slot 25)
void CICATStruct::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    pMsg->ReadBytes(&m_dwUnknown450, 4);
    SetHealth(m_dwUnknown450);
    LoadReferenceData(pMsg);                        // slot 22
    pMsg->ReadBytes(&m_dwStructId, sizeof(m_dwStructId));
    pMsg->ReadBytes(&m_wStructFlags, sizeof(m_wStructFlags));
    m_dwMaxHealth = m_pCharRecord->dwExt1C8;

    if (g_Game.m_settings.bLodDebug)
    {
        LWString strName;
        SStructNameRecord* pNameRecord = g_GlobalDataManager.FindStructure((BYTE)m_dwStructId);
        strName.assign(*g_TextStringManager.GetText(pNameRecord->strNameKey), 0, LWString::npos);
        wchar_t szLine[kDebugBufferChars];
        swprintf_s(szLine, kDebugBufferChars, L"%s [ %d ] [%s]", L"[Debug] OnEntered", m_dwStructId,
                   strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szLine);
    }

    ReadSpawnPosition(pMsg);                        // slot 23
    ReadCustomData(pMsg);                           // slot 34

    if (IsGuildStructureRecord(m_pCharRecord))
    {
        pMsg->ReadBytes(&m_dwGuildId, sizeof(m_dwGuildId));
        if (m_dwGuildId)
        {
            LString strNarrow;
            *pMsg >> strNarrow;     // 0x4F7A70
            MultiToWide(strNarrow.c_str(), &m_strGuildName);
        }
        m_pGuild = g_guildManager.AcquireGuild(&m_strGuildName, m_dwGuildId);
    }

    if (g_pLocalPlayer)
    {
        m_dwFortressId = g_pLocalPlayer->QuerySiegeFortress();
        m_bStructureActive = UpdateStructureAnimation(m_dwFortressId, m_dwStructId, 0, m_wStructFlags);
    }
    RegisterStructure(this);
    LoadReferenceModel(1);                          // slot 24

    // The structure stands at the height of its zone's anchor.
    SEventZoneRecord* pZone = g_GlobalDataManager.FindEventZone(m_dwStructId);
    m_movement.serverPos.place.y = pZone->pZoneObject->m_fY;
    SetWorldPosition(&m_movement.serverPos.place);  // slot 37

    if (!GetCompoundObj() && !BSAssertDialog(kLineCompoundObj, s_szATStructFile, "GetCompoundObj()"))
        __debugbreak();
    ResetAnimation();                               // slot 50
    PlayAnimation((m_wStructFlags & STRUCT_OPEN) ? kAnimationOpen : kAnimationClosed, 0, kAnimationParam, 0,
                  1.0f, 1.0f);                      // slot 47
}

// ---------------------------------------------------------------------------------------------------
// The structure visual table and the structure registry (free functions of ICATStruct.cpp)


namespace
{
    // 0x00EE7778: ref object id -> the structure's look.
    typedef LMap<DWORD, SStructureVisual>::Type StructureVisualMap;
    StructureVisualMap g_mapStructureVisual;

    // 0x00EE776C: structure id -> the spawned structures of it.
    typedef LVector<CICATStruct*>::Type StructureList;
    typedef LMap<DWORD, StructureList>::Type StructureGroupMap;
    StructureGroupMap g_mapStructureGroup;

    // 0x00EE7788: the row keywords of atstructeffect.txt (filled while it is empty).
    typedef LHashMap<LWString, int>::Type VisualKeywordMap;
    VisualKeywordMap g_mapVisualKeyword;

    enum EVisualKeyword
    {
        KEYWORD_TARGET = 0,   // "#TARGET"
        KEYWORD_BSR    = 1,   // "#BSR"
        KEYWORD_EFFECT = 2,   // "#EFFECT"
        KEYWORD_SOUND  = 3,   // "#SOUND"
    };

    // The look of dwRefObjId; NULL when it has none.
    SStructureVisual* FindStructureVisual(DWORD dwRefObjId)
    {
        StructureVisualMap::iterator it = g_mapStructureVisual.find(dwRefObjId);
        if (it == g_mapStructureVisual.end())
            return NULL;
        return &it->second;
    }

    // The look of dwRefObjId, inserted empty when it has none (the find / insert / find of the setters).
    SStructureVisual& AcquireStructureVisual(DWORD dwRefObjId)
    {
        StructureVisualMap::iterator it = g_mapStructureVisual.find(dwRefObjId);
        if (it == g_mapStructureVisual.end())
            it = g_mapStructureVisual.insert(StructureVisualMap::value_type(dwRefObjId, SStructureVisual())).first;
        return it->second;
    }
}

// 0x52D460
BOOL StopModelAnimation(ICompoundObj* pModel, const LString& strName, int nIndex, DWORD dwParam)
{
    void* pHandle = pModel->FindOrCreateAnimation(1, strName, nIndex);   // slot 42
    if (!pHandle)
        return FALSE;
    const int nKind = pModel->GetAttachedOperationIndex(pHandle);        // slot 28
    if (nKind == -1)
    {
        pModel->GetAttachedOperationIndex(pHandle);                      // asked again, result unused
        return FALSE;
    }
    if (nKind == 0)
        pModel->QueueGeometryCommandTypeTwo(pHandle, dwParam);           // slot 46
    else if (nKind == 1)
        pModel->QueueGeometryCommandTypeFive(pHandle, dwParam);          // slot 47
    return TRUE;
}

// 0x52D4E0
void* PlayModelAnimation(ICompoundObj* pModel, const LString& strName, int nIndex, DWORD dwMode,
                         DWORD dwParam5, DWORD dwFlags, float fBlend, float fRange)
{
    void* pHandle = pModel->FindOrCreateAnimation(1, strName, nIndex);   // slot 42
    if (!pHandle)
        return NULL;
    const int nKind = pModel->GetAttachedOperationIndex(pHandle);        // slot 28
    if (nKind == 0)
        pModel->QueueGeometryCommandTypeZero(pHandle, fRange, dwMode, fBlend, dwFlags);    // slot 29
    else if (nKind == 1)
        pModel->QueueGeometryCommandTypeOne(pHandle, dwMode, dwParam5, fBlend, dwFlags);   // slot 30
    return pHandle;
}

// 0x531460
LString* FindStageModel(DWORD dwRefObjId, int nStage)
{
    if ((unsigned int)nStage >= SStructureVisual::MODEL_STAGE_COUNT)
        return NULL;
    SStructureVisual* pVisual = FindStructureVisual(dwRefObjId);
    return pVisual ? &pVisual->astrModel[nStage] : NULL;
}

// 0x5314D0
LWString* FindStageSound(DWORD dwRefObjId, int nStage)
{
    if ((unsigned int)nStage >= SStructureVisual::MODEL_STAGE_COUNT)
        return NULL;
    SStructureVisual* pVisual = FindStructureVisual(dwRefObjId);
    return pVisual ? &pVisual->awstrSound[nStage] : NULL;
}

// 0x531540
int GetStageSoundParam(DWORD dwRefObjId, int nStage)
{
    if ((unsigned int)nStage >= SStructureVisual::MODEL_STAGE_COUNT)
        return 0;
    SStructureVisual* pVisual = FindStructureVisual(dwRefObjId);
    return pVisual ? (int)pVisual->adwSoundParam[nStage] : 0;
}

// 0x5315A0
LVector<SStructureStageEffect>::Type* FindStageEffects(DWORD dwRefObjId, int nStage)
{
    if ((unsigned int)nStage >= SStructureVisual::EFFECT_STAGE_COUNT)
        return NULL;
    SStructureVisual* pVisual = FindStructureVisual(dwRefObjId);
    return pVisual ? &pVisual->avecEffect[nStage] : NULL;
}

// 0x533450
BOOL SetStageModel(DWORD dwRefObjId, int nStage, const LString& strModel)
{
    if ((unsigned int)nStage >= SStructureVisual::MODEL_STAGE_COUNT)
        return FALSE;
    AcquireStructureVisual(dwRefObjId).astrModel[nStage] = strModel;
    return TRUE;
}

// 0x533600
BOOL SetStageSound(DWORD dwRefObjId, int nStage, const LWString& strSound, DWORD dwParam)
{
    if ((unsigned int)nStage >= SStructureVisual::MODEL_STAGE_COUNT)
        return FALSE;
    SStructureVisual& visual = AcquireStructureVisual(dwRefObjId);
    LWString& strStageSound = visual.awstrSound[nStage];
    strStageSound = strSound;
    // Lower case in place (the buffer and its length + 1).
    _wcslwr_s(&strStageSound[0], strStageSound.size() + 1);
    visual.adwSoundParam[nStage] = dwParam;
    return TRUE;
}

// 0x5337D0
BOOL AddStageEffect(DWORD dwRefObjId, int nStage, const SStructureStageEffect& effect)
{
    if ((unsigned int)nStage >= SStructureVisual::EFFECT_STAGE_COUNT)
        return FALSE;
    AcquireStructureVisual(dwRefObjId).avecEffect[nStage].push_back(effect);
    return TRUE;
}

// 0x5339F0
BOOL ParseStructureVisualRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, DWORD* pdwRefObjId)
{
    if (g_mapVisualKeyword.empty())
    {
        g_mapVisualKeyword.insert(VisualKeywordMap::value_type(LWString(L"#TARGET"), KEYWORD_TARGET));
        g_mapVisualKeyword.insert(VisualKeywordMap::value_type(LWString(L"#BSR"), KEYWORD_BSR));
        g_mapVisualKeyword.insert(VisualKeywordMap::value_type(LWString(L"#EFFECT"), KEYWORD_EFFECT));
        g_mapVisualKeyword.insert(VisualKeywordMap::value_type(LWString(L"#SOUND"), KEYWORD_SOUND));
    }

    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    VisualKeywordMap::iterator itKeyword = g_mapVisualKeyword.find(strToken);
    if (itKeyword == g_mapVisualKeyword.end())
        return FALSE;

    switch (itKeyword->second)
    {
    case KEYWORD_TARGET:
    {
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordByCodeName(strToken);
        *pdwRefObjId = pRecord ? pRecord->dwID : 0;
        return TRUE;
    }
    case KEYWORD_BSR:
    {
        if (!*pdwRefObjId)
            return TRUE;
        int nStage = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        return SetStageModel(*pdwRefObjId, nStage, WideToLString(strToken));
    }
    case KEYWORD_EFFECT:
    {
        if (!*pdwRefObjId)
            return TRUE;
        SStructureStageEffect effect;
        int nStage = pLine->ReadInt(NULL, true);
        LWString strEffect;
        pLine->ReadToken(&strEffect, pSeparators, true, false);
        WideToMulti(strEffect.c_str(), &effect.strEffectName);
        effect.afParam00[0] = pLine->ReadFloat(NULL, true);
        effect.afParam00[1] = pLine->ReadFloat(NULL, true);
        effect.afParam00[2] = pLine->ReadFloat(NULL, true);
        effect.dwParam28 = (DWORD)pLine->ReadInt(NULL, true);
        effect.dwParam2C = pLine->ReadInt(NULL, true) > 0;
        effect.nTransition = pLine->ReadInt(NULL, true);
        if (effect.nTransition > SStructureStageEffect::TRANSITION_FALLING)
            effect.nTransition = SStructureStageEffect::TRANSITION_ANY;
        return AddStageEffect(*pdwRefObjId, nStage, effect);
    }
    case KEYWORD_SOUND:
    {
        if (!*pdwRefObjId)
            return TRUE;
        int nStage = pLine->ReadInt(NULL, true);
        pLine->ReadToken(&strToken, pSeparators, true, false);
        DWORD dwParam = (DWORD)pLine->ReadInt(NULL, true);
        return SetStageSound(*pdwRefObjId, nStage, strToken, dwParam);
    }
    default:
        return TRUE;
    }
}

// 0x5340C0
void RegisterStructure(CICATStruct* pStruct)
{
    StructureGroupMap::iterator it = g_mapStructureGroup.find(pStruct->m_dwStructId);
    if (it == g_mapStructureGroup.end())
        it = g_mapStructureGroup.insert(StructureGroupMap::value_type(pStruct->m_dwStructId, StructureList())).first;
    it->second.push_back(pStruct);
}

// 0x531620
BOOL UnregisterStructure(CICATStruct* pStruct)
{
    StructureGroupMap::iterator itGroup = g_mapStructureGroup.find(pStruct->m_dwStructId);
    if (itGroup == g_mapStructureGroup.end())
        return FALSE;
    StructureList& list = itGroup->second;
    for (StructureList::iterator it = list.begin(); it != list.end(); ++it)
    {
        if (*it == pStruct)
        {
            list.erase(it);
            return TRUE;
        }
    }
    return FALSE;
}

// 0x5316F0
int CountRegisteredStructures(DWORD dwStructId)
{
    StructureGroupMap::iterator it = g_mapStructureGroup.find(dwStructId);
    if (it == g_mapStructureGroup.end())
        return 0;
    return (int)it->second.size();
}

// 0x531750
BOOL AreAllStructuresBroken(DWORD dwStructId)
{
    StructureGroupMap::iterator itGroup = g_mapStructureGroup.find(dwStructId);
    if (itGroup == g_mapStructureGroup.end())
        return TRUE;
    StructureList& list = itGroup->second;
    for (StructureList::iterator it = list.begin(); it != list.end(); ++it)
    {
        if (!(*it)->IsBroken())
            return FALSE;
    }
    return TRUE;
}

// 0x5317F0
BOOL AreAllStructuresOpen(DWORD dwStructId)
{
    StructureGroupMap::iterator itGroup = g_mapStructureGroup.find(dwStructId);
    if (itGroup == g_mapStructureGroup.end())
        return TRUE;
    StructureList& list = itGroup->second;
    for (StructureList::iterator it = list.begin(); it != list.end(); ++it)
    {
        if (!(*it)->IsOpen())
            return FALSE;
    }
    return TRUE;
}

// 0x5306C0
void ClearRegisteredStructures()
{
    g_mapStructureGroup.clear();
}

// 0x531890
int UpdateStructureAnimation(DWORD dwFortressId, DWORD dwStructId, int nDirection, WORD wFlags)
{
    // The binding key of the gate (SBoundControl.h): kind 1, the fortress, the structure; bit 31
    // selects the second side.
    const DWORD dwKey = dwStructId | ((dwFortressId | 0x100) << 16);
    SBoundModelSlot* apSide[2];
    int bWasAnimating = 0;
    for (int i = 0; i < 2; ++i)
    {
        SBoundModelSlot* pSlot = FindBoundControl(dwKey | ((DWORD)i << 31));
        apSide[i] = pSlot;
        if (!pSlot)
            continue;
        if (pSlot->bAnimating)
            bWasAnimating = 1;
        pSlot->bAnimating = 0;
        if (pSlot->pModel)
        {
            StopModelAnimation(pSlot->pModel, g_aAnimationSetNames[ANIMSET_DEFAULT], 0, 0);
            StopModelAnimation(pSlot->pModel, g_aAnimationSetNames[ANIMSET_DEFAULT], 61, 0);
        }
    }

    if (CountRegisteredStructures(dwStructId) > 0)
        return 1;
    if (nDirection == 0 || (nDirection < 0 && !bWasAnimating))
        return bWasAnimating;

    SBoundModelSlot* pSlot = ((wFlags & 1) && apSide[1]) ? apSide[1] : apSide[0];
    if (!pSlot)
        return 0;
    if (nDirection > 0 || bWasAnimating)
        pSlot->bAnimating = 1;
    if (pSlot->pModel)
        PlayModelAnimation(pSlot->pModel, g_aAnimationSetNames[ANIMSET_DEFAULT], (wFlags & 2) ? 61 : 0, 0, 200, 0, 1.0f, 1.0f);
    return bWasAnimating;
}
