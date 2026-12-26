#include "CIFDecoratedStatic.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds, the quad draw,
                                                // RestoreTextureAlphaModes
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <d3d9.h>                               // D3DSURFACE_DESC

// --- runtime-class record ---
// 0x00EE94F8 (registered at 0xD6A6D0): "CIFDecoratedStatic", sizeof 0x420, base CIFStatic.
SGWndRuntimeClass g_CIFDecoratedStaticRuntimeClass("CIFDecoratedStatic", CIFDecoratedStatic::CreateObject,
                                                   CIFDecoratedStatic::DestroyObject,
                                                   &g_CIFStaticRuntimeClass,
                                                   sizeof(CIFDecoratedStatic), 0);

namespace
{
    const int    DEFAULT_CELL      = 32;     // ctor cell size
    const double SHEET_CELL        = 16.0;   // the default sheet: 16 x 16 pixel cells ...
    const int    SHEET_COLUMNS     = 8;      // ... 8 per row

    // Texture coordinates of the quad (TL, TR, BR, BL) over u0..u1 / v0..v1.
    void SetQuadUVs(SIFVertex* q, float u0, float v0, float u1, float v1)
    {
        q[0].u = u0; q[0].v = v0;
        q[1].u = u1; q[1].v = v0;
        q[2].u = u1; q[2].v = v1;
        q[3].u = u0; q[3].v = v1;
    }
}

// 0x634350
CIFDecoratedStatic::CIFDecoratedStatic()   // : CIFStatic() (0x64D5F0), m_strDecoTextureName (empty)
{
    SetCellGrid(0);
    SetFlag39D(0);
    m_cellSize.cx = DEFAULT_CELL;
    m_cellSize.cy = DEFAULT_CELL;
    m_bPulseRising = 1;
    m_bConsumeMouse = 1;
    m_pDecoTexture = NULL;
    m_dwFrame = (DWORD)-1;
    m_bFollowGeometry = 0;
    m_byPulseAlpha = 0;
}

// 0x634550 (scalar deleting 0x634620, CTextBoard thunk 0x6343E0)
CIFDecoratedStatic::~CIFDecoratedStatic()
{
    SetDecorationTexture(LString(""));
    // The name string, then ~CIFStatic (0x64D690) - implicit.
}

// 0x634400
CIFDecoratedStatic* CIFDecoratedStatic::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDecoratedStatic));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDecoratedStatic();
}

// 0x6338F0
void CIFDecoratedStatic::DestroyObject(CIFDecoratedStatic* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDecoratedStatic();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6343D0)
void* CIFDecoratedStatic::GetClassMetadataAddress()
{
    return &g_CIFDecoratedStaticRuntimeClass;
}

// slot 1 (0x6343F0): the dword at record+0x0C (0xEE9504).
INT_PTR CIFDecoratedStatic::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDecoratedStaticRuntimeClass.pParent;
}

// slot 5 (0x633930)
void CIFDecoratedStatic::OnTimer(DWORD /*dwTimerId*/)
{
}

// slot 10 (0x633C80)
char CIFDecoratedStatic::OnCreate(int /*nParam*/)
{
    CopyDecorationVertices();
    SetBlendMode(BLEND_NORMAL);
    return 1;
}

// slot 12 (0x633920)
void CIFDecoratedStatic::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
}

// slot 13 (0x634640)
int CIFDecoratedStatic::DispatchEnabledPhases()
{
    int nResult = CIFStatic::DispatchEnabledPhases();
    if ( !m_pDecoTexture )
        return nResult;

    switch ( m_byBlendMode )
    {
    case BLEND_NORMAL:
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        ApplyTextureFactor(0);
        g_RStateMgr.SetTexture(0, m_pDecoTexture);
        IFDraw::DrawQuadFan(m_aDecoVertices);
        RestoreTextureAlphaModes();
        break;

    case BLEND_ADDITIVE:
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
        g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        g_RStateMgr.SetTexture(0, m_pDecoTexture);
        ApplyTextureFactor(0);
        IFDraw::DrawQuadFan(m_aDecoVertices);
        RestoreTextureAlphaModes();
        g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        break;

    case BLEND_PULSE:
    {
        if ( !m_dwPulsePeriod )
            return nResult;
        // This frame's share of a 0 -> 255 sweep (a frame longer than the period counts as one period).
        DWORD dwElapsed = g_dwElapsedTime;
        if ( dwElapsed >= m_dwPulsePeriod )
            dwElapsed = m_dwPulsePeriod;
        const int nStep = (int)((double)dwElapsed * 255.0 / (double)m_dwPulsePeriod);
        if ( m_bPulseRising )
        {
            const int nAlpha = nStep + m_byPulseAlpha;
            if ( nAlpha >= 255 )
            {
                m_bPulseRising = 0;
                m_byPulseAlpha = 255;
            }
            else
            {
                m_byPulseAlpha = (BYTE)nAlpha;
            }
        }
        else
        {
            const int nAlpha = m_byPulseAlpha - nStep;
            if ( nAlpha < 0 )
            {
                m_bPulseRising = 1;
                m_byPulseAlpha = 0;
            }
            else
            {
                m_byPulseAlpha = (BYTE)nAlpha;
            }
        }
        // Drawn at the pulse alpha; the window's alpha is put back afterwards.
        const BYTE bySavedAlpha = GetAlpha();
        m_currentAlpha = m_byPulseAlpha;
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        ApplyTextureFactor(0);
        g_RStateMgr.SetTexture(0, m_pDecoTexture);
        IFDraw::DrawQuadFan(m_aDecoVertices);
        RestoreTextureAlphaModes();
        m_currentAlpha = bySavedAlpha;
        break;
    }
    }
    return nResult;
}

