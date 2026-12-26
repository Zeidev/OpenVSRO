#include "CICharactor.h"
#include "CIFQuickStateHalfWnd.h"
#include "CIFQuickStateWnd.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFMagicStateBoard.h"           // GetAbnormalStateInfo
#include "CCObjCharacter.h"               // the character model (m_pAnimation)
#include "AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "CEntityManager.h"
#include "CGWorld.h"                    // g_pGWorld (the terrain light)
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "StringConvert.h"                      // MultiToWide, MultiToLWString
#include "Data/SObjectDefinition.h"             // record fields
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager (FindObjectRecordById 0x93F710)
#include "SStateHandler.h"                      // g_aStateHandlers
#include "CIDeco.h"                             // the attached decorations (m_decoList): IsRunning / Draw / OnRegionShift
#include "CIDecoSkill.h"
#include "Data/CSkillData.h"
#include "SSkillEffectDef.h"
#include "CICMonster.h"                         // CICMonster rarity (SetName)
#include "CICUser.h"                            // the user fields CICharactor reads after IsKindOf(CICUser)
#include "SGuildRecord.h"
#include "CCharacterDependentData.h"
#include "CICPlayer.h"                          // g_pLocalPlayer and its members
#include "SNavCellView.h"
#include "CGEffSoundBody.h"                  // g_pSoundBody
#include "CICGuard.h"
#include "CICCos.h"
#include "SGuildRecord.h"
#include "Landscape/MapEngine/SWorld.h"
#include "CGlobalObj.h"                        // g_GlobalObj (0x01112FB0): the render context
#include "CGInterface.h"
#include "CGame.h"                      // g_Game (its options / settings / pack files)
#include "SPartyMember.h"
#include "CSOItem.h"                            // the equipment window slot items
#include "CQuestManager.h"
#include "SQuestStateRecord.h"
#include "CGFXVideo3d.h"                // g_pCamera (the video object)
#include "SSkillLight.h"
#include "CGWnd.h"                              // the quick-state windows (DrawStatusBars)
#include "CCOSDataMgr.h"                        // CCOSDataMgr::FindCos (DrawStatusBars)
#include "EngineCommon/EngineMath.h"            // Vector3 / Matrix44
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CIFWnd.h"                             // the quick-state windows are CIFWnd-derived
#include "EquipGearByLevel.h"                   // EquipGearByLevelImpl (EquipGearByLevel)
#include <math.h>                               // sin, cos
#include <string.h>                             // memset
#include <wchar.h>                              // wcsncmp
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "GlobalEffectManager.h"                // g_GlobalEffectManager (0x0110AF80): FindCharLodData
#include "TypeID.h"                             // STypeID: the job-suit predicates
#include "CIDecoAppear.h"

// 0x00EC4CE4: the auto-link flag of the list is 1 in the client, so every object links itself in its constructor.
template <> BOOL CClassLink<CICharactor>::ms_bAutoLink = TRUE;

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// Runtime-class records (each class's slot 0 returns its record) and CICharactor's class id.
// 0x00EF1A5C (registered at 0xD76480): "CICharactor", sizeof 0x78C, base CIGIDObject.
SGWndRuntimeClass g_CICharactorRuntimeClass("CICharactor", CICharactor::CreateObject, CICharactor::DestroyObject,
                                            &g_CIGIDObjectRuntimeClass, sizeof(CICharactor), 0);
extern SGWndRuntimeClass g_CICUserRuntimeClass;   // 0x00EF1BC0  CICUser
extern SGWndRuntimeClass g_CICMonsterRuntimeClass;   // 0x00EF1A84  CICMonster
extern SGWndRuntimeClass g_CICNonuserRuntimeClass;   // 0x00EF1AA4  base of COS / ATStruct / NPC (inferred: CICNonuser)
extern SGWndRuntimeClass g_CICNPCRuntimeClass;   // 0x00EF1AC4  CICNPC
extern SGWndRuntimeClass g_CICCosRuntimeClass;   // 0x00EEF6F0  CICCos
extern SGWndRuntimeClass g_CICATStructRuntimeClass;   // 0x00EE774C  CICATStruct

// The capture-mode flag, frame time and the current time (the local character g_pLocalPlayer is
// declared in CICPlayer.h).
extern BYTE  g_bCaptureMode;             // 0x00EEF5F4  only some characters are drawn while set
D3DXVECTOR3 g_vUpNormal(0.0f, 1.0f, 0.0f);   // 0x00EE5C54  the normal in dungeon regions



// The global-id hash map behind 0xA95D30 (instance 0x0110AF80, unported); returns the model record.

// The navigation cell under the character (SNavCellView.h): typed-vtable view of the unported object.

// The spawn packet's buff list: count, skill ids, tokens and flags (globals of ICharactor.cpp),
// consumed by CreatePendingSkillEffects. The local CICPlayer also keeps (skill, token) entries in its
// list CICPlayer::m_listBuffTokens (+0x204C).
// (1000 entries each: the arrays are 0x3E8 / 0xFA0 bytes apart.)
const int    PENDING_BUFF_CAPACITY = 1000;
int   g_nPendingBuffCount = 0;                                   // 0x00EF1A58
DWORD g_adwPendingBuffSkill[PENDING_BUFF_CAPACITY];             // 0x00EF0AB8
DWORD g_adwPendingBuffToken[PENDING_BUFF_CAPACITY];             // 0x00EEFB18
BYTE  g_abPendingBuffFlag[PENDING_BUFF_CAPACITY];               // 0x00EEF730

// The key of the monster rank prefix in the UI text table (g_TextStringManager).
const wchar_t g_szMonsterRankTextKey[] = L"UIIT_STT_MOB_STRONG";   // 0x00DA51E4

// --- foreign functions (thiscall members modelled as typed pointers; VC8 forbids __thiscall on a free
// function, so the first parameter is the ECX receiver) -----------------------------------------------
// The text table lookups (free; receiver = the table).
// CQuestManager::FindActiveQuest (unported): the active quest of the NPC dwGID, or NULL. The local
// player's quest manager is CICPlayer::m_pQuestManager (+0x20D0, inline getter 0x9D4C60).
class CQuestManager;
// The record type predicate (free; receiver = the record).

namespace
{
    const char s_szCharactorFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\ICharactor.cpp";

    // The original downcasts after an IsKindOf(CICUser) test (or, in SetVisibilityMode, without one).
    CICUser* AsUser(CICharactor* pChar)
    {
        return static_cast<CICUser*>(pChar);
    }

    const int    kStateCount          = 16;
    const DWORD  kModelInterfaceQuery = 0x10000001;  // OnEntityMessage: the engine model
    const int    kWorldOptionModelSfx = 25;          // world option tied to record flag 0x01
    const BYTE   kLodFlagWorldOption  = 0x01;        // SCharLodData::byFlags
    const int    kSoundChannelLoop    = 2;
    const float  kNoLightFactor       = 0.6f;        // colour factor off the outdoor cells
    const float  kModelHeightUnit     = 20.0f;
    const float  kNormalBlendSeconds  = 0.3f;
    const float  kScaleBlendSeconds   = 0.1f;        // flt_E1B7FC
    const float  kScaleBlendRate      = 10.0f;       // flt_D81A88
    const float  kSpawnFadeSeconds    = 2.0f;
    const int    kIdleEmoteMinMs      = 2000;
    const int    kIdleEmoteRetryMs    = 15000;
    const int    kIdleEmoteNextMs     = 10000;
    const int    kIdleEmoteRandomMs   = 5000;
    const WORD   kIdleStates          = 0x0109;      // idle emotes only in these states ...
    const WORD   kNonIdleStates       = 0xFEF6;      // ... and none of these
    const DWORD  kNpcNameColor        = 0xFF9ED0FF;  // -6369025
    const BYTE   kStanceStall         = 4;
    const BYTE   kMotionWalk          = 2;
    const BYTE   kMotionRun           = 3;
    const BYTE   kMotionSit           = 4;
    const BYTE   kLifeDead            = 2;
    const BYTE   kGuildWarRelation    = 0xC0;

    // The character states the movement / timers enter.
    enum
    {
        STATE_STAND     = 0,
        STATE_DEAD      = 1,
        STATE_MOVE      = 3,
        STATE_SIT       = 6,
        STATE_IDLE_EMOTE = 7,
        STATE_8         = 8,
        STATE_MOVING    = 9,
        STATE_STALL     = 15,
    };

    // The record type both IsFriendly and CanAttack accept besides CICUser: bionic, TypeID 1/2/3/2.
    bool IsRecordType_1_2_3_2(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2
            && pRecord->GetTID3() == 3 && pRecord->GetTID4() == 2;
    }

    // The renderer behind the render context (0xBBDA90 -> 0xBC1030).
    IObjRenderer* GetModelRenderer()
    {
        return g_GlobalObj.m_pRenderer;
    }

    SNavCellView* AsNavCell(DWORD_PTR dwCell)
    {
        return reinterpret_cast<SNavCellView*>(dwCell);
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9D2AD0
CICharactor::CICharactor()
{
    // Bases: CIGIDObject (0x9C2340), SICharInfo (zeroes the destination); members in declaration order:
    // the CClassLink<CICharactor> ctor (0x9C8A50), the two lists, the set, the map, the vector, the
    // label CGFontTexture, the byte set and the movement controller (0x9E0CD0).

    m_dwUnknown468   = 0;
    m_bPointLightActive = 0;
    m_dwUnknown46C   = 0;
    m_byStance       = 0;
    m_wActiveStates  = 0;
    m_movement.Initialize(this);
    m_nActionDelayMs = 0;
    m_dwUnknown4E4   = 0;
    m_byRideMode   = 0;
    m_dwRideEntityId = 0;
    m_dwRiderEntityId = 0;
    m_dwOverrideRefObjId = 0;
    m_byUnknown441   = 0;
    m_bDrawnByRide   = 0;
    m_dwUnknown2A4   = 0;
    lifeState        = 1;
    m_byVisibilityMode = 0;

    m_animSpeedBlend.vCurrent  = 1.0f;
    m_animSpeedBlend.vStart    = 1.0f;
    m_animSpeedBlend.vTarget   = 1.0f;
    m_animSpeedBlend.vDelta    = 0.0f;
    m_animSpeedBlend.bDone     = 1;
    m_animSpeedBlend.fT        = 1.0f;
    m_animSpeedBlend.fDuration = 0.5f;
    m_animSpeedBlend.fRate     = 2.0f;

    m_dwAbnormalMask   = 0;
    m_dwHealth       = 0;
    m_dwUnknown450   = 0;
    m_dwMaxHealth    = 0;
    m_pSoundClass = NULL;
    m_pCharRecord    = NULL;
    m_byUnknown4FC   = 0;
    m_dwSpawnScalePercents = 0;
    m_bNormalDirty   = 0;
    m_byUnknown2A8   = 0;
    m_pLodData       = NULL;
    m_bNormalPending = 0;
    m_normalBlend.Reset(D3DXVECTOR3(0.0f, 1.0f, 0.0f), kNormalBlendSeconds);

    m_scaleBlend.fDuration = kScaleBlendSeconds;
    m_scaleBlend.fRate     = kScaleBlendRate;
    m_scaleBlend.Reset(D3DXVECTOR2(0.0f, 0.0f));

    m_customFlags.clear();
    m_bMovementFrozen = 0;
    m_byPkState    = 0;
    m_byObjectKind    = KIND_DEFAULT;
    m_byUnknown50E    = 0;
    m_dwHealthUpdateTime = g_dwFrameTime;
    for (int i = 0; i < kStateCount; ++i)
        m_aStateSlot[i].nTimer = -1;

    AddTimer(TIMER_MOVE_CHECK, 3000);
    m_labelFont.SetMaxWidth(200);

    m_fUnknown444    = 0.0f;
    m_byQuestMarkState   = 0xFF;
    m_fUnknown44C    = 0.0f;
    m_nUnknown514    = -1;
    m_dwAttachedEffectId = 0;
    m_bHidden        = 0;
    m_abyPendingHit[0] = 0;
    m_abyPendingHit[1] = 0;
    m_abyPendingHit[2] = 0;
    m_byUnknown75C   = 0;
    m_dwUnknown760   = 0;
    m_dwUnknown464   = 0;
    m_byUnknown448   = 0;
    m_byUnknown770   = 1;
    m_byUnknown2C3   = 0;
    m_dwVisualId     = 0;
    m_dwActionFlags  = 0;
    m_dwPendingStateMask = 0;
    m_pCurrentStateSlot  = NULL;
    m_dwModelVariant   = 0;
    m_dwRefreshSkillId = 0;
    m_dwRefreshRequested = 0;
    m_bRefreshPlain  = 0;
    m_bRefreshPending = 0;
    m_nIdleEmoteTimer = rand() % kIdleEmoteRandomMs + kIdleEmoteMinMs;
}

// 0x9D2900; scalar deleting thunk 0x9D2EC0.
CICharactor::~CICharactor()
{
    SpawnPendingHitEffects();
    ClearEffects();
    ClearAttachedEntities();
    // The members tear down in reverse order (byte set, label font, vector, map, set, the two lists,
    // the CClassLink<CICharactor> unlink 0x9C7D30), then ~CIGIDObject.
}

// 0x9D2EE0
CICharactor* CICharactor::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICharactor));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICharactor();
}

// 0x9C73E0
void CICharactor::DestroyObject(CICharactor* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICharactor();
        MemCacheFree(pObject);
    }
}

// 0x9D2AB0 (slot 0)
void* CICharactor::GetClassMetadataAddress()
{
    return &g_CICharactorRuntimeClass;
}

// 0x9D2AC0 (slot 1)
INT_PTR CICharactor::GetClassMetadataValue()
{
    return (INT_PTR)g_CICharactorRuntimeClass.pParent;
}

// --- CIEntity / CIObject slots -----------------------------------------------------------------------

// 0x9CA260 (slot 5)
void CICharactor::OnTimer(DWORD dwTimerId)
{
    switch (dwTimerId)
    {
    case TIMER_LABEL_FADE:
        KillTimer(dwTimerId);
        m_labelFont.ClearGlyphs();
        break;
    case TIMER_MOVE_CHECK:
        if (!m_bMovementFrozen)
            m_movement.ValidateDestinationDistance();
        break;
    case TIMER_STATE_RESET:
        KillTimer(dwTimerId);
        TryEnterState(STATE_MOVE, 0);
        break;
    case TIMER_MOVE_STOP:
        TryEnterState(STATE_DEAD, 0);
        m_movement.ClearMovementState();
        break;
    default:
        break;
    }
}

// 0x9D0A30 (slot 8)
void CICharactor::OnDestroy()
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->SetRiderGid(NULL);
    SetRideGid(NULL);
    if (pRider)
        pRider->SetRideGid(NULL);
    SetRiderGid(NULL);
}

