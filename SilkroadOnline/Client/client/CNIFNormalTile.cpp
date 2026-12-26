#include "CNIFNormalTile.h"
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x0115E328: "CNIFNormalTile", sizeof 0x78C, base CNIFTileWnd.
SGWndRuntimeClass g_CNIFNormalTileRuntimeClass("CNIFNormalTile", CNIFNormalTile::CreateObject,
                                              CNIFNormalTile::DestroyObject, &g_CNIFTileWndRuntimeClass,
                                              sizeof(CNIFNormalTile), 0);

// The LoadEdgeTextures slot of each tiling piece.
enum
{
    TILE_FILL         = CNIFTileWnd::EDGE_LEFT,     // the whole cells
    TILE_RIGHT_STRIP  = CNIFTileWnd::EDGE_TOP,      // the right column, cut to the remaining width
    TILE_CORNER_CELL  = CNIFTileWnd::EDGE_RIGHT,    // the bottom-right cell, cut to both
    TILE_BOTTOM_STRIP = CNIFTileWnd::EDGE_BOTTOM,   // the bottom row, cut to the remaining height
};

CNIFNormalTile::CNIFNormalTile()   // : CNIFTileWnd() (0x474800)
{
}

// scalar deleting 0x49BF30 (CNIFTextBoard thunk 0x49C7F0)
CNIFNormalTile::~CNIFNormalTile()
{
    // ~CNIFTileWnd (0x4748C0) - implicit.
}

// 0x49BE80
CNIFNormalTile* CNIFNormalTile::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFNormalTile));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFNormalTile();
}

// 0x49BEF0
void CNIFNormalTile::DestroyObject(CNIFNormalTile* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFNormalTile();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x49BE60)
void* CNIFNormalTile::GetClassMetadataAddress()
{
    return &g_CNIFNormalTileRuntimeClass;
}

// slot 1 (0x49BE70): the dword at record+0x0C (0x115E334).
INT_PTR CNIFNormalTile::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFNormalTileRuntimeClass.pParent;
}

// Part of 0x49BF80.
void CNIFNormalTile::DrawEdgeQuad(int nEdge, float fX0, float fY0, float fX1, float fY1)
{
    SIFVertex* q = m_aEdgeQuad[nEdge];
    q[0].x = fX0; q[0].y = fY0;
    q[1].x = fX1; q[1].y = fY0;
    q[2].x = fX1; q[2].y = fY1;
    q[3].x = fX0; q[3].y = fY1;
    IFDraw::DrawQuadFan(q);
}

// slot 13 (0x49BF80)
int CNIFNormalTile::DispatchEnabledPhases()
{
    // Nothing at all while the cell piece is not loaded.
    if ( !m_apEdgeTex[TILE_FILL] )
        return 0;

    ApplyTextRenderState(0);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);

    // The corner pieces where they stand (skipped when not loaded).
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
    const SIZE& fill = m_aEdgeSize[TILE_FILL];
    const int nCols = rc.right / fill.cx;
    const int nRestX = rc.right % fill.cx;
    const int nRows = rc.bottom / fill.cy;
    const int nRestY = rc.bottom % fill.cy;
    const float fLeft = (float)((double)rc.left - 0.5);
    const float fTop  = (float)((double)rc.top - 0.5);

    // The whole cells, full texture coordinates.
    g_RStateMgr.SetTexture(0, m_apEdgeTex[TILE_FILL]);
    ResetEdgeTextureCoordinates();
    for ( int nRow = 0; nRow < nRows; ++nRow )
    {
        for ( int nCol = 0; nCol < nCols; ++nCol )
        {
            DrawEdgeQuad(TILE_FILL,
                         (float)((double)(nCol * fill.cx) + fLeft), (float)((double)(nRow * fill.cy) + fTop),
                         (float)(fLeft + (double)(fill.cx * (nCol + 1))),
                         (float)(fTop + (double)(fill.cy * (nRow + 1))));
        }
    }

    // The right column: the strip piece cut to the remaining width. The original places it with the
    // strip piece's own size (column start nCols * strip width, rows of the strip height), not the
    // fill piece's; the two are the same in the shipped frames.
    const SIZE& strip = m_aEdgeSize[TILE_RIGHT_STRIP];
    g_RStateMgr.SetTexture(0, m_apEdgeTex[TILE_RIGHT_STRIP]);
    if ( nRestX )
    {
        const float fRestX = (float)nRestX;
        for ( int nRow = 0; nRow < nRows; ++nRow )
        {
            SIFVertex* q = m_aEdgeQuad[TILE_RIGHT_STRIP];
            const float fU = (float)(fRestX / (double)strip.cx);
            q[1].u = fU; q[1].v = 0.0f;
            q[2].u = fU; q[2].v = 1.0f;
            const double dX0 = (double)(nCols * strip.cx) + fLeft;
            DrawEdgeQuad(TILE_RIGHT_STRIP,
                         (float)dX0, (float)((double)(nRow * strip.cy) + fTop),
                         (float)(dX0 + fRestX), (float)(fTop + (double)(strip.cy * (nRow + 1))));
        }
    }

    // The bottom row: the bottom piece cut to the remaining height, in columns of the right strip
    // piece's width starting at row nRows of its height (as the original).
    const SIZE& bottom = m_aEdgeSize[TILE_BOTTOM_STRIP];
    g_RStateMgr.SetTexture(0, m_apEdgeTex[TILE_BOTTOM_STRIP]);
    if ( nRestY )
    {
        const float fRestY = (float)nRestY;
        for ( int nCol = 0; nCol < nCols; ++nCol )
        {
            SIFVertex* q = m_aEdgeQuad[TILE_BOTTOM_STRIP];
            const float fV = (float)(fRestY / (double)bottom.cy);
            q[2].u = 1.0f; q[2].v = fV;
            q[3].u = 0.0f; q[3].v = fV;
            const double dY0 = (double)(nRows * strip.cy) + fTop;
            DrawEdgeQuad(TILE_BOTTOM_STRIP,
                         (float)((double)(nCol * strip.cx) + fLeft), (float)dY0,
                         (float)(fLeft + (double)(strip.cx * (nCol + 1))), (float)(dY0 + fRestY));
        }
    }

    // The bottom-right cell: the corner piece cut to both remainders (u by its own width, v by the
    // bottom piece's height; x from the bottom piece's width, y from the strip piece's height).
    g_RStateMgr.SetTexture(0, m_apEdgeTex[TILE_CORNER_CELL]);
    if ( nRestX && nRestY )
    {
        SIFVertex* q = m_aEdgeQuad[TILE_CORNER_CELL];
        const float fRestX = (float)nRestX;
        const float fRestY = (float)nRestY;
        const float fU = (float)(fRestX / (double)m_aEdgeSize[TILE_CORNER_CELL].cx);
        const float fV = (float)(fRestY / (double)bottom.cy);
        q[0].u = 0.0f; q[0].v = 0.0f;
        q[1].u = fU;   q[1].v = 0.0f;
        q[2].u = fU;   q[2].v = fV;
        q[3].u = 0.0f; q[3].v = fV;
        const double dX0 = (double)(nCols * bottom.cx) + fLeft;
        const double dY0 = (double)(nRows * strip.cy) + fTop;
        DrawEdgeQuad(TILE_CORNER_CELL, (float)dX0, (float)dY0, (float)(dX0 + fRestX), (float)(dY0 + fRestY));
    }

    // Alpha op / alpha arg1 of stage 0 back to D3DTOP_SELECTARG1 / D3DTA_TEXTURE (2).
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    return 0;
}
