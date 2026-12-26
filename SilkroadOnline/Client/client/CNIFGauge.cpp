#include "CNIFGauge.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, g_RStateMgr
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9
#include <math.h>                               // fabs
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E280 (registered near 0xD64E31): "CNIFGauge", sizeof 0x3A0, base CNIFStatic.
SGWndRuntimeClass g_CNIFGaugeRuntimeClass("CNIFGauge", CNIFGauge::CreateObject, CNIFGauge::DestroyObject,
                                          &g_CNIFStaticRuntimeClass, sizeof(CNIFGauge), 0);

namespace
{
    // The text-board alpha of the base bar, the leading part of a change and the settled bar.
    const unsigned char kBaseAlpha    = 64;
    const unsigned char kPendingAlpha = 96;
    const unsigned char kOpaqueAlpha  = 255;
}

// 0x498610
CNIFGauge::CNIFGauge()
{
    m_fCurrent = 1.0f;
    m_fTarget = 1.0f;
    m_fBase = 1.0f;
    m_dwReserved378 = 0;
    m_fEaseSpeed = 0.0099999998f;
    m_pTexture = NULL;
    m_bShowBase = 0;
}

// 0x4986F0
CNIFGauge::~CNIFGauge()
{
    SetBackgroundTexture(LString());
}

// 0x498580
CNIFGauge* CNIFGauge::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGauge));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGauge();
}

void CNIFGauge::DestroyObject(CNIFGauge* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGauge();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x498560)
void* CNIFGauge::GetClassMetadataAddress()
{
    return &g_CNIFGaugeRuntimeClass;
}

// slot 1 (0x498570): the dword at record+0x0C (0x115E28C).
INT_PTR CNIFGauge::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGaugeRuntimeClass.pParent;
}

// slot 10 (0x498840)
char CNIFGauge::OnCreate(int)
{
    return 1;
}

// slot 12 (0x498850)
void CNIFGauge::UpdateChildrenAndOrder()
{
    if ( m_fTarget < m_fCurrent )
    {
        m_fCurrent = (float)(m_fCurrent - fabs(m_fTarget - m_fCurrent) * 10.0 * m_fEaseSpeed);
        if ( m_fTarget >= m_fCurrent )
            m_fCurrent = m_fTarget;
    }
    else if ( m_fTarget > m_fCurrent )
    {
        m_fCurrent = (float)(fabs(m_fTarget - m_fCurrent) * 10.0 * m_fEaseSpeed + m_fCurrent);
        if ( m_fTarget <= m_fCurrent )
            m_fCurrent = m_fTarget;
    }
    if ( m_fCurrent > 1.0f )
        m_fCurrent = 1.0f;
    if ( m_fTarget > 1.0f )
        m_fTarget = 1.0f;
}

// slot 13 (0x498960)
int CNIFGauge::DispatchEnabledPhases()
{
    if ( m_pTexture )
    {
        m_fScaleX = 1.0f;
        RebuildGeometry();
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTexture(0, m_pTexture);
        IFDraw::DrawQuadFan(&m_aVertices[0]);
    }
    if ( m_fCurrent > 1.0f )
        m_fCurrent = 1.0f;
    if ( m_fTarget > 1.0f )
        m_fTarget = 1.0f;

    if ( m_bShowBase )
    {
        m_fScaleX = m_fBase;
        SetAlpha(kBaseAlpha);
        SetHorizontalTextureScale(m_fScaleX);
        RebuildGeometry();
        CNIFStatic::DispatchEnabledPhases();
    }

    if ( m_fTarget == m_fCurrent )
    {
        m_fScaleX = m_fCurrent;
        SetHorizontalTextureScale(m_fScaleX);
        SetAlpha(kOpaqueAlpha);
    }
    else
    {
        // The larger fill first, half transparent, then the smaller one opaque over it.
        float fSmaller;
        if ( m_fTarget >= m_fCurrent )
        {
            m_fScaleX = m_fTarget;
            fSmaller = m_fCurrent;
        }
        else
        {
            m_fScaleX = m_fCurrent;
            fSmaller = m_fTarget;
        }
        SetAlpha(kPendingAlpha);
        SetHorizontalTextureScale(m_fScaleX);
        RebuildGeometry();
        CNIFStatic::DispatchEnabledPhases();
        m_fScaleX = fSmaller;
        SetAlpha(kOpaqueAlpha);
        SetHorizontalTextureScale(m_fScaleX);
    }
    RebuildGeometry();
    return CNIFStatic::DispatchEnabledPhases();
}

// slot 17 (0x498C20)
char CNIFGauge::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_KEYDOWN )
    {
        if ( pMsg->wParam == '9' )
            m_fTarget = 1.0f;
        else if ( pMsg->wParam == '0' )
            m_fTarget = 0.1f;
    }
    return CNIFWnd::DispatchInputTree(pMsg);
}

// 0x498C60
void CNIFGauge::SetBackgroundTexture(LString strName)
{
    if ( m_strTextureName.size() )
    {
        if ( m_pTexture )
            ReleaseCachedTextureByName(m_strTextureName);
    }
    else if ( m_pTexture )
    {
        m_pTexture->Release();
    }
    if ( strName.size() )
    {
        m_pTexture = AcquireCachedTextureByName(strName);
        m_strTextureName.assign(strName, 0, LString::npos);
    }
    else
    {
        m_strTextureName.erase();
        m_pTexture = NULL;
    }
}
