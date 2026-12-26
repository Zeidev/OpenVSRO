#pragma once

#include <windows.h>          // MSG, RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LWString
#include "CIFWnd.h"
#include "CLinkedScroll.h"
#include "SIFListItem.h"

// CIFListCtrl (RTTI .?AVCIFListCtrl@@): a single-column list of text (or image) rows drawn one row
// height apart, with a hover and a selection bar, scrolled through a linked scroll bar. The base of
// CIFTextBox, CIFSimpleListCtrl (the columns of CIFOListCtrl) and CIFOption_Video. Bases CIFWnd at +0
// and CLinkedScroll at +0x36C (the scroll bar link: the bar's position is the first visible row, the
// content extent the row count, the visible extent the rows that fit the window). sizeof 0x3CC (the
// factory CreateObject 0x6398F0 allocates 972 bytes; registration at 0xD6A810 records 0x3CC). Runtime-
// class record 0xEE9580 (registered under CIFWnd's 0xEE9808). No message map of its own (slot 3 is
// CIFWnd's).
//
// Primary vtable 0xD9B08C (50 slots: CIFWnd's 49 + 1 new); overrides:
//   0 0x6397B0 GetClassMetadataAddress   1 0x6397D0 GetClassMetadataValue   2 0x63B0C0 ~CIFListCtrl
//  10 0x638B20 OnCreate                 13 0x639AB0 DispatchEnabledPhases (draws the rows)
//  17 0x63AD10 DispatchInputTree        19 0x63ABA0 OnWndMessage
//  new: 49 0x63B0E0 RenderSelectionRect
// Secondary (CTextBoard, 0xD9B044): only slot 0 0x6397C0 (dtor thunk).
// CLinkedScroll (0xD9B158): 0 SetScrollBar (inherited), 1 0x638C80 OnScrollPos (SetFirstVisibleRow),
//   2 0x638CD0 GetContentExtent (the row count), 3 0x638BA0 GetVisibleExtent (GetVisibleRowCount).
class CIFListCtrl : public CIFWnd, public CLinkedScroll
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6397B0): the CIFListCtrl runtime-class record (0xEE9580).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6397D0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x63AC60 (scalar deleting 0x63B0C0 frees through MemCacheFree).
    virtual ~CIFListCtrl();
    // slot 10 (0x638B20): accept. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x639AB0): CIFWnd's draw, then the visible rows clipped to the client area: the
    // selection / hover bars, each row's text and image window.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x63AD10): hover tracking (mouse move), press / release selection (0x806D to the
    // parents), double click (0x806E).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x63ABA0): a mouse-leave (0x400A) clears the hover when hover tracking is on; then
    // CIFWnd's.
    virtual void OnWndMessage(const MSG* pMsg);

    // --- new virtual slot 49 ---
    // slot 49 (0x63B0E0): a flat bar over [left, right] x [top, bottom] in the selection colour (nKind
    // 0) or the hover colour (nKind 1).
    virtual void RenderSelectionRect(int nLeft, int nRight, int nTop, int nBottom, char nKind);

    // --- CLinkedScroll slot overrides ---
    // slot 1 (0x638C80, index name SetFirstVisibleRow): the first row shown (negative -> 0).
    virtual void OnScrollPos(int nPos);
    // slot 2 (0x638CD0, index name GetItemCount): the row count.
    virtual int GetContentExtent();
    // slot 3 (0x638BA0, index name GetVisibleRowCount): the window height in rows, rounded to the
    // nearest row.
    virtual int GetVisibleExtent();

