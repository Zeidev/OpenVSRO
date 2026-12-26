#include "CIDecoMoveObj.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <math.h>                               // sin / cos
#include <stdlib.h>                             // rand
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/MemPool.h"               // CMemPool (the absorption particle pool)
#include "EngineCommon/EngineMath.h"            // Vector3
#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager (0x0111A02C): GetRegionOffset
#include "ICompoundObj.h"
#include "CICharactor.h"
#include "CIGIDObject.h"                        // GetGidObject (0x9C3220)
#include "CIDecoDamageEffect.h"
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity / CreateEntity / DeferEntityRemoval
#include "CGEffSoundBody.h"                     // g_pSoundBody (0x0110AAD8): PlayOneShotSound
#include "CGInterface.h"                        // g_pCGInterface (0x0110F80C): StartCameraTween
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "SDisplayConfig.h"
#include "SSkillEffectDef.h"
#include "SSkillEffectPhase.h"
#include "SSkillEffectTarget.h"
#include "DecoEffectPlacement.h"              // ComputeAttachWorldPosition / CreateScaledEntityEffect /
                                                // ShouldDisplayEntityEffect
#include "STrajectory.h"
#include "stAbsorptionParticle.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_fElapsedTime / g_nFrameTickDelta
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)

// 0x00EC5DC4: the auto-link flag of the list is 1 in the client, so every object links itself in its constructor.
template <> BOOL CClassLink<CIDecoMoveObj>::ms_bAutoLink = TRUE;

// --- foreign globals ---------------------------------------------------------------------------------------
extern WORD g_wOriginRegionId;                  // 0x00EEF68C the region the world coordinates start in
extern SGWndRuntimeClass g_CICUserRuntimeClass; // 0x00EF1BC0 CICUser
// The absorption particle pool (CICPlayer.cpp); the homing projectile borrows its particles.
extern CMemPool<0x5331303030320000ui64, stAbsorptionParticle, 100, 1> g_poolAbsorptionParticle;   // 0x00EF1AF0

// --- unported callees (typed externs with their addresses) ------------------------------------------------

// 0x0110A7B0 (registered at 0xD77110): "CIDecoMoveObj", sizeof 0x1C0, base CIDecoStopObj.
SGWndRuntimeClass g_CIDecoMoveObjRuntimeClass("CIDecoMoveObj", CIDecoMoveObj::CreateObject,
                                              CIDecoMoveObj::DestroyObject, &g_CIDecoStopObjRuntimeClass,
                                              sizeof(CIDecoMoveObj), 0);

namespace
{
    const float  kPi                = 3.1415927f;
    const double kDegreesToRadians  = 0.01745329238474369;
    const float  kSoundScale        = 1.0f;
    const float  kNearestStart      = 9.9999997e37f;
    const double kVerticalLimit     = 0.9999989867210388;

    // SSkillEffectPhase::byType values the projectile tests.
    enum
    {
        TYPE_MULTI_TARGET = 10,   // from victim to victim (UpdateMultipleTargetMovement)
        TYPE_PASS_THROUGH = 11,   // each hit shown once the projectile passed its victim
    };
    // SSkillEffectPhase::byMoveType values.
    enum
    {
        MOVE_ARC        = 2,
        MOVE_TILTED_ARC = 3,
        MOVE_HOMING     = 5,
    };
    // The camera shakes of the entry's script flags (StartCameraTween range / timer 5 period).
    struct SCameraShake { DWORD dwFlag; int nRange; int nPeriod; };
    const SCameraShake s_aCameraShakes[] =
    {
        { 0x0020,  50, 20 },
        { 0x0040, 200, 25 },
        { 0x0200, 300, 25 },
        { 0x0400, 400, 25 },
    };
    const int kCameraShakeTimer4Period = 500;

    void RemoveEntity(CIEntity* pEntity)
    {
        if (g_pEntityManager->FindEntity(pEntity->m_dwEntityId))
            g_pEntityManager->DeferEntityRemoval(pEntity);
    }

