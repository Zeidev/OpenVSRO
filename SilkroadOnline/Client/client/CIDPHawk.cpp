#include "CIDPHawk.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <math.h>                               // sqrt / atan
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "ICompoundObj.h"
#include "CCObjAnimation.h"
#include "CICharactor.h"
#include "CIGIDObject.h"                        // GetGidObject (0x9C3220)
#include "CIDecoSkill.h"
#include "CIDecoDamageEffect.h"
#include "CGlobalObj.h"                         // g_GlobalObj.m_pBlock192 (the shared scratch matrices)
#include "SSkillEffectDef.h"
#include "SSkillResult.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)

extern WORD g_wOriginRegionId;                  // 0x00EEF68C the region the world coordinates start in

// 0x0110A92C (registered at 0xD77260): "CIDPHawk", sizeof 0x158, base CIDPMover.
SGWndRuntimeClass g_CIDPHawkRuntimeClass("CIDPHawk", CIDPHawk::CreateObject, CIDPHawk::DestroyObject,
                                         &g_CIDPMoverRuntimeClass, sizeof(CIDPHawk), 0);

namespace
{
    const float  kPi             = 3.1415927f;
    const float  kTwoPi          = 6.2831855f;
    const float  kAngleLimit     = 18.849556f;   // 6 * PI: a larger angle counts as 0 (ApproachAngle)

    // The default animations of the hawk model.
    const int    kAnimationIdle   = 0;
    const int    kAnimationAttack = 2;
    const int    kAnimationFly    = 7;

    const int    kAttackTimeMs        = 5000;   // SetAttackTarget: the time at the target
    const float  kTargetDistance      = 10.0f;  // the hawk stays this far before the target (X-Z)
    const double kHeightPerScale      = 20.0;   // GetScaledHeight * 20: the top of a character
    const double kPerchHeight         = 1.0;    // above the caster's head
    const double kTargetHeight        = 9.0;    // above the target's head
    const float  kSnapDistanceSq      = 250000.0f;   // 500 units: the hawk jumps to the target
    const double kFlightSpeedDivisor  = 10.0;   // the step of a frame: elapsed ms / 10
    const double kTurnRatePerMs       = 5.0 / 1000.0;   // 5 radians per second

    // The state bit of a character the hover ends at (m_wActiveStates bit 1, the dead state).
    const WORD   kStateDeadBit        = 0x2;

    // The direction from pFrom to pTo in the X-Z plane, of length 1 ((0, 0, 1) for the same point).
    D3DXVECTOR3 DirectionXZ(const D3DXVECTOR3& vFrom, const D3DXVECTOR3& vTo)
    {
        const float fDeltaX = vTo.x - vFrom.x;
        const float fDeltaZ = vTo.z - vFrom.z;
        const float fLengthSq = fDeltaX * fDeltaX + 0.0f * 0.0f + fDeltaZ * fDeltaZ;
        if (fLengthSq == 0.0f)
            return D3DXVECTOR3(0.0f, 0.0f, 1.0f);
        const float fLength = (float)sqrt(fLengthSq);
        return D3DXVECTOR3(fDeltaX / fLength, 0.0f / fLength, fDeltaZ / fLength);
    }

    // The point kTargetDistance before pTarget (seen from vFrom) at the hover height above it.
    D3DXVECTOR3 HoverPoint(CICharactor* pTarget, const D3DXVECTOR3& vFrom)
    {
        const D3DXVECTOR3 vDirection = DirectionXZ(vFrom, pTarget->m_vWorldPos);
        D3DXVECTOR3 vGoal = pTarget->m_vWorldPos - vDirection * kTargetDistance;
        vGoal.y = (float)(pTarget->GetScaledHeight() * kHeightPerScale + pTarget->m_vWorldPos.y + kTargetHeight);
        return vGoal;
    }
}

// 0xA56A20
CIDPHawk::CIDPHawk()
{
    // The CIDPMover base ctor (0xA579C0) runs first, then both vptrs.
    m_dwTargetGID      = 0;
    m_nFlightState     = FLIGHT_PERCHED;
    m_nAttackTimeLeft  = 0;
    m_pAnimation       = new CCObjAnimation();   // operator new(0x30) + 0xA5B3A0; the model comes in OnCreate
    m_fTargetYaw       = 0.0f;
    m_pAttackAnimation = NULL;
    m_fCurrentYaw      = 0.0f;
}

