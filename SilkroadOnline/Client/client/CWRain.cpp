#include "CWRain.h"
#include "CWRainWave.h"
#include "CGWeatherManager.h"                   // the weather statics: player position, camera yaw matrix
#include "SGWndRuntimeClass.h"
#include "SBillboardVertexXYZ.h"
#include "CRStateMgr.h"                         // g_RStateMgr
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "Landscape/MapEngine/SWorld.h"         // g_World (0x01101950; the accessor 0x9EDD60 is inlined)
#include "CFrustum.h"

// The CWRain list auto-links its members (flag 0x00EC5A24 is 1 in .data).
template <> BOOL CClassLink<CWRain>::ms_bAutoLink = TRUE;

// 0x0110A3E0 (registered at 0xD76A20): "CWRain", sizeof 0x88, base CWeather.
SGWndRuntimeClass g_CWRainRuntimeClass("CWRain", CWRain::CreateObject, CWRain::DestroyObject,
                                       &g_CWeatherRuntimeClass, sizeof(CWRain), 0);

namespace
{
    // The three corners (x, y, z, u, v) of the streak, drawn as a triangle fan of one triangle (static
    // 0x0110A430, filled by the initialiser 0xD76A30). The positions are replaced per draw.
    SBillboardVertexXYZ s_aStreakVertices[3] =
    {
        { 0.0f, 2.0f, 0.0f, 0.5f, 0.0f },
        { 1.0f, 0.0f, 0.0f, 0.7f, 1.0f },
        {-1.0f, 0.0f, 0.0f, 0.3f, 1.0f },
    };

    // The streak corners in the drop's own space (.data 0x00EC5A40 / 0x00EC5A50 / 0x00EC5A60): 10 high, 0.6
    // wide.
    const D3DXVECTOR3 s_vStreakTop  ( 0.0f, 10.0f, 0.0f);
    const D3DXVECTOR3 s_vStreakRight( 0.3f,  0.0f, 0.0f);
    const D3DXVECTOR3 s_vStreakLeft (-0.3f,  0.0f, 0.0f);

    // Half the gravity of the fall (Update, SetFallTime).
    const float kGravityHalf = 4.9f;
    // The drop is already this many ms old when its age is turned into a fall time.
    const DWORD kHeadStartMs = 10000;
    // The drop is removed when it is this far below the player.
    const float kRemoveBelowPlayer = 500.0f;
    // The wave starts this far above the water.
    const float kWaveLift = 0.5f;
}

// 0xA44470
CWRain::CWRain()
{
    // The CWeather base ctor (0xA44020) runs first, then the CWRain vptr, then the CClassLink<CWRain> member
    // ctor (0xA443D0). m_fWaterHeight is left untouched (exact).
}

// 0xA444B0
CWRain::~CWRain()
{
    // The vptr is set to CWRain's vftable, the link member is destroyed (0xA44220 unlinks it), then
    // ~CWeather (0xA44070) runs.
}

// 0xA444D0
CWRain* CWRain::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CWRain));
    if (!pBlock)
        return NULL;
    return new (pBlock) CWRain();
}

// 0xA44120
void CWRain::DestroyObject(CWRain* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA44540).
    if (pObject)
    {
        pObject->~CWRain();
        MemCacheFree(pObject);
    }
}

// 0xA44490 (slot 0)
void* CWRain::GetClassMetadataAddress()
{
    return &g_CWRainRuntimeClass;
}

// 0xA444A0 (slot 1)
INT_PTR CWRain::GetClassMetadataValue()
{
    return (INT_PTR)g_CWRainRuntimeClass.pParent;
}

// 0xA44140 (slot 7)
void CWRain::OnCreate(void* pCreateParam)
{
    const D3DXVECTOR3* pStart = static_cast<const D3DXVECTOR3*>(pCreateParam);
    m_vPos         = *pStart;
    m_fStartY      = m_vPos.y;
    m_fWaterHeight = g_World.GetCachedWaterHeightOrDefault(&m_vPos, -9.9999997e37f);   // world slot 31
}

// 0xA44190 (slot 14)
void CWRain::SetFallTime(float fSeconds)
{
    m_fStartY = fSeconds * fSeconds * kGravityHalf + m_fStartY;
}

// 0xA442C0 (slot 9)
void CWRain::Update()
{
    float fFallSeconds = (float)((double)(m_dwElapsedTime + kHeadStartMs) / 1000.0);
    m_vPos.y = m_fStartY - fFallSeconds * fFallSeconds * kGravityHalf;
    if (CGWeatherManager::s_vPlayerPos.y - kRemoveBelowPlayer > m_vPos.y)
    {
        RequestRemoval();
        return;
    }
    if (m_fWaterHeight <= m_vPos.y)
        return;

    // The drop hit the water: a wave on the water, then the drop is gone.
    CIEntity::s_dwPendingCreatorId = m_dwEntityId;
    CWRainWave* pWave = CWRainWave::CreateObject();
    pWave->OnCreate(NULL);
    pWave->m_vPos.x = m_vPos.x;
    pWave->m_vPos.y = m_fWaterHeight + kWaveLift;
    pWave->m_vPos.z = m_vPos.z;
    RequestRemoval();
}

// 0xA44560 (slot 10)
void CWRain::Render()
{
    if (!g_World.FindRegion(NULL)->IntersectsSphere(&m_vPos, 0.0f))   // world slot 8, frustum slot 7
        return;

    // The yaw matrix of the camera (CGWeatherManager::Render) with this drop as its translation row.
    D3DXMATRIX& matStreak = CGWeatherManager::s_matCameraYaw;
    matStreak._41 = m_vPos.x;
    matStreak._42 = m_vPos.y;
    matStreak._43 = m_vPos.z;

    D3DXVECTOR4 vTop, vRight, vLeft;   // 0x110A400 / 410 / 420 (D3DXVec3Transform: 4-component out, w unused)
    D3DXVec3Transform(&vTop,   &s_vStreakTop,   &matStreak);
    D3DXVec3Transform(&vRight, &s_vStreakRight, &matStreak);
    D3DXVec3Transform(&vLeft,  &s_vStreakLeft,  &matStreak);

    for (int i = 0; i < kTileCount; ++i)
    {
        const D3DXVECTOR3& vTile = s_avTileOffsets[i];
        s_aStreakVertices[0].x = vTile.x + vTop.x;
        s_aStreakVertices[0].y = vTile.y + vTop.y;
        s_aStreakVertices[0].z = vTile.z + vTop.z;
        s_aStreakVertices[1].x = vTile.x + vRight.x;
        s_aStreakVertices[1].y = vTile.y + vRight.y;
        s_aStreakVertices[1].z = vTile.z + vRight.z;
        s_aStreakVertices[2].x = vTile.x + vLeft.x;
        s_aStreakVertices[2].y = vTile.y + vLeft.y;
        s_aStreakVertices[2].z = vTile.z + vLeft.z;
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 1, s_aStreakVertices, sizeof(SBillboardVertexXYZ));
    }
}