    // Spawn the impact effect pFile (a CIDecoStopObj) of the creator dwCreatorId at the object's place.
    void SpawnImpactEffect(const LString* pFile, DWORD dwCreatorId, const CIObject* pAt)
    {
        CIEntity::s_dwPendingCreatorId = dwCreatorId;
        CIDecoStopObj* pImpact =
            static_cast<CIDecoStopObj*>(g_pEntityManager->CreateEntity(&g_CIDecoStopObjRuntimeClass, NULL));
        pImpact->InitializeEffectAtPosition(pFile, pAt->m_wRegionId, &pAt->m_vLocalPos, pAt->m_fYaw);
    }

    // Turn pModel's rotation rows to face vDirection (normalised): right = up x dir, up' = dir x right.
    void FaceModelAlong(ICompoundObj* pModel, const D3DXVECTOR3& vDirection)
    {
        const D3DXVECTOR3 vUp(0.0f, 1.0f, 0.0f);
        D3DXVECTOR3 vRight, vNewUp;
        D3DXVec3Cross(&vRight, &vUp, &vDirection);
        D3DXVec3Cross(&vNewUp, &vDirection, &vRight);
        D3DXVec3Normalize(&vNewUp, &vNewUp);   // 0x410CD0
        D3DXVec3Normalize(&vRight, &vRight);
        if (!pModel)
            return;
        D3DXMATRIX* pTransform = static_cast<D3DXMATRIX*>(pModel->GetTransform());
        pTransform->_11 = vRight.x;     pTransform->_12 = vRight.y;     pTransform->_13 = vRight.z;
        pTransform->_21 = vNewUp.x;     pTransform->_22 = vNewUp.y;     pTransform->_23 = vNewUp.z;
        pTransform->_31 = vDirection.x; pTransform->_32 = vDirection.y; pTransform->_33 = vDirection.z;
    }
}

// 0xA4C290
CIDecoMoveObj::CIDecoMoveObj()
{
    // The CIDecoStopObj base ctor (0xA556B0) runs first, then both vptrs and the list link (0xA4A410).
    m_target.dw00      = 0;
    m_target.dw04      = 0;
    m_target.wRegionID = 0;
    m_target.x         = 0.0f;
    m_target.y         = 0.0f;
    m_target.z         = 0.0f;
    m_bHasHits         = 0;
    m_fTravelled       = 0.0f;
    m_fArcHeight       = 0.0f;
    m_dwMainTargetId   = 0;
    m_fArcCos          = 0.0f;
    m_dwAttackerId     = 0;
    m_fArcSin          = 0.0f;
    m_fArcAngle        = 0.0f;
    m_pPendingHit      = NULL;
    m_fStartYawCos     = 0.0f;
    m_pParticle        = NULL;
    m_fStartYawSin     = 0.0f;
    m_pSkillDef        = NULL;
    m_fStartYaw        = 0.0f;
}

// 0xA4B0D0
CIDecoMoveObj::~CIDecoMoveObj()
{
    if (m_pParticle)
        g_poolAbsorptionParticle.Delete(m_pParticle);   // 0x9D5FD0
    // The hits' element destructor (0xA4AE60): the references not released by ApplyHitEffects.
    for (LVector<SSkillResult>::Type::iterator it = m_vecHits.begin(); it != m_vecHits.end(); ++it)
        it->ReleaseHealthUpdate();
    // m_vecHits' storage, then m_link (0xA4A470) and ~CIDecoStopObj (0xA55340) follow.
}

// 0xA4CC00
CIDecoMoveObj* CIDecoMoveObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDecoMoveObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDecoMoveObj();
}

// 0xA49CC0
void CIDecoMoveObj::DestroyObject(CIDecoMoveObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA4B3D0).
    if (pObject)
    {
        pObject->~CIDecoMoveObj();
        MemCacheFree(pObject);
    }
}