// 0xA56AE0
CIDPHawk::~CIDPHawk()
{
    // Only the vptrs; ~CIDPMover (0xA579F0) follows.
}

// 0xA57000
CIDPHawk* CIDPHawk::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDPHawk));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDPHawk();
}

// 0xA56A00
void CIDPHawk::DestroyObject(CIDPHawk* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA57070).
    if (pObject)
    {
        pObject->~CIDPHawk();
        MemCacheFree(pObject);
    }
}

// 0xA56AD0 (slot 0)
void* CIDPHawk::GetClassMetadataAddress()
{
    return &g_CIDPHawkRuntimeClass;
}

// 0xA56FF0 (slot 1)
INT_PTR CIDPHawk::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDPHawkRuntimeClass.pParent;
}

// 0xA56B00 (slot 7)
void CIDPHawk::OnCreate(void* pCreateParam)
{
    // Not in the original (fix): CIDecoSkill creates a hawk without a model for an effect entry and the original
    // used it unchecked; such a hawk keeps no model (yaw 0).
    ICompoundObj* pModel = static_cast<ICompoundObj*>(pCreateParam);
    m_pAnimation->m_pAnim = pModel;
    if (!pModel)
        return;
    pModel->SetAttachedCallback(static_cast<CAnimationCallback*>(this));
    const float fYaw = pModel->GetYaw();
    m_fTargetYaw  = fYaw;
    m_fCurrentYaw = fYaw;
}

// 0xA56B50
void CIDPHawk::SetTargetYaw(float fYaw)
{
    if (fYaw == m_fTargetYaw)
        return;
    while (fYaw > kTwoPi)
        fYaw -= kTwoPi;
    while (fYaw < 0.0f)
        fYaw += kTwoPi;
    m_fTargetYaw = fYaw;
}

// 0xA56EA0
void CIDPHawk::SetFlightState(int nState)
{
    if (m_nFlightState == nState)
        return;
    // Not in the original (fix): a hawk without a model only changes state (the animation calls would use the
    // missing model; found by the T106 review).
    if (!m_pAnimation->m_pAnim)
    {
        m_nFlightState = nState;
        return;
    }

    // Leave the current state.
    switch (m_nFlightState)
    {
    case FLIGHT_PERCHED:
    case FLIGHT_HOVER:
        m_pAnimation->FindDefaultAnimation(kAnimationIdle, 0);
        break;
    case FLIGHT_APPROACH:
    case FLIGHT_RETURN:
        m_pAnimation->PlayDefaultAnimation(kAnimationFly, 0, 0, 0, 1.0f, 1.0f);
        break;
    case FLIGHT_ATTACK:
        m_pAnimation->FindDefaultAnimation(kAnimationAttack, 0);
        break;
    }

    m_nFlightState = nState;
    switch (nState)
    {
    case FLIGHT_PERCHED:
    case FLIGHT_HOVER:
        m_pAnimation->PlayDefaultAnimation(kAnimationIdle, 0, 0, 0, 1.0f, 1.0f);
        break;
    case FLIGHT_APPROACH:
    case FLIGHT_RETURN:
        m_pAnimation->PlayDefaultAnimation(kAnimationFly, 0, 0, 0, 1.0f, 1.0f);
        break;
    case FLIGHT_ATTACK:
        m_pAttackAnimation = m_pAnimation->PlayDefaultAnimation(kAnimationAttack, 0, 0, 0, 1.0f, 1.0f);
        break;
    }
}

// 0xA56FC0
void CIDPHawk::SetAttackTarget(DWORD dwTargetGID, WORD wDamage)
{
    m_dwTargetGID     = dwTargetGID;
    m_wDamage         = wDamage;
    m_nAttackTimeLeft = kAttackTimeMs;
    SetFlightState(FLIGHT_APPROACH);
}

