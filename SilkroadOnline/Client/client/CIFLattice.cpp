#include "CIFLattice.h"
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EECB34: "CIFLattice", sizeof 0x7B0, base CIFTileWnd.
SGWndRuntimeClass g_CIFLatticeRuntimeClass("CIFLattice", CIFLattice::CreateObject, CIFLattice::DestroyObject,
                                           &g_CIFTileWndRuntimeClass, sizeof(CIFLattice), 0);

// 0x8163B0
CIFLattice::CIFLattice()   // : CIFTileWnd() (0x81AB10)
{
}

// 0x8163E0 (scalar deleting 0x816490, CTextBoard thunk 0x816400)
CIFLattice::~CIFLattice()
{
    // ~CIFTileWnd (0x81B490) - implicit.
}

// 0x816420
CIFLattice* CIFLattice::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFLattice));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFLattice();
}

// 0x816390
void CIFLattice::DestroyObject(CIFLattice* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFLattice();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x8163D0)
void* CIFLattice::GetClassMetadataAddress()
{
    return &g_CIFLatticeRuntimeClass;
}

// slot 1 (0x816410): the dword at record+0x0C (0xEECB40).
INT_PTR CIFLattice::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFLatticeRuntimeClass.pParent;
}

// slot 49 (0x8164B0)
void CIFLattice::LoadFrameTextures(LString strPath)
{
    LoadCornerTextures(strPath + "left_up.ddj", strPath + "right_up.ddj", strPath + "right_down.ddj",
                       strPath + "left_down.ddj");
}

// Part of 0x8165A0.
void CIFLattice::DrawLatticeCell(int nCorner, int nCol, int nRow, float fLeft, float fTop)
{
    SIFVertex* q = m_aCornerQuad[nCorner];
    const SIZE& size = m_aCornerSize[nCorner];
    float fX0 = (float)((double)(nCol * size.cx) + fLeft);
    float fY0 = (float)((double)(nRow * size.cy) + fTop);
    float fX1 = (float)(fLeft + (double)(size.cx * (nCol + 1)));
    float fY1 = (float)(fTop + (double)(size.cy * (nRow + 1)));
    q[0].x = fX0; q[0].y = fY0;
    q[1].x = fX1; q[1].y = fY0;
    q[2].x = fX1; q[2].y = fY1;
    q[3].x = fX0; q[3].y = fY1;
    IFDraw::DrawQuadFan(q);
}

// slot 13 (0x8165A0)
int CIFLattice::DispatchEnabledPhases()
{
    ApplyTextureFactor(0);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);

    // The four corner quads where the last frame (or RebuildGeometry) left them; unlike CIFFrame the
    // texture is bound even when it is empty.
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        g_RStateMgr.SetTexture(0, m_apCornerTex[i]);
        IFDraw::DrawQuadFan(m_aCornerQuad[i]);
    }

    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    // The lattice is cut in cells of the top-left piece's size.
    const int nCols = rc.right / m_aCornerSize[CORNER_TOP_LEFT].cx;
    const int nRows = rc.bottom / m_aCornerSize[CORNER_TOP_LEFT].cy;
    const float fLeft = (float)((double)rc.left - 0.5);
    const float fTop  = (float)((double)rc.top - 0.5);

    // The inner cells: every cell but the last column and row. The last column / row index is what
    // the loops stop at (0 when there is at most one column / row).
    g_RStateMgr.SetTexture(0, m_apCornerTex[CORNER_TOP_LEFT]);
    int nLastCol = 0;
    int nLastRow = 0;
    for ( ; nLastRow < nRows - 1; ++nLastRow )
    {
        for ( nLastCol = 0; nLastCol < nCols - 1; ++nLastCol )
            DrawLatticeCell(CORNER_TOP_LEFT, nLastCol, nLastRow, fLeft, fTop);
    }

    // The last column (top-right piece), down every row but the last.
    g_RStateMgr.SetTexture(0, m_apCornerTex[CORNER_TOP_RIGHT]);
    for ( int nRow = 0; nRow < nRows - 1; ++nRow )
        DrawLatticeCell(CORNER_TOP_RIGHT, nLastCol, nRow, fLeft, fTop);

    // The last row (bottom-left piece), along every column but the last.
    g_RStateMgr.SetTexture(0, m_apCornerTex[CORNER_BOTTOM_LEFT]);
    for ( int nCol = 0; nCol < nCols - 1; ++nCol )
        DrawLatticeCell(CORNER_BOTTOM_LEFT, nCol, nLastRow, fLeft, fTop);

    // The last cell (bottom-right piece).
    g_RStateMgr.SetTexture(0, m_apCornerTex[CORNER_BOTTOM_RIGHT]);
    DrawLatticeCell(CORNER_BOTTOM_RIGHT, nLastCol, nLastRow, fLeft, fTop);

    RestoreTextureAlphaModes();
    return 0;
}