// 0xA4B1B0 (slot 0)
void* CIDecoMoveObj::GetClassMetadataAddress()
{
    return &g_CIDecoMoveObjRuntimeClass;
}

// 0xA4B1C0 (slot 1)
INT_PTR CIDecoMoveObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDecoMoveObjRuntimeClass.pParent;
}

// 0xA49CF0
BOOL CIDecoMoveObj::UpdateEffects()
{
    if (m_effect.pModel)
        m_effect.pModel->Update(g_dwElapsedTime, 1, 0.0f);
    return !m_effect.pEffect || m_effect.pEffect->Update(g_nFrameTickDelta);
}

// 0xA49D50
void CIDecoMoveObj::UpdateArcOffset()
{
    const float fSide = m_fArcSin * -m_fArcHeight;
    m_vOffset.x = m_fStartYawCos * fSide;
    m_vOffset.y = m_fArcCos * m_fArcHeight;
    m_vOffset.z = fSide * m_fStartYawSin;
}

// 0xA4BCF0
void CIDecoMoveObj::UpdateParticleMovement()
{
    // Re-aim the particle at the target's world position.
    Vector3 vTarget;
    g_pRegionManager->GetRegionOffset(g_wOriginRegionId, m_target.wRegionID, &vTarget);
    STrajectory& trajectory = m_pParticle->trajectory;
    trajectory.vTarget.x = m_target.x + vTarget.x;
    trajectory.vTarget.y = m_target.y + vTarget.y;
    trajectory.vTarget.z = m_target.z + vTarget.z;

    if (trajectory.Update(g_dwElapsedTime))
    {
        if (m_effect.pEffect)
            m_effect.pEffect->SetPosition(reinterpret_cast<const D3DXVECTOR3*>(&trajectory.vPos));
        UpdateEffects();
        return;
    }
    RemoveEntity(this);
}

// 0xA4BDD0
void CIDecoMoveObj::ApplyHitEffects(SSkillResult* pHit)
{
    pHit->bApplied = 1;
    CICharactor* pVictim = static_cast<CICharactor*>(CIGIDObject::GetGidObject(pHit->dwTargetGID));
    CIObject* pAttacker = static_cast<CIObject*>(g_pEntityManager->FindEntity(m_dwAttackerId));
    if (pVictim && pAttacker)
    {
        // No damage effect when its allocation fails (the original uses the NULL).
        void* pBlock = MemCacheAlloc(sizeof(CIDecoDamageEffect));
        CIDecoDamageEffect* pDamage = pBlock ? new (pBlock) CIDecoDamageEffect() : NULL;

        const bool bAtProjectile = m_dwMainTargetId == pVictim->m_dwEntityId || m_pPhase->byType == TYPE_MULTI_TARGET;
        const int bCharacterHitEffect = m_pSkillDef ? m_pSkillDef->bColumnFA != 0 : 1;
        const D3DXVECTOR3* pvEffectPos = bAtProjectile ? &m_vWorldPos : &pVictim->m_vWorldPos;
        if (pDamage)
        {
            pDamage->InitializeDamageEffects(NULL, pAttacker, pVictim, m_pHitEffectFile, pHit, m_nHitEffectId, 0,
                                             bCharacterHitEffect, pvEffectPos);
            pVictim->AddAttachedEntity(pDamage);
        }
    }
    pHit->ReleaseHealthUpdate();
}

