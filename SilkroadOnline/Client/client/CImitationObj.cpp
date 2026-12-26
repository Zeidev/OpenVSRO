#include "CImitationObj.h"
#include "SGWndRuntimeClass.h"
#include "CCObjAnimation.h"                     // the model, RayDistanceToBounds (0xA5B000)
#include "ICompoundObj.h"                       // SetPackedOpacity / GetBounds
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <string.h>                             // memset
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEF64C (registered at 0xD76340): "CImitationObj", sizeof 0x2C4, base CIGIDObject.
SGWndRuntimeClass g_CImitationObjRuntimeClass("CImitationObj", CImitationObj::CreateObject,
                                              CImitationObj::DestroyObject, &g_CIGIDObjectRuntimeClass,
                                              sizeof(CImitationObj), 0);

namespace
{
    // The empty bounding box: min +1e38, max -1e38 (flt_E1B858 / flt_E1B85C).
    const float kEmptyBoundsExtent = 1.0e38f;
    // The pulse values: opacity range of a selected object, and the value of an unselected one.
    const BYTE kPulseOpaque       = 0xFF;
    const BYTE kPulseIdle         = 120;
    const BYTE kPulseSelectedMin  = 140;
    const BYTE kPulseSelectedMax  = 200;
}

// 0x9C3E50
CImitationObj::CImitationObj()
{
    // The CIGIDObject base ctor (0x9C2340) runs first, then both vptrs.
    m_bounds.min.x = kEmptyBoundsExtent;
    m_bounds.min.y = kEmptyBoundsExtent;
    m_bounds.min.z = kEmptyBoundsExtent;
    m_bounds.max.x = -kEmptyBoundsExtent;
    m_bounds.max.y = -kEmptyBoundsExtent;
    m_bounds.max.z = -kEmptyBoundsExtent;
    memset(&m_matTransform, 0, sizeof(m_matTransform));
    m_matTransform._11 = 1.0f;
    m_matTransform._22 = 1.0f;
    m_matTransform._33 = 1.0f;
    m_matTransform._44 = 1.0f;
    m_dwPulseFlags    = 0;
    m_dwPulseInterval = 0;
    m_byPulseValue    = kPulseOpaque;
    m_byPulseMax      = kPulseOpaque;
    m_byPulseMin      = kPulseOpaque;
    m_byPulseStep     = 0;
    m_nItemSlot       = 0;
    // A plain model replaces whatever the base left (nothing, in practice).
    delete m_pAnimation;
    m_pAnimation = new CCObjAnimation();
}

// 0x9C3B40; scalar deleting dtor 0x9C3D40
CImitationObj::~CImitationObj()
{
    // Both vptrs are reset, then ~CIGIDObject (0x9C2460) follows.
}

// 0x9C3FB0
CImitationObj* CImitationObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CImitationObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CImitationObj();
}

// 0x9C3B20
void CImitationObj::DestroyObject(CImitationObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0x9C3D40).
    if (pObject)
    {
        pObject->~CImitationObj();
        MemCacheFree(pObject);
    }
}

// 0x9C3B60 (slot 0)
void* CImitationObj::GetClassMetadataAddress()
{
    return &g_CImitationObjRuntimeClass;
}

// 0x9C3D30 (slot 1)
INT_PTR CImitationObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CImitationObjRuntimeClass.pParent;
}

// 0x9C3B70 (slot 5)
void CImitationObj::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId != TIMER_PULSE)
        return;
    m_byPulseValue = (BYTE)(m_byPulseValue + m_byPulseStep);
    if (m_byPulseValue >= m_byPulseMax)
        m_byPulseValue = m_byPulseMin;
    GetCompoundObj()->SetPackedOpacity(m_byPulseValue);        // ICompoundObj slot 5
}

// 0x9C3D60 (slot 9)
void CImitationObj::Update()
{
    CIObject::Update();                                        // 0x9C4180
    if (NeedsSelectionUpdate())
        OnTransformChanged(MESSAGE_SELECTION, m_dwDisplayFlags);
}

// 0x9C3C60
BOOL CImitationObj::NeedsSelectionUpdate() const
{
    return m_dwDisplayFlags != (m_dwPulseFlags & PULSE_ACTIVE);
}

// 0x9C3BC0 (slot 15)
void CImitationObj::OnTransformChanged(int nKind, INT_PTR nParam)
{
    if (nKind != MESSAGE_SELECTION)
        return;
    if (nParam)
        StartSelectionPulse();      // slot 35
    else
        StopSelectionPulse();       // slot 34
}

// 0x9C3BF0
void CImitationObj::InitializeModelAndPosition(LString* pPath, float fYaw, WORD wRegionId,
                                               const D3DXVECTOR3* pLocalPos)
{
    LoadModelWithFallback(pPath, 1);
    SetAngle(fYaw);
    SetRegionPosition(wRegionId, pLocalPos);
    ApplySpawnPosition();           // slot 27
}

// 0x9C3C80
void CImitationObj::SetPulseTimer(DWORD dwTimerId, DWORD dwIntervalMs, BYTE byStep)
{
    if (m_dwDisplayFlags)
        AddTimer(dwTimerId, dwIntervalMs);
    if (dwTimerId == TIMER_PULSE)
    {
        m_byPulseStep     = byStep;
        m_dwPulseInterval = dwIntervalMs;
    }
}

// 0x9C3CC0 (slot 34)
void CImitationObj::StopSelectionPulse()
{
    m_dwPulseFlags &= ~PULSE_ACTIVE;
    m_byPulseValue = kPulseIdle;
    m_byPulseMax   = kPulseIdle;
    m_byPulseMin   = kPulseIdle;
    KillTimer(TIMER_PULSE);
    GetCompoundObj()->SetPackedOpacity(m_byPulseValue);        // ICompoundObj slot 5
}

// 0x9C3D00 (slot 35)
void CImitationObj::StartSelectionPulse()
{
    m_dwPulseFlags |= PULSE_ACTIVE;
    AddTimer(TIMER_PULSE, m_dwPulseInterval);
    m_byPulseValue = kPulseSelectedMin;
    m_byPulseMax   = kPulseSelectedMax;
    m_byPulseMin   = kPulseSelectedMin;
}

// 0x9C3D90 (slot 27)
void CImitationObj::ApplySpawnPosition()
{
    StopSelectionPulse();           // slot 34
    UpdateWorldPosition(1);
    UpdateModelHeight();            // slot 28
    memset(&m_matTransform, 0, sizeof(m_matTransform));
    m_matTransform._11 = 1.0f;
    m_matTransform._22 = 1.0f;
    m_matTransform._33 = 1.0f;
    m_matTransform._44 = 1.0f;
    Matrix44_RotationY(&m_matTransform, m_fYaw);               // 0x43CDA0
    m_matTransform._41 = m_vWorldPos.x;
    m_matTransform._42 = m_vWorldPos.y;
    m_matTransform._43 = m_vWorldPos.z;
    m_bounds = *static_cast<const SCompoundBounds*>(GetCompoundObj()->GetBounds());   // slot 4
}

// 0x9C3C30 (slot 33)
float CImitationObj::IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir)
{
    return (float)RayDistanceToBounds(pOrigin, pDir, &m_bounds, &m_matTransform);
}