// 0xA57090 (CAnimationCallback slot 0)
int CIDPHawk::OnAnimationEvent(int nEvent, INT_PTR nParam2, int /*nParam3*/)
{
    if (nEvent == ANIMATION_EVENT_HIT)
    {
        if (m_dwTargetGID)
        {
            CICharactor* pTarget = static_cast<CICharactor*>(CIGIDObject::GetGidObject(m_dwTargetGID));
            if (pTarget)
            {
                const int nSkillId = m_pLauncher->m_nSkillId;
                SSkillResult result;
                result.dwTargetGID = 0;
                result.byKilled    = (m_wDamage & 0x8000) != 0;
                result.byType      = 0;
                result.byFlags     = 1;
                result.nDamage     = m_wDamage & 0x7FFF;
                result.pRef        = NULL;
                // No damage effect when its allocation fails (the original uses the NULL).
                void* pBlock = MemCacheAlloc(sizeof(CIDecoDamageEffect));
                CIDecoDamageEffect* pDamage = pBlock ? new (pBlock) CIDecoDamageEffect() : NULL;
                if (pDamage)
                {
                    pDamage->InitializeDamageEffects(NULL, this, pTarget, m_pLauncher->m_pEffectDef->afterimage.pFile,
                                                     &result, nSkillId, 0, 1, NULL);
                    pTarget->AddAttachedEntity(pDamage);
                }
                // result's destructor releases its (empty) health-update reference.
            }
            else
            {
                m_dwTargetGID = 0;
            }
            m_wDamage = 0;
        }
    }
    else if (nEvent == ANIMATION_EVENT_END && m_pAttackAnimation == reinterpret_cast<void*>(nParam2)
             && m_nFlightState == FLIGHT_ATTACK)
    {
        SetFlightState(FLIGHT_HOVER);
    }
    return 0;
}

// 0xA57200 (slot 14)
void CIDPHawk::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    m_vWorldPos += *pOffset;
    m_wRegionId = g_wOriginRegionId;
    m_vLocalPos = m_vWorldPos;
    if (m_pAnimation->m_pAnim)      // Not in the original (fix): a hawk without a model
        m_pAnimation->m_pAnim->OnRegionShift(pOffset);
}

// 0xA57280 (slot 9)
void CIDPHawk::Update()
{
    m_pAnimation->SetAnimationBlendTime(g_dwElapsedTime, 1.0f);
    CICharactor* pCaster = m_pLauncher->m_pCaster;

    // The states at the target need the target object; without it the hawk flies back.
    CICharactor* pTarget = NULL;
    if (m_nFlightState == FLIGHT_APPROACH || m_nFlightState == FLIGHT_ATTACK || m_nFlightState == FLIGHT_HOVER)
    {
        if (m_dwTargetGID)
            pTarget = static_cast<CICharactor*>(CIGIDObject::GetGidObject(m_dwTargetGID));
        if (!pTarget)
        {
            SetFlightState(FLIGHT_RETURN);
            return;
        }
    }

    D3DXVECTOR3 vGoal;
    int nNextState;
    switch (m_nFlightState)
    {
    case FLIGHT_PERCHED:
    {
        // On the caster's head, facing its way.
        ICompoundObj* pCasterModel = pCaster->m_pAnimation->m_pAnim;
        D3DXVECTOR3 vPosition;
        m_vWorldPos = D3DXVECTOR3(pCasterModel->GetPosition(&vPosition.x));
        m_vWorldPos.y = (float)(pCaster->GetScaledHeight() * kHeightPerScale + kPerchHeight + m_vWorldPos.y);
        SetTargetYaw(pCasterModel->GetYaw());
        nNextState = -1;
        break;
    }
    case FLIGHT_APPROACH:
    {
        vGoal = HoverPoint(pTarget, m_vWorldPos);
        D3DXVECTOR3 vDelta = vGoal - m_vWorldPos;
        const float fDistanceSq = D3DXVec3LengthSq(&vDelta);
        if (fDistanceSq > 0.0f)
            SetTargetYaw(ComputeHeadingFromDirection(&vDelta));
        if (fDistanceSq > kSnapDistanceSq)
            m_vWorldPos = vGoal;
        nNextState = FLIGHT_ATTACK;
        break;
    }
    case FLIGHT_HOVER:
    {
        vGoal = HoverPoint(pTarget, m_vWorldPos);
        D3DXVECTOR3 vToTarget = pTarget->m_vWorldPos - m_vWorldPos;
        SetTargetYaw(ComputeHeadingFromDirection(&vToTarget));
        m_nAttackTimeLeft -= g_dwElapsedTime;
        nNextState = FLIGHT_HOVER;
        if (m_nAttackTimeLeft <= 0 || (pTarget->m_wActiveStates & kStateDeadBit))
        {
            SetFlightState(FLIGHT_RETURN);
            nNextState = FLIGHT_RETURN;
        }
        break;
    }
    case FLIGHT_RETURN:
    {
        vGoal = pCaster->m_vWorldPos;
        vGoal.y = (float)(pCaster->GetScaledHeight() * kHeightPerScale + kPerchHeight + pCaster->m_vWorldPos.y);
        D3DXVECTOR3 vDelta = vGoal - m_vWorldPos;
        if (D3DXVec3LengthSq(&vDelta) > 0.0f)
            SetTargetYaw(ComputeHeadingFromDirection(&vDelta));
        nNextState = FLIGHT_PERCHED;
        break;
    }
    default:
        // FLIGHT_ATTACK: the hawk stays where it is while the attack animation runs.
        nNextState = -1;
        break;
    }

    // Fly towards vGoal, elapsed / 10 units this frame; arriving switches to nNextState.
    if (nNextState >= 0)
    {
        D3DXVECTOR3 vDelta = vGoal - m_vWorldPos;
        const float fStep = (float)(g_dwElapsedTime / kFlightSpeedDivisor);
        const float fDistanceSq = D3DXVec3LengthSq(&vDelta);
        if (fDistanceSq <= fStep * fStep)
        {
            m_vWorldPos = vGoal;
            SetFlightState(nNextState);
        }
        else
        {
            const float fDistance = (float)sqrt(fDistanceSq);
            m_vWorldPos += (vDelta / fDistance) * fStep;
        }
    }

    // Turn towards the heading.
    if (m_fTargetYaw != m_fCurrentYaw)
        m_fCurrentYaw = ApproachAngle(m_fCurrentYaw, m_fTargetYaw, (float)(g_dwElapsedTime * 5 / 1000.0));

    // Place the model (the shared scratch matrix 0 of 0x111316C, accessor 0xBBDFA0).
    D3DXMATRIX* pTransform = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    D3DXMatrixRotationY(pTransform, m_fCurrentYaw * -1.0f);
    pTransform->_41 = m_vWorldPos.x;
    pTransform->_42 = m_vWorldPos.y;
    pTransform->_43 = m_vWorldPos.z;
    m_pAnimation->SetModelTransform(pTransform);
}

// 0xA56BE0
float ComputeHeadingFromDirection(const D3DXVECTOR3* pDirection)
{
    const float fForward = -pDirection->z;
    const float fSide    = pDirection->x;
    if (fSide == 0.0f)
        return fForward < 0.0f ? kPi : 0.0f;

    float fRatio = fSide / fForward;
    if (fRatio < 0.0f)
        fRatio = fRatio * -1.0f;
    const float fAngle = (float)atan(fRatio);
    if (fForward < 0.0f)
        return fSide >= 0.0f ? kPi - fAngle : fAngle + kPi;
    return fSide < 0.0f ? kTwoPi - fAngle : fAngle;
}

// 0xA56CD0
float ApproachAngle(float fCurrent, float fTarget, float fStep)
{
    if (fCurrent < -kAngleLimit || fCurrent > kAngleLimit)
    {
        fCurrent = 0.0f;
    }
    else
    {
        while (fCurrent < 0.0f)
            fCurrent += kTwoPi;
        while (fCurrent > kTwoPi)
            fCurrent -= kTwoPi;
    }
    if (fTarget < -kAngleLimit || fTarget > kAngleLimit)
    {
        fTarget = 0.0f;
    }
    else
    {
        while (fTarget < 0.0f)
            fTarget += kTwoPi;
        while (fTarget > kTwoPi)
            fTarget -= kTwoPi;
    }

    const float fDelta = fTarget - fCurrent;
    if (fDelta == 0.0f)
        return fTarget;
    const float fDistance = fDelta < 0.0f ? fDelta * -1.0f : fDelta;

    // The "close enough" tests use the distance (the original compares fStep with the signed fDelta, so
    // a target below the current angle is reached at once).
    float fResult;
    if (fDistance > kPi)
    {
        // The short way crosses 0 / 2*PI.
        if (fStep >= kTwoPi - fDistance)
            return fTarget;
        fResult = fDelta > 0.0f ? fCurrent - fStep : fCurrent + fStep;
    }
    else
    {
        if (fStep >= fDistance)
            return fTarget;
        fResult = fDelta <= 0.0f ? fCurrent - fStep : fCurrent + fStep;
    }
    if (fResult < 0.0f)
        return fResult + kTwoPi;
    if (fResult > kTwoPi)
        return fResult - kTwoPi;
    return fResult;
}