// 0xA4BF00
void CIDecoMoveObj::HandleImpact()
{
    CIObject* pAttacker = static_cast<CIObject*>(g_pEntityManager->FindEntity(m_dwAttackerId));
    if (m_pPhase->pSound9C && pAttacker)
        g_pSoundBody->PlayOneShotSound(*m_pPhase->pSound9C, reinterpret_cast<const Vector3*>(&pAttacker->m_vWorldPos),
                                       kSoundScale);

    // No shake for the impacts of another player's skill (the original tests the projectile itself, never
    // a CICUser, so the shake always runs).
    if (!(pAttacker && pAttacker->IsExactKindOf(&g_CICUserRuntimeClass)))
    {
        for (int i = 0; i < (int)(sizeof(s_aCameraShakes) / sizeof(s_aCameraShakes[0])); ++i)
        {
            if (m_pPhase->dwScriptFlags & s_aCameraShakes[i].dwFlag)
                g_pCGInterface->StartCameraTween(0, s_aCameraShakes[i].nRange, kCameraShakeTimer4Period,
                                                 s_aCameraShakes[i].nPeriod);
        }
    }

    if (pAttacker && m_bHasHits)
    {
        for (LVector<SSkillResult>::Type::iterator it = m_vecHits.begin(); it != m_vecHits.end(); ++it)
        {
            if (!it->bApplied)
                ApplyHitEffects(&*it);
        }
    }
}

// 0xA4C380
void CIDecoMoveObj::UpdateSingleTargetMovement()
{
    if (m_bStopped)
    {
        // Arrived: a faded-out effect of a fading entry is released.
        if (m_effect.pPhase->wColumn0C > 0 && m_effect.fade.bDone && m_effect.pEffect)
        {
            m_effect.pEffect->Release();
            m_effect.pEffect = NULL;
        }
    }
    else
    {
        const float fStep = m_effect.wRandomValue * g_fElapsedTime;
        m_fTravelled = fStep + m_fTravelled;
        if (!MoveTowardPosition(GetPlace(), &m_target, fStep))
        {
            // Arrived: the impact effect, the hits, then the end of the effect by the entry's wColumn0C
            // (negative: remove at once, 0: stop looping, positive: fade out).
            if (m_pPhase->pFile74
                && ShouldDisplayEntityEffect(GetCurrentDisplayConfig()->current.byEffectDetail, m_dwAttackerId))
                SpawnImpactEffect(m_pPhase->pFile74, m_dwEntityId, this);
            UpdateWorldPosition(1);
            HandleImpact();

            const short nEndMode = (short)m_effect.pPhase->wColumn0C;
            if (nEndMode < 0)
            {
                RemoveEntity(this);
                return;
            }
            m_bStopped = 1;
            if (nEndMode)
            {
                m_effect.FadeOutAll();
            }
            else
            {
                if (m_effect.pEffect)
                    m_effect.pEffect->SetLoop(0);
                m_effect.StopChildEffects();
            }
        }

        // The arc height: half a sine over the flight, nColumn18 / 1000 of the distance at its top.
        if (m_pPhase->byMoveType == MOVE_ARC || m_pPhase->byMoveType == MOVE_TILTED_ARC)
        {
            m_fArcHeight = m_fTravelled / m_fTotalDistance;
            if (m_fArcHeight > 1.0f)
                m_fArcHeight = 1.0f;
            m_fArcHeight = m_fArcHeight * kPi;
            m_fArcHeight = (float)sin(m_fArcHeight) * m_fTotalDistance * (float)(m_pPhase->nColumn18 / 1000.0);
        }
        UpdateArcOffset();
    }

    if (m_pPhase->byType == TYPE_PASS_THROUGH)
    {
        // A hit is shown once the distance to its victim grows again.
        for (LVector<SSkillResult>::Type::iterator it = m_vecHits.begin(); it != m_vecHits.end(); ++it)
        {
            if (it->bApplied)
                continue;
            const float fDistance = ComputeRegionDistanceSquared(&it->wKnockRegion, &it->vKnockPos.x,
                                                                 &m_wRegionId, &m_vLocalPos.x, NULL);
            if (it->fNearestDistance >= fDistance)
                it->fNearestDistance = fDistance;
            else
                ApplyHitEffects(&*it);
        }
    }

    D3DXVECTOR3 vDirection = m_vWorldPos;
    if (!m_bStopped)
    {
        UpdateWorldPosition(1);
        if (m_fArcAngle != 0.0f)
        {
            // A tilted arc turns the model along the flight.
            vDirection -= m_vWorldPos;
            if (D3DXVec3LengthSq(&vDirection) > 1.0f)
            {
                D3DXVec3Normalize(&vDirection, &vDirection);
                FaceModelAlong(m_effect.pModel, vDirection);
            }
        }
    }

    if (m_effect.pModel)
        m_effect.pModel->Update(g_dwElapsedTime, 1, 0.0f);
    int bRunning = 0;
    if (m_effect.pEffect)
    {
        if (m_effect.pEffect->Update(g_nFrameTickDelta))
        {
            bRunning = 1;
        }
        else
        {
            m_effect.pEffect->Release();
            m_effect.pEffect = NULL;
        }
    }
    if (m_effect.UpdateChildEffects())
        bRunning = 1;
    if (m_bStopped && !bRunning && (m_effect.pModel || m_effect.fade.bDone))
        RemoveEntity(this);
}

