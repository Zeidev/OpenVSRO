#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager (0x0111A02C): ResolveMove (winsock2.h first)
#include "CIDecoSkill.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <math.h>                               // sqrt / atan
#include <stdlib.h>                             // rand
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640) / BSAssertDialog (0x49E490)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/EngineMath.h"            // Vector3
#include "ICompoundObj.h"
#include "IObjRenderer.h"
#include "CCObjAnimation.h"
#include "CICharactor.h"
#include "CICUser.h"                            // g_CICUserRuntimeClass (0x00EF1BC0)
#include "CICPlayer.h"                          // g_pLocalPlayer (0x00EEF5EC), g_CICPlayerRuntimeClass
#include "CIGIDObject.h"                        // GetGidObject (0x9C3220)
#include "CIDecoStopObj.h"
#include "CIDecoMoveObj.h"
#include "CIDecoDamageEffect.h"
#include "CIDPHawk.h"                           // the hawk of SCRIPT_HAWK entries; ApproachAngle (0xA56CD0)
#include "SkillManager.h"                       // RegisterSkillInstance / UnregisterSkillInstance
#include "CEntityManager.h"                     // g_pEntityManager: CreateEntity / FindEntity
#include "CRuntimeClassRegistry.h"              // g_RuntimeClassRegistry: FindClass (0xB9B6A0)
#include "CGEffSoundBody.h"                     // g_pSoundBody (0x0110AAD8)
#include "CGInterface.h"                        // g_pCGInterface (0x0110F80C)
#include "CGame.h"                              // g_Game (the client settings), GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGlobalObj.h"                         // g_GlobalObj: the renderer / the effect manager
#include "IEasyFxSystem.h"
#include "IEasyFxEffect.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: FindSkillDataOnDemand / GetUsableCharacterObjects
#include "GlobalEffectManager.h"                // g_GlobalEffectManager: FindSkillEffectDef (0xA95DC0)
#include "CPSMission.h"                         // g_nRegionLoadCount (0x0110A7D4)
#include "CDataManager.h"                       // g_charVisualChangeData: Apply / RemoveMatchingSkillVisuals
#include "EquipGearByLevel.h"                   // EquipGearByLevelImpl (0x9E3C40)
#include "MsgStreamBuffer.h"
#include "TypeID.h"                             // STypeID (the weapon's TypeID4)
#include "Data/CSkillData.h"
#include "Data/CCharacterData.h"                // SCharacterRecord (the gender column)
#include "Data/SObjectDefinition.h"
#include "SSkillEffectDef.h"
#include "SSkillEffectPhase.h"
#include "SSkillEffectPhaseGroup.h"
#include "SSkillEffectPhaseTable.h"
#include "SSkillEffectTarget.h"
#include "SSkillAfterimage.h"
#include "SHealthUpdate.h"
#include "DecoEffectPlacement.h"                // ShouldDisplayEntityEffect / CreateScaledEntityEffect /
                                                // ComputeAttachWorldPosition
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_fElapsedTime / g_nFrameTickDelta
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)
#include "Landscape/MapEngine/ModelResourceCache.h" // the model instances (0x9EF0C0 / 0x9EF2F0)

// --- unported callees (typed externs with their addresses) ------------------------------------------------

// --- globals ------------------------------------------------------------------------------------------------
// 0x0110A808 (registered at 0xD77160): "CIDecoSkill", sizeof 0x190, base CIDeco.
SGWndRuntimeClass g_CIDecoSkillRuntimeClass("CIDecoSkill", CIDecoSkill::CreateObject, CIDecoSkill::DestroyObject,
                                            &g_CIDecoRuntimeClass, sizeof(CIDecoSkill), 0);

// 0x0110A7D0 (NetProcessInNavAndSkill.cpp): a skill action message arrived; the caster then keeps its angle.
extern BYTE g_bSkillActionReceived;

namespace
{
    // 0x00EC5E5C (static initialiser 0xD77140): the model node the aim of a skill turns.
    LString s_strSpineBase("Spine_Base");
    // 0x0110A828: the count shown by the auto-cancel debug line.
    BYTE    s_byAutoCancelCount = 0;

    // The animation arguments every play / stop of the decoration passes.
    const DWORD kAnimationBlendMs = 200;
    const float kAnimationRange   = 1.0f;
    const float kSoundScale       = 1.0f;
    // The GM message colour.
    const int   kGmTextAlpha = 255;
    const DWORD kGmTextColor = 0xFFFF1E00;
    // The aim of the spine: no pitch closer than 15 units, at most 30 degrees, turned at 100 degrees / s.
    const float kAimMinDistance = 15.0f;
    const float kAimMaxPitch    = 0.52359879f;
    const float kAimTurnSpeed   = 1.7453291f;
    // The caster turns to its target at 10 radians per second.
    const float kTurnRate = 10.0f;
    // The skill motion: the cancel timer (1, 2 s), the timer the motion pauses (11); the packet's motion
    // speed and trail interval; a packet place more than 10 units off replaces the resolved one.
    const DWORD kMoveTimeoutTimer   = 1;
    const DWORD kMoveTimeoutMs      = 2000;
    const DWORD kMoveEndTimer       = 11;
    const float kPacketMoveSpeed    = 500.0f;
    const float kPacketMoveTrail    = 20.0f;
    const float kPlaceCorrection    = 10.0f;
    // ResolveMove: the move failed / the target was not reached.
    const DWORD kMoveBlocked   = 0x10000000;
    const DWORD kMoveStopped   = 0x00000001;
    // The resource kinds of an entry (SSkillEffectPhase::byResourceKind).
    enum
    {
        RESOURCE_NONE   = 0,   // only the start sound
        RESOURCE_MODEL  = 1,   // a .bsr model
        RESOURCE_EFFECT = 2,   // an .efp effect
        RESOURCE_SOUND  = 3,   // a .wav played at the caster
        RESOURCE_WEAPON = 5,
    };
    // The attach types of an entry (SSkillEffectPhase::byType).
    enum
    {
        ATTACH_PLACED      = 0,    // placed once
        ATTACH_FOLLOW      = 1,    // follows its target node
        ATTACH_FOLLOW_LOOP = 2,    // follows, looping
        ATTACH_AT_TARGET   = 3,    // a stop object (or a projectile with wColumn12) at the target
        ATTACH_ON_TARGET   = 4,    // a skill decoration of its own on the target
        ATTACH_FROM_TARGET = 5,    // projectiles from the targets / stop objects at the caster
        ATTACH_SWING       = 6,    // a turned effect at the caster (the weapon swing)
        ATTACH_PROJECTILE  = 7,    // a projectile to the target(s)
        ATTACH_NO_TARGET   = 8,    // a projectile without target
        ATTACH_PROJECTILE2 = 10,
    };
    // The script flags of an entry handled here (SSkillEffectPhase::dwScriptFlags).
    enum
    {
        SCRIPT_BONE_EFFECTS = 0x0001,
        SCRIPT_HAWK         = 0x0004,
        SCRIPT_SHAKE_1      = 0x0008,
        SCRIPT_SHAKE_2      = 0x0010,
        SCRIPT_SHAKE_3      = 0x0080,
        SCRIPT_SHAKE_4      = 0x0100,
    };
    // The aim kinds (SSkillEffectDef::byRotation): the spine axis and sign of the pitch.
    enum { AIM_NEG_Z = 1, AIM_X = 2, AIM_Y = 3, AIM_Z = 4, AIM_NEG_X = 5, AIM_NEG_Y = 6 };
    // The model codes of a skill (CSkillData parameters).
    const DWORD kMschRandomGear      = 3;     // 'msch' kind: a random character with random gear
    const DWORD kMschModelVariant1   = 5;
    const DWORD kMschModelVariant2   = 6;
    const DWORD kPmhpFull            = 100;   // 'pmhp' third value
    const int   kMschDefaultMaxLevel = 140;
    // The skill definition's refresh codes (aawAnimation[3][0]).
    const WORD  kRefreshPlain = 1000;
    const WORD  kRefreshSkill = 1001;
    // The effect id of the 'hitm' attachment removed at the end.
    const int   kHitMarkEffectId = (int)0x80000029;
    // The states of the caster used here.
    enum { CHAR_STATE_DEAD = 1, CHAR_STATE_CAST = 2, CHAR_STATE_STAND = 3, CHAR_STATE_MOVE = 9 };
    const WORD kStatesKeepingMovement = 0x30;
    // The default animation of a loose model.
    const int  kAnimationLoad = 0;

    // "Invalid skill(%d)" (0xDE5878 / 0xDE5860, CP949).
    const wchar_t s_szInvalidSkill[]  = L"\uC720\uD6A8\uD558\uC9C0 \uC54A\uB294 \uC2A4\uD0AC(%d)";
    const char    s_szInvalidSkillA[] = "\xC0\xAF\xC8\xBF\xC7\xCF\xC1\xF6 \xBE\xCA\xB4\xC2 \xBD\xBA\xC5\xB3(%d)";
    // 0xDE5900
    const wchar_t s_szNoEffectInfo[]  = L"m_pSkillEffInfo == NULL";
    // 0xDE57B8
    const wchar_t s_szAutoCancel[]    = L"-->  Skill Auto Cancel(%d) %d";

    // The swing angles in degrees (0x00EC5E82 .. 0x00EC5EAE), indexed from a table start by the result group:
    // per weapon kind (TypeID4) and end animation of the caster. The tables overlap (exact).
    const WORD s_awSwingAngle[] =
    {
        0, 45, 305, 90, 325, 55, 155, 270, 0, 25, 270, 270, 330, 0, 45, 30, 330, 150, 270, 45, 225, 30, 330
    };
    enum
    {
        SWING_TYPE9_ANIM2  = 0,  SWING_TYPE9_ANIM5  = 2,                          // 0xEC5E82 / 0xEC5E86
        SWING_TYPE8_ANIM2  = 4,  SWING_TYPE8_ANIM5  = 5,  SWING_TYPE8_ANIM16 = 6, // 0xEC5E8A / 8C / 8E
        SWING_TYPE7_ANIM2  = 8,  SWING_TYPE7_ANIM5  = 9,                          // 0xEC5E92 / 94
        SWING_TYPE45_ANIM2 = 10, SWING_TYPE45_ANIM5 = 11,                         // 0xEC5E96 / 98
        SWING_TYPE45_ANIM16 = 12, SWING_TYPE45_ANIM17 = 13,                       // 0xEC5E9A / 9C
        SWING_TYPE23_ANIM2 = 14, SWING_TYPE23_ANIM5 = 16,                         // 0xEC5E9E / A2
        SWING_TYPE23_ANIM16 = 18, SWING_TYPE23_ANIM17 = 20,                       // 0xEC5EA6 / AA
    };
    // The end animations the swing tables know.
    enum { ANIM_SWING_2 = 2, ANIM_SWING_5 = 5, ANIM_SWING_16 = 0x10, ANIM_SWING_17 = 0x11 };
    const float kDegToRad = 0.01745329238474369f;
    const float kTwoPi    = 6.283185482025146f;

    // Start the default animation nIndex of the loose model pModel through the shared player.
    void PlayModelDefaultAnimation(ICompoundObj* pModel, int nIndex)
    {
        g_DecoAnimationPlayer.m_pAnim = pModel;
        g_DecoAnimationPlayer.PlayDefaultAnimation(nIndex, 0, 0, 0, 1.0f, 1.0f);
        g_DecoAnimationPlayer.m_pAnim = NULL;
    }

    // The model of a character (the original reaches it through m_pAnimation->m_pAnim each time).
    ICompoundObj* ModelOf(CIObject* pObject)
    {
        return pObject->m_pAnimation->m_pAnim;
    }

    // The CIObject region place (+0x74) as the NavPlace the region manager moves.
    NavPlace* PlaceOf(CIObject* pObject)
    {
        return reinterpret_cast<NavPlace*>(&pObject->m_dwUnknown74);
    }

