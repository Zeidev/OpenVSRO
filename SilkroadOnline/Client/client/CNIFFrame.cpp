#include "CNIFFrame.h"
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x0115DF28 (registered at 0xD64680): "CNIFFrame", sizeof 0x78C, base CNIFTileWnd.
SGWndRuntimeClass g_CNIFFrameRuntimeClass("CNIFFrame", CNIFFrame::CreateObject, CNIFFrame::DestroyObject,
                                          &g_CNIFTileWndRuntimeClass, sizeof(CNIFFrame), 0);

// 0x473600
CNIFFrame::CNIFFrame()   // : CNIFTileWnd() (0x474800)
{
}

// 0x473650 (scalar deleting 0x473620, CNIFTextBoard thunk 0x474740)
CNIFFrame::~CNIFFrame()
{
    // ~CNIFTileWnd (0x4748C0) - implicit.
}

// 0x473570
CNIFFrame* CNIFFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFFrame();
}

// 0x4735E0
void CNIFFrame::DestroyObject(CNIFFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFFrame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x473550)
void* CNIFFrame::GetClassMetadataAddress()
{
    return &g_CNIFFrameRuntimeClass;
}

// slot 1 (0x473560): the dword at record+0x0C (0x115DF34).
INT_PTR CNIFFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFFrameRuntimeClass.pParent;
}

// slot 10 (0x473670): the inlined CNIFTileWnd::OnCreate body, run twice (harmless redundancy).
char CNIFFrame::OnCreate(int /*nParam*/)
{
    InitializeTextures();
    m_bTileFlag = 0;
    InitializeTextures();
    m_bTileFlag = 0;
    return 1;
}

// slot 50 (0x4745A0)
void CNIFFrame::LoadFrameTextures(LString strPath)
{
    LoadCornerTextures(strPath + "left_up.ddj", strPath + "right_up.ddj", strPath + "right_down.ddj",
                       strPath + "left_down.ddj");
    LoadEdgeTextures(strPath + "left_side.ddj", strPath + "mid_up.ddj", strPath + "right_side.ddj",
                     strPath + "mid_down.ddj");
}

// slot 13 (0x4736A0)
int CNIFFrame::DispatchEnabledPhases()
{
    ApplyTextRenderState(0);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);

    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        if ( m_apCornerTex[i] )
        {
            g_RStateMgr.SetTexture(0, m_apCornerTex[i]);
            IFDraw::DrawQuadFan(m_aCornerQuad[i]);
        }
    }

    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    float fLeft   = (float)((double)rc.left - 0.5);
    float fRight  = (float)((double)(rc.left + rc.right) - 0.5);
    float fTop    = (float)((double)rc.top - 0.5);
    float fBottom = (float)((double)(rc.top + rc.bottom) - 0.5);

    const SIZE& tl = m_aCornerSize[CORNER_TOP_LEFT];
    const SIZE& tr = m_aCornerSize[CORNER_TOP_RIGHT];
    const SIZE& br = m_aCornerSize[CORNER_BOTTOM_RIGHT];
    const SIZE& bl = m_aCornerSize[CORNER_BOTTOM_LEFT];

    // Top: between the top corners, edge-height band at the top.
    if ( m_apEdgeTex[EDGE_TOP] )
        DrawEdgeTiles(EDGE_TOP, false, fTop, (float)(fTop + (double)m_aEdgeSize[EDGE_TOP].cy),
                      tl.cx + (double)fLeft, rc.right - tr.cx - tl.cx, m_aEdgeSize[EDGE_TOP].cx);
    // Bottom: between the bottom corners, edge-height band at the bottom.
    if ( m_apEdgeTex[EDGE_BOTTOM] )
        DrawEdgeTiles(EDGE_BOTTOM, false, (float)(fBottom - (double)m_aEdgeSize[EDGE_BOTTOM].cy), fBottom,
                      bl.cx + (double)fLeft, rc.right - br.cx - bl.cx, m_aEdgeSize[EDGE_BOTTOM].cx);
    // Left: between the left corners, edge-width band at the left.
    if ( m_apEdgeTex[EDGE_LEFT] )
        DrawEdgeTiles(EDGE_LEFT, true, fLeft, (float)(m_aEdgeSize[EDGE_LEFT].cx + (double)fLeft),
                      tl.cy + (double)fTop, rc.bottom - bl.cy - tl.cy, m_aEdgeSize[EDGE_LEFT].cy);
    // Right: between the right corners, edge-width band at the right.
    if ( m_apEdgeTex[EDGE_RIGHT] )
        DrawEdgeTiles(EDGE_RIGHT, true, (float)(fRight - (double)m_aEdgeSize[EDGE_RIGHT].cx), fRight,
                      tr.cy + (double)fTop, rc.bottom - br.cy - tr.cy, m_aEdgeSize[EDGE_RIGHT].cy);

    // Alpha op / alpha arg1 of stage 0 back to D3DTOP_SELECTARG1 / D3DTA_TEXTURE (2).
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    return 0;
}

// Part of 0x4736A0: draw edge nEdge as whole tiles of nTileLength along nSpan pixels from dAlongStart
// (x for a horizontal edge, y for a vertical one), spanning fAcrossFrom..fAcrossTo across the side,
// then one tile cut to the remaining length (its texture coordinates scaled to match).
void CNIFFrame::DrawEdgeTiles(int nEdge, bool bVertical, float fAcrossFrom, float fAcrossTo,
                              double dAlongStart, int nSpan, int nTileLength)
{
    SIFVertex* q = m_aEdgeQuad[nEdge];
    int nTiles = nSpan / nTileLength;
    int nRest = nSpan % nTileLength;

    // A cut tile last frame left scaled coordinates on the far side: restore the full tile first.
    if ( nRest )
    {
        if ( bVertical ) { q[2].u = 1.0f; q[2].v = 1.0f; q[3].u = 0.0f; q[3].v = 1.0f; }
        else             { q[1].u = 1.0f; q[1].v = 0.0f; q[2].u = 1.0f; q[2].v = 1.0f; }
    }
    g_RStateMgr.SetTexture(0, m_apEdgeTex[nEdge]);

    int nTile = 0;
    for ( ; nTile < nTiles; ++nTile )
    {
        float fFrom = (float)(nTile * nTileLength + dAlongStart);
        float fTo   = (float)(dAlongStart + (nTile + 1) * nTileLength);
        if ( bVertical )
        {
            q[0].x = fAcrossFrom; q[0].y = fFrom;
            q[1].x = fAcrossTo;   q[1].y = fFrom;
            q[2].x = fAcrossTo;   q[2].y = fTo;
            q[3].x = fAcrossFrom; q[3].y = fTo;
        }
        else
        {
            q[0].x = fFrom; q[0].y = fAcrossFrom;
            q[1].x = fTo;   q[1].y = fAcrossFrom;
            q[2].x = fTo;   q[2].y = fAcrossTo;
            q[3].x = fFrom; q[3].y = fAcrossTo;
        }
        IFDraw::DrawQuadFan(q);
    }

    if ( nRest )
    {
        float fRest = (float)nRest;
        float fPart = (float)(fRest / (double)nTileLength);
        double dFrom = dAlongStart + (double)(nTile * nTileLength);
        float fFrom = (float)dFrom;
        float fTo   = (float)(dFrom + fRest);
        if ( bVertical )
        {
            q[2].u = 1.0f; q[2].v = fPart; q[3].u = 0.0f; q[3].v = fPart;
            q[0].x = fAcrossFrom; q[0].y = fFrom;
            q[1].x = fAcrossTo;   q[1].y = fFrom;
            q[2].x = fAcrossTo;   q[2].y = fTo;
            q[3].x = fAcrossFrom; q[3].y = fTo;
        }
        else
        {
            q[1].u = fPart; q[1].v = 0.0f; q[2].u = fPart; q[2].v = 1.0f;
            q[0].x = fFrom; q[0].y = fAcrossFrom;
            q[1].x = fTo;   q[1].y = fAcrossFrom;
            q[2].x = fTo;   q[2].y = fAcrossTo;
            q[3].x = fFrom; q[3].y = fAcrossTo;
        }
        IFDraw::DrawQuadFan(q);
    }
}