// 0x9D1D60 (slot 9)
void CICharactor::Update()
{
    if (this != g_pLocalPlayer)
        UpdateStealthVisibility();

    // Re-read the ground normal after a move (dungeon regions: straight up).
    if (m_bNormalDirty && m_dwUnknown74)
    {
        m_bNormalDirty = 0;
        const D3DXVECTOR3* pNormal;
        if ((short)m_wRegionId >= 0)
        {
            NavPlace place = GetCurrentPlace();
            pNormal = AsNavCell(m_dwUnknown74)->vfptr->GetWorldNormal(AsNavCell(m_dwUnknown74), &place);
        }
        else
        {
            pNormal = &g_vUpNormal;
        }
        SetOrientationTarget(pNormal);
    }
    UpdateOrientation();

    // A requested model refresh (plain, or followed by the skill restart).
    if (m_bRefreshPending == 1 && m_dwRefreshRequested == 1)
    {
        if (m_bRefreshPlain == 1)
        {
            ReloadModelFromRecord();
        }
        else
        {
            ReloadModelFromRecord();
            static_cast<CIDecoSkill*>(m_pRefreshSkill)->BeginSkill(this, (int)m_dwRefreshSkillId);
        }
        m_bRefreshPending = 0;
        m_bRefreshPlain   = 0;
    }

    if (!m_animSpeedBlend.bDone)
    {
        m_animSpeedBlend.Step(g_fElapsedTime);
        GetCompoundObj()->SetAnimationSpeed(m_animSpeedBlend.vCurrent);
    }

    // The point-light fade: diffuse = 2 * fade, ambient = fade; off once red has faded out.
    if (m_bPointLightActive)
    {
        m_aLightFade[0].Step(g_fElapsedTime);
        m_aLightFade[1].Step(g_fElapsedTime);
        m_aLightFade[2].Step(g_fElapsedTime);
        float fRed   = m_aLightFade[0].vCurrent;
        float fGreen = m_aLightFade[1].vCurrent;
        float fBlue  = m_aLightFade[2].vCurrent;
        m_pointLight.Ambient.r = fRed;
        m_pointLight.Ambient.g = fGreen;
        m_pointLight.Ambient.b = fBlue;
        m_pointLight.Diffuse.r = fRed * 2.0f;
        m_pointLight.Diffuse.g = fGreen * 2.0f;
        m_pointLight.Diffuse.b = 2.0f * fBlue;
        if (m_aLightFade[0].bDone)
            m_bPointLightActive = 0;
    }

    if (!(m_dwUnknown464 & 1))
    {
        // Idle emote: only while idle (and no pending action delay); otherwise re-armed to 15 s.
        if (!(m_wActiveStates & kIdleStates) || (m_wActiveStates & kNonIdleStates) || m_nActionDelayMs)
        {
            m_nIdleEmoteTimer = kIdleEmoteRetryMs;
        }
        else
        {
            m_nIdleEmoteTimer -= (int)g_dwElapsedTime;
            if (m_nIdleEmoteTimer <= 0)
            {
                TryEnterState(STATE_IDLE_EMOTE, 0);
                m_nIdleEmoteTimer = rand() % kIdleEmoteRandomMs + kIdleEmoteNextMs;
            }
        }

        if (m_nActionDelayMs > 0)
        {
            m_nActionDelayMs -= (int)g_dwElapsedTime;
            if (m_nActionDelayMs <= 0)
            {
                m_nActionDelayMs = 0;
                if (m_wActiveStates & (1 << STATE_8))
                {
                    ClearState(STATE_8);
                    TryEnterState(STATE_8, 0);
                }
            }
        }
    }

    if (!GetRideObject())
        m_movement.StepMovement();

    CIObject::Update();

    m_fAnimUpdateParam = 0.0f;
    if (!m_blend22C.bDone)
        m_blend22C.Step(g_fElapsedTime);

    // The update handler of every active state.
    for (int i = 0; i < kStateCount; ++i)
    {
        if ((m_wActiveStates & (1 << i)) && g_aStateHandlers[i].pfnUpdate)
        {
            m_pCurrentStateSlot = &m_aStateSlot[i];
            (this->*g_aStateHandlers[i].pfnUpdate)();
        }
    }

    UpdateRiderTransform();
    UpdateRideTransform();

    // Tick the attached decorations; delete the finished ones.
    LList<CIEntity*>::Type::iterator it = m_decoList.begin();
    while (it != m_decoList.end())
    {
        CIEntity* pDeco = *it;
        if (static_cast<CIDeco*>(pDeco)->IsRunning())
        {
            ++it;
        }
        else
        {
            it = m_decoList.erase(it);
            pDeco->~CIEntity();         // the deleting destructor (slot 2, flags 1)
            MemCacheFree(pDeco);
        }
    }
}

// 0x9D20D0 (slot 10)
void CICharactor::Render()
{
    // Displayed (or the local character / its rider), not a rider drawn on its own, not render-hidden.
    bool bShown = (m_byVisibilityMode != 4 && !IsHidden())
               || this == g_pLocalPlayer || GetRiderObject() == g_pLocalPlayer;
    if (!bShown || (GetRiderObject() && !m_bDrawnByRide) || (m_dwRenderFlags & RENDER_HIDDEN))
        return;

    // The ride draws first, flagged as drawn by its rider.
    CICharactor* pRide = GetRideObject();
    if (pRide)
    {
        pRide->m_bDrawnByRide = 1;
        pRide->Render();
        pRide->m_bDrawnByRide = 0;
    }

    if (g_bCaptureMode && !ShouldRenderInCapture())
        return;

    if (pRide && g_pLocalPlayer == this)
        m_bSkipCullOnce = 1;
    CIObject::Render();

    if (m_bVisible || (g_pLocalPlayer == this && pRide))
    {
        for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
            static_cast<CIDeco*>(*it)->Draw();
        DrawNameLabels();
    }
}

// 0x9C74F0 (slot 13)
INT_PTR CICharactor::OnEntityMessage(DWORD dwMessage, DWORD dwParam)
{
    if (dwMessage == kModelInterfaceQuery && m_pAnimation)
        return reinterpret_cast<INT_PTR>(m_pAnimation->m_pAnim);   // the slot returns the model as an int
    return 0;
}

// 0x9CD390 (slot 14)
void CICharactor::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    CIObject::OnRegionShift(pOffset);
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
        static_cast<CIDeco*>(*it)->OnRegionShift(pOffset);
}

// 0x9CF1B0 (slot 15)
void CICharactor::OnTransformChanged(int nKind, INT_PTR nParam)
{
    switch (nKind)
    {
    case TRANSFORM_REMOVED:
        ClearEffects();
        if (m_pLodData && (m_pLodData->byFlags & kLodFlagWorldOption))
            g_World.SetOption(kWorldOptionModelSfx, 0);
        if (m_pLodData && m_pLodData->pSoundName)
            g_pSoundBody->ClearMusicPriority(FALSE, kSoundChannelLoop);   // slot 23
        break;
    case TRANSFORM_ANGLE:
    {
        CICharactor* pRider = GetRiderObject();
        if (pRider)
            pRider->SetAngle(m_fYaw);
    }
        // fall through: the position case also re-reads the ground normal
    case TRANSFORM_POSITION:
        if (m_dwSpawnScalePercents)
            m_bNormalDirty = 1;
        break;
    case TRANSFORM_STATUS:
        DrawStatusBars();
        break;
    default:
        break;
    }
}

// --- CIGIDObject slots -------------------------------------------------------------------------------

// 0x9D11C0 (slot 20)
bool CICharactor::IsVisible()
{
    if (!CIGIDObject::IsVisible() || m_byVisibilityMode == 4 || IsHidden())
        return false;
    CICharactor* pRider = GetRiderObject();
    if (pRider && pRider->IsHidden())
        return false;
    return !g_bCaptureMode || ShouldRenderInCapture();
}

// 0x9C75A0 (slot 21)
int CICharactor::CanDisplay()
{
    return m_byVisibilityMode != 4 && !IsHidden();
}

// 0x9D1220 (slot 22)
void CICharactor::LoadReferenceData(CMsgStreamBuffer* /*pMsg*/)
{
    m_pCharRecord = static_cast<SCharacterRecord*>(m_pRefObj);
    // The main model file = the first AssocFileObj path (checked vector access).
    m_pCharRecord->strModelFile.assign(m_pCharRecord->m_vecAssocFileObj.at(0)->c_str());

    m_pLodData = g_GlobalEffectManager.FindCharLodData(m_dwRefObjId, m_pCharRecord);
    if (m_pLodData && (m_pLodData->byFlags & kLodFlagWorldOption))
        g_World.SetOption(kWorldOptionModelSfx, 1);
    if (m_pLodData && m_pLodData->pSoundName)
        g_pSoundBody->SetMusicPriority(m_pLodData->pSoundName->c_str(), kSoundChannelLoop, 1);   // slot 21
    if (m_pLodData)
        m_pSoundClass = m_pLodData->pSoundClass;
}

// 0x9D1300 (slot 23)
void CICharactor::ReadSpawnPosition(CMsgStreamBuffer* pMsg)
{
    CIGIDObject::ReadSpawnPosition(pMsg);
    moveDest.Read(pMsg, TRUE);                          // 0x8A5640
    pMsg->ReadBytes(&lifeState, 1);
    pMsg->ReadBytes(&field_273, 1);
    pMsg->ReadBytes(&motionState, 1);
    pMsg->ReadBytes(&m_bySpawnVisibility, 1);
    pMsg->ReadBytes(&walkSpeed, 4);
    pMsg->ReadBytes(&runSpeed, 4);
    pMsg->ReadBytes(&m_fHwanSpeed, 4);
    m_fHwanSpeedRatio = 100.0f / m_fHwanSpeed;

    // The buff list: skill id, a token for skills that carry one, a flag byte for skills that carry
    // one (else 2). The local character also records (skill, token) in its CICPlayer list.
    BYTE byCount;
    pMsg->ReadBytes(&byCount, 1);
    g_nPendingBuffCount = byCount;
    for (int i = 0; i < byCount; ++i)
    {
        pMsg->ReadBytes(&g_adwPendingBuffSkill[i], 4);
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(g_adwPendingBuffSkill[i]);
        if (pSkill->GetRecord()->byBasicActivity)
        {
            pMsg->ReadBytes(&g_adwPendingBuffToken[i], 4);
            if (this == g_pLocalPlayer)
            {
                DWORD dwUnused;
                pMsg->ReadBytes(&dwUnused, 4);
                // The third dword of the entry is not set by the original (stack residue).
                SBuffToken token = { g_adwPendingBuffSkill[i], g_adwPendingBuffToken[i], 0 };
                g_pLocalPlayer->m_listBuffTokens.push_back(token);
            }
        }
        BYTE byFlag;
        if (pSkill->m_params.pEfta)        // the skill has the 'efta' parameter
            pMsg->ReadBytes(&byFlag, 1);
        else
            byFlag = 2;
        g_abPendingBuffFlag[i] = (byFlag == 1);
    }

    if (m_strName.empty())
    {
        const LWString* pName = g_TextStringManager.GetText(m_pCharRecord->strNameStrID);
        m_strName.assign(pName->c_str(), wcslen(pName->c_str()));
    }
}

// 0x9D17E0 (slot 27)
void CICharactor::ApplySpawnPosition()
{
    m_movement.SetSpeed(0, walkSpeed, 1.0f, 1.0f);
    m_movement.SetSpeed(1, runSpeed, 1.0f, 1.0f);

    // Monsters and COS take their scale from the four percent bytes of the record.
    if (IsKindOf(&g_CICMonsterRuntimeClass) || IsKindOf(&g_CICCosRuntimeClass))
    {
        m_dwSpawnScalePercents = m_pCharRecord->adwStat1DC[10];
        float fPercent0 = (float)(BYTE)m_dwSpawnScalePercents / 100.0f;
        float fPercent1 = (float)(BYTE)(m_dwSpawnScalePercents >> 8) / 100.0f;
        float fPercent2 = (float)(BYTE)(m_dwSpawnScalePercents >> 16) / 100.0f;
        float fPercent3 = (float)(BYTE)(m_dwSpawnScalePercents >> 24) / 100.0f;
        SetScaleFactors(fPercent3, fPercent2, fPercent1, fPercent0);
        SetScaleTarget(0);
    }

    // Newly created objects fade in (not while the entity manager is locked, which gives no
    // entity; the original writes through it).
    if (m_byUnknown770)
    {
        CIEntity* pAppear = g_pEntityManager->CreateEntity(&g_CIDecoAppearRuntimeClass, NULL);
        if (pAppear)
            static_cast<CIDecoAppear*>(pAppear)->SetFadeFromZero(m_dwEntityId, kSpawnFadeSeconds);
    }

    CIGIDObject::ApplySpawnPosition();

    // The original builds a 0x1C-byte record; ApplyMovementPacket reads only its place.
    SNavPosition spawn;
    spawn.fAngle          = 0.0f;   // not set by the original (stack residue)
    spawn.place.w0A       = 0;      // not set by the original (stack residue)
    spawn.place.dw00      = 0;
    spawn.place.dw04      = 0;
    spawn.place.wRegionID = m_wSpawnRegionId;
    spawn.place.x         = m_vSpawnPos.x;
    spawn.place.y         = m_vSpawnPos.y;
    spawn.place.z         = m_vSpawnPos.z;
    m_movement.ApplyMovementPacket(&spawn.place);
    SetAngle(m_fSpawnAngle);
    m_movement.bRun = moveDest.runFlag;
    ApplyMovementState();
    CreatePendingSkillEffects();

    if (g_pLocalPlayer)
    {
        CQuestManager* pQuests = g_pLocalPlayer->GetQuestManager();
        if (pQuests->FindActiveQuest(m_dwGID))
            UpdateStateEffect(1);
    }

    SetVisibilityMode(m_bySpawnVisibility, 1, 0);

    if (!m_strName.empty())
    {
        if (IsKindOf(&g_CICNPCRuntimeClass))
            m_nameFont.SetAllColorSlots(kNpcNameColor);
        SetName(&m_strName, 1);
    }

    // The model's spawn effect (none without a model record; the original reads through NULL).
    DWORD dwEffectId = m_pLodData ? m_pLodData->dwSpawnEffectId : 0;
    if (dwEffectId)
    {
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        pDeco->StartSkillActionById(0, this, dwEffectId, 1, 0, 0);
        AddAttachedEntity(pDeco);
    }
}

// 0x9C7780 (slot 28)
void CICharactor::UpdateModelHeight()
{
    m_fModelHeight = GetScaledHeight() * kModelHeightUnit;
}

// 0x9CBB90 (slot 29)
void CICharactor::SetName(const LWString* pName, int bRebuild)
{
    m_strName.assign(*pName, 0, LWString::npos);
    if (!bRebuild)
        return;

    LWString strLabel;
    if (!m_strName.empty())
    {
        if (IsKindOf(&g_CICUserRuntimeClass))
        {
            // Every user kind but the default one gets a "*" mark.
            if (GetObjectKind() != KIND_DEFAULT)
                strLabel.assign(L"*" + m_strName, 0, LWString::npos);
            else
                strLabel.assign(m_strName, 0, LWString::npos);
        }
        else if (IsKindOf(&g_CICMonsterRuntimeClass)
                 && static_cast<CICMonster*>(this)->m_byRarity == CICMonster::RARITY_RANK_PREFIX)
        {
            strLabel.assign(g_TextStringManager.GetText(g_szMonsterRankTextKey)->c_str());
            LWString strPrefix = strLabel + L" ";
            strLabel.assign(strPrefix + m_strName, 0, LWString::npos);
        }
        else if (IsKindOf(&g_CICCosRuntimeClass))
        {
            strLabel.assign(L"< " + m_strName + L" >", 0, LWString::npos);
        }
        else
        {
            strLabel.assign(m_strName, 0, LWString::npos);
        }
    }
    m_nameFont.SetTextWithDefaultFont(&strLabel);
}