public:
    // 0x639680
    CIFListCtrl();

    // 0x6398F0: factory create entry of the runtime-class record: MemCacheAlloc(0x3CC) + ctor; NULL
    // when the allocation fails.
    static CIFListCtrl* CreateObject();
    // 0x638AD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFListCtrl* pObject);

    // --- rows ---
    // 0x63A560: add a text row (a heap CGFontTexture with the window's font, the colour dwColor or, for
    // 0, the list's three state colours) at nIndex (negative: append); see InsertItem. Returns its row.
    int   AddItem(int nIndex, LWString strText, DWORD_PTR dwData, DWORD dwColor);
    // 0x63A380: insert *pItem before row nIndex (past the end: append). A negative nIndex appends and
    // gives a group-start row the index as its id. Keeps the first visible row and the selection on
    // their rows, then UpdateScrollBar. Returns the row (the id for a negative nIndex).
    int   InsertItem(int nIndex, SIFListItem* pItem);
    // 0x63AFF0: delete row nIndex (its text; the image window stays) and move the selection and the
    // first visible row up. 0 without such a row.
    char  DeleteItem(int nIndex);
    // 0x63A860: delete every row (texts deleted, image windows scheduled for deletion).
    void  DeleteAllItems();
    // 0x638B70: over the item limit delete the first row (which comes back here), else sync the linked
    // scroll bar to the rows.
    void  UpdateScrollBar(int nUnused);
    // 0x63A260: the text of row nIndex into *pOut; 0 without such a row.
    char  GetItemText(int nIndex, LWString* pOut);
    // 0x63A2C0: the value of row nIndex into *pOut; 0 without such a row.
    char  GetItemData(int nIndex, DWORD_PTR* pOut);
    // 0x63A940: the selected row's record, NULL when there is none.
    SIFListItem* GetSelectedItem();
    // 0x63A0A0: the text width of the widest row.
    int   MeasureItemWidths();

    // --- selection / hover ---
    // 0x638BE0: select row nRow (out of range: none, 0).
    char  SetSelectedRow(int nRow);
    // 0x638C50 (inlined accessor)
    int   GetSelectedRow() const { return m_nSelectedRow; }
    // 0x63A100: draw the group of row nRow (from its group start up to the next one) in state nState
    // (0 normal, 1 hover - which also records the hover row, 2 selected). 0.
    int   SetItemGroupState(int nRow, int nState);
    // 0x63AA30: the hover row back to normal; no hover row.
    void  ClearHover();
    // 0x63AA50: the row under the message's cursor, -1 when none (left of the row's text / image /
    // full row width when m_bFullRowHitTest).
    int   HitTestItem(const MSG* pMsg);

    // --- options (inlined setters of the original) ---
    // 0x638B30: the text offset inside a row.
    void  SetRowMargins(int nX, int nY) { m_nTextOffsetX = nX; m_nTextOffsetY = nY; }
    // 0x638C70
    void  SetTrackHover(unsigned char b) { m_bTrackHover = b; }
    // 0x638C90: the text colours of the state slots 5 / 2 / 1 for rows added with colour 0.
    void  SetStateTextColors(DWORD dwDefault, DWORD dwSelected, DWORD dwHover)
    {
        m_dwDefaultTextColor = dwDefault; m_dwSelectedTextColor = dwSelected; m_dwHoverTextColor = dwHover;
    }
    // 0x638CF0
    void  SetHoverRectColor(DWORD dwColor) { m_dwHoverRectColor = dwColor; }
    // 0x638D00
    void  SetShowHoverRect(unsigned char b) { m_bShowHoverRect = b; }
    // 0x638D20
    void  SetFullRowHitTest(unsigned char b) { m_bFullRowHitTest = b; }
    // 0x638D30
    void  SetFullRowHeightRect(unsigned char b) { m_bFullRowHeightRect = b; }
    // 0x638D40
    void  SetTextWidthRect(unsigned char b) { m_bTextWidthRect = b; }
    // 0x638D50
    void  SetOption388(unsigned char b) { m_by388 = b; }
    // 0x638C30 / 0x638C20 (inlined accessors)
    int   GetRowHeight() const { return m_nRowHeight; }
    void  SetRowHeight(int nHeight) { m_nRowHeight = nHeight; }
    // 0x638C40 (inlined accessor): the rows.
    LList<SIFListItem>::Type* GetItems() { return &m_items; }

    enum
    {
        MSG_ITEM_SELECTED  = 0x2806D,   // BubbleMessage code of a release on a row (0x806D)
        MSG_ITEM_ACTIVATED = 0x2806E,   // BubbleMessage code of a double click (0x806E)
    };

