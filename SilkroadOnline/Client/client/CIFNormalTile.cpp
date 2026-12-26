#include "CIFNormalTile.h"
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EECB74: "CIFNormalTile", sizeof 0x7B0, base CIFTileWnd.
SGWndRuntimeClass g_CIFNormalTileRuntimeClass("CIFNormalTile", CIFNormalTile::CreateObject,
                                              CIFNormalTile::DestroyObject, &g_CIFTileWndRuntimeClass,
                                              sizeof(CIFNormalTile), 0);

// The LoadEdgeTextures slot of each tiling piece.
enum
{
    TILE_FILL         = CIFTileWnd::EDGE_LEFT,     // the whole cells
    TILE_RIGHT_STRIP  = CIFTileWnd::EDGE_TOP,      // the right column, cut to the remaining width
    TILE_CORNER_CELL  = CIFTileWnd::EDGE_RIGHT,    // the bottom-right cell, cut to both
    TILE_BOTTOM_STRIP = CIFTileWnd::EDGE_BOTTOM,   // the bottom row, cut to the remaining height
};

// 0x817320
CIFNormalTile::CIFNormalTile()   // : CIFTileWnd() (0x81AB10)
{
}

// 0x817360 (scalar deleting 0x817420)
CIFNormalTile::~CIFNormalTile()
{
    // ~CIFTileWnd (0x81B490) - implicit.
}

// 0x8173B0
CIFNormalTile* CIFNormalTile::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNormalTile));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNormalTile();
}

// 0x817300
void CIFNormalTile::DestroyObject(CIFNormalTile* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNormalTile();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x817340)
void* CIFNormalTile::GetClassMetadataAddress()
{
    return &g_CIFNormalTileRuntimeClass;
}

// slot 1 (0x8173A0): the dword at record+0x0C (0xEECB80).
INT_PTR CIFNormalTile::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNormalTileRuntimeClass.pParent;
}

// slot 10 (0x817380)
char CIFNormalTile::OnCreate(int nParam)
{
    CIFTileWnd::OnCreate(nParam);
    return 1;
}

// slot 27 (0x817350)
char CIFNormalTile::DefaultAccept()
{
    return 0;
}

// Part of 0x817440.
void CIFNormalTile::DrawEdgeQuad(int nEdge, float fX0, float fY0, float fX1, float fY1)
{
    SIFVertex* q = m_aEdgeQuad[nEdge];
    q[0].x = fX0; q[0].y = fY0;
    q[1].x = fX1; q[1].y = fY0;
    q[2].x = fX1; q[2].y = fY1;
    q[3].x = fX0; q[3].y = fY1;
    IFDraw::DrawQuadFan(q);
}

// slot 13 (0x817440)
int CIFNormalTile::DispatchEnabledPhases()
{
    ApplyTextureFactor(0);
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

    RestoreTextureAlphaModes();
    return 0;
}