// 0xA4C8F0
void CIDecoMoveObj::UpdateMultipleTargetMovement()
{
    bool bMoving = m_bStopped != 0;
    if (!bMoving)
    {
        const float fStep = m_effect.wRandomValue * g_fElapsedTime;
        m_fTravelled = fStep + m_fTravelled;
        bMoving = MoveTowardPosition(GetPlace(), &m_target, fStep) != 0;
    }
    UpdateWorldPosition(1);

    if (!bMoving)
    {
        // Reached the current victim: the impact effect and its hit, then on to the next victim.
        if (m_pPhase->pFile74
            && ShouldDisplayEntityEffect(GetCurrentDisplayConfig()->current.byEffectDetail, m_dwAttackerId))
            SpawnImpactEffect(m_pPhase->pFile74, m_dwEntityId, this);
        if (m_pPendingHit)
        {
            ApplyHitEffects(m_pPendingHit);
            m_pPendingHit = NULL;
        }
        for (LVector<SSkillResult>::Type::iterator it = m_vecHits.begin(); it != m_vecHits.end(); ++it)
        {
            if (it->bApplied)
                continue;
            it->bApplied = 1;
            CIGIDObject* pVictim = CIGIDObject::GetGidObject(it->dwTargetGID);
            if (pVictim)
            {
                m_pPendingHit = &*it;
                ComputeAttachWorldPosition(static_cast<CICharactor*>(pVictim), SSkillEffectTarget::ColumnB(m_pPhase),
                                           &m_target.wRegionID, reinterpret_cast<D3DXVECTOR3*>(&m_target.pos), 1,
                                           0.0f);
                return;
            }
        }

        // No victim left: the end of the flight.
        m_bStopped = 1;
        m_effect.StopChildEffects();
        if (m_effect.pEffect)
            m_effect.pEffect->SetLoop(0);
        if ((short)m_effect.pPhase->wColumn0C < 0)
        {
            RemoveEntity(this);
            return;
        }
    }

    if (UpdateEffects())
    {
        const int bChildren = m_effect.UpdateChildEffects();
        if (!m_bStopped || bChildren || (!m_effect.pModel && !m_effect.fade.bDone))
            return;
    }
    RemoveEntity(this);
}