public:
    // +0x36C .. +0x373 CLinkedScroll sub-object (vptr, m_pScrollBar)
    int             m_nSelectedRow;         // +0x374 -1: none
    int             m_nHoverRow;            // +0x378 -1: none (SetItemGroupState state 1)
    unsigned char   m_bFullRowHitTest;      // +0x37C hits over the full row width
    unsigned char   m_pad37D[3];            // +0x37D
    int             m_nFirstVisibleRow;     // +0x380
    unsigned char   m_bFullRowHeightRect;   // +0x384 bars a row height tall (else the text height)
    unsigned char   m_bTextWidthRect;       // +0x385 bars the text width + margin wide (else the window)
    unsigned char   m_bShowHoverRect;       // +0x386 draw the hover bar
    unsigned char   m_bShowSelectionRect;   // +0x387 draw the selection bar (ctor 0; no setter here)
    unsigned char   m_by388;                // +0x388 (ctor 0; SetOption388; not read here)
    unsigned char   m_pad389[3];            // +0x389
    DWORD           m_dwDefaultTextColor;   // +0x38C state slot 5 of colour-0 rows (-1)
    DWORD           m_dwSelectedTextColor;  // +0x390 state slot 2 (-1)
    DWORD           m_dwHoverTextColor;     // +0x394 state slot 1 (-1)
    unsigned char   m_bTextRows;            // +0x398 the last row added was text (vertical centring on text)
    unsigned char   m_pad399[3];            // +0x399
    int             m_nRowHeight;           // +0x39C (23)
    int             m_nMaxItems;            // +0x3A0 rows kept; more delete the first (0x7FFFFFFF)
    int             m_nMaxVisibleRows;      // +0x3A4 rows drawn (0x7FFFFFFF)
    unsigned char   m_bBottomAlign;         // +0x3A8 fewer rows than m_nMaxVisibleRows sit at the bottom
    unsigned char   m_bTextHitTest;         // +0x3A9 a release selects only over the row's text
    unsigned char   m_bTrackHover;          // +0x3AA mouse moves set the hover row
    unsigned char   m_pad3AB;               // +0x3AB
    int             m_nTextOffsetX;         // +0x3AC
    int             m_nTextOffsetY;         // +0x3B0
    LList<SIFListItem>::Type m_items;       // +0x3B4 the rows (68-byte nodes)
    int             m_nItemCount;           // +0x3C0
    DWORD           m_dwSelectionRectColor; // +0x3C4 (0xFF0686C2)
    DWORD           m_dwHoverRectColor;     // +0x3C8 (0)

private:
    CIFListCtrl(const CIFListCtrl&);            // not defined
    CIFListCtrl& operator=(const CIFListCtrl&); // not defined
};

C_ASSERT(sizeof(CIFListCtrl) == 0x3CC);
C_ASSERT(offsetof(CIFListCtrl, m_pScrollBar)          == 0x370);
C_ASSERT(offsetof(CIFListCtrl, m_nSelectedRow)        == 0x374);
C_ASSERT(offsetof(CIFListCtrl, m_nHoverRow)           == 0x378);
C_ASSERT(offsetof(CIFListCtrl, m_bFullRowHitTest)     == 0x37C);
C_ASSERT(offsetof(CIFListCtrl, m_nFirstVisibleRow)    == 0x380);
C_ASSERT(offsetof(CIFListCtrl, m_bFullRowHeightRect)  == 0x384);
C_ASSERT(offsetof(CIFListCtrl, m_bShowSelectionRect)  == 0x387);
C_ASSERT(offsetof(CIFListCtrl, m_by388)               == 0x388);
C_ASSERT(offsetof(CIFListCtrl, m_dwDefaultTextColor)  == 0x38C);
C_ASSERT(offsetof(CIFListCtrl, m_dwHoverTextColor)    == 0x394);
C_ASSERT(offsetof(CIFListCtrl, m_bTextRows)           == 0x398);
C_ASSERT(offsetof(CIFListCtrl, m_nRowHeight)          == 0x39C);
C_ASSERT(offsetof(CIFListCtrl, m_nMaxItems)           == 0x3A0);
C_ASSERT(offsetof(CIFListCtrl, m_nMaxVisibleRows)     == 0x3A4);
C_ASSERT(offsetof(CIFListCtrl, m_bBottomAlign)        == 0x3A8);
C_ASSERT(offsetof(CIFListCtrl, m_bTrackHover)         == 0x3AA);
C_ASSERT(offsetof(CIFListCtrl, m_nTextOffsetX)        == 0x3AC);
C_ASSERT(offsetof(CIFListCtrl, m_items)               == 0x3B4);
C_ASSERT(offsetof(CIFListCtrl, m_nItemCount)          == 0x3C0);
C_ASSERT(offsetof(CIFListCtrl, m_dwSelectionRectColor) == 0x3C4);
C_ASSERT(offsetof(CIFListCtrl, m_dwHoverRectColor)    == 0x3C8);

// 0x00EE9580: the CIFListCtrl runtime-class record (defined in CIFListCtrl.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFListCtrlRuntimeClass;
