#include "CICScriptObj.h"
#include "CCObjCharacter.h"               // the character model (m_pAnimation)
#include "AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "CEntityManager.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include <wchar.h>                              // wcslen
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPool.h"               // CMemPool (the move-command pool)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CCObjAnimation.h"                     // m_pAnimation
#include "ICompoundObj.h"                       // the model (LOD, update)
#include "Data/CCharacterData.h"                // CCharacterData / SCharacterRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "SCharLodData.h"
#include "ICScriptObjManager.h"                 // g_ICScriptObjManager
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "GlobalEffectManager.h"                // g_GlobalEffectManager (0x0110AF80): FindCharLodData
#include "CIDecoDisappear.h"

// --- statics of icscriptobj.cpp -----------------------------------------------------------------------
// 0xEF1D38: the pool of the queued move commands (CMemPool<"S10003", SMoveCommand, 100, 1>).
CMemPool<0x5331303030330000ui64, SMoveCommand, 100, 1> g_poolMoveCommand;

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CICScriptObj (data of the class registration).
// 0x00EF1D8C (registered at 0xD76880): "CICScriptObj", sizeof 0x84C, base CICUser.
SGWndRuntimeClass g_CICScriptObjRuntimeClass("CICScriptObj", CICScriptObj::CreateObject, CICScriptObj::DestroyObject,
                                             &g_CICUserRuntimeClass, sizeof(CICScriptObj), 0);



// The global-id hash map behind 0xA95D30 (instance 0x0110AF80, unported); returns the model record.

// The text table (unported).

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
// The text table lookup (free; receiver = the table).

namespace
{
    const char   s_szScriptObjFile[]    = "D:\\vss-od\\Silkroad\\Client\\client\\icscriptobj.cpp";
    const int    kLineInitialize        = 616;
    const int    kLineSetup             = 679;

    const float  kRenderDistance        = 600.0f;
    const double kLodDistanceScale      = 800.0;     // dbl_D83080
    const float  kFollowDistanceSq      = 2500.0f;   // 50 units
    const float  kDespawnFadeSeconds    = 1.5f;      // flt_D819EC
    const float  kScriptHwanSpeed       = 10.0f;     // flt_D81A88 (speed and ratio alike)
    const DWORD  kScriptBCRadius        = 12;
    const DWORD  kUserFlagScript        = 2;         // CICharactor::m_dwUnknown464 after construction
    const DWORD  kUserFlagNoKeep        = 4;         // InitializeScriptCharacter without bKeepFlags
    const int    kInitialAnimTimeMs     = 300;
    const int    kRandomAnimTimeMs      = 700;
    const wchar_t s_szIdleAnimation[]   = L"ANI_STAND1";   // off_D832A8

    // The character states UpdateMoveCommands reads (bits of CICharactor::m_wActiveStates).
    const WORD   kStateBit2             = 0x0004;
    const WORD   kStateBitSit           = 0x0040;    // state 6
    const WORD   kStateBitMoving        = 0x0200;    // state 9
    const WORD   kStateBit11            = 0x0800;
    const BYTE   kStateMoving           = 9;
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9E4520
CICScriptObj::CICScriptObj()
{
    m_byMoveState = 0;
    m_dwNextCommandDelay = 0;
    m_nFollowTarget = 0;
    m_bAlwaysRender = 0;
    m_dwGID = 0;
    m_dwUnknown464 = kUserFlagScript;
}

// 0x9E4AC0; scalar deleting dtor 0x9E4D80.
CICScriptObj::~CICScriptObj()
{
    ClearMoveCommands();
    // m_moveCommands, then ~CICUser (0x9DC120).
}

// 0x9E4A50
CICScriptObj* CICScriptObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICScriptObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICScriptObj();
}

// 0x9E2240
void CICScriptObj::DestroyObject(CICScriptObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICScriptObj();
        MemCacheFree(pObject);
    }
}

// 0x9E45B0 (slot 0)
void* CICScriptObj::GetClassMetadataAddress()
{
    return &g_CICScriptObjRuntimeClass;
}

// 0x9E45C0 (slot 1)
INT_PTR CICScriptObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CICScriptObjRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x9E2300 (slot 7)
void CICScriptObj::OnCreate(void* pCreateParam)
{
    CICUser::OnCreate(pCreateParam);
}

// 0x9E5130 (slot 9)
void CICScriptObj::Update()
{
    UpdateMoveCommands();
    CICUser::Update();
    GetCompoundObj()->SetNormalizedLod((float)(m_fLodDistance / kLodDistanceScale), 0);   // slot 2

    // With nothing queued, walk after the followed object once it is 50 units away.
    if (!m_nFollowTarget || !m_moveCommands.empty())
        return;
    CICScriptObj* pTarget = g_ICScriptObjManager.FindLiveObject(m_nFollowTarget);
    if (!pTarget)
        return;
    D3DXVECTOR3 vDelta = pTarget->m_vWorldPos - m_vWorldPos;
    float fDistanceSq = vDelta.x * vDelta.x + vDelta.y * vDelta.y + vDelta.z * vDelta.z;
    if (fDistanceSq > kFollowDistanceSq)
    {
        m_movement.BeginMoveToPosition(pTarget->m_wRegionId, &pTarget->m_vLocalPos);
        TryEnterState(kStateMoving, 0);
    }
}

// 0x9E2340 (slot 10)
void CICScriptObj::Render()
{
    if (m_fLodDistance <= kRenderDistance || m_bAlwaysRender)
        CICUser::Render();
}

// 0x9E45D0 (slot 19)
void CICScriptObj::Despawn(int bImmediate)
{
    if (!bImmediate && m_pAnimation && m_pAnimation->m_pAnim)
    {
        // While the entity manager is locked there is no fade-out and the object goes the deferred
        // way (the original writes through the NULL entity).
        CIEntity* pDisappear = g_pEntityManager->CreateEntity(&g_CIDecoDisappearRuntimeClass, NULL);
        if (pDisappear)
        {
            static_cast<CIDecoDisappear*>(pDisappear)->SetFadeFromFull(m_dwEntityId, kDespawnFadeSeconds);
            return;
        }
    }
    if (g_pEntityManager->FindEntity(m_dwEntityId))
        g_pEntityManager->DeferEntityRemoval(this);
}

// 0x9E2320 (CAnimationCallback slot 0)
int CICScriptObj::OnAnimationEvent(int /*nKind*/, INT_PTR /*nParam*/, int /*nExtra*/)
{
    return 0;
}

// --- placement -----------------------------------------------------------------------------------------

// 0x9E2590
int CICScriptObj::InitializeScriptCharacter(CCharacterData* pData, WORD wRegion, const D3DXVECTOR3* pPos,
                                            float fAngle, float fScale, int bKeepFlags)
{
    if (!pData)
        return 0;

    m_pCharRecord = pData->GetRecord();
    m_dwRefObjId = m_pCharRecord->dwID;
    if (!bKeepFlags)
        m_dwUnknown464 |= kUserFlagNoKeep;      // inline 0x9C7A90
    m_pCharRecord->dwBCRadius = kScriptBCRadius;
    m_pLodData = g_GlobalEffectManager.FindCharLodData(m_dwRefObjId, m_pCharRecord);
    if (m_pLodData)
        m_pSoundClass = m_pLodData->pSoundClass;

    // The spawn place and the move destination (a run to the same place).
    m_wSpawnRegionId = wRegion;
    m_vSpawnPos = *pPos;
    m_fSpawnAngle = fAngle;
    moveDest.destRegion = wRegion;
    moveDest.moveDestMode = 1;
    moveDest.runFlag = 1;
    moveDest.destX = (int)pPos->x;
    moveDest.destY = (int)pPos->y;
    moveDest.destZ = (int)pPos->z;
    lifeState = 1;
    motionState = 0;
    m_bySpawnVisibility = 0;
    runSpeed = (float)(int)pData->GetRecord()->dwSpeed2;
    walkSpeed = (float)(int)pData->GetRecord()->dwSpeed1;
    m_fHwanSpeed = kScriptHwanSpeed;
    m_fHwanSpeedRatio = kScriptHwanSpeed;

    LoadModelWithFallback(&m_pCharRecord->strModelFile, 1);
    m_byUnknown770 = 0;                         // inline 0x9C7B10
    SetScale(fScale);
    UpdateModelHeight();                        // slot 28
    // The model keeps the record (the original stores the CCharacterData object itself).
    m_pAnimation->m_pResData = pData->GetRecord();
    CICharactor::ApplySpawnPosition();          // called directly (not CICUser's slot 27)
    // The model is asserted before its update; without one the result is 0 (the original updates
    // first).
    if (!GetCompoundObj())
    {
        if (!BSAssertDialog(kLineInitialize, s_szScriptObjFile, "GetCompoundObj()"))
            __debugbreak();
        return 0;
    }
    GetCompoundObj()->Update(kInitialAnimTimeMs, 1, 0.0f);   // ICompoundObj slot 14
    return 1;
}

// 0x9E4E30
int CICScriptObj::SetupScriptCharacter(const LWString& strCodeName, WORD wRegion, const D3DXVECTOR3* pPos,
                                       float fAngle, float fScale)
{
    // 0x945AE0: the CCharacterData of the code name.
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByCodeName(strCodeName);
    if (!pData)
        return 0;

    m_pCharRecord = pData->GetRecord();
    m_dwRefObjId = m_pCharRecord->dwID;
    m_pLodData = g_GlobalEffectManager.FindCharLodData(m_dwRefObjId, m_pCharRecord);
    if (m_pLodData)
        m_pSoundClass = m_pLodData->pSoundClass;

    m_wSpawnRegionId = wRegion;
    m_vSpawnPos = *pPos;
    m_fSpawnAngle = fAngle;
    moveDest.destRegion = wRegion;
    moveDest.moveDestMode = 1;
    moveDest.runFlag = 1;
    moveDest.destX = (int)pPos->x;
    moveDest.destY = (int)pPos->y;
    moveDest.destZ = (int)pPos->z;
    lifeState = 1;
    motionState = 0;
    m_bySpawnVisibility = 0;
    runSpeed = (float)(int)pData->GetRecord()->dwSpeed2;
    walkSpeed = (float)(int)pData->GetRecord()->dwSpeed1;
    m_fHwanSpeed = kScriptHwanSpeed;
    m_fHwanSpeedRatio = kScriptHwanSpeed;

    // The name from the name table; an unnamed record takes its original object's name.
    const LWString* pName = g_TextStringManager.GetText(m_pCharRecord->strNameStrID);
    m_strName.assign(pName->c_str(), wcslen(pName->c_str()));
    if (m_strName.empty())
    {
        SObjectDefinition* pOrg = g_GlobalDataManager.FindObjectRecordByCodeName(m_pCharRecord->strOrgObjCodeName);
        if (pOrg)
            m_strName.assign(g_TextStringManager.GetText(pOrg->strNameStrID)->c_str());
    }

    LoadModelWithFallback(&m_pCharRecord->strModelFile, 1);
    SetScale(fScale);
    UpdateModelHeight();                        // slot 28
    CICharactor::ApplySpawnPosition();          // called directly (not CICUser's slot 27)
    if (!GetCompoundObj() && !BSAssertDialog(kLineSetup, s_szScriptObjFile, "GetCompoundObj()"))
        __debugbreak();

    // Idle from a random point of the animation.
    GetCompoundObj()->Update(rand() % kRandomAnimTimeMs + kInitialAnimTimeMs, 1, 0.0f);   // ICompoundObj slot 14
    ResetAnimation();                           // slot 50
    LWString strIdle(s_szIdleAnimation);
    int nAnimation = g_ICScriptObjManager.GetAnimationID(strIdle);
    PlayAnimation(nAnimation, 0, 0, 0, 1.0f, 1.0f);   // slot 47
    return 1;
}

// 0x9E4C80
void CICScriptObj::AttachToScriptObject(int nTarget)
{
    CICScriptObj* pRide = g_ICScriptObjManager.FindLiveObject(nTarget);
    if (!pRide)
        return;
    SetRideGid(pRide);
    SetRideState(1);
    ResetAnimation();                           // slot 50
    pRide->SetRiderGid(this);
    SetRideGid(pRide);
    GetCompoundObj()->SetAttachmentVisibility(1, 0);   // ICompoundObj slot 22
    static_cast<CCObjCharacter*>(m_pAnimation)->m_pAnimationSetName = &g_aAnimationSetNames[ANIMSET_CART];
    SetAnimation(&g_aAnimationSetNames[ANIMSET_CART], 0, 0, 0, 0, 1.0f, 1.0f);   // slot 45
}

// --- the move queue --------------------------------------------------------------------------------------

// 0x9E4C20
void CICScriptObj::QueueMoveCommand(BYTE byFlags, WORD wRegion, const D3DXVECTOR3* pPos, DWORD dwDelayMs)
{
    SMoveCommand* pCommand = g_poolMoveCommand.AllocRaw();
    pCommand->byFlags = byFlags;
    pCommand->wRegionId = wRegion;
    pCommand->vPos = *pPos;
    pCommand->dwDelayMs = dwDelayMs;
    m_moveCommands.push_back(pCommand);
}

// 0x9E4640
void CICScriptObj::ClearMoveCommands()
{
    for (LVector<SMoveCommand*>::Type::iterator it = m_moveCommands.begin(); it != m_moveCommands.end(); ++it)
        g_poolMoveCommand.Delete(*it);
    m_moveCommands.clear();
}

// 0x9E4B70
void CICScriptObj::ExecuteNextMoveCommand()
{
    if (m_moveCommands.empty())
        return;
    SMoveCommand* pCommand = m_moveCommands.front();
    m_moveCommands.erase(m_moveCommands.begin());
    m_movement.BeginMoveToPosition(pCommand->wRegionId, &pCommand->vPos);
    TryEnterState(kStateMoving, 0);
    if (pCommand->byFlags & SMoveCommand::MOVE_REPEAT)
        m_moveCommands.push_back(pCommand);
    else
        g_poolMoveCommand.Delete(pCommand);
}

// 0x9E3670
void CICScriptObj::SetMovementState(BYTE byState)
{
    if (m_byMoveState == byState)
        return;
    if (byState == MOVESTATE_READY)
        m_dwNextCommandDelay = m_moveCommands.empty() ? 0 : m_moveCommands.front()->dwDelayMs;
    m_byMoveState = byState;
}

// 0x9E4DA0
void CICScriptObj::UpdateMoveCommands()
{
    WORD wStates = m_wActiveStates;
    if (wStates & kStateBitMoving)
    {
        if (m_byMoveState != MOVESTATE_HELD)
            SetMovementState(MOVESTATE_MOVING);
    }
    else if ((wStates & kStateBit2) || (wStates & kStateBit11))
    {
        SetMovementState(MOVESTATE_BUSY);
    }
    else if (wStates & kStateBitSit)
    {
        SetMovementState(MOVESTATE_SITTING);
    }
    else if (m_byMoveState != MOVESTATE_HELD)
    {
        SetMovementState(MOVESTATE_READY);
    }

    if (!m_dwNextCommandDelay)
        return;
    if (m_dwNextCommandDelay <= g_dwElapsedTime)
    {
        ExecuteNextMoveCommand();
        m_dwNextCommandDelay = 0;
    }
    else
    {
        m_dwNextCommandDelay -= g_dwElapsedTime;
    }
}