    // The scale of an entry's effect / model on pCaster: its scale, times fScript94 when set.
    float GetEntryScale(const SSkillEffectPhase* pPhase, const CICharactor* pCaster)
    {
        if ((pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_0x2000) && pPhase->fScript94 != 0.0f)
            return pCaster->m_fScale * pPhase->fScript94;
        return pCaster->m_fScale;
    }

    // An effect of an entry: no effect, model or entity yet, the opaque finished fade.
    void InitEntryEffect(SActiveEffect* pEffect, const SSkillEffectPhase* pPhase, BYTE bFollowTarget)
    {
        pEffect->pEffect       = NULL;
        pEffect->pModel        = NULL;
        pEffect->dwEntityId    = 0;
        pEffect->pTarget       = SSkillEffectTarget::ColumnA(pPhase);
        pEffect->pPhase        = pPhase;
        pEffect->w2C           = 0;
        pEffect->wRandomValue  = 0;
        pEffect->byFlag30      = bFollowTarget;
        pEffect->fHeightOffset = 0.0f;
        pEffect->pChildren     = NULL;
    }

    // The hit-number / swing angle of the result group nGroup (radians) for the caster's weapon kind and end
    // animation; *ppFile becomes the critical pierce effect for a spear / glaive without a table angle.
    float GetSwingAngle(CICharactor* pCaster, int nEndAnimation, short nGroup, const LString** ppFile)
    {
        static LString s_strPierceCritical("hiteffect\\hit_1_pierce_critical.efp");   // 0x0110A86C
        float fDegrees = 0.0f;
        const SObjectDefinition* pWeapon = reinterpret_cast<const SObjectDefinition*>(pCaster->HandleEvent());
        if (!pWeapon)
            return fDegrees * kDegToRad;
        int nTable = -1;
        switch (STypeID(pWeapon->wTypeBits).GetTID4())
        {
        case 2:
        case 3:
            switch (nEndAnimation)
            {
            case ANIM_SWING_2:  nTable = SWING_TYPE23_ANIM2;  break;
            case ANIM_SWING_5:  nTable = SWING_TYPE23_ANIM5;  break;
            case ANIM_SWING_16: nTable = SWING_TYPE23_ANIM16; break;
            case ANIM_SWING_17: nTable = SWING_TYPE23_ANIM17; break;
            }
            break;
        case 4:
        case 5:
            switch (nEndAnimation)
            {
            case ANIM_SWING_2:  nTable = SWING_TYPE45_ANIM2;  break;
            case ANIM_SWING_5:  nTable = SWING_TYPE45_ANIM5;  break;
            case ANIM_SWING_16: nTable = SWING_TYPE45_ANIM16; break;
            case ANIM_SWING_17: nTable = SWING_TYPE45_ANIM17; break;
            }
            if (nTable >= 0)
                fDegrees = (float)s_awSwingAngle[nTable + nGroup];
            if (fDegrees == 0.0f)
                *ppFile = &s_strPierceCritical;
            return fDegrees * kDegToRad;
        case 7:
            if (nEndAnimation == ANIM_SWING_2)
                nTable = SWING_TYPE7_ANIM2;
            else if (nEndAnimation == ANIM_SWING_5)
                nTable = SWING_TYPE7_ANIM5;
            break;
        case 8:
            switch (nEndAnimation)
            {
            case ANIM_SWING_2:  nTable = SWING_TYPE8_ANIM2;  break;
            case ANIM_SWING_5:  nTable = SWING_TYPE8_ANIM5;  break;
            case ANIM_SWING_16: nTable = SWING_TYPE8_ANIM16; break;
            }
            break;
        case 9:
            if (nEndAnimation == ANIM_SWING_2)
                nTable = SWING_TYPE9_ANIM2;
            else if (nEndAnimation == ANIM_SWING_5)
                nTable = SWING_TYPE9_ANIM5;
            break;
        }
        if (nTable >= 0)
            fDegrees = (float)s_awSwingAngle[nTable + nGroup];
        return fDegrees * kDegToRad;
    }
}

// 0xA54180
CIDecoSkill::CIDecoSkill()
    : m_nState(STATE_IDLE)
    , m_pCaster(NULL)
    , m_nSkillId(0)
    , m_pEffectDef(NULL)
    , m_bHasSoundPosition(0)
    , m_nResultCount(0)
    , m_nAppliedGroups(0)
    , m_nPhaseBase(0)
    , m_nGroupIndex(0)
    , m_bKeepEffectsOnEnd(0)
    , m_bCastAnimating(0)
    , m_bCastState(0)
    , m_dwParamC8(0)
    , m_dwTargetGID(0)
    , m_bFinished(0)
    , m_byUnknown0DC(0)
    , m_dwInstanceId(0)
    , m_dwHasteValue(0)
    , m_bCancelled(0)
    , m_bAimSpine(0)
    , m_fAimHeightOffset(0.0f)
    , m_dwFlags(0)
    , m_pFallbackTarget(NULL)
    , m_nLoadingSerial(g_nRegionLoadCount)
    , m_dwAnimHandle(0)
    , m_pAfterimage(NULL)
    , m_pSkillData(NULL)
    , m_pCurrentPhase(NULL)
    , m_pColorPhase(NULL)
    , m_pfnUpdate(NULL)
    , m_pfnOnEnd(NULL)
    , m_dwCastTargetGID(0)
{
    for (int i = 0; i < 6; ++i)
        m_anAnimation[i] = -1;
    m_moveTarget.dw00      = 0;
    m_moveTarget.dw04      = 0;
    m_moveTarget.wRegionID = 0;
    m_moveTarget.x         = 0.0f;
    m_moveTarget.y         = 0.0f;
    m_moveTarget.z         = 0.0f;
}

// 0xA53DD0
CIDecoSkill::~CIDecoSkill()
{
    // The colour fade of the entry stops unless the caster's own Hwan decoration hides it.
    if (!(m_dwFlags & FLAG_CASTER_OWNED) || !m_pCaster->GetStealthKind())
    {
        if (m_pColorPhase && (m_pColorPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_COLOR) && m_pCaster)
            ModelOf(m_pCaster)->StopMovementInterpolation();   // slot 19
    }
    if (m_pfnOnEnd)
        (this->*m_pfnOnEnd)();
    ClearActiveEffects();
    if (m_dwInstanceId)
    {
        UnregisterSkillInstance(m_dwInstanceId);
        m_dwInstanceId = 0;
    }
    if (m_pEffectDef)
        m_pCaster->ApplyActionFlagRule(1, 2, m_pEffectDef->byColumn02 != 0, NULL, 0, 0, 0);
    if (m_bAimSpine)
    {
        ModelOf(m_pCaster)->StopNodeRotation(s_strSpineBase, 0);
        m_bAimSpine = 0;
    }
    if (m_bCastState)
        AutoCancelSkillAction();
    // The containers and ~CIDeco (0xA47CE0) follow.
}

// 0xA54420
CIDecoSkill* CIDecoSkill::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDecoSkill));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDecoSkill();
}

// 0xA4D4B0
void CIDecoSkill::DestroyObject(CIDecoSkill* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA54330).
    if (pObject)
    {
        pObject->~CIDecoSkill();
        MemCacheFree(pObject);
    }
}

// 0xA53FA0 (slot 0)
void* CIDecoSkill::GetClassMetadataAddress()
{
    return &g_CIDecoSkillRuntimeClass;
}

// 0xA53FB0 (slot 1)
INT_PTR CIDecoSkill::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDecoSkillRuntimeClass.pParent;
}

// 0xA51100 (slot 5)
void CIDecoSkill::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId == kMoveTimeoutTimer)
        AutoCancelSkillAction();
}

// --- starting the skill -------------------------------------------------------------------------------------

// 0xA53610
int CIDecoSkill::BeginSkill(CICharactor* pCaster, int nSkillId)
{
    m_nState   = STATE_SERVER;
    m_pCaster  = pCaster;
    m_nSkillId = nSkillId;
    m_pEffectDef = g_GlobalEffectManager.FindSkillEffectDef(nSkillId);
    if (!m_pEffectDef)
    {
        if (g_pCGInterface && g_pLocalPlayer->GetAccountFlag0())
            g_pCGInterface->ShowSystemMessageColorFormat(kGmTextAlpha, kGmTextColor, 1, s_szInvalidSkill, m_nSkillId);
        BSDebugOutput(s_szInvalidSkillA, m_nSkillId);
        return 0;
    }
    m_pAnimationName = m_pEffectDef->pFile04;
    m_pAfterimage    = &m_pEffectDef->afterimage;
    m_pSkillData     = nSkillId >= 0 ? g_GlobalDataManager.FindSkillDataOnDemand(nSkillId) : NULL;

    // One animation of each of the three groups, picked by the seed.
    BYTE bAny = 0;
    for (int nPhase = PHASE_CAST; nPhase < PHASE_COUNT; ++nPhase)
    {
        const BYTE byCount = m_pEffectDef->abAnimationCount[nPhase];
        if (!byCount)
            continue;
        m_anAnimation[nPhase] = (short)m_pEffectDef->aawAnimation[nPhase][(BYTE)(m_byRandomSeed % (short)byCount)];
        if (nPhase != PHASE_END)
            bAny = 1;
    }
    if (!m_pEffectDef->abAnimationCount[PHASE_END] && !bAny && nSkillId >= 0)
    {
        DestroyObject(this);
        return 0;
    }

    pCaster->AddAttachedEntity(this);
    if (m_anAnimation[PHASE_ACTION] != -1)
    {
        m_bCastAnimating = 1;
        pCaster->SetAnimation(m_pAnimationName, m_anAnimation[PHASE_ACTION], kAnimationBlendMs, kAnimationBlendMs, 0,
                              pCaster->m_fHwanSpeedRatio, kAnimationRange);
    }
    if (m_anAnimation[PHASE_CAST] != -1 || m_anAnimation[PHASE_ACTION] != -1 || m_anAnimation[PHASE_END] != -1)
    {
        m_bCastState = 1;
        m_pCaster->TryEnterState(CHAR_STATE_CAST, (INT_PTR)this);
    }
    if (m_bCastAnimating)
        m_pCaster->ClearState(CHAR_STATE_STAND);
    m_pCaster->ApplyActionFlagRule(1, 1, m_pEffectDef->byColumn02 == 1, NULL, 0, 0, 0);
    m_byPhase = PHASE_CAST;
    AdvanceSkillPhase();
    m_pCaster->ClearState(CHAR_STATE_STAND);
    return 1;
}

