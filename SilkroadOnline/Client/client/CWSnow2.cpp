#include "CWSnow2.h"
#include "CGWeatherManager.h"                   // the weather statics: player position, camera vectors
#include "CGFXMainFrame.h"                      // g_pMainFrame (0x0110F7D0): the camera focus
#include "SGWndRuntimeClass.h"
#include "SBillboardVertexXYZ.h"
#include "CRStateMgr.h"                         // g_RStateMgr
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "Landscape/MapEngine/SWorld.h"         // g_World (0x01101950; the accessor 0x9EDD60 is inlined)
#include "CFrustum.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime

// The CWSnow2 list auto-links its members (flag 0x00EC5BE0 is 1 in .data).
template <> BOOL CClassLink<CWSnow2>::ms_bAutoLink = TRUE;

// 0x0110A6D4 (registered at 0xD76F30): "CWSnow2", sizeof 0x88, base CWeather.
SGWndRuntimeClass g_CWSnow2RuntimeClass("CWSnow2", CWSnow2::CreateObject, CWSnow2::DestroyObject,
                                      &g_CWeatherRuntimeClass, sizeof(CWSnow2), 0);

namespace
{
    // The three corners (x, y, z, u, v) of the flake, drawn as a triangle fan of one triangle (static
    // 0x0110A6F4, filled by the initialiser 0xD76F40). The positions are replaced per draw.
    SBillboardVertexXYZ s_aFlakeVertices[3] =
    {
        { 0.0f, 2.0f, 0.0f, 0.5f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f },
        {-1.0f, 0.0f, 0.0f, 1.0f, 1.0f },
    };

    // The flake falls this fast (height per second).
    const double kFallSpeed = 10.0;
    // The flake is removed when it is this far below the player.
    const double kRemoveBelowPlayer = 500.0;
    // Update wraps the flake in x / z when it is this far (+-) from the camera focus, by 2 * this.
    const float kWrapDistance = 100.0f;
    const float kWrapStep     = 200.0f;
    // Render: the drift per second.
    const double kDriftSpeed = 2.0;
    // CIEntity::m_dwFrameStamp bits: Update wraps on frames with 4 set, Render re-rolls the drift with 0x10.
    const DWORD kWrapFrameBit  = 0x04;
    const DWORD kDriftFrameBit = 0x10;
}

// 0xA45DD0
CWSnow2::CWSnow2()
{
    // The CWeather base ctor (0xA44020) runs first, then the CWSnow2 vptr, then the CClassLink<CWSnow2> member
    // ctor (0xA45D30).
    m_bDriftXPlus = 0;
    m_bDriftZPlus = 0;
}

// 0xA45E20
CWSnow2::~CWSnow2()
{
    // The vptr is set to CWSnow2's vftable, the link member is destroyed (0xA45BC0 unlinks it), then
    // ~CWeather (0xA44070) runs.
}

// 0xA45E40
CWSnow2* CWSnow2::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CWSnow2));
    if (!pBlock)
        return NULL;
    return new (pBlock) CWSnow2();
}

// 0xA45B20
void CWSnow2::DestroyObject(CWSnow2* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA45EB0).
    if (pObject)
    {
        pObject->~CWSnow2();
        MemCacheFree(pObject);
    }
}

// 0xA45E00 (slot 0)
void* CWSnow2::GetClassMetadataAddress()
{
    return &g_CWSnow2RuntimeClass;
}

// 0xA45E10 (slot 1)
INT_PTR CWSnow2::GetClassMetadataValue()
{
    return (INT_PTR)g_CWSnow2RuntimeClass.pParent;
}

// 0xA45B40 (slot 7)
void CWSnow2::OnCreate(void* /*pCreateParam*/)
{
}

// 0xA45C30 (slot 9)
void CWSnow2::Update()
{
    m_vPos.y = (float)(m_vPos.y - g_fElapsedTime * kFallSpeed);
    if (CGWeatherManager::s_vPlayerPos.y - kRemoveBelowPlayer > m_vPos.y)
    {
        RequestRemoval();
        return;
    }
    if (!(m_dwFrameStamp & kWrapFrameBit))
        return;

    const D3DXVECTOR3& vFocus = g_pMainFrame->m_Camera.vLookAt;
    float fOffsetX = m_vPos.x - vFocus.x;
    if (fOffsetX > kWrapDistance)
        m_vPos.x = m_vPos.x - kWrapStep;
    else if (fOffsetX < -kWrapDistance)
        m_vPos.x = m_vPos.x + kWrapStep;

    float fOffsetZ = m_vPos.z - vFocus.z;
    if (fOffsetZ > kWrapDistance)
        m_vPos.z = m_vPos.z - kWrapStep;
    else if (fOffsetZ < -kWrapDistance)
        m_vPos.z = m_vPos.z + kWrapStep;
}

// 0xA45ED0 (slot 10)
void CWSnow2::Render()
{
    if (!g_World.FindRegion(NULL)->IntersectsSphere(&m_vPos, 0.0f))   // world slot 8, frustum slot 7
        return;

    // The flake drifts sideways by kDriftSpeed per second.
    double dDrift = g_fElapsedTime * kDriftSpeed;
    if (m_bDriftXPlus)
        m_vPos.x = (float)(dDrift + m_vPos.x);
    else
        m_vPos.x = (float)(m_vPos.x - dDrift);
    if (m_bDriftZPlus)
        m_vPos.z = (float)(dDrift + m_vPos.z);
    else
        m_vPos.z = (float)(m_vPos.z - dDrift);
    if (m_dwFrameStamp & kDriftFrameBit)
    {
        if (rand() & 1)
            m_bDriftXPlus = !m_bDriftXPlus;
        if (rand() & 1)
            m_bDriftZPlus = !m_bDriftZPlus;
    }

    // The three corners of the camera-facing flake: the top (+up / 2), bottom right (+right / 2 - up / 2) and
    // bottom left (-right / 2 - up / 2) around the flake position.
    const D3DXVECTOR3& vRight = CGWeatherManager::s_vCameraRightHalf;
    const D3DXVECTOR3& vUp    = CGWeatherManager::s_vCameraUpHalf;
    D3DXVECTOR3 vTop(m_vPos.x + vUp.x, m_vPos.y + vUp.y, m_vPos.z + vUp.z);
    D3DXVECTOR3 vBottomRight(m_vPos.x + (vRight.x - vUp.x), m_vPos.y + (vRight.y - vUp.y),
                             m_vPos.z + (vRight.z - vUp.z));
    D3DXVECTOR3 vBottomLeft(m_vPos.x + (-vUp.x - vRight.x), m_vPos.y + (-vUp.y - vRight.y),
                            m_vPos.z + (-vUp.z - vRight.z));

    for (int i = 0; i < kTileCount; ++i)
    {
        const D3DXVECTOR3& vTile = s_avTileOffsets[i];
        s_aFlakeVertices[0].x = vTop.x + vTile.x;
        s_aFlakeVertices[0].y = vTop.y + vTile.y;
        s_aFlakeVertices[0].z = vTop.z + vTile.z;
        s_aFlakeVertices[1].x = vBottomRight.x + vTile.x;
        s_aFlakeVertices[1].y = vBottomRight.y + vTile.y;
        s_aFlakeVertices[1].z = vBottomRight.z + vTile.z;
        s_aFlakeVertices[2].x = vBottomLeft.x + vTile.x;
        s_aFlakeVertices[2].y = vBottomLeft.y + vTile.y;
        s_aFlakeVertices[2].z = vBottomLeft.z + vTile.z;
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 1, s_aFlakeVertices, sizeof(SBillboardVertexXYZ));
    }
}
