#include "CNIFBothSidesGauge.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, g_RStateMgr
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E050 (registered at 0xD64980): "CNIFBothSidesGauge", sizeof 0x440, base CNIFGauge.
SGWndRuntimeClass g_CNIFBothSidesGaugeRuntimeClass("CNIFBothSidesGauge", CNIFBothSidesGauge::CreateObject,
                                                   CNIFBothSidesGauge::DestroyObject, &g_CNIFGaugeRuntimeClass,
                                                   sizeof(CNIFBothSidesGauge), 0);

namespace
{
    const char* const   kLeftTexture       = "interface\\character\\chr_hp.ddj";
    const char* const   kRightTexture      = "interface\\character\\chr_mp.ddj";
    const float         kDefaultLimit      = 0.1f;
    const float         kHalf              = 0.5f;
    const unsigned char kOpaqueAlpha       = 255;
    const float         kVertexDepth       = 1.0f;
    const float         kVertexRhw         = 0.1f;
}

// (inlined into 0x47F850)
CNIFBothSidesGauge::CNIFBothSidesGauge()   // : CNIFGauge() (0x498610)
{
}

// 0x47F980 (scalar deleting 0x47F960, CNIFTextBoard thunk 0x480160)
CNIFBothSidesGauge::~CNIFBothSidesGauge()
{
    SetRightTexture(LString(""));
    // m_strRightTextureName, then ~CNIFGauge (0x4986F0) - implicit.
}

// 0x47F850
CNIFBothSidesGauge* CNIFBothSidesGauge::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBothSidesGauge));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBothSidesGauge();
}

// 0x47F8C0
void CNIFBothSidesGauge::DestroyObject(CNIFBothSidesGauge* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBothSidesGauge();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x47F830)
void* CNIFBothSidesGauge::GetClassMetadataAddress()
{
    return &g_CNIFBothSidesGaugeRuntimeClass;
}

// slot 1 (0x47F840): the dword at record+0x0C (0x115E05C).
INT_PTR CNIFBothSidesGauge::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBothSidesGaugeRuntimeClass.pParent;
}

// slot 10 (0x47FAC0)
char CNIFBothSidesGauge::OnCreate(int /*nParam*/)
{
    m_pRightTexture = NULL;
    SetLeftTexture(LString(kLeftTexture));
    SetRightTexture(LString(kRightTexture));
    InitBarVertices();
    m_fMinRatio = kDefaultLimit;
    m_fMaxRatio = kDefaultLimit;
    m_fTarget = kHalf;
    return 1;
}

// slot 12 (0x47FC40)
void CNIFBothSidesGauge::UpdateChildrenAndOrder()
{
    CNIFGauge::UpdateChildrenAndOrder();
}

// slot 51 (0x47FBB0)
void CNIFBothSidesGauge::InitBarVertices()
{
    InitVertexUVs();
    static const float s_afU[BAR_VERTICES] = { 0.0f, 1.0f, 1.0f, 0.0f, 0.0f };
    static const float s_afV[BAR_VERTICES] = { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f };
    for ( int i = 0; i < BAR_VERTICES; ++i )
    {
        m_aBarVertices[i].z = kVertexDepth;
        m_aBarVertices[i].rhw = kVertexRhw;
        m_aBarVertices[i].u = s_afU[i];
        m_aBarVertices[i].v = s_afV[i];
    }
}

// slot 41 (0x47FEA0)
void CNIFBothSidesGauge::RebuildGeometry()
{
    CNIFWnd::RebuildGeometry();
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    const float fLeft = (float)rc.left;
    const float fTop = (float)rc.top;
    const float fRight = (float)(rc.left + rc.right);
    const float fBottom = (float)(rc.top + rc.bottom);
    m_aBarVertices[0].x = fLeft;
    m_aBarVertices[0].y = fTop;
    m_aBarVertices[1].x = fRight;
    m_aBarVertices[1].y = fTop;
    m_aBarVertices[2].x = fRight;
    m_aBarVertices[2].y = fBottom;
    m_aBarVertices[3].x = fLeft;
    m_aBarVertices[3].y = fBottom;
    m_aBarVertices[4].x = fLeft;
    m_aBarVertices[4].y = fBottom;
}

// slot 13 (0x47FC50)
int CNIFBothSidesGauge::DispatchEnabledPhases()
{
    if ( m_currentPrimaryTexture )
        DrawPrimaryTexture();

    const float fMaxRatio = 1.0f - m_fMaxRatio;
    if ( m_fTarget > fMaxRatio )
        m_fTarget = fMaxRatio;
    else if ( m_fMinRatio > m_fTarget )
        m_fTarget = m_fMinRatio;
    m_fCurrent = m_fTarget;
    SetAlpha(kOpaqueAlpha);
    // The right edge of the textured quad at the ratio (the original writes it with m_fTarget, then
    // again with the equal m_fCurrent).
    m_aVertices[1].u = m_uvQuad.uTR * m_fCurrent;
    m_aVertices[1].v = m_uvQuad.vTR;
    m_aVertices[2].u = m_uvQuad.uBR * m_fCurrent;
    m_aVertices[2].v = m_uvQuad.vBR;

    if ( m_pRightTexture )
    {
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTexture(0, m_pRightTexture);
        IFDraw::DrawQuadFan(&m_aBarVertices[0]);
        SetAlpha(kOpaqueAlpha);
        SetHorizontalTextureScale(1.0f);
    }
    RebuildGeometry();
    return CNIFGauge::DispatchEnabledPhases();
}

// 0x47FF50
void CNIFBothSidesGauge::SetLeftTexture(LString strName)
{
    SetPrimaryTextureName(strName, 0, 0);
}

// 0x480000
void CNIFBothSidesGauge::SetRightTexture(LString strName)
{
    if ( m_strRightTextureName.size() )
    {
        if ( m_pRightTexture )
            ReleaseCachedTextureByName(m_strRightTextureName);
    }
    else if ( m_pRightTexture )
    {
        m_pRightTexture->Release();
    }
    if ( strName.size() )
    {
        m_pRightTexture = AcquireCachedTextureByName(strName);
        m_strRightTextureName.assign(strName, 0, LString::npos);
    }
    else
    {
        m_strRightTextureName.erase();
        m_pRightTexture = NULL;
    }
}

// 0x4800F0
void CNIFBothSidesGauge::SetValues(int nLeft, int nRight)
{
    if ( nLeft == nRight )
        m_fTarget = kHalf;
    else
        m_fTarget = (float)((double)nLeft / (double)(nRight + nLeft));
}

// 0x480130
void CNIFBothSidesGauge::SetRatioLimits(int nLeftPercent, int nRightPercent)
{
    m_fMinRatio = (float)((double)nLeftPercent / 100.0);
    m_fMaxRatio = (float)((double)nRightPercent / 100.0);
}