// 0xA54F00
int CIDecoSkill::BeginSkillAction(DWORD dwInstanceId, CIGIDObject* pCaster, int nSkillId, CMsgStreamBuffer* pMsg,
                                  CIGIDObject* pFallbackTarget)
{
    m_nState   = STATE_SERVER;
    m_pCaster  = static_cast<CICharactor*>(pCaster);
    m_nSkillId = nSkillId;
    SetSkillInstance(dwInstanceId);
    m_pEffectDef = g_GlobalEffectManager.FindSkillEffectDef(m_nSkillId);
    if (!m_pEffectDef)
    {
        if (g_pCGInterface && g_pLocalPlayer->GetAccountFlag0())
            g_pCGInterface->ShowSystemMessageColorFormat(kGmTextAlpha, kGmTextColor, 1, s_szInvalidSkill, m_nSkillId);
        BSDebugOutput(s_szInvalidSkillA, m_nSkillId);
        pMsg->m_nRead = pMsg->m_nWritten;   // the rest of the packet is dropped
        return 0;
    }
    m_pAnimationName = m_pEffectDef->pFile04;
    m_pAfterimage    = &m_pEffectDef->afterimage;
    const bool bClientEffect = nSkillId < 0;
    m_pSkillData = !bClientEffect ? g_GlobalDataManager.FindSkillDataOnDemand(nSkillId) : NULL;

    const WORD wRefresh = m_pEffectDef->aawAnimation[3][0];
    if (wRefresh == kRefreshPlain)
        m_pCaster->RequestModelRefresh(m_nSkillId, 1);
    else if (wRefresh == kRefreshSkill)
        m_pCaster->RequestModelRefresh(m_nSkillId, 0);

    m_pFallbackTarget = pFallbackTarget;
    m_vecResultGroups.resize(m_pEffectDef->byKeyEntryCount);
    ApplyActionPacketState(pMsg, m_nSkillId, 0);

    // The aim: the height of the target node above the caster's node.
    if (m_pEffectDef->byRotation)
    {
        m_bAimSpine = 1;
        const SSkillEffectPhase* pAimPhase = m_pEffectDef->pLightPhase;
        CIGIDObject* pTarget = GetTarget();
        float fOffset = 0.0f;
        if (pAimPhase && pTarget)
        {
            CICharactor* pTargetChar = static_cast<CICharactor*>(pTarget);
            WORD        wRegion = 0;
            D3DXVECTOR3 vNode(0.0f, 0.0f, 0.0f);
            float       afModelPos[3];
            ComputeAttachWorldPosition(m_pCaster, SSkillEffectTarget::ColumnA(pAimPhase), &wRegion, &vNode, 0, 0.0f);
            // The caster's height against the caster's ride, when he has one (the original takes the
            // target's ride).
            CICharactor* pRide = m_pCaster->GetRideObject();
            const float* pfCasterModel = ModelOf(pRide ? pRide : static_cast<CIObject*>(m_pCaster))->GetPosition(afModelPos);
            const float fCasterHeight = vNode.y - pfCasterModel[1];
            ComputeAttachWorldPosition(pTargetChar, SSkillEffectTarget::ColumnB(pAimPhase), &wRegion, &vNode, 1, 0.0f);
            pRide = pTargetChar->GetRideObject();
            const float* pfTargetModel = ModelOf(pRide ? pRide : pTargetChar)->GetPosition(afModelPos);
            fOffset = (vNode.y - pfTargetModel[1]) - fCasterHeight;
        }
        m_fAimHeightOffset = fOffset;
    }

    BYTE bAny = 0;
    for (int nPhase = PHASE_CAST; nPhase < PHASE_COUNT; ++nPhase)
    {
        const BYTE byCount = m_pEffectDef->abAnimationCount[nPhase];
        if (!byCount)
            continue;
        m_anAnimation[nPhase] = (short)m_pEffectDef->aawAnimation[nPhase][(BYTE)(m_byRandomSeed % (short)byCount)];
        if (nPhase != PHASE_END)
            bAny = 1;
    }
    if (!m_pEffectDef->abAnimationCount[PHASE_END] && !bAny && !bClientEffect)
    {
        DestroyObject(this);
        return 0;
    }

    m_pCaster->AddAttachedEntity(this);
    if (m_anAnimation[PHASE_ACTION] != -1)
    {
        m_bCastAnimating = 1;
        m_pCaster->SetAnimation(m_pAnimationName, m_anAnimation[PHASE_ACTION], kAnimationBlendMs, kAnimationBlendMs,
                                0, m_pCaster->m_fHwanSpeedRatio, kAnimationRange);
    }
    if (m_anAnimation[PHASE_CAST] != -1 || m_anAnimation[PHASE_ACTION] != -1 || m_anAnimation[PHASE_END] != -1)
    {
        m_bCastState = 1;
        m_pCaster->TryEnterState(CHAR_STATE_CAST, (INT_PTR)this);
    }
    if (m_bCastAnimating)
        m_pCaster->ClearState(CHAR_STATE_STAND);
    m_pCaster->ApplyActionFlagRule(1, 1, m_pEffectDef->byColumn02 == 1, NULL, 0, 0, 0);
    m_byPhase = PHASE_CAST;
    AdvanceSkillPhase();
    return 1;
}

// 0xA53850
void CIDecoSkill::StartSkillAction(DWORD dwInstanceId, CICharactor* pCaster, const SSkillEffectDef* pDef,
                                   int bNoInitialGroup, int bFinishNow, int bShortPhases)
{
    m_nState            = STATE_EFFECT;
    m_bNoInitialGroup   = bNoInitialGroup;
    m_bKeepEffectsOnEnd = 1;
    m_pCaster           = pCaster;
    SetSkillInstance(dwInstanceId);
    m_pEffectDef = pDef;
    if (!pDef)
        return;

    m_pAfterimage    = &pDef->afterimage;
    m_pAnimationName = pDef->pFile04;
    m_pSkillData     = m_nSkillId > 0 ? g_GlobalDataManager.FindSkillDataOnDemand(m_nSkillId) : NULL;
    m_nPhaseBase     = bShortPhases ? 0 : 3;
    if (!bNoInitialGroup)
        ExecuteInitialEffectGroups(m_pEffectDef->apPhaseTables[m_nPhaseBase + 3]);
    ExecuteInitialEffectGroups(m_pEffectDef->apPhaseTables[m_nPhaseBase + 4]);

    if (m_pSkillData)
    {
        const SSkillParamPointers& params = m_pSkillData->m_params;
        if (params.pStns)
        {
            // A stun: the caster freezes.
            m_pCaster->ClearState(CHAR_STATE_MOVE);
            pCaster->m_bAnimationStopped = 1;
            pCaster->m_pAnimation->SetAnimationBlendTime(1, 0.0f);
        }
        if (params.pHste)
            m_dwHasteValue = params.pHste[0];
        if (params.pMsch && params.pMsch[0] == kMschRandomGear)
        {
            // A random character of a random country with random gear.
            const BYTE byCountry = (rand() % 2) == 0 ? 1 : 0;
            LVector<DWORD>::Type* pModels = g_GlobalDataManager.GetUsableCharacterObjects(byCountry);
            const UINT nModels = pModels->size();
            m_pCaster->SetTransformObject((*pModels)[rand() % nModels], NULL);
            int nArmorClass;
            int nWeaponKind;
            if (byCountry == 1)
            {
                const int anArmor[3]  = { 3, 2, 1 };
                nArmorClass = anArmor[rand() % 3u];
                const int anWeapon[9] = { 7, 8, 9, 15, 11, 12, 13, 14, 10 };
                nWeaponKind = anWeapon[rand() % 9u];
            }
            else
            {
                const int anArmor[3]  = { 3, 2, 1 };
                nArmorClass = anArmor[rand() % 3u];
                const int anWeapon[5] = { 3, 2, 5, 4, 6 };
                nWeaponKind = anWeapon[rand() % 5u];
            }
            int nMaxLevel = (BYTE)params.pMsch[1];
            if (!nMaxLevel)
                nMaxLevel = kMschDefaultMaxLevel;
            const SCharacterRecord* pRecord = static_cast<const SCharacterRecord*>(m_pCaster->m_pRefObj);
            EquipGearByLevelImpl(m_pCaster, byCountry, pRecord->dwExt1C4, rand() % nMaxLevel, nArmorClass,
                                 nWeaponKind, 0);
        }
        if (params.pMom)
            m_pCaster->m_byUnknown448 = 2;
    }
    if (m_pEffectDef && m_pEffectDef->aawAnimation[3][0])
        m_pCaster->m_dwRefreshRequested = 0;   // inlined setter 0x9C7B70
    if (m_pEffectDef->bColumn01)
        m_nPhaseBase = 0;
    if (m_pEffectDef->abAnimationCount[4] && !m_nPhaseBase)
    {
        // The ready animation of a ready - wait - shot skill.
        m_pCaster->ClearState(CHAR_STATE_STAND);
        m_bCastAnimating  = 1;
        m_anAnimation[4]  = (short)m_pEffectDef->aawAnimation[4][0];
        m_dwAnimHandle    = (DWORD_PTR)m_pCaster->SetAnimation(m_pAnimationName, m_anAnimation[4], kAnimationBlendMs,
                                                           kAnimationBlendMs, 0, m_pCaster->m_fHwanSpeedRatio,
                                                           kAnimationRange);
    }
    if (m_pCaster && m_nSkillId)
        g_charVisualChangeData.ApplyMatchingSkillVisuals(m_pCaster, m_nSkillId);
    g_pSoundBody->PlayDispatchedSound(L"snd_activate", m_pCaster, m_nSkillId);
    if (bFinishNow)
        FinishSkillAction();
}

// 0xA54020
void CIDecoSkill::StartSkillActionById(DWORD dwInstanceId, CICharactor* pCaster, int nSkillId, int bNoInitialGroup,
                                       int bFinishNow, int bShortPhases)
{
    m_nSkillId = nSkillId;
    StartSkillAction(dwInstanceId, pCaster, g_GlobalEffectManager.FindSkillEffectDef(nSkillId), bNoInitialGroup,
                     bFinishNow, bShortPhases);
}

// 0xA53FC0
void CIDecoSkill::InitializeSkill(DWORD dwInstanceId, CICharactor* pCaster, int nSkillId, int bNoInitialGroup,
                                  int bFinishNow, int /*nUnused*/, const LString* pstrExtra)
{
    m_nSkillId = nSkillId;
    if (pstrExtra)
        m_strName.assign(*pstrExtra, 0, LString::npos);
    StartSkillAction(dwInstanceId, pCaster, g_GlobalEffectManager.FindSkillEffectDef(m_nSkillId), bNoInitialGroup,
                     bFinishNow, 1);
    m_nState = STATE_SCRIPTED;
}

// 0xA530D0
void CIDecoSkill::PlaySkillPhase(int nSkillId, BYTE byTable)
{
    m_nSkillId = nSkillId;
    const SSkillEffectDef* pDef = g_GlobalEffectManager.FindSkillEffectDef(nSkillId);
    if (!m_pCaster)
        m_pCaster = static_cast<CICharactor*>(FindTarget());
    ExecuteInitialEffectGroups(pDef->apPhaseTables[byTable]);
}

// 0xA4D730
void CIDecoSkill::SetOptionalPosition(const D3DXVECTOR3* pvPosition)
{
    if (pvPosition)
    {
        m_bHasSoundPosition = 1;
        m_vSoundPosition    = *pvPosition;
    }
    else
    {
        m_bHasSoundPosition = 0;
    }
}

// 0xA4D5B0
void CIDecoSkill::SetSkillInstance(DWORD dwInstanceId)
{
    m_dwInstanceId = dwInstanceId;
    if (dwInstanceId)
        RegisterSkillInstance(dwInstanceId, this);
}

// --- the packet ---------------------------------------------------------------------------------------------

