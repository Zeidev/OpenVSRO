#include "CIFGauge.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, g_RStateMgr
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9
#include <math.h>                               // fabs
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9560 (registered near 0xD6A7D1): "CIFGauge", sizeof 0x3B8, base CIFStatic.
SGWndRuntimeClass g_CIFGaugeRuntimeClass("CIFGauge", CIFGauge::CreateObject, CIFGauge::DestroyObject,
                                         &g_CIFStaticRuntimeClass, sizeof(CIFGauge), 0);

namespace
{
    // The text-board alpha of the base bar, the leading part of a change and the settled bar.
    const unsigned char kBaseAlpha    = 64;
    const unsigned char kPendingAlpha = 96;
    const unsigned char kOpaqueAlpha  = 255;
}

// 0x638460
CIFGauge::CIFGauge()
{
    m_fCurrent = 1.0f;
    m_fTarget = 1.0f;
    m_fBase = 1.0f;
    m_dwReserved390 = 0;
    m_fEaseSpeed = 0.0099999998f;
    m_pTexture = NULL;
    m_bShowBase = 0;
}

// 0x638690
CIFGauge::~CIFGauge()
{
    SetBackgroundTexture(LString());
}

// 0x638620
CIFGauge* CIFGauge::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGauge));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGauge();
}

// 0x638AD0
void CIFGauge::DestroyObject(CIFGauge* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGauge();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x638510)
void* CIFGauge::GetClassMetadataAddress()
{
    return &g_CIFGaugeRuntimeClass;
}

// slot 1 (0x638530): the dword at record+0x0C (0xEE956C).
INT_PTR CIFGauge::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGaugeRuntimeClass.pParent;
}

// slot 10 (0x638300)
char CIFGauge::OnCreate(int nParam)
{
    return CIFStatic::OnCreate(nParam);
}

// slot 12 (0x638310)
void CIFGauge::UpdateChildrenAndOrder()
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

// slot 13 (0x6387D0)
int CIFGauge::DispatchEnabledPhases()
{
    if ( m_pTexture )
    {
        m_fExtentMulX = 1.0f;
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
        m_fExtentMulX = m_fBase;
        SetAlpha(kBaseAlpha);
        ScaleHorizontalTextureCoordinates(0, m_fExtentMulX, 0);
        RebuildGeometry();
        CIFStatic::DispatchEnabledPhases();
    }

    if ( m_fTarget == m_fCurrent )
    {
        m_fExtentMulX = m_fCurrent;
        ScaleHorizontalTextureCoordinates(0, m_fExtentMulX, 0);
        SetAlpha(kOpaqueAlpha);
    }
    else
    {
        // The larger fill first, half transparent, then the smaller one opaque over it.
        float fSmaller;
        if ( m_fTarget >= m_fCurrent )
        {
            m_fExtentMulX = m_fTarget;
            fSmaller = m_fCurrent;
        }
        else
        {
            m_fExtentMulX = m_fCurrent;
            fSmaller = m_fTarget;
        }
        SetAlpha(kPendingAlpha);
        ScaleHorizontalTextureCoordinates(0, m_fExtentMulX, 0);
        RebuildGeometry();
        CIFStatic::DispatchEnabledPhases();
        m_fExtentMulX = fSmaller;
        SetAlpha(kOpaqueAlpha);
        ScaleHorizontalTextureCoordinates(0, m_fExtentMulX, 0);
    }
    RebuildGeometry();
    return CIFStatic::DispatchEnabledPhases();
}

// slot 17 (0x638410)
char CIFGauge::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_KEYDOWN )
    {
        if ( pMsg->wParam == '9' )
            m_fTarget = 1.0f;
        else if ( pMsg->wParam == '0' )
            m_fTarget = 0.1f;
    }
    return CIFWnd::DispatchInputTree(pMsg);
}

// 0x638540
void CIFGauge::SetBackgroundTexture(LString strName)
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
