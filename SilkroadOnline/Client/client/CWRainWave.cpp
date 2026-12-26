#include "CWRainWave.h"
#include "SGWndRuntimeClass.h"
#include "CRStateMgr.h"                         // g_RStateMgr
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "Landscape/MapEngine/SWorld.h"         // g_World (0x01101950; the accessor 0x9EDD60 is inlined)
#include "CFrustum.h"

// The CWRainWave list auto-links its members (flag 0x00EC5AB4 is 1 in .data).
template <> BOOL CClassLink<CWRainWave>::ms_bAutoLink = TRUE;

// 0x0110A470 (registered at 0xD76B50): "CWRainWave", sizeof 0x84, base CWeather.
SGWndRuntimeClass g_CWRainWaveRuntimeClass("CWRainWave", CWRainWave::CreateObject, CWRainWave::DestroyObject,
                                           &g_CWeatherRuntimeClass, sizeof(CWRainWave), 0);

const SBillboardVertexXYZ CWRainWave::s_aQuadTemplate[CWRainWave::kQuadCorners] =
{
    {-1.0f, 0.0f,  1.0f, 0.0f, 0.0f },
    { 1.0f, 0.0f,  1.0f, 1.0f, 0.0f },
    { 1.0f, 0.0f, -1.0f, 1.0f, 1.0f },
    {-1.0f, 0.0f, -1.0f, 0.0f, 1.0f },
};

// The positions are replaced per draw; the texture corners stay.
SBillboardVertexXYZ CWRainWave::s_aQuadVertices[CWRainWave::kQuadCorners] =
{
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
};

namespace
{
    // The wave lives this long (ms).
    const DWORD kLifetimeMs = 1200;
    // The wave grows by 1 every kGrowMs; it is drawn until it reached this scale.
    const double kGrowMs   = 300.0;
    const float  kMaxScale = 4.0f;
    // The texture-factor alpha falls from 255 to 3 over the growth (63 per scale unit).
    const double kFadePerScale = 63.0;
}

// 0xA44CE0
CWRainWave::CWRainWave()
{
    // The CWeather base ctor (0xA44020) runs first, then the CWRainWave vptr, then the
    // CClassLink<CWRainWave> member ctor (0xA44BA0).
}

// 0xA44D20
CWRainWave::~CWRainWave()
{
    // The vptr is set to CWRainWave's vftable, the link member is destroyed (0xA448B0 unlinks it), then
    // ~CWeather (0xA44070) runs.
}

// 0xA44DB0
CWRainWave* CWRainWave::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CWRainWave));
    if (!pBlock)
        return NULL;
    return new (pBlock) CWRainWave();
}

// 0xA447D0
void CWRainWave::DestroyObject(CWRainWave* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA44E90).
    if (pObject)
    {
        pObject->~CWRainWave();
        MemCacheFree(pObject);
    }
}

// 0xA44D00 (slot 0)
void* CWRainWave::GetClassMetadataAddress()
{
    return &g_CWRainWaveRuntimeClass;
}

// 0xA44D10 (slot 1)
INT_PTR CWRainWave::GetClassMetadataValue()
{
    return (INT_PTR)g_CWRainWaveRuntimeClass.pParent;
}

// 0xA44810 (slot 7)
void CWRainWave::OnCreate(void* /*pCreateParam*/)
{
}

// 0xA44A00 (slot 9)
void CWRainWave::Update()
{
    if (m_dwElapsedTime > kLifetimeMs)
        RequestRemoval();
}

// 0xA44ED0 (slot 10)
void CWRainWave::Render()
{
    if (!g_World.FindRegion(NULL)->IntersectsSphere(&m_vPos, 0.0f))   // world slot 8, frustum slot 7
        return;

    float fScale = (float)((double)m_dwElapsedTime / kGrowMs);
    if (fScale > kMaxScale)
        return;

    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)(-1 - (DWORD)(__int64)(fScale * kFadePerScale)) << 24);
    for (int i = 0; i < kQuadCorners; ++i)
    {
        s_aQuadVertices[i].x = s_aQuadTemplate[i].x * fScale + m_vPos.x;
        s_aQuadVertices[i].y = s_aQuadTemplate[i].y * fScale + m_vPos.y;
        s_aQuadVertices[i].z = s_aQuadTemplate[i].z * fScale + m_vPos.z;
    }
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, s_aQuadVertices, sizeof(SBillboardVertexXYZ));
}
