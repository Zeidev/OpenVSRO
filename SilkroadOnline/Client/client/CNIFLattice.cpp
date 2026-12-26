#include "CNIFLattice.h"
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x0115E348: "CNIFLattice", sizeof 0x78C, base CNIFTileWnd.
SGWndRuntimeClass g_CNIFLatticeRuntimeClass("CNIFLattice", CNIFLattice::CreateObject, CNIFLattice::DestroyObject,
                                            &g_CNIFTileWndRuntimeClass, sizeof(CNIFLattice), 0);

CNIFLattice::CNIFLattice()   // : CNIFTileWnd() (0x474800)
{
}

// scalar deleting 0x49C8D0 (CNIFTextBoard thunk 0x49D140)
CNIFLattice::~CNIFLattice()
{
    // ~CNIFTileWnd (0x4748C0) - implicit.
}

// 0x49C820
CNIFLattice* CNIFLattice::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFLattice));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFLattice();
}

// 0x49C890
void CNIFLattice::DestroyObject(CNIFLattice* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFLattice();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x49C800)
void* CNIFLattice::GetClassMetadataAddress()
{
    return &g_CNIFLatticeRuntimeClass;
}

// slot 1 (0x49C810): the dword at record+0x0C (0x115E354).
INT_PTR CNIFLattice::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFLatticeRuntimeClass.pParent;
}

// slot 50 (0x49D030)
void CNIFLattice::LoadFrameTextures(LString strPath)
{
    LoadCornerTextures(strPath + "left_up.ddj", strPath + "right_up.ddj", strPath + "right_down.ddj",
                       strPath + "left_down.ddj");
}

// Part of 0x49C920.
void CNIFLattice::DrawLatticeCell(int nCorner, int nCol, int nRow, float fLeft, float fTop)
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

// slot 13 (0x49C920)
int CNIFLattice::DispatchEnabledPhases()
{
    ApplyTextRenderState(0);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);

    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    const float fLeft = (float)((double)rc.left - 0.5);
    const float fTop  = (float)((double)rc.top - 0.5);
    // The lattice is cut in cells of the top-left piece's size; unlike CIFLattice at least one
    // column and one row.
    int nCols = rc.right / m_aCornerSize[CORNER_TOP_LEFT].cx;
    int nRows = rc.bottom / m_aCornerSize[CORNER_TOP_LEFT].cy;
    if ( nCols < 1 )
        nCols = 1;
    if ( nRows < 1 )
        nRows = 1;

    // The inner cells: every cell but the last column and row.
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

    // Alpha op / alpha arg1 of stage 0 back to D3DTOP_SELECTARG1 / D3DTA_TEXTURE (2).
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    return 0;
}