// 0xA4CC70
void CIDecoMoveObj::Initialize(CICharactor* pOwner, const SSkillEffectPhase* pPhase, const SActiveEffect* pEffect,
                               WORD wRegionId, const D3DXVECTOR3* pvPosition, WORD wTargetRegionId,
                               const D3DXVECTOR3* pvTargetPosition, float fYaw)
{
    if (pOwner)
        m_dwAttackerId = pOwner->m_dwEntityId;
    m_pPhase = pPhase;
    if (pEffect)
    {
        m_effect = *pEffect;
    }
    else
    {
        LoadEffect(pPhase, pOwner);
        if (m_effect.pEffect)
            m_effect.pEffect->SetLoop(1);
    }

    m_target.wRegionID = wTargetRegionId;
    m_target.x = pvTargetPosition->x;
    m_target.y = pvTargetPosition->y;
    m_target.z = pvTargetPosition->z;
    if (pOwner)
    {
        ComputeAttachWorldPosition(pOwner, SSkillEffectTarget::ColumnA(m_pPhase), &m_wRegionId, &m_vLocalPos, 0,
                                   0.0f);
    }
    else
    {
        m_wRegionId = wRegionId;
        m_vLocalPos = *pvPosition;
    }

    if (m_pPhase->bColumn24)
    {
        // A spiral: the flight ends fColumn2C away from the position, at the yaw turned by fAngle28.
        fYaw = pPhase->fAngle28 + fYaw;
        const float fSin    = (float)sin(fYaw);
        const float fCos    = (float)cos(fYaw);
        const float fRadius = m_pPhase->fColumn2C;
        m_target.wRegionID = wRegionId;
        m_target.x = pvPosition->x + fSin * fRadius;
        m_target.y = pvPosition->y + 0.0f * fRadius;
        m_target.z = pvPosition->z + fRadius * -fCos;
    }

    UpdateWorldPosition(1);
    SetAngle(fYaw);
    m_fStartYaw    = fYaw;
    m_fStartYawSin = (float)sin(fYaw);
    m_fStartYawCos = (float)cos(fYaw);

    // The start sound: delayed by wColumn10 ms, or at once at the owner.
    m_nSoundDelay = pPhase->wColumn10;
    if (!pPhase->wColumn10 && m_pPhase->pSound98 && pOwner)
        g_pSoundBody->PlayOneShotSound(*m_pPhase->pSound98, reinterpret_cast<const Vector3*>(&pOwner->m_vWorldPos),
                                       kSoundScale);

    m_pfnMove = m_pPhase->byType == TYPE_MULTI_TARGET ? &CIDecoMoveObj::UpdateMultipleTargetMovement
                                                      : &CIDecoMoveObj::UpdateSingleTargetMovement;
    if (m_pPhase->byMoveType == MOVE_HOMING)
    {
        // A homing particle from the start to the target (world positions), launched up to 60 degrees aside.
        m_pfnMove   = &CIDecoMoveObj::UpdateParticleMovement;
        m_pParticle = g_poolAbsorptionParticle.New();   // 0x9D5D10
        Vector3 vFrom, vTo;
        g_pRegionManager->GetRegionOffset(g_wOriginRegionId, m_wRegionId, &vFrom);
        vFrom.x = m_vLocalPos.x + vFrom.x;
        vFrom.y = m_vLocalPos.y + vFrom.y;
        vFrom.z = m_vLocalPos.z + vFrom.z;
        g_pRegionManager->GetRegionOffset(g_wOriginRegionId, m_target.wRegionID, &vTo);
        vTo.x = vTo.x + m_target.x;
        vTo.y = m_target.y + vTo.y;
        vTo.z = m_target.z + vTo.z;
        const float fAngle = (float)(((double)(rand() % 120) - 60.0) * kDegreesToRadians);
        m_pParticle->trajectory.Initialize(&vFrom, &vTo, fAngle, 1.0f, 1.0f);
    }

    m_effect.pPhase = pPhase;
    m_effect.StartRandomizedFade();
    m_fTotalDistance = ComputeRegionDistanceXZ(GetPlace(), &m_target, NULL);
    if (m_pPhase->byMoveType == MOVE_TILTED_ARC)
    {
        m_fArcAngle = (float)(RandomInRange(m_pPhase->nColumn1C, m_pPhase->nColumn20) * kDegreesToRadians);
        m_fArcSin   = (float)sin(m_fArcAngle);
        m_fArcCos   = (float)cos(m_fArcAngle);
    }

    // The model faces the target (straight up / down: along +X).
    Vector3 vDelta;
    if (ComputeRegionDistanceSquared(&m_target.wRegionID, &m_target.x, &m_wRegionId, &m_vLocalPos.x, &vDelta) > 0.0f)
    {
        D3DXVECTOR3 vDirection(vDelta.x, vDelta.y, vDelta.z);
        D3DXVec3Normalize(&vDirection, &vDirection);
        if (vDirection.y >= kVerticalLimit || vDirection.y < -kVerticalLimit)
            vDirection = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
        FaceModelAlong(m_effect.pModel, vDirection);
    }
}

