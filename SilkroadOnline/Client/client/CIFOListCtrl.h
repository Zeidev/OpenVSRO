#pragma once

#include <windows.h>          // RECT
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LVector / LString / LWString
#include "CIFWnd.h"
#include "SIFVertex.h"

class CIFListCtrl;

// CIFOListCtrl (RTTI .?AVCIFOListCtrl@@): a multi-column list (the title screen's server list, ...).
// Each column is a child CIFSimpleListCtrl (control id 10000 + column) placed at its x offset; a row is
// one item in every column, so the columns scroll, select and clear together. The list itself draws
// only a textured selection bar and a textured hover bar over the client area; the columns draw the
// texts. Their row notifications (0x806D release, 0x806E double click, all column ids mapped to 10000
// by slot 4) are passed on to the parents from this window. sizeof 0x4DC (the factory CreateObject
// 0x80EB60 allocates 1244 bytes; registration at 0xD73FE0 records 0x4DC). Runtime-class record 0xEECA74
// (registered under CIFWnd's 0xEE9808).
//
// Primary vtable 0xDD1554 (49 slots = CIFWnd's, no new ones); overrides:
//   0 0x80DAA0 GetClassMetadataAddress   1 0x80DAC0 GetClassMetadataValue   2 0x80DDA0 ~CIFOListCtrl
//   3 0x80CBA0 GetSharedDispatchMetadata 4 0x80D0F0 ReturnMinusOneForArgument (column id -> 10000)
//  12 0x80D130 UpdateChildrenAndOrder (hover row)   13 0x80EBD0 DispatchEnabledPhases (the bars)
//  19 0x80CDE0 OnWndMessage (empty)
// Secondary (CTextBoard, 0xDD150C): only slot 0 0x80DAB0 (dtor thunk).
// Message map 0xDD13D0: notifications 0x806D / 0x806E from id 10000 (a column) ->
//   NotifyParentItemSelected / NotifyParentItemActivated.
class CIFOListCtrl : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x80DAA0): the CIFOListCtrl runtime-class record (0xEECA74).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x80DAC0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x80D950 (scalar deleting 0x80DDA0 frees through MemCacheFree).
    virtual ~CIFOListCtrl();
    // slot 3 (0x80CBA0): the CIFOListCtrl message map (0xDD13D0).
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x80D0F0, index name GetColumnBaseId): the message-map id of a child id - 10000 for the
    // columns (10000 .. 10000 + column count - 1), else -1. The argument is the child's control id.
    virtual int ReturnMinusOneForArgument(void* arg);
    // slot 12 (0x80D130, index name UpdateHoveredRow): the hover row under the cursor (none outside
    // the window or below the last row) and its bar. CIFWnd's fade update is not run.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x80EBD0): CIFWnd's draw, then the selection and hover bars with their textures, clipped
    // to the client area.
    virtual int DispatchEnabledPhases();
    // slot 19 (0x80CDE0): empty (no tooltip / parent hand-off).
    virtual void OnWndMessage(const MSG* pMsg);

public:
    // 0x80E820
    CIFOListCtrl();

    // 0x80EB60: factory create entry of the runtime-class record: MemCacheAlloc(0x4DC) + ctor; NULL
    // when the allocation fails.
    static CIFOListCtrl* CreateObject();
    // 0x80F010: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOListCtrl* pObject);

    // --- message-map handlers (entries of the 0xDD13D0 map) ---
    // 0x80CDF0: a column's 0x806D: send it on from this window.
    int   NotifyParentItemSelected(int* pInfo, void* pArgument);
    // 0x80CE30: a column's 0x806E: send it on from this window.
    int   NotifyParentItemActivated(int* pInfo, void* pArgument);

    // --- columns ---
    // 0x80EED0: a new column at x offset nX, nWidth wide and the list's height: a CIFSimpleListCtrl
    // child (id 10000 + index) with this window's font, alignment, text colour (slot 3 grey), the row
    // limits of the list.
    void  AddColumn(int nX, int nWidth);
    // 0x80E390 (index name SetColumnEnabled): the horizontal text alignment of column nColumn (CTextBoard
    // layout value 1: 1 centre, 2 right).
    void  SetColumnAlignment(int nColumn, int nAlign);
    // 0x80E4D0 (index name SetColumnTextStyleAlternate): the rows shown at once, also by the
    // existing columns.
    void  SetMaxVisibleRows(int nRows);
    // 0x80E530: the row height of the list and its columns.
    void  SetRowHeight(int nHeight);

    // --- rows ---
    // 0x80DDC0: no rows (every column emptied).
    void  ClearRows();
    // 0x80DE20: a row at nRow (clamped to 0 .. row count) with strText in the first column and empty
    // texts in the others. Returns the row, -1 without columns.
    int   InsertRow(int nRow, LWString strText, int nData, DWORD dwColor);
    // 0x80E130: replace the cell (nRow, nColumn) (delete + add). 0 for a bad column.
    char  SetCellText(int nRow, int nColumn, LWString strText, int nData, DWORD dwColor);
    // 0x80E260: the text of the cell (nRow, nColumn) into *pOut.
    void  GetCellText(int nRow, int nColumn, LWString* pOut);
    // 0x80E2C0: the value of the cell (nRow, nColumn) into *pOut.
    void  GetCellData(int nRow, int nColumn, DWORD_PTR* pOut);
    // 0x80E640: the first row whose text in column nColumn is pszText, -1 when none (0 for a bad
    // column).
    int   FindRowByText(int nColumn, const wchar_t* pszText);

    // --- selection / scrolling ---
    // 0x80E320: select row nRow in the list and every column; move the selection bar. 1.
    char  SetSelectedRow(int nRow);
    // 0x80E3F0: the first row shown, in every column; move both bars.
    void  SetFirstVisibleRow(int nRow);

    // --- bars ---
    // 0x80CD50: the bar rectangle inside a row (offset and size); move the selection bar.
    void  SetHighlightRect(int nX, int nY, int nCx, int nCy);
    // 0x80D5D0: the selection bar's texture by file name (empty: none); the old one is released.
    void  SetSelectionTexture(LString strName);
    // 0x80D690: the hover bar's texture, as SetSelectionTexture.
    void  SetHoverTexture(LString strName);
    // 0x80CBB0: place the selection bar on the selected row.
    void  UpdateSelectionVertices();
    // 0x80CC80: place the hover bar on the hover row.
    void  UpdateHoverVertices();

    enum
    {
        COLUMN_ID_BASE = 10000,   // control id of column 0
        QUAD_VERTICES  = 5,
    };

public:
    LVector<CIFListCtrl*>::Type m_columns;  // +0x36C the column windows (CIFSimpleListCtrl children)
    int             m_nRowCount;            // +0x37C
    int             m_nColumnMaxItems;      // +0x380 item limit given to new columns (0x7FFFFFFF)
    int             m_nMaxVisibleRows;      // +0x384 rows shown at once (0x7FFFFFFF)
    int             m_nSelectedRow;         // +0x388 -1: none
    int             m_nHoverRow;            // +0x38C -1: none
    int             m_nFirstVisibleRow;     // +0x390
    int             m_nRowHeight;           // +0x394 (23)
    unsigned char   m_by398;                // +0x398 (ctor 0; not read here)
    unsigned char   m_pad399[3];            // +0x399
    RECT            m_rcHighlight;          // +0x39C bar {x, y, cx, cy} inside a row (SetHighlightRect)
    SIFVertex       m_aSelectionQuad[QUAD_VERTICES];   // +0x3AC selection bar (0..3 drawn, 4 = 3)
    SIFVertex       m_aHoverQuad[QUAD_VERTICES];       // +0x424 hover bar
    LString         m_strSelectionTexture;  // +0x49C
    LString         m_strHoverTexture;      // +0x4B8
    IDirect3DTexture9* m_pSelectionTexture; // +0x4D4 (texture cache, by name)
    IDirect3DTexture9* m_pHoverTexture;     // +0x4D8

private:
    // The position of a bar on row nRow: m_rcHighlight in that row of the window rect.
    void  PlaceBar(SIFVertex* pQuad, int nRow);

    CIFOListCtrl(const CIFOListCtrl&);            // not defined
    CIFOListCtrl& operator=(const CIFOListCtrl&); // not defined
};

C_ASSERT(sizeof(CIFOListCtrl) == 0x4DC);
C_ASSERT(offsetof(CIFOListCtrl, m_columns)            == 0x36C);
C_ASSERT(offsetof(CIFOListCtrl, m_nRowCount)          == 0x37C);
C_ASSERT(offsetof(CIFOListCtrl, m_nColumnMaxItems)    == 0x380);
C_ASSERT(offsetof(CIFOListCtrl, m_nMaxVisibleRows)    == 0x384);
C_ASSERT(offsetof(CIFOListCtrl, m_nSelectedRow)       == 0x388);
C_ASSERT(offsetof(CIFOListCtrl, m_nHoverRow)          == 0x38C);
C_ASSERT(offsetof(CIFOListCtrl, m_nFirstVisibleRow)   == 0x390);
C_ASSERT(offsetof(CIFOListCtrl, m_nRowHeight)         == 0x394);
C_ASSERT(offsetof(CIFOListCtrl, m_by398)              == 0x398);
C_ASSERT(offsetof(CIFOListCtrl, m_rcHighlight)        == 0x39C);
C_ASSERT(offsetof(CIFOListCtrl, m_aSelectionQuad)     == 0x3AC);
C_ASSERT(offsetof(CIFOListCtrl, m_aHoverQuad)         == 0x424);
C_ASSERT(offsetof(CIFOListCtrl, m_strSelectionTexture) == 0x49C);
C_ASSERT(offsetof(CIFOListCtrl, m_strHoverTexture)    == 0x4B8);
C_ASSERT(offsetof(CIFOListCtrl, m_pSelectionTexture)  == 0x4D4);
C_ASSERT(offsetof(CIFOListCtrl, m_pHoverTexture)      == 0x4D8);

// 0x00EECA74: the CIFOListCtrl runtime-class record (defined in CIFOListCtrl.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFOListCtrlRuntimeClass;
