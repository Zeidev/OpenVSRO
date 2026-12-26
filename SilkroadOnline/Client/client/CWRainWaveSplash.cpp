#include "CWRainWaveSplash.h"
#include "CWRainWave.h"                         // the shared quad template and vertices
#include "SGWndRuntimeClass.h"
#include "CRStateMgr.h"                         // g_RStateMgr
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime

// The CWRainWaveSplash list auto-links its members (flag 0x00EC5AD0 is 1 in .data).
template <> BOOL CClassLink<CWRainWaveSplash>::ms_bAutoLink = TRUE;

// 0x0110A530 (registered at 0xD76DE0): "CWRainWaveSplash", sizeof 0x94, base CWeather.
SGWndRuntimeClass g_CWRainWaveSplashRuntimeClass("CWRainWaveSplash", CWRainWaveSplash::CreateObject,
                                                 CWRainWaveSplash::DestroyObject, &g_CWeatherRuntimeClass,
                                                 sizeof(CWRainWaveSplash), 0);

namespace
{
    // The scale the swelling starts with (the first Update after the delay).
    const float kStartScale = 10.0f;
    // The scale grows by this per second once the delay is over.
    const float kGrowPerSecond = 3.0f;
    // The fade-out lasts this long (ms) after the delay.
    const DWORD kFadeMs = 2000;
    // The alpha of the splash at its strongest.
    const double kMaxAlpha = 150.0;
    // The alpha texture-factor shift.
    const int kAlphaShift = 24;
}

// 0xA44D40
CWRainWaveSplash::CWRainWaveSplash()
{
    // The CWeather base ctor (0xA44020) runs first, then the CWRainWaveSplash vptr, then the
    // CClassLink<CWRainWaveSplash> member ctor (0xA44C10). m_dwStartDelay and m_bStarted are left untouched
    // (exact).
    m_fScale  = 0.0f;
    m_dwColor = 0;
}

// 0xA44D90
CWRainWaveSplash::~CWRainWaveSplash()
{
    // The vptr is set to CWRainWaveSplash's vftable, the link member is destroyed (0xA44990 unlinks it), then
    // ~CWeather (0xA44070) runs.
}

// 0xA44E20
CWRainWaveSplash* CWRainWaveSplash::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CWRainWaveSplash));
    if (!pBlock)
        return NULL;
    return new (pBlock) CWRainWaveSplash();
}

// 0xA447F0
void CWRainWaveSplash::DestroyObject(CWRainWaveSplash* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA44EB0).
    if (pObject)
    {
        pObject->~CWRainWaveSplash();
        MemCacheFree(pObject);
    }
}

// 0xA44D70 (slot 0)
void* CWRainWaveSplash::GetClassMetadataAddress()
{
    return &g_CWRainWaveSplashRuntimeClass;
}

// 0xA44D80 (slot 1)
INT_PTR CWRainWaveSplash::GetClassMetadataValue()
{
    return (INT_PTR)g_CWRainWaveSplashRuntimeClass.pParent;
}

// 0xA44820 (slot 7)
void CWRainWaveSplash::OnCreate(void* pCreateParam)
{
    m_dwStartDelay = (DWORD)(DWORD_PTR)pCreateParam;   // the delay in ms travels in the pointer-sized creation parameter
    m_bStarted     = 0;
}

// 0xA44A40 (slot 9)
void CWRainWaveSplash::Update()
{
    if (m_dwElapsedTime > m_dwStartDelay)
    {
        if (!m_bStarted)
        {
            m_bStarted = 1;
            m_fScale   = kStartScale;
            m_dwColor  = 0x96000000;   // alpha 150, replaced at once below
        }
        m_dwColor = 0;
        DWORD dwFading = m_dwElapsedTime - m_dwStartDelay;
        m_fScale = g_fElapsedTime * kGrowPerSecond + m_fScale;
        if (dwFading >= kFadeMs)
        {
            m_dwColor = 0;
            RequestRemoval();
        }
        else
        {
            m_dwColor = (DWORD)(__int64)((double)(kFadeMs - dwFading) / 1000.0 * kMaxAlpha) << kAlphaShift;
        }
    }
    else
    {
        float fProgress = (float)((double)m_dwElapsedTime / (double)m_dwStartDelay);
        m_dwColor = (DWORD)(__int64)(kMaxAlpha * fProgress) << kAlphaShift;
        m_fScale  = fProgress * 10.0f;
    }
}

// 0xA45140 (slot 10)
void CWRainWaveSplash::Render()
{
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwColor);
    for (int i = 0; i < CWRainWave::kQuadCorners; ++i)
    {
        CWRainWave::s_aQuadVertices[i].x = m_vPos.x + CWRainWave::s_aQuadTemplate[i].x * m_fScale;
        CWRainWave::s_aQuadVertices[i].y = m_vPos.y + CWRainWave::s_aQuadTemplate[i].y * m_fScale;
        CWRainWave::s_aQuadVertices[i].z = m_vPos.z + CWRainWave::s_aQuadTemplate[i].z * m_fScale;
    }
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, CWRainWave::s_aQuadVertices, sizeof(SBillboardVertexXYZ));
}
