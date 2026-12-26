#include "CICRide.h"
#include "CEntityManager.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <d3dx9math.h>                          // D3DXMATRIX, D3DXMatrixIdentity
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CCObjAnimation.h"                     // m_pAnimation
#include "ICompoundObj.h"                       // the engine model (SetTransform)
#include "EngineCommon/EngineMath.h"            // Matrix44_RotationY

// The runtime-class record and class id of CICRide (data of the class registration).
// 0x00EF1B98 (registered at 0xD765D0): "CICRide", sizeof 0x79C, base CICNonuser.
SGWndRuntimeClass g_CICRideRuntimeClass("CICRide", CICRide::CreateObject, CICRide::DestroyObject,
                                        &g_CICNonuserRuntimeClass, sizeof(CICRide), 0);

namespace
{
    // CICharactor::m_byRideMode values a ride follows its rider in.
    enum
    {
        RIDE_MODE_TURN   = 0,   // at the rider's position, turned to its yaw
        RIDE_MODE_PLAIN1 = 1,   // at the rider's position, unrotated
        RIDE_MODE_PLAIN2 = 2,
    };
}

// 0x9DAAD0
CICRide::CICRide()
{
}

// 0x9DAB00; scalar deleting dtor 0x9DABB0.
CICRide::~CICRide()
{
    // Nothing of its own; ~CICNonuser (0x9D4330) follows.
}

// 0x9DAB40
CICRide* CICRide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICRide));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICRide();
}

// 0x9DAAB0
void CICRide::DestroyObject(CICRide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICRide();
        MemCacheFree(pObject);
    }
}

// 0x9DAAF0 (slot 0)
void* CICRide::GetClassMetadataAddress()
{
    return &g_CICRideRuntimeClass;
}

// 0x9DAB30 (slot 1)
INT_PTR CICRide::GetClassMetadataValue()
{
    return (INT_PTR)g_CICRideRuntimeClass.pParent;
}

// 0x9DABD0 (slot 9)
void CICRide::Update()
{
    CICharactor* pRider = GetRiderObject();
    if (!pRider)
    {
        // No rider: the ride removes itself (no CICharactor update this frame).
        if (g_pEntityManager->FindEntity(m_dwEntityId))
            g_pEntityManager->DeferEntityRemoval(this);
        return;
    }

    m_vWorldPos = pRider->m_vWorldPos;
    switch (m_byRideMode)
    {
    case RIDE_MODE_TURN:
    case RIDE_MODE_PLAIN1:
    case RIDE_MODE_PLAIN2:
    {
        D3DXMATRIX mTransform;
        D3DXMatrixIdentity(&mTransform);
        if (m_byRideMode == RIDE_MODE_TURN)
            Matrix44_RotationY(reinterpret_cast<Matrix44*>(&mTransform), pRider->m_fYaw);   // 0x43CDA0
        mTransform._41 = pRider->m_vWorldPos.x;
        mTransform._42 = pRider->m_vWorldPos.y;
        mTransform._43 = pRider->m_vWorldPos.z;
        GetCompoundObj()->SetTransform(&mTransform);    // ICompoundObj slot 3
        break;
    }
    default:
        break;
    }
    CICharactor::Update();
}

// 0x9DAB20 (slot 10)
void CICRide::Render()
{
    CICharactor::Render();
}