// 0x9C74A0 (slot 31)
DWORD CICharactor::GetRefObjId()
{
    if (m_dwOverrideRefObjId)
        return m_dwOverrideRefObjId;
    return m_dwRefObjId;
}

// --- new slots ---------------------------------------------------------------------------------------

// 0x9C7620 (slot 33)
float CICharactor::IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir)
{
    if (!IsVisible())
        return -1.0f;
    ICompoundObj* pModel = GetCompoundObj();
    if (!pModel)
        return -1.0f;
    return (float)RayDistanceToBounds(pOrigin, pDir, &m_bounds, pModel->GetTransform());
}

// 0x9D15A0 (slot 34)
void CICharactor::ReadCustomData(CMsgStreamBuffer* pMsg)
{
    enum { CUSTOM_NAME = 0x01, CUSTOM_FLAGS = 0x02, CUSTOM_EXTRA = 0x04 };
    enum { EXTRA_HEALTH = 1, EXTRA_MODEL = 2 };

    pMsg->ReadBytes(&m_byUnknown4FC, 1);

    if (m_byUnknown4FC & CUSTOM_NAME)
    {
        LString strName;
        *pMsg >> strName;     // 0x4F7A70
        MultiToWide(strName.c_str(), &m_strName);
        if (!m_strName.empty() && IsKindOf(&g_CICNPCRuntimeClass))
            m_nameFont.SetAllColorSlots(kNpcNameColor);
    }

    if (m_byUnknown4FC & CUSTOM_FLAGS)
    {
        BYTE byCount;
        pMsg->ReadBytes(&byCount, 1);
        for (BYTE n = byCount; n; --n)
        {
            BYTE byFlag;
            pMsg->ReadBytes(&byFlag, 1);
            m_customFlags.insert(byFlag);
        }
    }

    if (m_byUnknown4FC & CUSTOM_EXTRA)
    {
        BYTE  byKind  = 0;
        DWORD dwValue = 0;
        pMsg->ReadBytes(&byKind, 1);
        pMsg->ReadBytes(&dwValue, 4);
        if (byKind == EXTRA_HEALTH)
        {
            SetHealth(dwValue);
        }
        else if (byKind == EXTRA_MODEL)
        {
            // Values 5 / 6 pick the 2nd / 3rd AssocFileObj model, anything else the first.
            if (dwValue == 5)
                m_dwModelVariant = 1;
            else if (dwValue == 6)
                m_dwModelVariant = 2;
            else
                m_dwModelVariant = 0;
            m_pCharRecord->strModelFile.assign(m_pCharRecord->m_vecAssocFileObj.at(m_dwModelVariant)->c_str());
        }
        else
        {
            if (!BSAssertDialog(1540, s_szCharactorFile, "Not Defined NPC_CUSTOM_FLAG_EXTRA Recv!!"))
                __debugbreak();
        }
    }
}

// 0x52EA00 (slot 35)
void CICharactor::OnStateEntered(int nState)
{
}

// 0x9C74D0 (slot 36)
SObjectDefinition* CICharactor::GetEffectiveReferenceData()
{
    if (m_dwOverrideRefObjId)
        return g_GlobalDataManager.FindObjectRecordById(m_dwOverrideRefObjId);
    return m_pCharRecord;
}

// 0x9CF530 (slot 37)
void CICharactor::SetWorldPosition(const NavPlace* pPlace)
{
    // Tint the model with the terrain light of the new place (0.6 off the outdoor cells). No null
    // check of the model (exact).
    float fLight = g_pGWorld->GetRegionLightFactor(pPlace->wRegionID, &pPlace->pos);
    SNavCellView* pCell = AsNavCell(m_dwUnknown74);
    float fFactor = (pCell && pCell->vfptr->Slot02(pCell)) ? fLight : kNoLightFactor;
    GetCompoundObj()->SetColorComponents(fFactor, fFactor, fFactor);

    m_dwUnknown74 = pPlace->dw00;
    m_dwUnknown78 = pPlace->dw04;
    m_wRegionId   = pPlace->wRegionID;
    m_wPad7E      = pPlace->w0A;
    m_vLocalPos   = D3DXVECTOR3(pPlace->x, pPlace->y, pPlace->z);
    UpdateWorldPosition(1);

    CICharactor* pRider = GetRiderObject();
    if (pRider)
    {
        pRider->SetWorldPosition(pPlace);
        pRider->m_movement.serverPos = m_movement.serverPos;
    }
}

// 0x52EA10 (slot 39)
DWORD CICharactor::SetMaxHealth(DWORD dwMaxHealth)
{
    m_dwMaxHealth = dwMaxHealth;
    return dwMaxHealth;
}

// 0x52EA20 (slot 40)
DWORD CICharactor::SetMaxMana(DWORD dwMaxMana)
{
    m_dwMaxMana = dwMaxMana;
    return dwMaxMana;
}

// 0x9C9C80 (slot 41)
bool CICharactor::IsFriendly()
{
    if (!IsKindOf(&g_CICUserRuntimeClass) && !IsRecordType_1_2_3_2(m_pCharRecord))
        return false;
    if (g_charDependentData.m_strLocalName == m_strName)
        return true;
    return GetObjectKind() == KIND_DEFAULT || g_pLocalPlayer->GetObjectKind() == KIND_DEFAULT;
}

// 0x9D02C0 (slot 42)
bool CICharactor::CanAttack(int nUnused)
{
    if (!IsKindOf(&g_CICUserRuntimeClass) && !IsRecordType_1_2_3_2(m_pCharRecord)
        && !STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_3())
        return false;

    // Never attack the local character itself.
    if (g_charDependentData.m_strLocalName == m_strName)
        return true;

    BYTE byLocalKind = g_pLocalPlayer->GetObjectKind();
    if (byLocalKind == 1 || g_pLocalPlayer->GetObjectKind() == 3)
    {
        if (GetObjectKind() == 2)
            return true;
        if (IsExactKindOf(&g_CICUserRuntimeClass) && (GetObjectKind() == 1 || GetObjectKind() == 3))
            return false;
    }
    if ((GetObjectKind() == 1 || GetObjectKind() == 3) && g_pLocalPlayer->GetObjectKind() == 2)
        return true;
    if (IsExactKindOf(&g_CICUserRuntimeClass) && g_pLocalPlayer->GetObjectKind() == 2
        && GetObjectKind() == 2)
        return false;
    if (m_byPkState != 1 && m_byPkState != 2)
        return false;
    if (!IsExactKindOf(&g_CICUserRuntimeClass))
        return true;

    // Users: not when both carry the war relation bits; not a member of a guild at war with ours.
    BYTE byLocalRelation = g_pLocalPlayer->GetCombatRelationFlags();
    if (byLocalRelation & AsUser(this)->GetCombatRelationFlags() & kGuildWarRelation)
        return false;
    SGuildRecord* pGuild = AsUser(this)->m_pGuild;
    if (!pGuild)
        return true;
    LWString strLocalGuild = g_charDependentData.m_guild.strName;
    if (!strLocalGuild.empty() && strLocalGuild == pGuild->strName
        && g_guildWarMap.find(pGuild->dwGuildId) != g_guildWarMap.end())
        return false;
    return true;
}

// 0x9C7A60 (slot 43)
BYTE CICharactor::GetObjectKind()
{
    return m_byObjectKind;
}

// 0x9C7A50 (slot 44)
BYTE CICharactor::SetObjectKind(BYTE byKind)
{
    m_byObjectKind = byKind;
    return byKind;
}

// 0x9CFA00 (slot 45)
void* CICharactor::SetAnimation(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags,
                               float fBlend, float fRange)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->PlayNamedAnimationWithFallback(pName, nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
    if (pRider)
        pRider->m_pAnimation->PlayNamedAnimationWithFallback(&g_aAnimationSetNames[ANIMSET_CART], nIndex, dwMode, dwParam5,
                                                            dwFlags, fBlend, fRange);
    return m_pAnimation->PlayNamedAnimationWithFallback(pName, nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
}

// 0x9CFAC0 (slot 46)
void CICharactor::SetAnimationState(LString* pName, int nIndex, DWORD dwParam)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->SetAnimationOnHandle(pName, nIndex, dwParam, 0);
    if (pRider)
        pRider->m_pAnimation->SetAnimationOnHandle(&g_aAnimationSetNames[ANIMSET_CART], nIndex, dwParam, 0);
    m_pAnimation->SetAnimationOnHandle(pName, nIndex, dwParam, 0);
}

// 0x9CFB40 (slot 47)
void* CICharactor::PlayAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend,
                                 float fRange)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->PlayDefaultAnimation(nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
    if (pRider && !pRider->IsKindOf(&g_CICUserRuntimeClass))
        pRider->m_pAnimation->PlayDefaultAnimation(nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
    return m_pAnimation->PlayDefaultAnimation(nIndex, dwMode, dwParam5, dwFlags, fBlend, fRange);
}

// 0x9CFC10 (slot 48)
void CICharactor::SetAnimationOption(int nIndex, DWORD dwParam)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->FindDefaultAnimation(nIndex, dwParam);
    if (pRider && !pRider->IsKindOf(&g_CICUserRuntimeClass))
        pRider->m_pAnimation->FindDefaultAnimation(nIndex, dwParam);
    m_pAnimation->FindDefaultAnimation(nIndex, dwParam);
}

// 0x9CFC80 (slot 49)
void CICharactor::SetAnimationSpeed(int nIndex, float fWeight)
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->m_pAnimation->SetDefaultAnimationSpeed(nIndex, fWeight);
    if (pRider)
        pRider->m_pAnimation->SetDefaultAnimationSpeed(nIndex, fWeight);
    m_pAnimation->SetDefaultAnimationSpeed(nIndex, fWeight);
}

// 0x9CFCF0 (slot 50)
void CICharactor::ResetAnimation()
{
    CICharactor* pRide  = GetRideObject();
    CICharactor* pRider = GetRiderObject();
    if (pRide)
        pRide->GetCompoundObj()->QueueFilteredStopCommand(-1, 1);
    if (pRider)
        pRider->GetCompoundObj()->QueueFilteredStopCommand(-1, 1);
    GetCompoundObj()->QueueFilteredStopCommand(-1, 1);
}

// 0x52EA30 (slot 51)
INT_PTR CICharactor::HandleEvent()
{
    return 0;
}

// 0x9CA510 (slot 52)
void CICharactor::ResetReferenceData()
{
    m_dwUnknown450       = 100;
    m_dwMana       = 100;
    moveDest.runFlag     = 1;
    moveDest.moveDestMode = 1;
    m_bySpawnVisibility  = 0;
    motionState          = 0;
    LoadReferenceModel(1);

    // The original builds an empty message buffer here that nothing reads (destroyed at the end).
    CMsgStreamBuffer msgUnused;
    m_pCharRecord = static_cast<SCharacterRecord*>(m_pRefObj);
    m_pLodData = g_GlobalEffectManager.FindCharLodData(m_dwRefObjId, m_pCharRecord);
    if (m_pLodData && (m_pLodData->byFlags & kLodFlagWorldOption))
        g_World.SetOption(kWorldOptionModelSfx, 1);
    if (m_pLodData)
        m_pSoundClass = m_pLodData->pSoundClass;
    ApplySpawnPosition();   // slot 27
}

// 0x52EA40 (slot 53)
void CICharactor::OnPendingStateEntered(DWORD dwStateBit)
{
}

// Slot 54 (see the header).
void CICharactor::OnPendingStateLeft(DWORD dwStateBit)
{
}

// 0x9CB980 (CAnimationCallback slot 0)
int CICharactor::OnAnimationEvent(int nKind, INT_PTR nParam, int nExtra)
{
    enum { EVENT_SOUND = 0, EVENT_LIGHT_ON = 5, EVENT_LIGHT_OFF = 6 };

    if (nKind == EVENT_SOUND)
    {
        // nParam: the narrow sound name (LString*).
        const LString* pSound = reinterpret_cast<const LString*>(nParam);
        LString strSound(pSound->c_str());
        LWString strWide = MultiToLWString(strSound);
        g_pSoundBody->PlayDispatchedSound(strWide.c_str(), this, 0);   // slot 9
        return 0;
    }
    if (nKind == EVENT_LIGHT_ON)
    {
        if (!m_bPointLightActive)
            return 0;
        IObjRenderer* pRenderer = GetModelRenderer();
        pRenderer->SetPointLight(&m_pointLight);
        return 1;
    }
    if (nKind == EVENT_LIGHT_OFF)
    {
        if (!m_bPointLightActive)
            return 0;
        IObjRenderer* pRenderer = GetModelRenderer();
        pRenderer->SetPointLight(NULL);
        return 1;
    }

    // Everything else goes to the animation-event handlers of the active states (only events 1, 2
    // and 100 reach them).
    for (int i = 0; i < kStateCount; ++i)
    {
        if ((m_wActiveStates & (1 << i)) && g_aStateHandlers[i].pfnAnimEvent)
        {
            m_pCurrentStateSlot = &m_aStateSlot[i];
            if (nKind == 1 || nKind == 2 || nKind == 100)
                (this->*g_aStateHandlers[i].pfnAnimEvent)(0, nKind, nParam, nExtra);
        }
    }
    return 0;
}

// --- non-virtual members ported here -------------------------------------------------------------------

// 0x9C76D0
void CICharactor::ClearStatesByMask(WORD wMask)
{
    for (int i = 0; i < kStateCount; ++i)
    {
        WORD wBit = (WORD)(1 << i);
        if (m_wActiveStates & wBit & wMask)
        {
            m_wActiveStates ^= wBit;
            LeaveState((BYTE)i);
        }
    }
}

// 0x9C7670
void CICharactor::LeaveState(BYTE nState)
{
    m_pCurrentStateSlot = &m_aStateSlot[nState];
    if (!g_aStateHandlers[nState].pfnLeave)
        return;
    (this->*g_aStateHandlers[nState].pfnLeave)();
    WORD wBit = (WORD)(1 << nState);
    if (m_dwPendingStateMask && (wBit & (WORD)m_dwPendingStateMask))
        OnPendingStateLeft(wBit);   // slot 54
}