// slot 41 (0x633BD0)
void CIFDecoratedStatic::RebuildGeometry()
{
    CIFWnd::RebuildGeometry();
    if ( !m_bFollowGeometry )
        return;
    for ( int i = 0; i < 4; ++i )
    {
        m_aDecoVertices[i].x = m_aVertices[i].x;
        m_aDecoVertices[i].y = m_aVertices[i].y;
        m_aDecoVertices[i].z = m_aVertices[i].z;
    }
}

// slot 52 (0x633BB0)
char CIFDecoratedStatic::VirtualHook52()
{
    return 0;
}

// 0x633990
void CIFDecoratedStatic::CopyDecorationVertices()
{
    for ( int i = 0; i < 4; ++i )
        m_aDecoVertices[i] = m_aVertices[i];
}

// 0x633CA0
void CIFDecoratedStatic::UpdateDecorationUVs()
{
    // Follow the label when its quad moved (the whole quad, texture coordinates included).
    if ( m_aDecoVertices[0].x != m_aVertices[0].x || m_aDecoVertices[0].y != m_aVertices[0].y )
        CopyDecorationVertices();

    if ( m_bCellGrid )
    {
        if ( !m_pDecoTexture )
            return;
        D3DSURFACE_DESC desc;
        m_pDecoTexture->GetLevelDesc(0, &desc);
        const float fCount = (float)m_dwFrameCount;
        const int nFrame = (int)((float)((double)m_dwFrame / fCount * fCount));
        const int nColumns = (int)desc.Width / m_cellSize.cx;
        const int nColumn = nFrame % nColumns;
        const int nRow = nFrame / nColumns;
        const float fWidth = (float)desc.Width;
        const float fHeight = (float)desc.Height;
        SetQuadUVs(m_aDecoVertices,
                   (float)((double)m_cellSize.cx * (float)nColumn / fWidth),
                   (float)((double)m_cellSize.cy * (float)nRow / fHeight),
                   (float)((double)m_cellSize.cx * (float)(nColumn + 1) / fWidth),
                   (float)((double)m_cellSize.cy * (float)(nRow + 1) / fHeight));
        return;
    }

    if ( m_dwFrameCount == 1 )
    {
        SetQuadUVs(m_aDecoVertices, 0.0f, 0.0f, 1.0f, 1.0f);
        return;
    }
    if ( !m_pDecoTexture )
        return;
    // The default sheet: frame index scaled over count - 1 frames, 16 x 16 cells 8 per row.
    D3DSURFACE_DESC desc;
    m_pDecoTexture->GetLevelDesc(0, &desc);
    const int nFrame = (int)((double)m_dwFrame / (double)m_dwFrameCount * (double)(m_dwFrameCount - 1));
    const int nColumn = nFrame % SHEET_COLUMNS;
    const int nRow = nFrame / SHEET_COLUMNS;
    const float fWidth = (float)desc.Width;
    const double dHeight = (double)desc.Height;
    SetQuadUVs(m_aDecoVertices,
               (float)((double)nColumn * SHEET_CELL / fWidth),
               (float)((double)nRow * SHEET_CELL / dHeight),
               (float)((double)(nColumn + 1) * SHEET_CELL / fWidth),
               (float)(SHEET_CELL * (double)(nRow + 1) / dHeight));
}

// 0x634300
void CIFDecoratedStatic::AdvanceFrame()
{
    if ( ++m_dwFrame >= m_dwFrameCount )
        m_dwFrame = 0;
    UpdateDecorationUVs();
}

// 0x634330
void CIFDecoratedStatic::SetDecorationProgress(DWORD dwFrame)
{
    m_dwFrame = dwFrame;
    UpdateDecorationUVs();
}

// 0x634470
void CIFDecoratedStatic::SetDecorationTexture(LString strName)
{
    // The previous picture: a cached one by its name, else (set directly) its own reference.
    if ( m_strDecoTextureName.size() )
    {
        if ( m_pDecoTexture )
            ReleaseCachedTextureByName(m_strDecoTextureName);
    }
    else if ( m_pDecoTexture )
    {
        m_pDecoTexture->Release();
    }

    if ( strName.size() )
    {
        m_pDecoTexture = AcquireCachedTextureByName(strName);
        m_strDecoTextureName.assign(strName, 0, LString::npos);
    }
    else
    {
        m_strDecoTextureName.clear();
        m_pDecoTexture = NULL;
    }
}