// 0xA54BE0
void CIDecoSkill::ApplyActionPacketState(CMsgStreamBuffer* pMsg, int nSkillId, int bFirst)
{
    m_byRandomSeed = (BYTE)rand();
    CSkillData* pSkillData = m_pSkillData;
    if (pSkillData)
    {
        const SSkillParamPointers& params = pSkillData->m_params;
        if (params.pMom)
            m_pCaster->m_byUnknown448 = 2;
        if (params.pPmhp && params.pPmhp[2] == kPmhpFull)
            m_pCaster->m_byUnknown448 = 1;
        if (params.pMsch)
        {
            if (params.pMsch[0] == kMschModelVariant1)
                m_pCaster->m_dwModelVariant = 1;   // inlined setter 0x9C7B80
            else if (params.pMsch[0] == kMschModelVariant2)
                m_pCaster->m_dwModelVariant = 2;
        }
    }

    DWORD dwTargetGID = 0;
    pMsg->ReadBytes(&dwTargetGID, sizeof(DWORD));
    if (!m_dwTargetGID)
        m_dwTargetGID = dwTargetGID;
    pMsg->ReadBytes(&m_byActionFlags, sizeof(BYTE));

    if (m_byActionFlags & ACTION_RESULTS)
    {
        ReadSkillResults(pMsg, nSkillId, bFirst);
    }
    else if (!g_bSkillActionReceived && pSkillData && pSkillData->m_params.pFitp)
    {
        // The caster faces the angle of the packet.
        float fAngle = 0.0f;
        pMsg->ReadBytes(&fAngle, sizeof(float));
        fAngle = CIGIDObject::NormalizeAnglePlusHalfPi(fAngle);
        CIGIDObject* pTarget = GetTarget();
        if (pTarget && pTarget != m_pCaster && m_pSkillData)
            m_pCaster->SetAngle(fAngle);
    }

    if (m_byActionFlags & ACTION_MOVE)
    {
        D3DXVECTOR3 vDest;
        int anPosition[3] = { 0, 0, 0 };
        pMsg->ReadBytes(&m_moveTarget.wRegionID, sizeof(WORD));
        pMsg->ReadBytes(anPosition, sizeof(anPosition));
        m_moveTarget.x = (float)anPosition[0];
        m_moveTarget.y = (float)anPosition[1];
        m_moveTarget.z = (float)anPosition[2];
        vDest = D3DXVECTOR3(m_moveTarget.x, m_moveTarget.y, m_moveTarget.z);
        BeginSkillMovement(m_moveTarget.wRegionID, &vDest, kPacketMoveSpeed, kPacketMoveTrail);
        // The caster faces the motion.
        float fHeading = m_pCaster->m_fYaw;
        Vector3 vDelta;
        ComputeRegionDistanceXZ(PlaceOf(m_pCaster), &m_moveTarget, &vDelta);
        D3DXVec3Normalize(reinterpret_cast<D3DXVECTOR3*>(&vDelta), reinterpret_cast<D3DXVECTOR3*>(&vDelta));   // 0x410CD0
        HeadingFromVector(&vDelta, &fHeading);
        if (m_pCaster)
            m_pCaster->SetAngle(fHeading);
    }

    if (m_byActionFlags & ACTION_PLACE)
    {
        NavPlace packetPlace;
        int anPosition[3] = { 0, 0, 0 };
        packetPlace.dw00      = 0;
        packetPlace.dw04      = 0;
        packetPlace.wRegionID = 0;
        packetPlace.w0A       = 0;   // not set by the original (stack residue)
        pMsg->ReadBytes(&packetPlace.wRegionID, sizeof(WORD));
        pMsg->ReadBytes(anPosition, sizeof(anPosition));
        packetPlace.x = (float)anPosition[0];
        packetPlace.y = (float)anPosition[1];
        packetPlace.z = (float)anPosition[2];
        m_moveTarget = packetPlace;
        if (m_pCaster)
        {
            const int bLocal = m_pCaster->IsExactKindOf(&g_CICPlayerRuntimeClass) ? 1 : 0;
            g_pRegionManager->ResolveMove(bLocal, 1, PlaceOf(m_pCaster), &m_moveTarget, NULL,
                                          reinterpret_cast<CGObj*>(m_pCaster));
            if (ComputeRegionDistance3D(&m_moveTarget, &packetPlace, NULL) > kPlaceCorrection)
                m_moveTarget = packetPlace;
            m_pCaster->m_movement.ApplyMovementPacket(&m_moveTarget);
        }
    }
}

// 0xA548E0
void CIDecoSkill::ReadSkillResults(CMsgStreamBuffer* pMsg, int /*nSkillId*/, int bFirst)
{
    BYTE byGroups  = 0;
    BYTE byTargets = 0;
    pMsg->ReadBytes(&byGroups, sizeof(BYTE));
    pMsg->ReadBytes(&byTargets, sizeof(BYTE));
    const int nGroups = byGroups;

    if (bFirst)
    {
        m_vecResultGroups.resize(nGroups);
        m_nAppliedGroups = nGroups;   // shown at once below
    }
    else if (m_nResultCount + (UINT)nGroups > m_vecResultGroups.size())
    {
        // More result groups than the definition has key groups: the rest of the packet is dropped.
        if (!m_pCaster && g_pCGInterface && g_pLocalPlayer->GetAccountFlag0())
            g_pCGInterface->ShowSystemMessageColorFormat(kGmTextAlpha, kGmTextColor, 1, s_szNoEffectInfo);
        pMsg->m_nRead = pMsg->m_nWritten;
        return;
    }

    for (int nGroup = 0; nGroup < nGroups; ++nGroup)
        m_vecResultGroups[m_nResultCount + nGroup].resize(byTargets);

    if (byTargets)
    {
        for (int nTarget = 0; nTarget < byTargets; ++nTarget)
        {
            DWORD dwVictimGID = 0;
            pMsg->ReadBytes(&dwVictimGID, sizeof(DWORD));
            // (The original also looks the victim up here; the result is not used.)
            for (int nGroup = 0; nGroup < nGroups; ++nGroup)
            {
                SSkillResult& result = m_vecResultGroups[m_nResultCount + nGroup][nTarget];
                result.dwSkillId = m_nSkillId;
                result.Read(pMsg);
                result.dwTargetGID = dwVictimGID;
                if (result.byKilled)
                {
                    CICharactor* pVictim = static_cast<CICharactor*>(CIGIDObject::GetGidObject(dwVictimGID));
                    if (pVictim)
                        pVictim->m_byUnknown2A8 = 1;   // dies with this hit
                }
            }
        }
        for (int nGroup = 0; nGroup < nGroups; ++nGroup)
        {
            const int nIndex = m_nResultCount + nGroup;
            if (m_nAppliedGroups > nIndex)
                ApplySkillResults(&m_vecResultGroups[nIndex]);
        }
    }
    m_nResultCount = (short)(m_nResultCount + nGroups);
}

// --- the phases ---------------------------------------------------------------------------------------------

// 0xA534D0
int CIDecoSkill::AdvanceSkillPhase()
{
    const BYTE byPhase = m_byPhase;
    if (byPhase >= PHASE_COUNT)
    {
        if (!m_bKeepEffectsOnEnd)
            StopActiveEffects(1);
        return 0;
    }
    if (byPhase != PHASE_ACTION && m_anAnimation[byPhase] != -1)
    {
        // A caster carrying a registered rider plays it on its own model only.
        CICharactor* pRider = m_pCaster->GetRiderObject();
        if (pRider && pRider->m_dwGID)
            m_dwAnimHandle = (DWORD_PTR)m_pCaster->m_pAnimation->PlayNamedAnimationWithFallback(
                m_pAnimationName, m_anAnimation[byPhase], kAnimationBlendMs, kAnimationBlendMs, 0,
                m_pCaster->m_fHwanSpeedRatio, kAnimationRange);
        else
            m_dwAnimHandle = (DWORD_PTR)m_pCaster->SetAnimation(m_pAnimationName, m_anAnimation[byPhase],
                                                            kAnimationBlendMs, kAnimationBlendMs, 0,
                                                            m_pCaster->m_fHwanSpeedRatio, kAnimationRange);
        m_pCaster->ApplyActionFlagRule(1, 1, m_pEffectDef->byColumn02 == 1, NULL, 0, 0, 0);
    }
    m_byPhase = (BYTE)(byPhase + 1);
    return AdvanceEffectPhase(byPhase);
}

// 0xA53480
int CIDecoSkill::AdvanceEffectPhase(BYTE byPhase)
{
    m_nGroupIndex = 0;
    if (byPhase >= PHASE_COUNT)
        return 0;
    ExecuteNextEffectGroup();
    if (!m_pEffectDef->abAnimationCount[byPhase])
        return AdvanceSkillPhase();
    rand();   // drawn and dropped (exact)
    return 1;
}

// 0xA52FE0
void CIDecoSkill::ExecuteNextEffectGroup()
{
    const SSkillEffectPhaseTable* pTable = m_pEffectDef->apPhaseTables[(BYTE)(m_byPhase - 1)];
    if (!pTable || m_nGroupIndex >= (int)pTable->vecGroups.size())
        return;
    const SSkillEffectPhaseGroup* pGroup = pTable->vecGroups[m_nGroupIndex++];
    if (!pGroup)
        return;
    LVector<SSkillResult>::Type* pResults = NULL;
    if (pGroup->bHasKeyEntry)
    {
        if (m_nAppliedGroups < (int)m_vecResultGroups.size())
            pResults = &m_vecResultGroups[m_nAppliedGroups];
        ++m_nAppliedGroups;
    }
    ExecuteSkillEffectCommands(pGroup, pResults);
}

// 0xA53090
void CIDecoSkill::ExecuteFinalEffectGroup()
{
    if (m_anAnimation[PHASE_ACTION] == -1 || m_pfnUpdate == &CIDecoSkill::UpdateSkillMovement)
        return;
    m_byPhase = PHASE_END;
    StartAnimation();
    m_byPhase = PHASE_COUNT;
    ExecuteNextEffectGroup();
}

// 0xA4D660
void CIDecoSkill::StartAnimation()
{
    if (m_anAnimation[PHASE_ACTION] != -1)
    {
        m_pCaster->SetAnimationState(m_pAnimationName, m_anAnimation[PHASE_ACTION], kAnimationBlendMs);
        m_anAnimation[PHASE_ACTION] = -1;
    }
    const int nAnimation = m_anAnimation[m_byPhase];
    if (nAnimation != -1)
        m_dwAnimHandle = (DWORD_PTR)m_pCaster->SetAnimation(m_pAnimationName, nAnimation, kAnimationBlendMs,
                                                        kAnimationBlendMs, 0, m_pCaster->m_fHwanSpeedRatio,
                                                        kAnimationRange);
    m_pCaster->ApplyActionFlagRule(1, 1, m_pEffectDef->byColumn02 == 1, NULL, 0, 0, 0);
    m_nGroupIndex = 0;
}

// 0xA4D610
void CIDecoSkill::StopAnimation()
{
    if (m_anAnimation[PHASE_ACTION] != -1)
    {
        m_pCaster->SetAnimationState(m_pAnimationName, m_anAnimation[PHASE_ACTION], kAnimationBlendMs);
        m_anAnimation[PHASE_ACTION] = -1;
    }
    m_nSkillId  = 0;
    m_bFinished = 1;
}

// 0xA53120
void CIDecoSkill::FinishSkillAction()
{
    if (m_pSkillData)
    {
        const SSkillParamPointers& params = m_pSkillData->m_params;
        if (params.pMsch && m_pCaster)
            m_pCaster->SetTransformObject(0, NULL);
        if (params.pStns && m_pCaster)
            m_pCaster->m_bAnimationStopped = 0;
        if (params.pMom && m_pCaster)
            m_pCaster->m_byUnknown448 = 0;
        if (params.pHitm)
        {
            CICharactor* pTarget = static_cast<CICharactor*>(CIGIDObject::GetGidObject(m_dwCastTargetGID));
            if (pTarget)
                pTarget->RemoveAttachedEntitiesWithId(kHitMarkEffectId);
        }
    }
    if (m_pEffectDef && m_pEffectDef->aawAnimation[3][0])
        m_pCaster->m_dwRefreshRequested = 1;   // inlined setter 0x9C7B70
    if (m_anAnimation[4] != -1)
    {
        m_pCaster->SetAnimationState(m_pAnimationName, m_anAnimation[4], kAnimationBlendMs);
        m_anAnimation[4] = -1;
    }
    if (m_bCastState)
    {
        m_bCastState = 0;
        m_pCaster->ClearState(CHAR_STATE_CAST);
    }
    if (m_bCastAnimating)
    {
        if (m_anAnimation[PHASE_ACTION] != -1)
        {
            m_pCaster->SetAnimationState(m_pAnimationName, m_anAnimation[PHASE_ACTION], kAnimationBlendMs);
            m_anAnimation[PHASE_ACTION] = -1;
        }
        m_pCaster->TryEnterState(CHAR_STATE_STAND, 0);
    }
    if (m_pEffectDef)
        ExecuteInitialEffectGroups(m_pEffectDef->apPhaseTables[m_nPhaseBase + 5]);
    if (m_pCaster && m_nSkillId)
        g_charVisualChangeData.RemoveMatchingSkillVisuals(m_pCaster, m_nSkillId);
    m_bFinished = 1;
    m_nSkillId  = 0;
    if (m_dwInstanceId)
    {
        UnregisterSkillInstance(m_dwInstanceId);
        m_dwInstanceId = 0;
    }
    StopActiveEffects(1);
}