// 0xA4D1A0 (slot 9)
void CIDecoMoveObj::Update()
{
    if (m_bSoundPending)
    {
        m_nSoundDelay -= g_dwElapsedTime;
        if (m_nSoundDelay > 0)
            return;
        m_bSoundPending = 0;
        if (m_pPhase->pSound98)
            g_pSoundBody->PlayOneShotSound(*m_pPhase->pSound98, reinterpret_cast<const Vector3*>(&m_vWorldPos),
                                           kSoundScale);
    }
    if (!m_effect.fade.bDone)
    {
        m_effect.fade.Update(g_fElapsedTime);
        if (m_effect.pEffect)
            m_effect.pEffect->SetAlpha((BYTE)m_effect.fade.wAlpha);
    }

    (this->*m_pfnMove)();

    if (!m_bStopped && m_pPhase->bColumn24 && m_pPhase->fColumn30 < m_fTravelled)
    {
        // A spiral leaves a trail effect every fColumn30 of flight.
        m_fTravelled = 0.0f;
        SEffectSlot trail;                       // an opaque, finished fade
        trail.pModel     = NULL;                 // pModel / dwEntityId / pTarget: stack residue in the original
        trail.dwEntityId = 0;
        trail.pTarget    = NULL;
        trail.pEffect = CreateScaledEntityEffect(m_pPhase->pResourceFile, m_pPhase->byBaseType,
                                                 static_cast<CICharactor*>(g_pEntityManager->FindEntity(m_dwAttackerId)));
        if (trail.pEffect)
        {
            trail.pEffect->SetLoop(1);
            D3DXMATRIX matTransform;
            Matrix44_RotationY(reinterpret_cast<Matrix44*>(&matTransform), m_fYaw);   // 0x43CDA0, the transpose of D3DXMatrixRotationY
            matTransform._41 = m_vWorldPos.x;
            matTransform._42 = m_vWorldPos.y;
            matTransform._43 = m_vWorldPos.z;
            trail.pEffect->SetTransform(&matTransform);
            m_effect.EnsureChildStorage();
            m_effect.pChildren->push_back(trail);
        }
    }
}

// 0xA4D370
void CIDecoMoveObj::SetHitTargets(LVector<SSkillResult>::Type* pHits)
{
    if (!pHits)
        return;
    m_bHasHits = 1;
    m_vecHits.swap(*pHits);
    for (LVector<SSkillResult>::Type::iterator it = m_vecHits.begin(); it != m_vecHits.end(); ++it)
    {
        it->fNearestDistance = kNearestStart;
        it->bApplied         = 0;
        CIGIDObject* pVictim = CIGIDObject::GetGidObject(it->dwTargetGID);
        if (pVictim)
        {
            it->wKnockRegion = pVictim->m_wRegionId;
            it->vKnockPos    = pVictim->m_vLocalPos;
        }
        else
        {
            it->bApplied = 1;
        }
    }
}

// 0xA4D430
void CIDecoMoveObj::SetParticipants(CICharactor* pAttacker, CIEntity* pTarget, LVector<SSkillResult>::Type* pHits)
{
    m_dwAttackerId   = pAttacker->m_dwEntityId;
    m_dwMainTargetId = pTarget->m_dwEntityId;
    SetHitTargets(pHits);
    const SSkillEffectDef* pDef = pAttacker->FindHighestDetectionEffect(&m_nHitEffectId);
    m_pHitEffectFile = pDef ? pDef->afterimage.pFile : NULL;
}