// 0x9CA320
void CICharactor::ApplyMovementState()
{
    if (!m_bMovementFrozen && (motionState == kMotionWalk || motionState == kMotionRun))
    {
        if (moveDest.moveDestMode == 1)
        {
            D3DXVECTOR3 vDest((float)moveDest.destX, (float)moveDest.destY, (float)moveDest.destZ);
            m_movement.BeginMoveToPosition(moveDest.destRegion, &vDest);
        }
        else if (moveDest.moveDestMode == 0)
        {
            m_movement.BeginMoveWithHeading(m_wSpawnRegionId, &m_vSpawnPos, m_fSpawnAngle);
        }
    }

    if (lifeState == kLifeDead)
    {
        TryEnterState(STATE_DEAD, 0);
        return;
    }
    TryEnterState(STATE_STAND, 0);
    if (m_byStance == kStanceStall)
    {
        TryEnterState(STATE_STALL, 0);
        AsUser(this)->SetStallOpen(1);
    }
    else if (motionState == kMotionSit)
    {
        TryEnterState(STATE_SIT, 0);
    }
    else
    {
        TryEnterState(STATE_MOVE, 0);
        if (m_movement.bMoving)
            TryEnterState(STATE_MOVING, 0);
    }
}

// 0x9C7740. No null check of m_pLodData (the callers test it).
float CICharactor::GetScaledHeight()
{
    return m_pLodData->fHeight * m_fScale;
}

// 0x9C75C0
DWORD CICharactor::GetReferenceHeight()
{
    if (!m_pCharRecord)
        return 0;
    return m_pCharRecord->dwBCRadius;
}

// 0x9C7580
BYTE CICharactor::IsHidden()
{
    if (m_dwRenderFlags & RENDER_HIDDEN)
        return 1;
    return m_bHidden;
}

// 0x9CE910
CICharactor* CICharactor::GetRiderObject()
{
    if (!m_dwRiderEntityId)
        return NULL;
    return static_cast<CICharactor*>(g_pEntityManager->FindEntity(m_dwRiderEntityId));
}

// 0x9CE930
CICharactor* CICharactor::GetRideObject()
{
    if (!m_dwRideEntityId)
        return NULL;
    return static_cast<CICharactor*>(g_pEntityManager->FindEntity(m_dwRideEntityId));
}

// 0x9C87B0
void CICharactor::SetRiderGid(CIEntity* pRider)
{
    m_dwRiderEntityId = pRider ? pRider->m_dwEntityId : 0;
}

// 0x9C87E0
void CICharactor::SetRideGid(CIEntity* pRide)
{
    if (pRide)
    {
        m_dwRideEntityId = pRide->m_dwEntityId;
    }
    else
    {
        m_dwRideEntityId = 0;
        m_dwUnknown2A4   = 0;
    }
}

// 0x9C93E0
void CICharactor::SetOrientationTarget(const D3DXVECTOR3* pNormal)
{
    m_bNormalPending = 1;
    m_normalBlend.SetTarget(*pNormal);
}

// 0x9C9350
void CICharactor::SetScaleTarget(int nPreset)
{
    m_scaleBlend.SetTarget(m_avScalePreset[nPreset]);
}

// 0x9C78F0
void CICharactor::SetScaleFactors(float fX0, float fY0, float fX1, float fY1)
{
    m_avScalePreset[0].x = fX0;
    m_avScalePreset[0].y = fY0;
    m_avScalePreset[1].x = fX1;
    m_avScalePreset[1].y = fY1;
}

// 0x9D0560
int CICharactor::ShouldRenderInCapture()
{
    if (IsExactKindOf(&g_CICUserRuntimeClass))
        return 0;
    if (IsKindOf(&g_CICNonuserRuntimeClass))
    {
        if (IsKindOf(&g_CICCosRuntimeClass))
        {
            if (g_pLocalPlayer && g_pLocalPlayer->GetRideObject() != this)
                return 0;
        }
        else if (!IsKindOf(&g_CICATStructRuntimeClass) && !IsKindOf(&g_CICNPCRuntimeClass))
        {
            return 0;
        }
    }
    return 1;
}

// The current place as a NavPlace record (CIObject +0x74..+0x8B; the original passes their address).
NavPlace CICharactor::GetCurrentPlace() const
{
    NavPlace place;
    place.dw00      = m_dwUnknown74;
    place.dw04      = m_dwUnknown78;
    place.wRegionID = m_wRegionId;
    place.w0A       = m_wPad7E;
    place.x         = m_vLocalPos.x;
    place.y         = m_vLocalPos.y;
    place.z         = m_vLocalPos.z;
    return place;
}

// =====================================================================================================
// Part B: the remaining CICharactor members.
// =====================================================================================================

// --- foreign globals used by part B --------------------------------------------------------------------
extern SGWndRuntimeClass g_CICPlayerRuntimeClass;   // 0x00EF1B44  CICPlayer (the local character's class)
extern SGWndRuntimeClass g_CICGuardRuntimeClass;   // 0x00EEF710  CICGuard
extern SGWndRuntimeClass g_CIDecoSkillRuntimeClass;   // 0x0110A808  CIDecoSkill (runtime class of the skill decorations)
BYTE  g_bShowCharacterLabels = 1;       // 0x00EC4B58  titles and names are drawn (the console toggles it)
// 0x00EC4CFC (static initialiser 0xD76440): the bone a rider sits on.
LString g_strRideBoneName("saddle");

// --- foreign functions used by part B -------------------------------------------------------------------
// 0x9C75E0 (free): the effect id of a quest mark kind.
int GetStateEffectId(BYTE byMarkState)
{
    switch (byMarkState)
    {
    case 2:  return (int)0x8000001C;
    case 3:  return (int)0x8000001B;
    case 4:  return (int)0x80000027;
    default: return (int)0x8000001A;
    }
}
// 0x9C7830 (free): raise the 32 slot levels of the set mask bits to pMask->dwLevel (bReset: zero
// them first).
void ApplyMaxToMaskedSlots(int bReset, const CSkillData::SLevelMask* pMask, DWORD adwSlots[32])
{
    DWORD dwMask = pMask->dwMask;
    for (int i = 0; i < 32; ++i)
    {
        if (bReset)
            adwSlots[i] = 0;
        if (dwMask & 1)
        {
            if (adwSlots[i] < pMask->dwLevel)
                adwSlots[i] = pMask->dwLevel;
        }
        dwMask >>= 1;
    }
}
// The interface windows (unported; CGWnd-derived receivers).
class CIFMainPopup;
class CIFEquipment;

namespace
{
    const DWORD  kStealthOpaque      = 255;
    const DWORD  kStealthTranslucent = 80;
    const DWORD  kStealthHidden      = 0;
    const int    kWorldOptionHideLabels = 24;
    const float  kLabelDistance      = 300.0f;
    const float  kLabelRideHeight    = 7.0f;     // dbl_DA7C60
    const float  kLabelHeight        = 2.0f;     // dbl_E1B898
    const float  kStatusBarRaise     = 25.0f;    // dbl_E1B8A0
    const DWORD  kChatLabelSeconds   = 10000;
    const DWORD  kHealthQueueTimeout = 5000;
    const DWORD  kColorFadeMs        = 1000;
    const D3DRENDERSTATETYPE    kRenderStateFog     = D3DRS_FOGENABLE;
    const D3DRENDERSTATETYPE    kRenderStateBlend   = D3DRS_ALPHABLENDENABLE;
    const DWORD  kAbnormalVisible    = 0x17FEFC0; // abnormal bits that carry a level in the state packet
    const float  kAnimSpeedSlow      = 0.5f;
    const float  kAnimSpeedSlower    = 0.75f;
    const float  kAnimSpeedNormal    = 1.0f;

    // Name colours (ARGB).
    const DWORD  kColorWhite         = 0xFFFFFFFF;
    const DWORD  kColorEnemy         = 0xFFFF6262;   // -40350
    const DWORD  kColorAlly          = 0xFF1ABAFF;   // -15025409
    const DWORD  kColorGm            = 0xFFFFD87A;   // -10118
    const DWORD  kColorParty         = 0xFF62F5B1;   // -10291791
    const DWORD  kColorCos           = 0xFFFFFF55;   // -171
    const DWORD  kColorMurderer      = 0xFFFF58FE;   // -42754
    const DWORD  kColorHostileGuild  = 0xFFFF0000;   // -65536

    // The abnormal-state bits SetAbnormalStateMask shows.
    enum
    {
        ABNORMAL_FROZEN   = 0x0001,
        ABNORMAL_FROSTBITE = 0x0002,
        ABNORMAL_SHOCK    = 0x0004,
        ABNORMAL_BURN     = 0x0008,
        ABNORMAL_POISON   = 0x0010,
        ABNORMAL_ZOMBIE   = 0x0020,
        ABNORMAL_SLOW     = 0x0100,
        ABNORMAL_2000     = 0x2000,
        ABNORMAL_4000     = 0x4000,
    };

    const BYTE   kVisibilityInvisible = 1;
    const BYTE   kVisibilityTranslucent = 4;
    const BYTE   kVisibilityStealthA  = 6;
    const BYTE   kVisibilityStealthB  = 7;
    const BYTE   kQuestMarkNone       = 0xFF;
    const int    kDecoPhaseServer     = 2;
    const int    kDecoPhaseScript     = 3;

    enum
    {
        STATE_ATTACHED_FX = 2,
        STATE_RIDE        = 12,
        STATE_MOTION_12   = 14,
    };

    // The IEntity.h assertion text of ClearAttachedEntities (Korean, CP949): "wrong destructor call
    // (only entities created with CreateEntityIC may use DestroyEntityIC)".
    const char s_szEntityHeader[] = "d:\\vss-od\\jmx_library\\gfx\\gfxmainframe\\IEntity.h";
    const char s_szWrongDestroy[] =
        "\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xc4\xb1\xab\xc0\xda \xc8\xa3\xc3\xe2\xc0\xcc\xb4\xd9.\n"
        "(CreateEntityIC \xc0\xcc\xbf\xeb\xc7\xd1 \xbb\xfd\xbc\xba\xb8\xb8 DestroyEntityIC\xb8\xa6 "
        "\xbb\xe7\xbf\xeb\xc7\xd8\xbe\xdf\xc7\xd1\xb4\xd9.";
    // The health-queue drop log (Korean, CP949: "discarded").
    const char s_szHealthDropped[] = "\xb9\xb0\xb2\xbf\xc6\xb4(Ref=%d, sz=%d)";

    bool IsDecoSkill(CIEntity* pDeco)
    {
        return pDeco->IsKindOf(&g_CIDecoSkillRuntimeClass) != 0;
    }


    // Start the abnormal colour fade on the model: from vFrom to vTo over a second.
    void StartModelColorFade(ICompoundObj* pModel, const D3DXVECTOR3& vFrom, const D3DXVECTOR3& vTo)
    {
        pModel->StartMovementInterpolation(&vFrom, &vTo, kColorFadeMs);
    }

    Vector3 ToVector3(const D3DXVECTOR3& v)
    {
        Vector3 vOut = { v.x, v.y, v.z };
        return vOut;
    }
}

// --- states --------------------------------------------------------------------------------------------

// 0x9C9920
BYTE CICharactor::TryEnterState(BYTE nState, INT_PTR nParam)
{
    if (nState == STATE_MOVING)
    {
        if (!m_movement.bMoving)
            return 0;
    }
    else if (nState == STATE_DEAD)
    {
        if (IsExactKindOf(&g_CICNPCRuntimeClass))
            return 0;
        // The local character's own death clears the string the client data keeps at +0x548.
        if (g_charDependentData.m_strLocalName.compare(0, g_charDependentData.m_strLocalName.size(),
                                                         m_strName.c_str(), m_strName.size()) == 0)
            g_charDependentData.SetLocalName(L"");
        if (m_byUnknown448 == 1)
            return 0;
    }

    const SStateHandler& handler = g_aStateHandlers[nState];
    if (handler.wRequiredMask && !(handler.wRequiredMask & m_wActiveStates))
        return 0;
    if (handler.wBlockMask && (handler.wBlockMask & m_wActiveStates))
        return 0;

    int nPrevStates = m_wActiveStates;
    ClearStatesByMask(handler.wClearMask);

    WORD wBit = (WORD)(1 << nState);
    m_pCurrentStateSlot = &m_aStateSlot[nState];
    m_wActiveStates |= wBit;
    m_pCurrentStateSlot->byState = nState;
    m_pCurrentStateSlot->nParam  = nParam;
    if (handler.pfnEnter)
    {
        if (m_dwPendingStateMask && (wBit & (WORD)m_dwPendingStateMask))
            OnPendingStateEntered(wBit);   // slot 53
        (this->*handler.pfnEnter)(nPrevStates);
    }
    OnStateEntered(nState);                // slot 35
    return 1;
}

// 0x9C8810
void CICharactor::ClearState(int nState)
{
    WORD wBit = (WORD)(1 << nState);
    if (m_wActiveStates & wBit)
    {
        m_wActiveStates ^= wBit;
        LeaveState((BYTE)nState);
    }
}

// 0x9CA2F0
void CICharactor::SetRideState(BYTE bRiding)
{
    m_bMovementFrozen = bRiding;
    if (bRiding == 0)
        ClearState(STATE_RIDE);
    else if (bRiding == 1)
        TryEnterState(STATE_RIDE, 0);
}

// 0x9CA430
void CICharactor::SetMotionMode(BYTE byMotion)
{
    switch (byMotion)
    {
    case 0:
        TryEnterState(STATE_MOVE, 0);
        break;
    case kMotionWalk:
    case kMotionRun:
    {
        BYTE bRun = (byMotion == kMotionRun) ? 1 : 0;
        moveDest.runFlag = bRun;
        m_movement.bRun  = bRun;
        // A running move restarts with the new speed.
        if (m_wActiveStates & (1 << STATE_MOVING))
        {
            ClearState(STATE_MOVING);
            TryEnterState(STATE_MOVING, 0);
        }
        break;
    }
    case kMotionSit:
        TryEnterState(STATE_SIT, 0);
        break;
    case 12:
        TryEnterState(STATE_MOTION_12, 0);
        break;
    default:
        break;
    }
}

// 0x9C7B20
BYTE CICharactor::GetStealthKind()
{
    if (m_byVisibilityMode != kVisibilityInvisible)
        return 0;
    if (!m_bHwanMode)
        return 1;
    return (BYTE)((m_byUnknown2C3 == 1) + 2);
}

// --- action flags --------------------------------------------------------------------------------------

// 0x9C7B50
bool CICharactor::HasActionFlag(DWORD dwFlag)
{
    return (dwFlag & m_dwActionFlags) != 0;
}

// 0x9C9630
void CICharactor::AddActionFlags(DWORD dwFlags)
{
    m_dwActionFlags |= dwFlags;
    if (dwFlags == 1)
        ApplyActionFlagRule(0, 0, 0, NULL, 0, 0, 0);
}

// 0x9C9650
void CICharactor::ToggleActionFlags(DWORD dwFlags)
{
    m_dwActionFlags ^= dwFlags;
    if (dwFlags == 1)
        ApplyActionFlagRule(0, 0, 0, NULL, 0, 0, 0);
}

// 0x9C92A0
BYTE CICharactor::ApplyActionFlagRule(int nKind, int nArg1, BYTE byArg2, const void* pArg3, int nArg4,
                                      int nArg5, int nArg6)
{
    BYTE bShow = 1;
    BYTE byResult;
    switch (nKind)
    {
    case 1:
        byResult = ProcessActionFlagKind1(nArg1, byArg2, &bShow);
        break;
    case 2:
        byResult = ProcessActionFlagKind2(pArg3, nArg4, &bShow);
        break;
    case 3:
        byResult = ProcessActionFlagKind3(nArg1, nArg5, nArg6, &bShow);
        break;
    default:
        // Without a rule the attachments follow action flag 1.
        bShow    = HasActionFlag(1) ? 0 : 1;
        byResult = 1;
        break;
    }
    if (byResult != 1)
        return byResult;

    // No null check of m_pAnimation (exact).
    ICompoundObj* pModel = GetCompoundObj();
    if (pModel)
        pModel->SetAttachmentVisibility(bShow ? 0 : 1, 0);
    return byResult;
}

// 0x9C8850
BYTE CICharactor::ProcessActionFlagKind1(int nSub, BYTE byValue, BYTE* pbShow)
{
    *pbShow = (byValue == 0);   // inlined SetBoolIfZero 0x9C77A0
    if (nSub == 1)
        return *pbShow == 0 ? 1 : 0;
    if (nSub == 2 && !*pbShow && !HasActionFlag(1))
    {
        *pbShow = 1;
        return 1;
    }
    return 0;
}

// 0x9C88A0
BYTE CICharactor::ProcessActionFlagKind2(const void* pSource, int nKind, BYTE* pbShow)
{
    if (!HasActionFlag(1))
        return 0;
    // the three nasrun avatar animation sets (0x00EC6408 / 0x00EC6424 / 0x00EC6440) hide the attachments
    if (pSource == &g_aAnimationSetNames[ANIMSET_AVATAR_NASRUN1]
        || pSource == &g_aAnimationSetNames[ANIMSET_AVATAR_NASRUN2]
        || pSource == &g_aAnimationSetNames[ANIMSET_AVATAR_NASRUN3])
        *pbShow = 0;
    else
        *pbShow = 1;
    if (nKind == 3 || nKind == 9 || nKind == 38)
        return 0;
    return 1;
}

// 0x9C8900
BYTE CICharactor::ProcessActionFlagKind3(int nSub, int nMode, int nValue, BYTE* pbShow)
{
    if (nSub == 1)
    {
        *pbShow = 0;
        if (nValue == 2 && HasActionFlag(1))
            *pbShow = 1;
    }
    else if (nSub == 2)
    {
        *pbShow = 1;
        if (HasActionFlag(1))
            *pbShow = 0;
    }

    if (nMode == 0x2000)
    {
        if (!g_pCGInterface->m_bCameraFlag3CE && nValue == 2)
            return HasActionFlag(1) ? 1 : 0;
        return 1;
    }
    if (nMode == 0x8000)
        return IsKindOf(&g_CICUserRuntimeClass) == 1 ? 1 : 0;
    return 0;
}

// --- health / labels ------------------------------------------------------------------------------------

// 0x9C7880
DWORD CICharactor::GetClampedHealth()
{
    if (m_dwHealth > m_dwMaxHealth)
        return m_dwMaxHealth;
    return m_dwHealth;
}

// 0x9C78B0
void CICharactor::AddHealth(int nDelta)
{
    if (nDelta > 0)
    {
        m_dwHealth += nDelta;
        return;
    }
    if ((int)m_dwHealth < -nDelta)
        m_dwHealth = 0;
    else
        m_dwHealth += nDelta;
}

// 0x9C77C0
void CICharactor::ShowChatMessage(const LWString* pText, DWORD dwColor)
{
    // A user with an open stall keeps the stall title in the label.
    if (IsDerivedKindOf(&g_CICUserRuntimeClass) && AsUser(this)->m_pStallModel)
        return;
    m_dwLabelColor = dwColor;
    m_labelFont.SetAllColorSlots(dwColor);
    m_labelFont.SetTextWithDefaultFont(pText);
    KillTimer(TIMER_LABEL_FADE);
    AddTimer(TIMER_LABEL_FADE, kChatLabelSeconds);
}

// 0x9C89A0
void CICharactor::SetLabelText(const LWString* pText, DWORD dwColor)
{
    if (!pText->empty())
    {
        m_dwLabelColor = dwColor;
        m_labelFont.SetAllColorSlots(dwColor);
        m_labelFont.SetTextWithDefaultFont(pText);
    }
    else
    {
        m_labelFont.ClearGlyphs();
    }
    KillTimer(TIMER_LABEL_FADE);
}

// 0x9D0A80
void CICharactor::DrawNameLabels()
{
    if (g_World.IsOptionEnabled(kWorldOptionHideLabels))
        return;
    if ((m_dwRenderFlags & RENDER_HIDDEN) || (m_dwUnknown464 & 2))
        return;
    if (!m_dwDisplayFlags && !(m_fDistanceToPlayer < kLabelDistance))
        return;

    // The name is highlighted (mask slot 5) while the character is the selected object.
    DWORD dwSelected = g_pCGInterface->m_dwSelectedObjectId;
    if (dwSelected && dwSelected == m_dwGID)
        m_nameFont.AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
    else if (m_nameFont.HasMaskInSlot(CGFontTexture::SLOT_CURRENT, CGFontTexture::STYLE_BOLD))
        m_nameFont.ClearMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
    m_nameFont.SetUnderline(m_dwDisplayFlags);

    // The labels sit over the model (over the ride's model while riding).
    D3DXVECTOR3 vLabel = m_vWorldPos;
    if (m_bMovementFrozen && GetRideObject())
        vLabel.y = GetRideObject()->m_blend22C.vCurrent + kLabelRideHeight + vLabel.y;
    else
        vLabel.y = m_blend22C.vCurrent + kLabelHeight + vLabel.y;
    D3DXVECTOR3 vScreen;
    g_pCamera->ProjectVertices(false, &vScreen, NULL, &vLabel, 1);   // video slot 33
    m_vLabelPos    = vScreen;
    m_vLabelPos.x += 0.5f;

    if (g_bShowCharacterLabels)
    {
        if (!m_strTitle.empty())
        {
            // Title and name side by side, centred together.
            short nTitleWidth = m_titleFont.m_nTextWidth;
            short nNameWidth  = m_nameFont.m_nTextWidth;
            int nHalfBoth  = (int)((double)(nNameWidth + nTitleWidth + 2) * -0.5);
            int nHalfTitle = (int)((double)nTitleWidth * 0.5);
            D3DXVECTOR3 vPos = m_vLabelPos;
            vPos.x = vPos.x - (float)(-nHalfBoth - nHalfTitle);
            m_titleFont.RenderBackground(&vPos, 255);

            int nStep = (int)((double)m_titleFont.m_nTextWidth * 0.5)
                      - (int)((double)m_nameFont.m_nTextWidth * -0.5) + 2;
            vPos.x = (float)nStep + vPos.x;
            if (ShouldDrawName())
                m_nameFont.RenderBackground(&vPos, 255);
        }
        else if (ShouldDrawName())
        {
            m_nameFont.RenderBackground(&m_vLabelPos, 255);
        }
        OnTransformChanged(TRANSFORM_STATUS, reinterpret_cast<INT_PTR>(&m_vLabelPos));   // slot 15: the bars
    }

    // The chat label above the rest (the inlined emptiness test 0x8B2D20 always answers 0).
    m_vLabelPos.y = m_vLabelPos.y - (float)(m_labelFont.m_nTextHeight / 2 + 10);
    m_labelFont.RenderBackground(&m_vLabelPos, 255);
    m_labelFont.SetAllColorSlots(m_dwLabelColor);
}

// 0x9D0DA0 (slot 38)
void CICharactor::DrawStatusBars()
{
    if (!ShouldDrawStatusBars())
        return;

    CGWnd* pWnd;
    bool   bHalfBar;
    float  fPrimary;
    float  fSecondary = 0.0f;
    if (IsKindOf(&g_CICCosRuntimeClass) || IsKindOf(&g_CICMonsterRuntimeClass))
    {
        // Monsters and COS: one HP bar.
        pWnd = g_pCGInterface->m_pQuickStateHalfWnd;
        if (!pWnd)
            return;
        bHalfBar = true;
        m_vLabelPos.y = m_vLabelPos.y - kStatusBarRaise;
        static_cast<CIFWnd*>(pWnd)->SetGeometryDepthRecursively(m_vLabelPos.z);
        if (IsKindOf(&g_CICCosRuntimeClass))
        {
            CCOSDataMgr* pCosData = g_pLocalPlayer->GetCosDataMgr();
            SCOSInfo* pCos = pCosData->FindCos(m_dwGID);
            // Without the COS record no bar is drawn (the original fills it with an uninitialised
            // value).
            if (!pCos)
                return;
            fPrimary = 0.0f;
            if (pCos)
            {
                CCharacterData* pCosChar = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
                if (!pCosChar)
                    return;
                if (!pCosChar->GetRecord()->dwExt1C8)
                    return;
                double dHealth = (double)pCos->dwField08;
                fPrimary = (float)(dHealth / (double)(int)pCosChar->GetRecord()->dwExt1C8);
            }
        }
        else
        {
            DWORD dwMax = m_dwMaxHealth;
            if (!dwMax)
                return;
            DWORD dwHealth = GetClampedHealth() < dwMax ? GetClampedHealth() : dwMax;
            fPrimary = (float)((double)dwHealth / (double)dwMax);
        }
    }
    else if (IsKindOf(&g_CICUserRuntimeClass))
    {
        // Players: HP and MP bars.
        pWnd = g_pCGInterface->m_pQuickStateWnd;
        if (!pWnd)
            return;
        bHalfBar = false;
        m_vLabelPos.y = m_vLabelPos.y - kStatusBarRaise;
        static_cast<CIFWnd*>(pWnd)->SetGeometryDepthRecursively(m_vLabelPos.z);
        if (g_dwLocalPlayerGID == m_dwGID)
        {
            DWORD dwMaxHealth = m_dwMaxHealth;
            if (!dwMaxHealth)
                return;
            DWORD dwMaxMana = m_dwMaxMana;
            if (!dwMaxMana)
                return;
            DWORD dwHealth = GetClampedHealth() < dwMaxHealth ? GetClampedHealth() : dwMaxHealth;
            fPrimary = (float)((double)dwHealth / (double)dwMaxHealth);
            DWORD dwMana = m_dwMana < dwMaxMana ? m_dwMana : dwMaxMana;
            fSecondary = (float)((double)dwMana / (double)dwMaxMana);
        }
        else
        {
            if (!g_charDependentData.HasPartyMemberNamed(m_strName))
                return;
            SPartyMember* pMember = g_charDependentData.FindPartyPlayerByName(m_strName);
            if (!pMember)
                return;
            int nMaxHealth = pMember->nMaxHealth;
            if (!nMaxHealth)
                return;
            int nMaxMana = pMember->nMaxMana;
            if (!nMaxMana)
                return;
            int nHealth = pMember->nHealth < nMaxHealth ? pMember->nHealth : nMaxHealth;
            fPrimary = (float)((double)nHealth / (double)nMaxHealth);
            int nMana = pMember->nMana < nMaxMana ? pMember->nMana : nMaxMana;
            fSecondary = (float)((double)nMana / (double)nMaxMana);
        }
    }
    else
    {
        return;
    }

    int nWidth = pWnd->m_nExtentX;   // inlined CGWnd::GetSize 0xB8F480
    if (bHalfBar)
    {
        static_cast<CIFQuickStateHalfWnd*>(pWnd)->SetFill(fPrimary);
    }
    else
    {
        static_cast<CIFQuickStateWnd*>(pWnd)->SetPrimaryFill(fPrimary);
        static_cast<CIFQuickStateWnd*>(pWnd)->SetSecondaryFill(fSecondary);
    }

    // Draw without fog, alpha-blended, centred over the label position.
    DWORD dwFog = 0;
    g_RStateMgr.GetRenderState(kRenderStateFog, &dwFog);
    if (dwFog)
        g_RStateMgr.SetRenderState(kRenderStateFog, 0);
    g_RStateMgr.SetRenderState(kRenderStateBlend, 1);
    int nY = (int)m_vLabelPos.y;
    int nX = (int)m_vLabelPos.x - nWidth / 2;
    pWnd->RedrawAtReferenceOffset(nX, nY);
    g_RStateMgr.SetRenderState(kRenderStateBlend, 0);
    if (dwFog)
        g_RStateMgr.SetRenderState(kRenderStateFog, 1);
}

// 0x9CEF40
BOOL CICharactor::ShouldDrawName()
{
    if (m_dwDisplayFlags)
        return TRUE;
    if (!(m_fDistanceToPlayer < kLabelDistance))
        return FALSE;

    if (IsKindOf(&g_CICMonsterRuntimeClass) || IsKindOf(&g_CICCosRuntimeClass))
    {
        if (g_Game.m_gameOptions.bShowMonsterNames && !GetRiderObject())
            return TRUE;
    }
    else if (IsKindOf(&g_CICNPCRuntimeClass))
    {
        return g_Game.m_gameOptions.bShowNpcNames != 0;
    }
    else if (IsKindOf(&g_CICUserRuntimeClass))
    {
        if (this == g_pLocalPlayer)
            return g_Game.m_gameOptions.bShowOwnName != 0;
        if (g_Game.m_gameOptions.bShowPlayerNames)
            return TRUE;
        const SGuildRecord* pGuild = AsUser(this)->m_pGuild;
        return g_Game.m_gameOptions.bShowGuildNames && g_pLocalPlayer &&
               pGuild && pGuild->dwGuildId && pGuild == g_pLocalPlayer->m_pGuild;
    }
    return FALSE;
}

// 0x9CF050
BOOL CICharactor::ShouldDrawStatusBars()
{
    if (g_pCGInterface->m_bHideStatusBars)
        return FALSE;
    if (g_Game.m_gameOptions.bShowOwnBars && g_dwLocalPlayerGID == m_dwGID)
        return TRUE;

    if (g_Game.m_gameOptions.bShowCosBars && IsKindOf(&g_CICCosRuntimeClass))
    {
        if (!g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwGID))
            return FALSE;
        // A ride COS shows no bar while its owner rides it.
        if (STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_1() || STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_2())
        {
            CIGIDObject* pOwner = CIGIDObject::GetGidObject(static_cast<CICCos*>(this)->m_dwOwnerGID);
            if (!pOwner || static_cast<CICharactor*>(pOwner)->GetRideObject())
                return FALSE;
        }
        if (!STypeID(m_pCharRecord->wTypeBits).IsTypeId_1_2_3_4())
            return TRUE;
    }

    if (g_Game.m_gameOptions.bShowPartyBars && IsKindOf(&g_CICUserRuntimeClass))
    {
        if (g_dwLocalPlayerGID == m_dwGID)
            return FALSE;
        if (g_charDependentData.HasPartyMemberNamed(m_strName))
            return TRUE;
    }

    DWORD dwSelected = g_pCGInterface->m_dwSelectedObjectId;
    return g_Game.m_gameOptions.bShowTargetBars && IsKindOf(&g_CICMonsterRuntimeClass) && dwSelected
        && dwSelected == m_dwGID;
}