// 0xA50A00
void CIDecoSkill::AutoCancelSkillAction()
{
    m_bCancelled = 1;
    if (m_bFinished)
        return;
    // A skill that fills the health is never cancelled.
    if (m_pSkillData && m_pSkillData->m_params.pPmhp && m_pSkillData->m_params.pPmhp[2] == kPmhpFull)
        return;

    if (g_Game.m_settings.bLodDebug && m_nAppliedGroups < (int)m_vecResultGroups.size() && g_pCGInterface)
        g_pCGInterface->ShowSystemMessageFormat(0, s_szAutoCancel, s_byAutoCancelCount++,
                                                (int)m_vecResultGroups.size() - m_nAppliedGroups);
    // Every result not shown yet is shown now.
    while (m_nAppliedGroups < (int)m_vecResultGroups.size())
    {
        ApplySkillResults(&m_vecResultGroups[m_nAppliedGroups]);
        ++m_nAppliedGroups;
    }
    if (m_bCastState)
    {
        m_bCastState = 0;
        m_pCaster->ClearState(CHAR_STATE_CAST);
    }
    if (m_anAnimation[PHASE_END] != -1)
    {
        m_pCaster->SetAnimationState(m_pAnimationName, m_anAnimation[PHASE_END], kAnimationBlendMs);
        m_anAnimation[PHASE_END] = -1;
    }
    if (m_bCastAnimating)
    {
        if (m_anAnimation[PHASE_ACTION] != -1)
        {
            m_pCaster->SetAnimationState(m_pAnimationName, m_anAnimation[PHASE_ACTION], kAnimationBlendMs);
            m_anAnimation[PHASE_ACTION] = -1;
        }
        m_pCaster->TryEnterState(CHAR_STATE_STAND, 0);
    }
    m_bFinished = 1;
    m_nSkillId  = 0;
    if (m_dwInstanceId)
    {
        UnregisterSkillInstance(m_dwInstanceId);
        m_dwInstanceId = 0;
    }
    StopActiveEffects(1);
    if (m_pEffectDef && m_pEffectDef->aawAnimation[3][0])
    {
        m_pCaster->m_dwRefreshRequested = 1;   // inlined setter 0x9C7B70
        m_pCaster->TryEnterState(CHAR_STATE_STAND, 0);
    }
}

// --- the effect groups --------------------------------------------------------------------------------------

// 0xA513A0
void CIDecoSkill::ExecuteInitialEffectGroups(const SSkillEffectPhaseTable* pTable)
{
    static LString s_strHawkClass("CIDPHawk");   // 0x0110A82C
    if (!pTable || pTable->vecGroups.empty())
        return;
    const SSkillEffectPhaseGroup* pGroup = pTable->vecGroups[0];
    if (!pGroup)
        return;

    for (LVector<SSkillEffectPhase>::Type::const_iterator itPhase = pGroup->vecPhase.begin();
         itPhase != pGroup->vecPhase.end(); ++itPhase)
    {
        const SSkillEffectPhase* pPhase = &*itPhase;
        m_pCurrentPhase = pPhase;
        StopEffectsByTag(pPhase->byColumn08);

        if (pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_COLOR)
        {
            // The caster's colour fades from dwColorFrom to dwColorTo (r, g, b of 0xAARRGGBB).
            const BYTE* pbyFrom = reinterpret_cast<const BYTE*>(&pPhase->dwColorFrom);
            const BYTE* pbyTo   = reinterpret_cast<const BYTE*>(&pPhase->dwColorTo);
            const D3DXVECTOR3 vFrom(pbyFrom[2] / 255.0f, pbyFrom[1] / 255.0f, pbyFrom[0] / 255.0f);
            const D3DXVECTOR3 vTo(pbyTo[2] / 255.0f, pbyTo[1] / 255.0f, pbyTo[0] / 255.0f);
            ModelOf(m_pCaster)->StartMovementInterpolation(&vFrom, &vTo, pPhase->nColorTime);   // slot 18
            m_pColorPhase = pPhase;
        }
        if (pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_0x1000)
        {
            // The caster grows to fScript8C (and its height with it) over fScriptSeconds90; the old scale is
            // kept in m_fUnknownC8 for StopEffectAndRestoreActor.
            CICharactor* pCaster = m_pCaster;
            ICompoundObj* pModel = ModelOf(pCaster);
            const float fRatio = pPhase->fScript8C / pCaster->m_fScale;
            pCaster->m_fUnknownC8 = pModel ? pModel->GetAnimationSpeed() : pCaster->m_fScale;
            pCaster->SetScale(pPhase->fScript8C);
            pCaster->m_animSpeedBlend.SetTarget(pPhase->fScript8C);
            pCaster->m_animSpeedBlend.SetDuration(pPhase->fScriptSeconds90);
            pCaster->UpdateModelHeight();   // slot 28
            pCaster->m_blend22C.SetTarget(pCaster->m_fModelHeight * fRatio);
            pCaster->m_blend22C.SetDuration(pPhase->fScriptSeconds90);
        }
        if (pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_0x2000)
            m_pCaster->m_fUnknown44C = pPhase->fScript94;

        switch (pPhase->byResourceKind)
        {
        case RESOURCE_MODEL:
        case RESOURCE_EFFECT:
        case RESOURCE_WEAPON:
        {
            SActiveEffect effect;
            switch (pPhase->byType)
            {
            case ATTACH_PLACED:
            case ATTACH_FOLLOW:
            case ATTACH_FOLLOW_LOOP:
                InitEntryEffect(&effect, pPhase, pPhase->byType != ATTACH_PLACED);
                if (pPhase->byResourceKind == RESOURCE_EFFECT)
                {
                    effect.pEffect = CreateScaledEntityEffect(pPhase->pResourceFile, pPhase->byBaseType, m_pCaster);
                    if (!effect.pEffect)
                        break;
                    if (pPhase->byType == ATTACH_FOLLOW_LOOP)
                        effect.pEffect->SetLoop(1);
                }
                else if (pPhase->byResourceKind == RESOURCE_MODEL)
                {
                    effect.pModel = AnimInstance_Acquire(pPhase->pResourceFile, 0, 1);
                    PlayModelDefaultAnimation(effect.pModel, kAnimationLoad);
                }
                else if (!BSAssertDialog(1042, "D:\\vss-od\\Silkroad\\Client\\client\\IDecoSkill.cpp", "0"))
                {
                    __debugbreak();
                }
                effect.StartRandomizedFade();
                if (pPhase->dwScriptFlags & SCRIPT_HAWK)
                {
                    // A hawk takes the model and flies it; the decoration only keeps the hawk.
                    CIEntity* pHawk = g_pEntityManager->CreateEntity(g_RuntimeClassRegistry.FindClass(s_strHawkClass),
                                                                     effect.pModel);
                    static_cast<CIDPHawk*>(pHawk)->m_pLauncher = this;
                    effect.pEffect    = NULL;
                    effect.pModel     = NULL;
                    effect.dwEntityId = pHawk->m_dwEntityId;
                }
                m_listEffects.push_back(effect);
                if (pPhase->byType == ATTACH_PLACED)
                    UpdateAttachedEffectTransform(&effect);
                break;

            case ATTACH_ON_TARGET:
                if (m_pCaster && pPhase->byRepeatCount)
                {
                    for (int nLeft = pPhase->byRepeatCount; nLeft; --nLeft)
                    {
                        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
                        pDeco->StopAnimation();
                        InitEntryEffect(&effect, pPhase, 1);
                        effect.pEffect = CreateScaledEntityEffect(pPhase->pResourceFile, pPhase->byBaseType, m_pCaster);
                        effect.pTarget = SSkillEffectTarget::ColumnB(pPhase);
                        pDeco->m_pCaster = m_pCaster;
                        pDeco->m_listEffects.push_back(effect);
                        m_pCaster->AddAttachedEntity(pDeco);
                    }
                }
                break;

            case ATTACH_FROM_TARGET:
                if (m_pCaster)
                {
                    for (int nLeft = pPhase->byRepeatCount; nLeft; --nLeft)
                    {
                        CIEntity::s_dwPendingCreatorId = m_dwEntityId;
                        CIDecoStopObj* pStop = static_cast<CIDecoStopObj*>(
                            g_pEntityManager->CreateEntity(&g_CIDecoStopObjRuntimeClass, NULL));
                        WORD        wRegion = 0;
                        D3DXVECTOR3 vPosition;
                        ComputeAttachWorldPosition(m_pCaster, SSkillEffectTarget::ColumnB(pPhase), &wRegion, &vPosition,
                                                   1, 0.0f);
                        pStop->InitializeSkillEffect(pPhase, wRegion, &vPosition, m_pCaster->m_fYaw);
                    }
                }
                break;
            }
            break;
        }

        case RESOURCE_SOUND:
            g_pSoundBody->PlayOneShotSound(*pPhase->pResourceFile,
                                           reinterpret_cast<const Vector3*>(&m_pCaster->m_vWorldPos), kSoundScale);
            break;
        }
        PlaySkillSounds(pPhase);
    }
}

// 0xA51BC0
void CIDecoSkill::ExecuteSkillEffectCommands(const SSkillEffectPhaseGroup* pGroup,
                                             LVector<SSkillResult>::Type* pResults)
{
    static LString s_strHawkClass("CIDPHawk");   // 0x0110A888
    if (!pGroup)
        return;

    for (LVector<SSkillEffectPhase>::Type::const_iterator itPhase = pGroup->vecPhase.begin();
         itPhase != pGroup->vecPhase.end(); ++itPhase)
    {
        const SSkillEffectPhase* pPhase = &*itPhase;
        m_pCurrentPhase = pPhase;
        if (m_bAimSpine && (pPhase->byFlags & SSkillEffectPhase::FLAG_LAST))
        {
            ModelOf(m_pCaster)->StopNodeRotation(s_strSpineBase, 0);
            m_bAimSpine = 0;
        }
        StopEffectsByTag(pPhase->byColumn08);

        bool bEntryDone = true;   // false: the entry started nothing; its results are shown without effect
        switch (pPhase->byResourceKind)
        {
        case RESOURCE_NONE:
            if (pPhase->pSound98 && m_pCaster)
                g_pSoundBody->PlayOneShotSound(*pPhase->pSound98,
                                               reinterpret_cast<const Vector3*>(&m_pCaster->m_vWorldPos), kSoundScale);
            break;

        case RESOURCE_SOUND:
            g_pSoundBody->PlayOneShotSound(*pPhase->pResourceFile,
                                           reinterpret_cast<const Vector3*>(&m_pCaster->m_vWorldPos), kSoundScale);
            break;

        case RESOURCE_MODEL:
        case RESOURCE_EFFECT:
        case RESOURCE_WEAPON:
        {
            SActiveEffect effect;
            InitEntryEffect(&effect, pPhase, pPhase->byType != ATTACH_PLACED);
            switch (pPhase->byType)
            {
            case ATTACH_PLACED:
            case ATTACH_FOLLOW:
            case ATTACH_FOLLOW_LOOP:
            {
                if (pPhase->byResourceKind == RESOURCE_EFFECT)
                {
                    effect.pEffect = CreateScaledEntityEffect(pPhase->pResourceFile, pPhase->byBaseType, m_pCaster);
                    if (!effect.pEffect)
                    {
                        bEntryDone = false;
                        break;
                    }
                    effect.pEffect->SetScale(GetEntryScale(pPhase, m_pCaster));
                    if (pPhase->byType == ATTACH_FOLLOW_LOOP)
                        effect.pEffect->SetLoop(1);
                }
                else if (pPhase->byResourceKind == RESOURCE_MODEL)
                {
                    effect.pModel = AnimInstance_Acquire(pPhase->pResourceFile, 0, 1);
                    effect.pModel->SetAnimationSpeed(GetEntryScale(pPhase, m_pCaster));   // the model's scale
                    PlayModelDefaultAnimation(effect.pModel, kAnimationLoad);
                }
                else if (!BSAssertDialog(1351, "D:\\vss-od\\Silkroad\\Client\\client\\IDecoSkill.cpp", "0"))
                {
                    __debugbreak();
                }
                effect.StartRandomizedFade();
                if (pPhase->dwScriptFlags & SCRIPT_BONE_EFFECTS)
                    SpawnBoneEffects(pPhase, &effect, 1);

                bool bSounds = true;
                const BYTE byLinkTag = pPhase->byColumn06;
                if (byLinkTag)
                {
                    // The effect joins the children of the stop object the linked entry spawned.
                    CIEntity* pLinked = g_pEntityManager->FindEntity(m_adwLinkedEntity[byLinkTag]);
                    if (!pLinked)
                        bSounds = false;
                    else if (pLinked->IsDerivedKindOf(&g_CIDecoStopObjRuntimeClass))
                    {
                        CIDecoStopObj* pStop = static_cast<CIDecoStopObj*>(pLinked);
                        pStop->m_effect.EnsureChildStorage();
                        SEffectSlot child;
                        child.pEffect    = effect.pEffect;
                        child.pModel     = NULL;
                        child.dwEntityId = 0;
                        child.pTarget = effect.pTarget;
                        pStop->m_effect.pChildren->push_back(child);
                    }
                }
                else if (pPhase->dwScriptFlags & SCRIPT_HAWK)
                {
                    CIEntity* pHawk = g_pEntityManager->CreateEntity(g_RuntimeClassRegistry.FindClass(s_strHawkClass),
                                                                     NULL);
                    static_cast<CIDPHawk*>(pHawk)->m_pLauncher = this;
                    static_cast<CIDPHawk*>(pHawk)->m_effect     = effect;
                    effect.pEffect    = NULL;
                    effect.pModel     = NULL;
                    effect.dwEntityId = pHawk->m_dwEntityId;
                    m_listEffects.push_back(effect);
                }
                else
                {
                    m_listEffects.push_back(effect);
                }
                if (bSounds)
                {
                    // The start / end sounds play in PlaySkillSounds below (the original also plays
                    // them here directly, so they sound twice).
                    if (pPhase->byType == ATTACH_PLACED)
                        UpdateAttachedEffectTransform(&effect);
                }
                PlaySkillSounds(pPhase);
                break;
            }

            case ATTACH_AT_TARGET:
            {
                CIGIDObject* pTarget = GetTarget();
                if (pTarget)
                {
                    CICharactor* pTargetChar = static_cast<CICharactor*>(pTarget);
                    for (int nLeft = pPhase->byRepeatCount; nLeft; --nLeft)
                    {
                        CIEntity::s_dwPendingCreatorId = m_dwEntityId;
                        if (!pPhase->wColumn12)
                        {
                            CIDecoStopObj* pStop = static_cast<CIDecoStopObj*>(
                                g_pEntityManager->CreateEntity(&g_CIDecoStopObjRuntimeClass, NULL));
                            WORD        wRegion = 0;
                            D3DXVECTOR3 vPosition;
                            ComputeAttachWorldPosition(pTargetChar, SSkillEffectTarget::ColumnB(pPhase), &wRegion,
                                                       &vPosition, 1, 0.0f);
                            pStop->InitializeSkillEffect(pPhase, wRegion, &vPosition, m_pCaster->m_fYaw);
                            pStop->m_nSoundDelay = pPhase->wColumn10;
                        }
                        else
                        {
                            // A projectile between the two target offsets of the target.
                            CIDecoMoveObj* pMove = static_cast<CIDecoMoveObj*>(
                                g_pEntityManager->CreateEntity(&g_CIDecoMoveObjRuntimeClass, NULL));
                            pMove->m_byRotationAxis = 0;
                            D3DXVECTOR3 vFrom = pTarget->m_vLocalPos;
                            D3DXVECTOR3 vTo   = pTarget->m_vLocalPos;
                            if (pPhase->pOffsetA)
                                vFrom += *pPhase->pOffsetA;
                            if (pPhase->pOffsetB)
                                vTo += *pPhase->pOffsetB;
                            pMove->Initialize(NULL, pPhase, NULL, pTarget->m_wRegionId, &vFrom, pTarget->m_wRegionId,
                                              &vTo, -1.5707964f);
                            pMove->SetParticipants(m_pCaster, pTarget, pResults);
                            pResults = NULL;
                        }
                    }
                }
                PlaySkillSounds(pPhase);
                break;
            }

            case ATTACH_ON_TARGET:
            {
                CIGIDObject* pTarget = GetTarget();
                if (!pTarget || pPhase->byResourceKind != RESOURCE_EFFECT)
                {
                    PlaySkillSounds(pPhase);
                    break;
                }
                CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
                pDeco->StopAnimation();
                effect.pEffect = CreateScaledEntityEffect(pPhase->pResourceFile, pPhase->byBaseType, m_pCaster);
                effect.pTarget = SSkillEffectTarget::ColumnB(pPhase);
                effect.pPhase  = pPhase;
                pDeco->m_pCaster = static_cast<CICharactor*>(pTarget);
                pDeco->m_listEffects.push_back(effect);
                static_cast<CICharactor*>(pTarget)->AddAttachedEntity(pDeco);
                PlaySkillSounds(pPhase);
                break;
            }

            case ATTACH_FROM_TARGET:
            {
                // A projectile from every target (the result victims without one) to the caster.
                CICharactor* pCaster = m_pCaster;
                CIGIDObject* pTarget = GetTarget();
                LList<CIGIDObject*>::Type targets;
                if (!pTarget)
                {
                    if (!m_vecResultGroups.empty())
                    {
                        const LVector<SSkillResult>::Type& firstGroup = m_vecResultGroups[0];
                        for (UINT i = 0; i < firstGroup.size(); ++i)
                        {
                            CIGIDObject* pVictim = CIGIDObject::GetGidObject(firstGroup[i].dwTargetGID);
                            if (pVictim)
                                targets.push_back(pVictim);
                        }
                    }
                }
                else
                {
                    targets.push_back(pTarget);
                }
                for (LList<CIGIDObject*>::Type::iterator it = targets.begin(); it != targets.end(); ++it)
                {
                    CIGIDObject* pFrom = *it;
                    if (!pCaster || !pFrom)
                        continue;
                    for (int nLeft = pPhase->byRepeatCount; nLeft; --nLeft)
                    {
                        CIEntity::s_dwPendingCreatorId = m_dwEntityId;
                        CIDecoMoveObj* pMove = static_cast<CIDecoMoveObj*>(
                            g_pEntityManager->CreateEntity(&g_CIDecoMoveObjRuntimeClass, NULL));
                        WORD        wRegion = 0;
                        D3DXVECTOR3 vTo(0.0f, 0.0f, 0.0f);
                        ComputeAttachWorldPosition(pCaster, SSkillEffectTarget::ColumnB(pPhase), &wRegion, &vTo, 1, 0.0f);
                        pMove->Initialize(static_cast<CICharactor*>(pFrom), pPhase, NULL, pFrom->m_wRegionId,
                                          &pFrom->m_vLocalPos, wRegion, &vTo, pFrom->m_fYaw);
                    }
                }
                PlaySkillSounds(pPhase);
                break;
            }

            case ATTACH_SWING:
            {
                CIGIDObject* pTarget = GetTarget();
                if (pTarget && (pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_ROTATE))
                {
                    SActiveEffect swing;
                    swing.pEffect       = NULL;
                    swing.pModel        = NULL;
                    swing.dwEntityId    = 0;
                    swing.pTarget       = NULL;
                    swing.pPhase        = pPhase;
                    swing.w2C           = 0;
                    swing.wRandomValue  = 0;
                    swing.byFlag30      = 0;
                    swing.fHeightOffset = 0.0f;
                    swing.pChildren     = NULL;
                    const LString* pFile = pPhase->pResourceFile;
                    float fAngle;
                    if (0.0f <= pPhase->fScriptAngle)
                        fAngle = pPhase->fScriptAngle;
                    else
                        fAngle = GetSwingAngle(m_pCaster, m_anAnimation[PHASE_END], m_nAppliedGroups, &pFile);
                    if (pPhase->byResourceKind == RESOURCE_EFFECT)
                        swing.pEffect = CreateScaledEntityEffect(pFile, pPhase->byBaseType, m_pCaster);

                    // The caster's model matrix at the effect origin, turned by the angle (beyond a full turn
                    // around X, else around Z).
                    D3DXMATRIX matTransform = *static_cast<const D3DXMATRIX*>(ModelOf(m_pCaster)->GetTransform());
                    m_pCaster->ComputeEffectOrigin(&m_pCaster->m_vWorldPos,
                                                   reinterpret_cast<D3DXVECTOR3*>(&matTransform._41));
                    D3DXMATRIX matRotation;
                    if (fAngle >= kTwoPi)
                        D3DXMatrixRotationX(&matRotation, fAngle - kTwoPi);   // 0x9ECC10
                    else
                        D3DXMatrixRotationZ(&matRotation, fAngle);            // 0xA4D820
                    matTransform = matRotation * matTransform;
                    if (swing.pEffect)
                        swing.pEffect->SetTransform(&matTransform);
                    m_listEffects.push_back(swing);
                }
                PlaySkillSounds(pPhase);
                break;
            }

            case ATTACH_PROJECTILE:
            case ATTACH_PROJECTILE2:
            {
                bool bTail = true;   // the action animation check after the projectiles
                if (pPhase->byRepeatCount > 1)
                {
                    // Several projectiles: one per hit of the first result group, in turn.
                    bTail = false;
                    if (m_nResultCount > 0 && !m_vecResultGroups[0].empty())
                    {
                        bTail = true;
                        LVector<SSkillResult>::Type& firstGroup = m_vecResultGroups[0];
                        for (int nShot = 0; nShot < pPhase->byRepeatCount; ++nShot)
                        {
                            SSkillResult* pResult = &firstGroup[nShot % firstGroup.size()];
                            CIGIDObject* pVictim = CIGIDObject::GetGidObject(pResult->dwTargetGID);
                            if (!pVictim)
                                continue;
                            CIEntity::s_dwPendingCreatorId = m_dwEntityId;
                            CIDecoMoveObj* pMove = static_cast<CIDecoMoveObj*>(
                                g_pEntityManager->CreateEntity(&g_CIDecoMoveObjRuntimeClass, NULL));
                            WORD        wRegion = 0;
                            D3DXVECTOR3 vTo(0.0f, 0.0f, 0.0f);
                            ComputeAttachWorldPosition(static_cast<CICharactor*>(pVictim),
                                                       SSkillEffectTarget::ColumnB(pPhase), &wRegion, &vTo, 1, 0.0f);
                            pMove->Initialize(m_pCaster, pPhase, NULL, m_pCaster->m_wRegionId, &m_pCaster->m_vLocalPos,
                                              wRegion, &vTo, m_pCaster->m_fYaw);
                            if ((UINT)nShot < firstGroup.size())
                            {
                                // The projectile carries its own copy of the hit.
                                LVector<SSkillResult>::Type single;
                                single.push_back(*pResult);
                                pMove->SetParticipants(m_pCaster, pVictim, &single);
                                pResult->ReleaseHealthUpdate();   // 0x4DE3E0
                            }
                            m_adwLinkedEntity[pPhase->byColumn05] = pMove->m_dwEntityId;
                            pResults = NULL;
                            if (pPhase->dwScriptFlags & SCRIPT_BONE_EFFECTS)
                                SpawnBoneEffects(pPhase, &pMove->m_effect, 0);
                        }
                    }
                }
                else
                {
                    CIGIDObject* pTarget;
                    if (m_dwTargetGID)
                        pTarget = GetTarget();
                    else
                        pTarget = m_pFallbackTarget ? m_pFallbackTarget : m_pCaster;
                    if (!pTarget)
                    {
                        m_adwLinkedEntity[pPhase->byColumn05] = 0;
                    }
                    else
                    {
                        // An effect of a linked entry flies on with the projectile.
                        SActiveEffect carried;
                        const int bCarried = ExtractEffectByTag(pPhase, &carried);
                        CIEntity::s_dwPendingCreatorId = m_dwEntityId;
                        CIDecoMoveObj* pMove = static_cast<CIDecoMoveObj*>(
                            g_pEntityManager->CreateEntity(&g_CIDecoMoveObjRuntimeClass, NULL));
                        WORD        wRegion = 0;
                        D3DXVECTOR3 vTo(0.0f, 0.0f, 0.0f);
                        ComputeAttachWorldPosition(static_cast<CICharactor*>(pTarget),
                                                   SSkillEffectTarget::ColumnB(pPhase), &wRegion, &vTo, 1, 0.0f);
                        pMove->m_pSkillDef = m_pEffectDef;
                        pMove->Initialize(m_pCaster, pPhase, bCarried ? &carried : NULL, m_pCaster->m_wRegionId,
                                          &m_pCaster->m_vLocalPos, wRegion, &vTo, m_pCaster->m_fYaw);
                        pMove->SetParticipants(m_pCaster, pTarget, pResults);
                        m_adwLinkedEntity[pPhase->byColumn05] = pMove->m_dwEntityId;
                        pResults = NULL;
                        if (pPhase->dwScriptFlags & SCRIPT_BONE_EFFECTS)
                            SpawnBoneEffects(pPhase, &pMove->m_effect, 0);
                    }
                }
                if (bTail && m_anAnimation[(BYTE)(m_byPhase - 1)] == -1)
                    StopAnimation();
                PlaySkillSounds(pPhase);
                break;
            }

            case ATTACH_NO_TARGET:
            {
                CIEntity::s_dwPendingCreatorId = m_dwEntityId;
                CIDecoMoveObj* pMove = static_cast<CIDecoMoveObj*>(
                    g_pEntityManager->CreateEntity(&g_CIDecoMoveObjRuntimeClass, NULL));
                const D3DXVECTOR3 vNowhere(0.0f, 0.0f, 0.0f);
                pMove->Initialize(m_pCaster, pPhase, NULL, m_pCaster->m_wRegionId, &m_pCaster->m_vLocalPos, 0,
                                  &vNowhere, m_pCaster->m_fYaw);
                m_adwLinkedEntity[pPhase->byColumn05] = pMove->m_dwEntityId;
                pResults = NULL;
                if (pPhase->dwScriptFlags & SCRIPT_BONE_EFFECTS)
                    SpawnBoneEffects(pPhase, &pMove->m_effect, 0);
                PlaySkillSounds(pPhase);
                break;
            }

            default:
                PlaySkillSounds(pPhase);
                break;
            }
            break;
        }

        default:
            break;
        }

        // The key entries show the results; the shakes of the camera (not for other players' characters).
        if ((pPhase->byFlags & SSkillEffectPhase::FLAG_KEY) && pResults)
            ApplySkillResults(pResults);
        if (!bEntryDone)
            continue;
        if (!m_pCaster->IsExactKindOf(&g_CICUserRuntimeClass))
        {
            if (pPhase->dwScriptFlags & SCRIPT_SHAKE_1)
                g_pCGInterface->StartCameraTween(0, 50, 500, 20);
            if (pPhase->dwScriptFlags & SCRIPT_SHAKE_2)
                g_pCGInterface->StartCameraTween(0, 200, 500, 25);
            if (pPhase->dwScriptFlags & SCRIPT_SHAKE_3)
                g_pCGInterface->StartCameraTween(0, 300, 500, 25);
            if (pPhase->dwScriptFlags & SCRIPT_SHAKE_4)
                g_pCGInterface->StartCameraTween(0, 400, 500, 25);
        }
    }
}

// 0xA51A10
void CIDecoSkill::SpawnBoneEffects(const SSkillEffectPhase* /*pPhase*/, SActiveEffect* pEffect, int bFadeIn)
{
    static LString s_strBone("Bone01");                                                        // 0x0110A84C
    static const SSkillEffectTarget s_boneTarget(&s_strBone, SSkillEffectTarget::KIND_KEEP_NODE_ROTATION);   // 0x00EC5E78

    if (m_pCaster)
    {
        const BYTE byDisplay = GetCurrentDisplayConfig()->current.byEffectDetail;
        if (!ShouldDisplayEntityEffect(byDisplay, m_pCaster->m_dwEntityId))
            return;
    }
    SEffectSlot child;
    child.pModel     = NULL;
    child.dwEntityId = 0;
    child.pTarget    = &s_boneTarget;
    if (m_pEffectDef->pFileE4)
    {
        IEasyFxSystem* pEffects = g_GlobalObj.GetEffectManager();
        pEffects->CreateEffect(m_pEffectDef->pFileE4, &child.pEffect);
        child.pEffect->SetLoop(1);
        pEffect->EnsureChildStorage();
        child.FadeIn(bFadeIn ? 3000 : 0);
        pEffect->pChildren->push_back(child);
    }
    if (m_pEffectDef->pFileE8)
    {
        IEasyFxSystem* pEffects = g_GlobalObj.GetEffectManager();
        pEffects->CreateEffect(m_pEffectDef->pFileE8, &child.pEffect);
        child.pEffect->SetLoop(1);
        pEffect->EnsureChildStorage();
        child.FadeIn(0);
        pEffect->pChildren->push_back(child);
    }
}

// 0xA4FE70
void CIDecoSkill::PlaySkillSounds(const SSkillEffectPhase* pPhase)
{
    if (pPhase->wColumn10)
    {
        // A delayed entry: the sounds wait in the list (at the caster's position now).
        SDelayedSkillSound sound;
        sound.vPosition = m_pCaster->m_vWorldPos;
        sound.dwElapsed = 0;
        sound.dwDelay   = pPhase->wColumn10;
        if (pPhase->pSound98)
        {
            sound.pSound = pPhase->pSound98;
            m_listDelayedSounds.push_back(sound);
        }
        if (pPhase->pSound9C)
        {
            sound.pSound    = pPhase->pSound9C;
            sound.vPosition = m_pCaster->m_vWorldPos;
            m_listDelayedSounds.push_back(sound);
        }
        return;
    }
    const D3DXVECTOR3* pvPosition = m_bHasSoundPosition ? &m_vSoundPosition : &m_pCaster->m_vWorldPos;
    if (pPhase->pSound98)
        g_pSoundBody->PlayOneShotSound(*pPhase->pSound98, reinterpret_cast<const Vector3*>(pvPosition), kSoundScale);
    if (pPhase->pSound9C)
        g_pSoundBody->PlayOneShotSound(*pPhase->pSound9C, reinterpret_cast<const Vector3*>(pvPosition), kSoundScale);
}

// 0xA4DDC0
void CIDecoSkill::UpdateAttachedEffectTransform(SActiveEffect* pEffect)
{
    D3DXMATRIX matTransform;
    D3DXMatrixIdentity(&matTransform);
    const SSkillEffectTarget* pTarget = pEffect->pTarget;
    ICompoundObj* pModel = pEffect->pModel;
    if (pTarget->wKind & 4)
    {
        // On a node of the caster's model: only the position.
        if (pTarget->pName)
        {
            ICompoundObj* pCasterModel = ModelOf(m_pCaster);
            const D3DXMATRIX* pNode = static_cast<const D3DXMATRIX*>(pCasterModel->FindNodeTransform(*pTarget->pName));
            if (pNode)
            {
                D3DXVECTOR3 vPosition;
                D3DXVec3TransformCoord(&vPosition, pTarget->pOffset, pNode);                               // 0x410C30
                D3DXVec3TransformCoord(&vPosition, &vPosition,
                                       static_cast<const D3DXMATRIX*>(pCasterModel->GetTransform()));     // 0x854E30
                D3DXMatrixIdentity(&matTransform);
                matTransform._41 = vPosition.x;
                matTransform._42 = vPosition.y;
                matTransform._43 = vPosition.z;
            }
        }
    }
    else
    {
        ComputeSkillAttachmentTransform(m_pCaster, pTarget, &matTransform);
        const SSkillEffectPhase* pPhase = pEffect->pPhase;
        if (pPhase->fRotation != 0.0f)
        {
            D3DXMATRIX matRotation;
            D3DXMatrixIdentity(&matRotation);
            switch (pPhase->byRotationTurns)
            {
            case 0: Matrix44_RotationY(reinterpret_cast<Matrix44*>(&matRotation), pPhase->fRotation); break;   // 0x43CDA0
            case 1: D3DXMatrixRotationX(&matRotation, pPhase->fRotation); break;   // 0x9ECC10
            case 2: D3DXMatrixRotationZ(&matRotation, pPhase->fRotation); break;   // 0xA4D820
            }
            matTransform = matRotation * matTransform;
        }
        matTransform._42 += pEffect->fHeightOffset;
        matTransform._41 += m_pCaster->m_vWorldPos.x;
        matTransform._42 += m_pCaster->m_vWorldPos.y;
        matTransform._43 += m_pCaster->m_vWorldPos.z;
    }
    if (pEffect->pEffect)
        pEffect->pEffect->SetTransform(&matTransform);
    if (pModel)
        pModel->SetTransform(&matTransform);   // slot 3
}

// --- the effect list ----------------------------------------------------------------------------------------

// 0xA4FC90
void CIDecoSkill::ClearActiveEffects()
{
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->Release();
        if (it->pModel)
            AnimInstance_Release(it->pModel, NULL);
        it->ClearChildEffects();
    }
    m_listEffects.clear();
}

// 0xA4FD30 (slot 15)
void CIDecoSkill::Draw()
{
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->Render();
        if (it->pModel)
            g_GlobalObj.GetRenderer()->QueueRenderItem(it->pModel, NULL);   // accessor 0xBBDA90
        it->RenderChildEffects();
    }
}

// 0xA4FDB0 (slot 16)
void CIDecoSkill::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (it->pEffect)
            it->pEffect->Translate(pOffset);
        if (it->pModel)
            it->pModel->OnRegionShift(pOffset);
    }
}

// 0xA4FE10
void CIDecoSkill::StopEffectsByTag(BYTE byTag)
{
    if (!byTag)
        return;
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (it->pPhase->byColumn05 == byTag)
            StopEffectAndRestoreActor(&*it);
    }
}

// 0xA4FFE0
void CIDecoSkill::StopActiveEffects(int bAll)
{
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (bAll || !it->pPhase->byColumn05)
        {
            StopEffectAndRestoreActor(&*it);
            it->ClearChildEffects();
        }
    }
}

// 0xA4DB00
void CIDecoSkill::StopEffectAndRestoreActor(SActiveEffect* pEffect)
{
    if (pEffect->FadeOutAll())
        return;
    if (pEffect->pEffect)
        pEffect->pEffect->SetLoop(0);
    if (pEffect->pModel)
    {
        AnimInstance_Release(pEffect->pModel, NULL);
        pEffect->pModel = NULL;
    }
    const SSkillEffectPhase* pPhase = pEffect->pPhase;
    if (!pPhase || !(pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_0x1000))
        return;
    // The caster shrinks back to the scale kept by the entry's start (and its height with it).
    CICharactor* pCaster = m_pCaster;
    const float fScale = pCaster->m_fUnknownC8;
    pCaster->SetScale(fScale);
    pCaster->m_animSpeedBlend.SetTarget(fScale);
    pCaster->m_animSpeedBlend.SetDuration(pPhase->fScriptSeconds90);   // 0x9C7C80
    pCaster->UpdateModelHeight();   // slot 28
    pCaster->m_blend22C.SetTarget(pCaster->m_fModelHeight);
    pCaster->m_blend22C.SetDuration(pPhase->fScriptSeconds90);
}

// 0xA50360
int CIDecoSkill::ExtractEffectByTag(const SSkillEffectPhase* pPhase, SActiveEffect* pOut)
{
    const BYTE byTag = pPhase->byColumn07;
    if (!byTag)
        return 0;
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (it->pPhase->byColumn05 == byTag)
        {
            *pOut = *it;
            m_listEffects.erase(it);
            return 1;
        }
    }
    return 0;
}

// 0xA50960
CIEntity* CIDecoSkill::FindOwnedEntity()
{
    for (LList<SActiveEffect>::Type::iterator it = m_listEffects.begin(); it != m_listEffects.end(); ++it)
    {
        if (!it->dwEntityId)
            continue;
        CIEntity* pEntity = g_pEntityManager->FindEntity(it->dwEntityId);
        if (pEntity)
            return pEntity;
        it->dwEntityId = 0;
    }
    return NULL;
}

// 0xA503F0 (slot 14)
int CIDecoSkill::IsRunning()
{
    // The delayed sounds count their time up and play once.
    for (LList<SDelayedSkillSound>::Type::iterator it = m_listDelayedSounds.begin(); it != m_listDelayedSounds.end();
         ++it)
    {
        if (it->dwElapsed < it->dwDelay)
        {
            it->dwElapsed += g_dwElapsedTime;
            if (it->dwElapsed >= it->dwDelay)
                g_pSoundBody->PlayOneShotSound(*it->pSound, reinterpret_cast<const Vector3*>(&it->vPosition),
                                               kSoundScale);
        }
    }

    bool bTurn;
    if (m_pfnUpdate)
    {
        if (!(this->*m_pfnUpdate)() || m_bFinished)
            return 0;
        bTurn = true;
    }
    else if (!m_bFinished)
    {
        bTurn = true;
    }
    else
    {
        if (m_listEffects.empty())
            return 0;
        bTurn = false;
    }

    if (bTurn)
    {
        // The caster turns to its target (not for a skill with 'fitp'), the spine to the target's height.
        CIGIDObject* pTarget = GetTarget();
        if (pTarget && pTarget != m_pCaster && m_pSkillData && !m_pSkillData->m_params.pFitp)
        {
            const D3DXVECTOR3& vFrom = m_pCaster->m_vWorldPos;
            const float fDeltaX = pTarget->m_vWorldPos.x - vFrom.x;
            const float fDeltaY = pTarget->m_vWorldPos.y - vFrom.y;
            const float fDeltaZ = pTarget->m_vWorldPos.z - vFrom.z;
            float fHeading = m_pCaster->m_fYaw;
            Vector3 vDirection;
            vDirection.x = fDeltaX;
            vDirection.y = 0.0f;
            vDirection.z = fDeltaZ;
            HeadingFromVector(&vDirection, &fHeading);
            m_pCaster->SetAngle(ApproachAngle(m_pCaster->m_fYaw, fHeading, g_fElapsedTime * kTurnRate));
            if (m_bAimSpine)
            {
                float fPitch;
                const float fDistance = (float)sqrt(fDeltaZ * fDeltaZ + fDeltaX * fDeltaX);
                if (fDistance <= kAimMinDistance)
                {
                    fPitch = 0.0f;
                }
                else
                {
                    fPitch = (float)atan((m_fAimHeightOffset + fDeltaY) / fDistance);
                    if (fPitch < -kAimMaxPitch)
                        fPitch = -kAimMaxPitch;
                    else if (fPitch >= kAimMaxPitch)
                        fPitch = kAimMaxPitch;
                }
                ICompoundObj* pModel = ModelOf(m_pCaster);
                switch (m_pEffectDef->byRotation)
                {
                case AIM_NEG_Z: pModel->SetNodeRotation(s_strSpineBase, 0.0f, 0.0f, -fPitch, kAimTurnSpeed); break;
                case AIM_X:     pModel->SetNodeRotation(s_strSpineBase, fPitch, 0.0f, 0.0f, kAimTurnSpeed);           break;
                case AIM_Y:     pModel->SetNodeRotation(s_strSpineBase, 0.0f, fPitch, 0.0f, kAimTurnSpeed);           break;
                case AIM_Z:     pModel->SetNodeRotation(s_strSpineBase, 0.0f, 0.0f, fPitch, kAimTurnSpeed);           break;
                case AIM_NEG_X: pModel->SetNodeRotation(s_strSpineBase, -fPitch, 0.0f, 0.0f, kAimTurnSpeed);          break;
                case AIM_NEG_Y: pModel->SetNodeRotation(s_strSpineBase, 0.0f, -fPitch, 0.0f, kAimTurnSpeed);          break;
                }
            }
        }
    }

    // Every effect: placement, update, fade; a finished effect that owns no entity is released.
    LList<SActiveEffect>::Type::iterator it = m_listEffects.begin();
    while (it != m_listEffects.end())
    {
        SActiveEffect& effect = *it;
        bool bKeep = false;
        if (effect.pModel || effect.pEffect)
        {
            BYTE bEnded = 0;
            if (effect.byFlag30)
                UpdateAttachedEffectTransform(&effect);
            if (effect.pEffect && !effect.pEffect->Update(g_nFrameTickDelta))
                bEnded = 1;
            if (effect.pModel)
                effect.pModel->Update(g_dwElapsedTime, 1, 0.0f);
            effect.UpdateChildEffects();
            if (effect.fade.bDone)
            {
                bKeep = !bEnded;
            }
            else
            {
                effect.fade.Update(g_fElapsedTime);
                const BYTE byAlpha = (BYTE)effect.fade.wAlpha;
                if (effect.pEffect)
                    effect.pEffect->SetAlpha(byAlpha);
                if (!effect.fade.bDone || byAlpha)
                    bKeep = !bEnded;
            }
        }
        if (bKeep || effect.dwEntityId)
        {
            ++it;
            continue;
        }
        if (effect.pEffect)
            effect.pEffect->Release();
        effect.ClearChildEffects();
        it = m_listEffects.erase(it);
    }
    return 1;
}

// --- targets and results ------------------------------------------------------------------------------------

// 0xA4D5D0
CIGIDObject* CIDecoSkill::GetTarget()
{
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(m_dwTargetGID);
    if (!pTarget && m_pFallbackTarget)
        return m_pFallbackTarget;
    return pTarget;
}

// 0xA50D00
CIGIDObject* CIDecoSkill::FindTarget()
{
    CIGIDObject* pTarget = GetTarget();
    if (pTarget)
        return pTarget;
    for (int nGroup = 0; nGroup < m_nResultCount; ++nGroup)
    {
        const LVector<SSkillResult>::Type& group = m_vecResultGroups[nGroup];
        for (LVector<SSkillResult>::Type::const_iterator it = group.begin(); it != group.end(); ++it)
        {
            CIGIDObject* pVictim = CIGIDObject::GetGidObject(it->dwTargetGID);
            if (pVictim)
                return pVictim;
        }
    }
    return NULL;
}

// 0xA50BF0
CIGIDObject* CIDecoSkill::FindUserTarget()
{
    CIGIDObject* pTarget = GetTarget();
    if (pTarget && pTarget->IsKindOf(&g_CICUserRuntimeClass))
        return pTarget;
    for (int nGroup = 0; nGroup < m_nResultCount; ++nGroup)
    {
        const LVector<SSkillResult>::Type& group = m_vecResultGroups[nGroup];
        for (LVector<SSkillResult>::Type::const_iterator it = group.begin(); it != group.end(); ++it)
        {
            CIGIDObject* pVictim = CIGIDObject::GetGidObject(it->dwTargetGID);
            if (pVictim && pVictim->IsKindOf(&g_CICUserRuntimeClass))
                return pVictim;
        }
    }
    return NULL;
}

// 0xA4F6B0
CIGIDObject* CIDecoSkill::ResolveResultTarget(const LVector<SSkillResult>::Type* pResults, UINT nIndex)
{
    if (!pResults || nIndex >= pResults->size())
        return NULL;
    CIGIDObject* pVictim = CIGIDObject::GetGidObject((*pResults)[nIndex].dwTargetGID);
    if (!pVictim && m_pFallbackTarget)
        return m_pFallbackTarget;
    return pVictim;
}

// 0xA4F720
void CIDecoSkill::ApplySkillResults(LVector<SSkillResult>::Type* pResults)
{
    if (g_pEntityManager->m_bLocked)
        return;
    for (UINT nIndex = 0; nIndex < pResults->size(); ++nIndex)
    {
        CICharactor* pVictim = static_cast<CICharactor*>(ResolveResultTarget(pResults, nIndex));
        if (!pVictim)
            continue;
        SSkillResult* pResult = &(*pResults)[nIndex];

        // No damage effect when its allocation fails (the original uses the NULL).
        void* pBlock = MemCacheAlloc(sizeof(CIDecoDamageEffect));
        CIDecoDamageEffect* pDamage = pBlock ? new (pBlock) CIDecoDamageEffect() : NULL;

        // The hit effect: the victim's own strongest one, else the caster's detection effect.
        int nEffectId = 0;
        const LString* pEffectFile = pVictim->GetHighestEffectName(&nEffectId);
        const SSkillEffectDef* pCasterDef = NULL;
        int nSoundMode;
        if (pEffectFile || !m_pCaster)
        {
            nSoundMode = 1;
        }
        else
        {
            pCasterDef  = m_pCaster->FindHighestDetectionEffect(&nEffectId);
            pEffectFile = pCasterDef ? pCasterDef->afterimage.pFile : NULL;
            nSoundMode  = 0;
        }
        if (pDamage)
        {
            pDamage->InitializeDamageEffects(pCasterDef, m_pCaster, pVictim, pEffectFile, pResult, nEffectId,
                                             nSoundMode, 1, NULL);
            pVictim->AddAttachedEntity(pDamage);
        }
        if (pResult->byKilled)
        {
            pVictim->TryEnterState(CHAR_STATE_DEAD, 0);
            if (!(pVictim->m_wActiveStates & kStatesKeepingMovement))
                pVictim->m_movement.ClearMovementState();
        }
        pResult->ReleaseHealthUpdate();
    }
}

// --- the skill motion ---------------------------------------------------------------------------------------

// 0xA51320
void CIDecoSkill::BeginSkillMovement(WORD wRegionId, const D3DXVECTOR3* pvPosition, float fSpeed,
                                     float fTrailInterval)
{
    AddTimer(kMoveTimeoutTimer, kMoveTimeoutMs);
    m_moveTarget.wRegionID = wRegionId;
    m_pfnUpdate        = &CIDecoSkill::UpdateSkillMovement;
    m_pfnOnEnd         = &CIDecoSkill::EnableEndTimer;
    m_moveTarget.x     = pvPosition->x;
    m_moveTarget.y     = pvPosition->y;
    m_moveTarget.z     = pvPosition->z;
    m_fTrailDistance   = 0.0f;
    m_fTrailInterval   = fTrailInterval;
    m_fMoveSpeed       = fSpeed;
    m_pCaster->DisableTimer(kMoveEndTimer);   // 0xA51360: mov ecx, [this+0x58] (the caster)
}

// 0xA50F70
int CIDecoSkill::UpdateSkillMovement()
{
    const float fStep = m_fMoveSpeed * g_fElapsedTime;
    m_fTrailDistance += fStep;
    NavPlace next = m_pCaster->GetCurrentPlace();
    BOOL bMoving = MoveTowardPositionHorizontal(&next, &m_moveTarget, fStep);
    const int bLocal = m_pCaster->IsExactKindOf(&g_CICPlayerRuntimeClass) ? 1 : 0;
    const DWORD dwResult = g_pRegionManager->ResolveMove(bLocal, 1, PlaceOf(m_pCaster), &next, NULL,
                                                         reinterpret_cast<CGObj*>(m_pCaster));
    if (dwResult & kMoveBlocked)
        bMoving = FALSE;
    else
        m_pCaster->m_movement.ApplyMovementPacket(&next);

    if (!(dwResult & kMoveStopped) && bMoving)
    {
        // A trail effect every m_fTrailInterval of the way.
        if (m_fTrailInterval > 0.0f && m_fTrailInterval < m_fTrailDistance)
        {
            m_fTrailDistance -= m_fTrailInterval;
            CIEntity::s_dwPendingCreatorId = m_dwEntityId;
            CIDecoStopObj* pTrail = static_cast<CIDecoStopObj*>(
                g_pEntityManager->CreateEntity(&g_CIDecoStopObjRuntimeClass, NULL));
            if (m_pCurrentPhase)
                pTrail->InitializeSkillEffect(m_pCurrentPhase, m_pCaster->m_wRegionId, &m_pCaster->m_vLocalPos,
                                              m_pCaster->m_fYaw);
        }
        return 1;
    }
    if (m_bCastAnimating)
    {
        AutoCancelSkillAction();
        return 0;
    }
    m_pfnUpdate = NULL;
    return 1;
}

// 0xA4D600
int CIDecoSkill::EnableEndTimer()
{
    m_pCaster->EnableTimer(kMoveEndTimer);   // 0xA4D600: mov ecx, [this+0x58] (the caster)
    return 1;
}