// 0x9C7930
void CICharactor::UpdateGuildNameColor()
{
    if (!IsKindOf(&g_CICUserRuntimeClass) && !IsKindOf(&g_CICGuardRuntimeClass)
        && !BSAssertDialog(3626, s_szCharactorFile,
                           "IsKindOf(GFX_RUNTIME_CLASS(CICUser)) || IsKindOf(GFX_RUNTIME_CLASS(CICGuard))"))
        __debugbreak();

    DWORD dwGuildId;
    if (IsKindOf(&g_CICUserRuntimeClass))
    {
        SGuildRecord* pGuild = AsUser(this)->m_pGuild;
        if (!pGuild)
        {
            SetNameColor(kColorWhite);
            return;
        }
        dwGuildId = pGuild->dwGuildId;
    }
    else if (IsKindOf(&g_CICGuardRuntimeClass))
    {
        dwGuildId = static_cast<CICGuard*>(this)->GetGuildId();
    }
    else
    {
        SetNameColor(kColorWhite);
        return;
    }
    if (!dwGuildId || !g_pLocalPlayer->GetGuildId())
    {
        SetNameColor(kColorWhite);
        return;
    }

    int nRelation = g_charDependentData.GetGuildRelationshipCode(dwGuildId);
    DWORD dwLocalGuildId = g_pLocalPlayer->GetGuildId();
    DWORD dwColor = kColorWhite;
    if (g_charDependentData.IsSiegeGuild(dwLocalGuildId))
    {
        if (nRelation == 204)
            dwColor = kColorEnemy;
    }
    else if (nRelation == 202)
    {
        dwColor = kColorEnemy;
    }
    else if (nRelation == 204)
    {
        dwColor = kColorAlly;
    }
    SetNameColor(dwColor);
}

// 0x9CFD50
void CICharactor::UpdateNameColor()
{
    BYTE bExempt = 0;   // no PK colour (same faction / guild war / matching equipment)

    if (IsKindOf(&g_CICUserRuntimeClass))
    {
        BYTE bSpecial = 0;
        if (m_strName.size() >= 4 && wcsncmp(m_strName.c_str(), L"[GM]", 4) == 0)
        {
            SetNameColor(kColorGm);
            return;
        }
        if (g_pCGInterface->m_pBattleArena
            && !g_charDependentData.HasPartyMemberNamed(m_strName)
            && !IsExactKindOf(&g_CICPlayerRuntimeClass) && CanAttack(0))
        {
            SetNameColor(kColorEnemy);
            return;
        }
        BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
        if (g_GlobalDataManager.IsFortressWarActive(byFortress) && AsUser(this)->m_pGuild)
        {
            if (g_charDependentData.HasPartyMemberNamed(m_strName))
                SetNameColor(kColorParty);
            else
                UpdateGuildNameColor();
            return;
        }

        // The equipment window's slot 8 item decides the job war sides.
        CIFMainPopup*   pPopup = g_pCGInterface->GetMainPopup();   // inlined 0x798D00
        CIFEquipment*   pEquip = pPopup->GetEquipment();
        CSOItem*        pSlot  = pEquip->GetEquipSlotObject(8);
        int  bAttackable   = 0;
        BYTE byFaction     = AsUser(this)->m_byPvpCape;
        BYTE byLocalFaction = g_pLocalPlayer->m_byPvpCape;
        if (byFaction != 0xFF && byFaction && byLocalFaction != 0xFF && byLocalFaction)
        {
            if ((byFaction != byLocalFaction || byLocalFaction == 5)
                && !g_charDependentData.HasPartyMemberNamed(m_strName))
                bAttackable = 1;
            if (IsExactKindOf(&g_CICUserRuntimeClass) && byFaction == byLocalFaction)
                bSpecial = 1;
        }
        if (pSlot && pSlot->GetRefItemId() && GetObjectKind() != KIND_DEFAULT)
        {
            const SItemRecord* pItem = pSlot->GetRefObjData();
            STypeID suitType(pItem->wTypeBits);
            if (suitType.IsJobSuit())
            {
                BYTE byKind = GetObjectKind();
                if (((byKind == 1 || byKind == 3) && suitType.IsThiefSuit())
                    || (byKind == 2 && (suitType.IsTraderSuit() || suitType.IsHunterSuit())))
                    bAttackable = 1;
                if (IsExactKindOf(&g_CICUserRuntimeClass))
                {
                    if (((byKind == 1 || byKind == 3) && (suitType.IsTraderSuit() || suitType.IsHunterSuit()))
                        || (byKind == 2 && suitType.IsThiefSuit()))
                        bSpecial = 1;
                }
            }
        }

        bool bTestAttack = bAttackable != 0;
        if (!IsExactKindOf(&g_CICPlayerRuntimeClass) && IsKindOf(&g_CICUserRuntimeClass))
        {
            if (bSpecial || !g_charDependentData.IsHostileGuildName(AsUser(this)->m_strGuildName))
            {
                // A member of a guild the local guild is at war with.
                SGuildRecord* pGuild = AsUser(this)->m_pGuild;
                if (pGuild)
                {
                    LWString strLocalGuild = g_charDependentData.m_guild.strName;
                    if (!strLocalGuild.empty() && strLocalGuild == pGuild->strName
                        && g_guildWarMap.find(pGuild->dwGuildId) != g_guildWarMap.end())
                        bSpecial = 1;
                }
                if (!g_charDependentData.HasPartyMemberNamed(m_strName))
                    SetNameColor(kColorWhite);
            }
            else if (!g_charDependentData.HasPartyMemberNamed(m_strName))
            {
                bTestAttack = true;
            }
        }
        if (bTestAttack && !IsExactKindOf(&g_CICPlayerRuntimeClass) && CanAttack(0))
        {
            SetNameColor(kColorEnemy);
            return;
        }
        bExempt = bSpecial;
    }

    if (IsKindOf(&g_CICGuardRuntimeClass))
    {
        BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
        if (g_GlobalDataManager.IsFortressWarActive(byFortress)
            && static_cast<CICGuard*>(this)->GetGuildId())
        {
            UpdateGuildNameColor();
            return;
        }
    }
    if (IsKindOf(&g_CICCosRuntimeClass))
    {
        SetNameColor(kColorCos);
        return;
    }

    if (m_byPkState == 1)
    {
        if (!bExempt)
            SetNameColor(kColorMurderer);
        return;
    }
    if (m_byPkState == 2)
    {
        if (!bExempt)
            SetNameColor(kColorEnemy);
        return;
    }
    if (m_byPkState == 0)
        SetNameColor(kColorWhite);

    if (IsKindOf(&g_CICUserRuntimeClass))
    {
        if (g_charDependentData.HasPartyMemberNamed(m_strName))
            SetNameColor(kColorParty);
        else
            SetNameColor(kColorWhite);
        if (!bExempt && !IsExactKindOf(&g_CICPlayerRuntimeClass) && GetObjectKind() != KIND_DEFAULT)
        {
            SGuildRecord* pGuild = AsUser(this)->m_pGuild;
            if (pGuild && g_charDependentData.IsHostileGuildName(pGuild->strName))
                SetNameColor(kColorHostileGuild);
        }
    }
}

// 0x9D02A0
void CICharactor::SetPkState(BYTE byState)
{
    m_byPkState = byState;
    UpdateNameColor();
}

// 0x9CA930
void CICharactor::SetHwanMode(BYTE byMode)
{
    m_bHwanMode = byMode;
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(GetRefObjId());
    BYTE byCountry = pRecord->byCountryCopy;
    LWString strTitle = g_GlobalDataManager.GetHwanTitle(byMode, byCountry);
    SetTitle(&strTitle, 1);   // slot 30
}

// --- spawn record --------------------------------------------------------------------------------------

// 0x9C7AB0
void CICharactor::SetSpawnRegionId(const WORD* pRegionId)
{
    m_wSpawnRegionId = *pRegionId;
}

// 0x9C7AD0
void CICharactor::SetSpawnPosition(const D3DXVECTOR3* pPos)
{
    m_vSpawnPos = *pPos;
}

// 0x9E4770
BYTE CICharactor::EquipGearByLevel(BYTE byRace, int nGender, int nLevel, int nArmorClass, int nWeaponKind,
                                   int bRare)
{
    return EquipGearByLevelImpl(this, byRace, nGender, nLevel, nArmorClass, nWeaponKind, bRare);
}

// --- model / transform ---------------------------------------------------------------------------------

// 0x9CA600
void CICharactor::ChangeModel(LString* pPath)
{
    BYTE  byKind = m_byObjectKind;
    float fYaw   = m_fYaw;
    ClearStatesByMask(0xFFFF);
    LoadModelWithFallback(pPath, 1);

    float fScale = 1.0f;
    if (m_pRefObj->dwScale != 100)
        fScale = (float)((double)(int)m_pRefObj->dwScale / 100.0);
    SetScale(fScale);
    UpdateModelHeight();      // slot 28
    UpdateWorldPosition(1);
    SetAngle(fYaw);
    ApplyMovementState();
    RefreshModel();           // slot 16
    ApplyMovementState();
    m_byObjectKind = byKind;
    UpdateModelHeight();
    m_blend22C.SetTarget(m_fModelHeight);
}

// 0x9D1AC0
void CICharactor::ReloadModelFromRecord()
{
    m_pCharRecord->strModelFile.assign(m_pCharRecord->m_vecAssocFileObj.at(m_dwModelVariant)->c_str());
    ChangeModel(&m_pCharRecord->strModelFile);
}

// 0x9CD090
void CICharactor::SetTransformObject(DWORD dwRefObjId, const LList<DWORD>::Type* pEquipItems)
{
    BYTE byKind = m_byObjectKind;
    BYTE bUser  = IsKindOf(&g_CICUserRuntimeClass);
    if (dwRefObjId)
    {
        if (!m_dwOverrideRefObjId)
        {
            DWORD dwOwnRefObjId = m_dwRefObjId;
            if (bUser)
                static_cast<CCObjCharacter*>(m_pAnimation)->SwapAppearanceEquipment(1);
            SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwRefObjId);
            DWORD dwResKey = 0;
            switch (pRecord->byExt260)
            {
            case 1:  dwResKey = 1; break;
            case 3:  dwResKey = 3; break;
            default: dwResKey = 0; break;
            }
            m_pAnimation->m_dwResKey = dwResKey;
            ChangeReferenceObject(dwRefObjId);   // slot 32
            m_pCharRecord = pRecord;

            // A transformed player keeps showing its (non-bionic, TID 3/1) equipment items.
            if (bUser && pEquipItems)
            {
                for (LList<DWORD>::Type::const_iterator it = pEquipItems->begin(); it != pEquipItems->end(); ++it)
                {
                    DWORD dwItemId = *it;
                    WORD wTypeBits = g_GlobalDataManager.GetItemData(dwItemId)->wTypeBits;
                    if (!(wTypeBits & 2) && (wTypeBits & 0x1C) == 0x0C && (wTypeBits & 0x60) == 0x20)
                    {
                        int nSlot = GetEquipSlotFromTypeId(wTypeBits);
                        if (nSlot >= 0)
                            static_cast<CCObjCharacter*>(m_pAnimation)->SetEquipVisual(nSlot, dwItemId, 0, 0);   // inlined 0x9DAF70
                    }
                }
            }
            m_dwOverrideRefObjId = dwOwnRefObjId;
            RefreshModel();   // slot 16
        }
    }
    else if (m_dwOverrideRefObjId)
    {
        ChangeReferenceObject(m_dwOverrideRefObjId);
        m_pCharRecord = g_GlobalDataManager.GetCharacterData(m_dwOverrideRefObjId);
        m_dwOverrideRefObjId = 0;
        if (bUser)
        {
            static_cast<CCObjCharacter*>(m_pAnimation)->SwapAppearanceEquipment(0);
            RefreshModel();
        }
    }

    ApplyMovementState();
    if (m_bMovementFrozen == 1)
    {
        SetRideState(1);
        m_dwRideEntityId = 0;
    }
    m_byObjectKind = byKind;
    m_pLodData = g_GlobalEffectManager.FindCharLodData(m_dwRefObjId, m_pCharRecord);
    UpdateModelHeight();
    m_blend22C.SetTarget(m_fModelHeight);
}

// 0x9C9400
void CICharactor::UpdateOrientation()
{
    if (!m_bNormalPending)
        return;
    BOOL bNormalMoved = m_normalBlend.Step(g_fElapsedTime);
    BOOL bScaleMoved  = m_scaleBlend.Step(g_fElapsedTime);
    if (!bNormalMoved && !bScaleMoved)
        return;

    // Right = normal x heading, forward = right x normal (the heights scaled by the scale blend),
    // up = forward x right; the three rows of the model rotation.
    Vector3 vNormal  = ToVector3(m_normalBlend.vCurrent);
    float   fSin     = (float)sin(m_fYaw);
    float   fCos     = (float)cos(m_fYaw);
    Vector3 vHeading = { -fSin, 0.0f, fCos };
    Vector3 vRight;
    Vector3::Cross(&vRight, &vNormal, &vHeading);
    Vector3 vForward;
    Vector3::Cross(&vForward, &vRight, &vNormal);
    vForward.y = m_scaleBlend.vCurrent.x * vForward.y;
    vRight.y   = vRight.y * m_scaleBlend.vCurrent.y;
    vForward.Normalize();
    vRight.Normalize();
    Vector3 vUp;
    Vector3::Cross(&vUp, &vForward, &vRight);
    vUp.Normalize();

    ICompoundObj* pModel = GetCompoundObj();
    if (pModel)
    {
        Matrix44* pTransform = static_cast<Matrix44*>(pModel->GetTransform());
        pTransform->_11 = vRight.x;
        pTransform->_12 = vRight.y;
        pTransform->_13 = vRight.z;
        pTransform->_21 = vUp.x;
        pTransform->_22 = vUp.y;
        pTransform->_23 = vUp.z;
        pTransform->_31 = vForward.x;
        pTransform->_32 = vForward.y;
        pTransform->_33 = vForward.z;
    }
}

// 0x9C9AC0
void CICharactor::StartColorEffect(const D3DXVECTOR3* pPos, const SSkillLight* pParam)
{
    if (!pParam)
        return;
    m_bPointLightActive = 1;
    memset(&m_pointLight, 0, sizeof(m_pointLight));
    m_pointLight.Type = D3DLIGHT_POINT;

    // Each colour channel fades from its value to black over the duration.
    DWORD dwColor   = pParam->dwColor;
    float fDuration = pParam->fDuration;
    m_aLightFade[0].Reset((float)((double)((dwColor >> 16) & 0xFF) / 255.0), fDuration);
    m_aLightFade[1].Reset((float)((double)((dwColor >> 8) & 0xFF) / 255.0), fDuration);
    m_aLightFade[2].Reset((float)((double)(dwColor & 0xFF) / 255.0), fDuration);
    m_aLightFade[0].SetTarget(0.0f);
    m_aLightFade[1].SetTarget(0.0f);
    m_aLightFade[2].SetTarget(0.0f);

    m_pointLight.Diffuse.r  = m_aLightFade[0].vCurrent;
    m_pointLight.Diffuse.g  = m_aLightFade[1].vCurrent;
    m_pointLight.Diffuse.b  = m_aLightFade[2].vCurrent;
    m_pointLight.Diffuse.a  = 0.0f;
    m_pointLight.Specular.b = 1.0f;
    m_pointLight.Specular.g = 1.0f;
    m_pointLight.Specular.r = 1.0f;
    m_pointLight.Range      = pParam->fRange;
    m_pointLight.Position   = *pPos;
    m_pointLight.Attenuation1 = pParam->fAttenuation1;
}

// 0x9CF880
BYTE CICharactor::SetVisibilityMode(BYTE byMode, int nParam2, BYTE byParam3)
{
    if (byMode != kVisibilityInvisible && byMode == m_byVisibilityMode)
        return 1;

    // Leave the current mode.
    if (m_byVisibilityMode == kVisibilityInvisible)
    {
        AsUser(this)->SetHwanEffect(0, nParam2, byParam3);
    }
    else if (m_byVisibilityMode == kVisibilityTranslucent)
    {
        GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthOpaque);
        CICharactor* pRide = GetRideObject();
        if (pRide)
            pRide->GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthOpaque);
    }

    // Enter the new one.
    if (byMode == kVisibilityInvisible)
    {
        AsUser(this)->SetHwanEffect(1, nParam2, byParam3);
    }
    else if (byMode == kVisibilityTranslucent)
    {
        GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthTranslucent);
        CICharactor* pRide = GetRideObject();
        if (pRide)
            pRide->GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthTranslucent);
    }
    m_byUnknown2C3     = byParam3;
    m_byVisibilityMode = byMode;
    return 1;
}

// 0x9CE950
void CICharactor::UpdateStealthVisibility()
{
    // 0 visible, 1 translucent (detected), 2 hidden.
    int nState = 0;
    DWORD adwStealth[32];
    if (GetStealthLevels(adwStealth))
    {
        DWORD adwLocalLevels[32];
        DWORD adwLocalRanges[32];
        DWORD adwOwnLevels[32];
        DWORD adwOwnRanges[32];
        BOOL bLocal = g_pLocalPlayer->GetDetectionLevels(adwLocalLevels, adwLocalRanges);
        BOOL bOwn   = CollectAttachedEffectLevels(adwOwnLevels, adwOwnRanges);
        // Every stealth kind decides anew; the last one present wins (exact).
        for (int i = 0; i < 32; ++i)
        {
            DWORD dwStealth = adwStealth[i];
            if (!dwStealth)
                continue;
            nState = 2;
            if (bLocal && adwLocalLevels[i] >= dwStealth
                && (!adwLocalRanges[i] || m_fDistanceToPlayer <= (double)adwLocalRanges[i]))
                nState = 1;
            if (bOwn && adwOwnLevels[i] >= dwStealth
                && (!adwOwnRanges[i] || m_fDistanceToPlayer <= (double)adwOwnRanges[i]))
                nState = 1;
        }
        // Party members always see each other.
        if (nState == 2 && g_charDependentData.HasPartyMemberNamed(m_strName))
            nState = 1;
    }

    if (nState == 0)
    {
        GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthOpaque);
        m_bHidden = 0;
    }
    else if (nState == 1)
    {
        GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthTranslucent);
        m_bHidden = 0;
    }
    else
    {
        GetCompoundObj()->SetPackedOpacity((unsigned char)kStealthHidden);
        m_bHidden = 1;
    }
}

// --- ride ----------------------------------------------------------------------------------------------

// 0x9D05D0
void CICharactor::UpdateRiderTransform()
{
    CICharactor* pRide = GetRideObject();
    if (!pRide || pRide->m_byRideMode)
        return;
    ICompoundObj* pRideModel = pRide->GetCompoundObj();
    const D3DXMATRIX* pBone = static_cast<const D3DXMATRIX*>(pRideModel->FindNodeTransform(g_strRideBoneName));
    if (!pBone && !BSAssertDialog(4388, s_szCharactorFile, "pBoneTM"))
        __debugbreak();
    const D3DXMATRIX* pRideTransform = static_cast<const D3DXMATRIX*>(pRideModel->GetTransform());
    D3DXMATRIX mSeat;
    D3DXMatrixMultiply(&mSeat, pBone, pRideTransform);   // 0x55EBD0
    GetCompoundObj()->SetTransform(&mSeat);
}

// 0x9D0660
void CICharactor::UpdateRideTransform()
{
    CICharactor* pRider = GetRiderObject();
    if (pRider && m_byRideMode == 2)
        GetCompoundObj()->SetTransform(pRider->GetCompoundObj()->GetTransform());
}

// 0x9CF600
void CICharactor::DetachRide()
{
    // The local character takes the movement control back from its ride.
    if (this == g_pLocalPlayer)
    {
        m_movement.SetActive(1);
        if (GetRideObject())
            GetRideObject()->m_movement.SetActive(0);
    }
    if (GetRideObject())
    {
        GetRideObject()->SetRiderGid(NULL);
        SetRideGid(NULL);
        D3DXMATRIX* pTransform = static_cast<D3DXMATRIX*>(GetCompoundObj()->GetTransform());
        Matrix44_RotationY(reinterpret_cast<Matrix44*>(pTransform), m_fYaw);   // 0x43CDA0
        pTransform->_41 = m_vWorldPos.x;
        pTransform->_42 = m_vWorldPos.y;
        pTransform->_43 = m_vWorldPos.z;
        ResetAnimation();                         // slot 50
        PlayAnimation(0, 0, 0, 0, 1.0f, 1.0f);    // slot 47
        UpdateWorldPosition(1);
    }
    RefreshModel();                               // slot 16
}

// 0x9CEC60
CICharactor* CICharactor::GetDisplayCharacter()
{
    CICharactor* pRide = GetRideObject();
    if (!pRide || !m_pLodData->pRideModelFile)
        return this;
    return pRide;
}

// 0x9CF6F0
D3DXVECTOR3* CICharactor::ComputeEffectOrigin(const D3DXVECTOR3* pTarget, D3DXVECTOR3* pOut)
{
    // The model's effect offset: x, height, distance towards the target; relative to a bone when
    // the record names one, carried by the ride's seat while riding.
    Vector3 vOffset = { m_pLodData->vEffectOffset.x, m_pLodData->vEffectOffset.y,
                        m_pLodData->vEffectOffset.z };
    LString* pBoneName = m_pLodData->pEffectBoneName;
    if (pBoneName)
    {
        const Matrix44* pBone = static_cast<const Matrix44*>(GetCompoundObj()->FindNodeTransform(*pBoneName));
        if (pBone)
        {
            vOffset.x = pBone->_41 + vOffset.x;
            vOffset.y = pBone->_42 + vOffset.y;
            vOffset.z = pBone->_43 + vOffset.z;
        }
        CICharactor* pRide = GetRideObject();
        if (pRide && !pRide->m_byRideMode)
        {
            const Matrix44* pSeat = static_cast<const Matrix44*>(pRide->GetCompoundObj()->FindNodeTransform(g_strRideBoneName));
            if (pSeat)
            {
                Vector3 vSeated;
                Vector3::TransformCoord(&vSeated, &vOffset, pSeat);   // 0x410C30
                vOffset = vSeated;
            }
        }
    }

    Vector3 vDir = { pTarget->x - m_vWorldPos.x, pTarget->y - m_vWorldPos.y, pTarget->z - m_vWorldPos.z };
    vDir.Normalize();
    float fDistance = -vOffset.z;
    pOut->x = m_vWorldPos.x + vDir.x * fDistance;
    pOut->y = m_vWorldPos.y + fDistance * vDir.y + vOffset.y;
    pOut->z = m_vWorldPos.z + fDistance * vDir.z;
    return pOut;
}

// --- attached decorations / effects ----------------------------------------------------------------------

// 0x9CD050
void CICharactor::AddAttachedEntity(CIEntity* pDeco)
{
    m_decoList.push_back(pDeco);
}

// 0x9CCF50
void CICharactor::ClearEffects()
{
    ClearState(STATE_ATTACHED_FX);
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        CIEntity* pDeco = *it;
        if (pDeco)
        {
            pDeco->~CIEntity();   // the deleting destructor (slot 2, flags 1)
            MemCacheFree(pDeco);
        }
    }
    m_decoList.clear();

    // Updates still waiting for their hits go back to the pool with their last holder's Release.
    for (LList<SHealthUpdate*>::Type::iterator it = m_healthUpdates.begin(); it != m_healthUpdates.end(); ++it)
    {
        if (!(*it)->nPendingHits)
            (*it)->ReturnToPool(this);
    }
    m_healthUpdates.clear();
}

// 0x9CEC80
void CICharactor::ClearAttachedEntities()
{
    for (LSet<CIEntity*>::Type::iterator it = m_attachedEntities.begin(); it != m_attachedEntities.end(); ++it)
    {
        CIEntity* pEntity = *it;
        // IEntity.h:114: only an entity without a manager id may be destroyed this way.
        if (pEntity->m_dwEntityId)
        {
            if (!BSAssertDialog(114, s_szEntityHeader, s_szWrongDestroy))
                __debugbreak();
        }
        else
        {
            g_pEntityManager->DeferEntityRemoval(pEntity);
        }
    }
    m_attachedEntities.clear();
}

// 0x9CD2B0
void CICharactor::RemoveAttachedEntitiesWithId(int nEffectId)
{
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        CIEntity* pDeco = *it;
        if (IsDecoSkill(pDeco) && nEffectId == static_cast<CIDecoSkill*>(pDeco)->m_nSkillId)
            static_cast<CIDecoSkill*>(pDeco)->FinishSkillAction();
    }
}

// 0x9CDC20
CIEntity* CICharactor::FindEffectById(int nEffectId)
{
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        CIEntity* pDeco = *it;
        if (IsDecoSkill(pDeco) && static_cast<CIDecoSkill*>(pDeco)->m_nSkillId == nEffectId)
            return pDeco;
    }
    return NULL;
}

// 0x9CE0D0
int CICharactor::GetActiveEffectId()
{
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        CIEntity* pDeco = *it;
        if (IsDecoSkill(pDeco) && static_cast<CIDecoSkill*>(pDeco)->m_bCastState)
            return static_cast<CIDecoSkill*>(pDeco)->m_nSkillId;
    }
    return 0;
}

// 0x9CD3F0
const SSkillEffectDef* CICharactor::FindHighestDetectionEffect(int* pnEffectId)
{
    *pnEffectId = 0;
    const SSkillEffectDef* pBest = NULL;
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        if (!IsDecoSkill(*it))
            continue;
        CIDecoSkill* pDeco = static_cast<CIDecoSkill*>(*it);
        const SSkillEffectDef* pRow = pDeco->m_pEffectDef;
        if (pDeco->m_nSkillId && pRow && pRow->afterimage.pFile && (!pBest || pBest->byLevel <= pRow->byLevel))
        {
            pBest = pRow;
            *pnEffectId = pDeco->m_nSkillId;
        }
    }
    return pBest;
}

// 0x9CD480
const LString* CICharactor::GetHighestEffectName(int* pnEffectId)
{
    *pnEffectId = 0;
    const SSkillEffectDef* pBest = NULL;
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        if (!IsDecoSkill(*it))
            continue;
        CIDecoSkill* pDeco = static_cast<CIDecoSkill*>(*it);
        const SSkillEffectDef* pRow = pDeco->m_pEffectDef;
        if (pDeco->m_nSkillId && pRow && pRow->pName80 && (!pBest || pBest->byLevel < pRow->byLevel))
        {
            pBest = pRow;
            *pnEffectId = pDeco->m_nSkillId;
        }
    }
    return pBest ? pBest->pName80 : NULL;
}

// 0x9CD530
const SSkillAfterimage* CICharactor::GetHighestAfterimage()
{
    const SSkillEffectDef* pBest = NULL;
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        if (!IsDecoSkill(*it))
            continue;
        CIDecoSkill* pDeco = static_cast<CIDecoSkill*>(*it);
        const SSkillEffectDef* pRow = pDeco->m_pEffectDef;
        if (pDeco->m_nSkillId && pRow && pRow->afterimage.pTextureName && (!pBest || pBest->byLevel <= pRow->byLevel))
            pBest = pRow;
    }
    return pBest ? &pBest->afterimage : NULL;
}

// 0x9CF960
void CICharactor::SetAttachedEffect(int nEffectId)
{
    ClearAttachedEffect();
    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    pDeco->StartSkillActionById(0, this, nEffectId, 1, 0, 0);
    AddAttachedEntity(pDeco);
    m_dwAttachedEffectId = nEffectId;
}

// 0x9CD5C0
void CICharactor::ClearAttachedEffect()
{
    if (m_dwAttachedEffectId)
    {
        RemoveAttachedEntitiesWithId(m_dwAttachedEffectId);
        m_dwAttachedEffectId = 0;
    }
}

// 0x9CF270
void CICharactor::CreatePendingSkillEffects()
{
    for (int i = 0; i < g_nPendingBuffCount; ++i)
    {
        DWORD dwSkillId = g_adwPendingBuffSkill[i];
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
        if (pSkill->GetRecord()->byBasicActivity)
        {
            CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
            pDeco->StartSkillActionById(g_adwPendingBuffToken[i], this, dwSkillId, 1, 0, g_abPendingBuffFlag[i]);
            AddAttachedEntity(pDeco);
        }
    }
    g_nPendingBuffCount = 0;
}

// 0x9CF2F0
void CICharactor::UpdateStateEffect(int bShow)
{
    if (0.0f == m_fScale)
        return;
    if (bShow)
    {
        // No null check of the quest record (exact; ApplySpawnPosition tests it first).
        SQuestStateRecord* pQuest = g_pLocalPlayer->GetQuestManager()->FindActiveQuest(m_dwGID);
        if (m_byQuestMarkState == pQuest->byState)
            return;
        if (m_byQuestMarkState != kQuestMarkNone)
            RemoveAttachedEntitiesWithId(GetStateEffectId(m_byQuestMarkState));
        m_byQuestMarkState = pQuest->byState;
        CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
        pDeco->StartSkillActionById(0, this, GetStateEffectId(pQuest->byState), 1, 0, 0);
        if (!pDeco->m_listEffects.empty())
            AddAttachedEntity(pDeco);
        else
            CIDecoSkill::DestroyObject(pDeco);
    }
    else if (m_byQuestMarkState != kQuestMarkNone)
    {
        RemoveAttachedEntitiesWithId(GetStateEffectId(m_byQuestMarkState));
        m_byQuestMarkState = kQuestMarkNone;
    }
}

// 0x9CB7C0
void CICharactor::SpawnPendingHitEffects()
{
    if (g_pEntityManager->IsLocked() || !g_pLocalPlayer)
        return;
    if (!m_abyPendingHit[0] && !m_abyPendingHit[1] && !m_abyPendingHit[2] && !m_byUnknown75C)
        return;

    if (GetCurrentDisplayConfig()->current.byEffectDetail > 1)
    {
        // The particles fly from the Bip01 bone (the position when the model has none).
        LString strBone("Bip01");
        ICompoundObj* pModel = GetCompoundObj();
        const Matrix44* pBone = static_cast<const Matrix44*>(pModel->FindNodeTransform(strBone));
        Vector3 vFrom;
        if (pBone)
        {
            Vector3 vBone = { pBone->_41, pBone->_42, pBone->_43 };
            Vector3::TransformCoord(&vFrom, &vBone, static_cast<const Matrix44*>(pModel->GetTransform()));   // 0x410C30
        }
        else
        {
            vFrom = ToVector3(m_vWorldPos);
        }
        g_pLocalPlayer->CreateAbsorptionParticles(&vFrom, m_abyPendingHit[0], m_abyPendingHit[1],
                                                  m_abyPendingHit[2], m_byUnknown75C, m_dwUnknown760);
    }
    else if (m_abyPendingHit[2])
    {
        g_pLocalPlayer->ConsumeHwanOrbs(m_abyPendingHit[2]);
    }
    m_abyPendingHit[0] = 0;
    m_abyPendingHit[1] = 0;
    m_abyPendingHit[2] = 0;
    m_byUnknown75C     = 0;
}

// 0x9C8A00
void CICharactor::RequestModelRefresh(DWORD dwSkillId, BYTE bPlain)
{
    m_dwRefreshSkillId = dwSkillId;
    m_bRefreshPlain    = bPlain;
    m_bRefreshPending  = 1;
    if (bPlain)
    {
        m_dwRefreshRequested = 0;   // inlined setter 0x9C7B70
        return;
    }
    m_dwRefreshRequested = 1;
    m_pRefreshSkill = CIDecoSkill::CreateObject();
}

// 0x9D1A50
void CICharactor::QueueHealthUpdate(SHealthUpdate* pUpdate)
{
    if (m_healthUpdates.empty())
    {
        // Nothing waiting: an update without pending hits applies at once.
        if (!pUpdate->nPendingHits)
        {
            pUpdate->ReturnToPool(this);
            return;
        }
        m_dwHealthUpdateTime = g_dwFrameTime;
    }
    m_healthUpdates.push_back(pUpdate);
    ProcessHealthUpdates(NULL);
}

// 0x9CF3E0
void CICharactor::ProcessHealthUpdates(SHealthUpdate* pUpdate)
{
    // An update that is not queued (any more) applies at once.
    if (pUpdate)
    {
        LList<SHealthUpdate*>::Type::iterator it = m_healthUpdates.begin();
        while (it != m_healthUpdates.end() && *it != pUpdate)
            ++it;
        if (it == m_healthUpdates.end())
            pUpdate->ReturnToPool(this);
    }

    // Apply the front updates whose hits have been shown; a front update that still waits blocks
    // the queue, and after 5 s without progress it is dropped.
    while (!m_healthUpdates.empty())
    {
        SHealthUpdate* pFront = m_healthUpdates.front();
        if (pFront->nPendingHits > 0)
        {
            if (g_dwFrameTime - m_dwHealthUpdateTime > kHealthQueueTimeout)
            {
                m_dwHealthUpdateTime = g_dwFrameTime;
                // The dropped update goes back to its pool with its last holder's Release.
                m_healthUpdates.pop_front();
                BSDebugOutput(s_szHealthDropped, pFront->nPendingHits, (int)m_healthUpdates.size());
            }
            return;
        }
        m_dwHealthUpdateTime = g_dwFrameTime;
        pFront->ReturnToPool(this);
        m_healthUpdates.pop_front();
    }
}

// --- stealth levels ------------------------------------------------------------------------------------

// 0x9CDC90
BOOL CICharactor::GetStealthLevels(DWORD adwLevels[32])
{
    BOOL bFound = FALSE;
    if (m_byVisibilityMode != kVisibilityStealthB && m_byVisibilityMode != kVisibilityStealthA)
        return FALSE;
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        if (!IsDecoSkill(*it))
            continue;
        CSkillData* pSkill = static_cast<CIDecoSkill*>(*it)->m_pSkillData;
        if (pSkill && pSkill->GetStealthLevels() && pSkill->GetStealthLevels()->dwMask)
        {
            ApplyMaxToMaskedSlots(bFound == FALSE, pSkill->GetStealthLevels(), adwLevels);
            bFound = TRUE;
        }
    }
    return bFound;
}

namespace
{
    // The level / range collection shared by GetDetectionLevels and CollectAttachedEffectLevels:
    // every set bit raises its level, and a raised level takes the skill's range (range kind 1).
    void CollectLevels(LList<CIEntity*>::Type& decoList, const CSkillData::SLevelMask* (CSkillData::* pGetLevels)() const,
                       DWORD adwLevels[32], DWORD adwRanges[32], BOOL& bFound)
    {
        for (LList<CIEntity*>::Type::iterator it = decoList.begin(); it != decoList.end(); ++it)
        {
            if (!IsDecoSkill(*it))
                continue;
            CSkillData* pSkill = static_cast<CIDecoSkill*>(*it)->m_pSkillData;
            if (!pSkill)
                continue;
            const CSkillData::SLevelMask* pMask = (pSkill->*pGetLevels)();
            if (!pMask || !pMask->dwMask)
                continue;
            if (!bFound)
            {
                bFound = TRUE;
                for (int i = 0; i < 32; ++i)
                {
                    adwRanges[i] = 0;
                    adwLevels[i] = 0;
                }
            }
            DWORD dwMask = pMask->dwMask;
            for (int i = 0; i < 32; ++i, dwMask >>= 1)
            {
                if (!(dwMask & 1))
                    continue;
                DWORD dwLevel = (pSkill->*pGetLevels)()->dwLevel;
                if (adwLevels[i] < dwLevel)
                {
                    adwLevels[i] = dwLevel;
                    if (pSkill->GetRangeParam() && pSkill->GetRangeParam()->dwKind == 1)
                        adwRanges[i] = pSkill->GetRangeParam()->dwRange;
                }
            }
        }
    }
}

// 0x9CDD30
BOOL CICharactor::GetDetectionLevels(DWORD adwLevels[32], DWORD adwRanges[32])
{
    BOOL bFound = FALSE;
    CollectLevels(m_decoList, &CSkillData::GetDetectLevels, adwLevels, adwRanges, bFound);
    return bFound;
}

// 0x9CDF00
BOOL CICharactor::CollectAttachedEffectLevels(DWORD adwLevels[32], DWORD adwRanges[32])
{
    BOOL bFound = FALSE;
    CollectLevels(m_decoList, &CSkillData::GetRevealLevels, adwLevels, adwRanges, bFound);
    return bFound;
}

// 0x9D25E0
int CICharactor::CollectAttachedEffectInfos(LVector<SAttachedEffectInfo>::Type* pOut)
{
    for (LList<CIEntity*>::Type::iterator it = m_decoList.begin(); it != m_decoList.end(); ++it)
    {
        if (!IsDecoSkill(*it))
            continue;
        CIDecoSkill* pDeco = static_cast<CIDecoSkill*>(*it);
        if (pDeco->m_nSkillId <= 0)
            continue;

        SAttachedEffectInfo info;
        info.nSkillId  = pDeco->m_nSkillId;
        info.dwParam   = pDeco->m_dwParamC8;
        info.bDetected = 0;
        // Detected: the character's reveal levels reach every stealth kind of the effect.
        if (pDeco->m_pSkillData && pDeco->m_pSkillData->GetStealthLevels())
        {
            DWORD adwStealth[32];
            DWORD adwReveal[32];
            DWORD adwRanges[32];
            ApplyMaxToMaskedSlots(1, pDeco->m_pSkillData->GetStealthLevels(), adwStealth);
            if (CollectAttachedEffectLevels(adwReveal, adwRanges))
            {
                int nResult = 0;
                for (int i = 0; i < 32; ++i)
                {
                    if (adwStealth[i])
                        nResult = (adwReveal[i] >= adwStealth[i]) ? 1 : 2;
                }
                if (nResult != 2)
                    info.bDetected = 1;
            }
        }
        if (pDeco->m_nState == kDecoPhaseServer)
        {
            info.byKind = 0;
            info.pName  = NULL;
            pOut->push_back(info);
        }
        else if (pDeco->m_nState == kDecoPhaseScript)
        {
            info.byKind = 1;
            info.pName  = &pDeco->m_strName;
            pOut->push_back(info);
        }
    }
    return (int)pOut->size();
}

// --- abnormal states ----------------------------------------------------------------------------------

// 0x9CD5E0
DWORD CICharactor::SetAbnormalStateMask(DWORD dwMask)
{
    DWORD dwChanged = dwMask ^ m_dwAbnormalMask;
    DWORD dwBit = 1;
    for (int i = 0; i < 32; ++i, dwBit <<= 1)
    {
        if (!(dwBit & dwChanged))
            continue;

        // The effect of the state: PARAM_<state name>.
        LWString strParam(L"PARAM_");
        strParam.append(MultiToLWString(GetAbnormalStateInfo(dwBit, 1)));
        int nEffectId = ResolveNameToId(strParam.c_str(), NULL);
        bool bColorAllowed = m_byVisibilityMode != kVisibilityInvisible && m_byUnknown448 != 2;
        ICompoundObj* pModel = GetCompoundObj();

        if (dwBit & dwMask)
        {
            // The state starts: its effect, a colour fade and the animation speed.
            CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
            pDeco->StartSkillActionById(0, this, nEffectId, 0, 0, 0);
            switch (dwBit)
            {
            case ABNORMAL_FROZEN:
                ClearState(STATE_MOVING);
                m_bAnimationStopped = 1;
                break;
            case ABNORMAL_FROSTBITE:
                if (bColorAllowed)
                    StartModelColorFade(pModel, D3DXVECTOR3(0.47058824f, 0.54901963f, 1.0f),
                                        D3DXVECTOR3(0.3137255f, 0.38431373f, 1.0f));
                m_fAnimSpeed = kAnimSpeedSlow;
                break;
            case ABNORMAL_SHOCK:
            case ABNORMAL_2000:
            case ABNORMAL_4000:
                if (bColorAllowed)
                    StartModelColorFade(pModel, D3DXVECTOR3(1.0f, 1.0f, 0.25098041f),
                                        D3DXVECTOR3(0.627451f, 1.0f, 0.0f));
                break;
            case ABNORMAL_BURN:
                if (bColorAllowed)
                    StartModelColorFade(pModel, D3DXVECTOR3(1.0f, 0.3137255f, 0.3137255f),
                                        D3DXVECTOR3(1.0f, 0.56470591f, 0.1254902f));
                break;
            case ABNORMAL_POISON:
                if (bColorAllowed)
                    StartModelColorFade(pModel, D3DXVECTOR3(0.10980392f, 0.19607843f, 0.062745102f),
                                        D3DXVECTOR3(0.25098041f, 0.35686275f, 0.17647059f));
                break;
            case ABNORMAL_ZOMBIE:
                if (bColorAllowed)
                    StartModelColorFade(pModel, D3DXVECTOR3(0.40784314f, 0.3137255f, 1.0f),
                                        D3DXVECTOR3(0.3137255f, 0.1882353f, 0.60392159f));
                break;
            case ABNORMAL_SLOW:
                m_fAnimSpeed = kAnimSpeedSlower;
                break;
            default:
                break;
            }
            if (pDeco)
                AddAttachedEntity(pDeco);
        }
        else
        {
            // The state ends: its effect, the colour and the speed go back.
            RemoveAttachedEntitiesWithId(nEffectId);
            switch (dwBit)
            {
            case ABNORMAL_FROZEN:
                m_bAnimationStopped = 0;
                break;
            case ABNORMAL_FROSTBITE:
                if (bColorAllowed)
                    pModel->StopMovementInterpolation();
                m_fAnimSpeed = kAnimSpeedNormal;
                break;
            case ABNORMAL_SHOCK:
            case ABNORMAL_BURN:
            case ABNORMAL_POISON:
            case ABNORMAL_ZOMBIE:
            case ABNORMAL_4000:
                if (bColorAllowed)
                    pModel->StopMovementInterpolation();
                break;
            case ABNORMAL_2000:
                // Only the visibility mode is tested here (exact).
                if (m_byVisibilityMode != kVisibilityInvisible)
                    pModel->StopMovementInterpolation();
                break;
            case ABNORMAL_SLOW:
                m_fAnimSpeed = kAnimSpeedNormal;
                break;
            default:
                break;
            }
        }
    }
    m_dwAbnormalMask = dwMask;
    return dwMask;
}

// 0x9D21E0
void CICharactor::SetAbnormalState(DWORD dwBit, const SAbnormalState* pState)
{
    m_abnormalStates[dwBit] = *pState;
}

// 0x9CF9A0
SAbnormalState* CICharactor::FindAbnormalState(DWORD dwBit)
{
    LMap<DWORD, SAbnormalState>::Type::iterator it = m_abnormalStates.find(dwBit);
    if (it == m_abnormalStates.end())
        return NULL;
    return &it->second;
}

namespace
{
    // A state record with only its level set (the padding bytes are left as they are).
    SAbnormalState MakeAbnormalState(BYTE byLevel)
    {
        SAbnormalState state;
        state.byFlag00  = 0;
        state.wValue02  = 0;
        state.byLevel   = byLevel;
        state.dwValue08 = 0;
        state.dwValue0C = 0;
        return state;
    }
}

// 0x9D2220
void CICharactor::ReadAbnormalStates(DWORD dwMask, CMsgStreamBuffer* pMsg)
{
    // Other characters rebuild their 32 slots; the local character keeps its own.
    if (this != g_pLocalPlayer)
    {
        m_abnormalSlots.clear();
        m_abnormalSlots.resize(32, MakeAbnormalState(0));
    }

    DWORD dwBit = 1;
    for (int i = 0; i < 32; ++i, dwBit <<= 1)
    {
        if (!(dwBit & dwMask))
            continue;
        if (!(dwBit & kAbnormalVisible))
            continue;

        if (pMsg->m_nWritten - pMsg->m_nRead == 0)
        {
            BSDebugOutput("AbnormalState Err. (%s)", m_strName.c_str());
            BSDebugOutput("    -> (%d - %x, %x)", i, dwMask, dwBit);
        }
        BYTE byLevel;
        pMsg->ReadBytes(&byLevel, 1);

        LMap<DWORD, SAbnormalState>::Type::iterator it = m_abnormalStates.find(dwBit);
        if (it == m_abnormalStates.end())
        {
            SAbnormalState state = MakeAbnormalState(byLevel);
            m_abnormalStates[dwBit] = state;
            m_abnormalSlots[i] = state;
        }
        else
        {
            it->second.byLevel = byLevel;
            m_abnormalSlots[i] = it->second;
        }
    }
}

// 0x9D2460
void CICharactor::RefreshAbnormalStates(DWORD dwMask)
{
    m_abnormalSlots.clear();
    m_abnormalSlots.resize(32, MakeAbnormalState(0));

    DWORD dwBit = 1;
    for (int i = 0; i < 32; ++i, dwBit <<= 1)
    {
        if (!(dwMask & dwBit))
            continue;
        LMap<DWORD, SAbnormalState>::Type::iterator it = m_abnormalStates.find(dwBit);
        if (it == m_abnormalStates.end())
        {
            SAbnormalState state = MakeAbnormalState(0);
            m_abnormalStates[dwBit] = state;
            m_abnormalSlots[i] = state;
        }
        else
        {
            m_abnormalSlots[i] = it->second;
        }
    }
}
