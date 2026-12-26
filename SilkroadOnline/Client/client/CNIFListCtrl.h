#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LWString
#include "CNIFWnd.h"
#include "CNLinkedScroll.h"
#include "SNIFListItem.h"

// CNIFListCtrl (RTTI .?AVCNIFListCtrl@@): the sriflib twin of CIFListCtrl: a single-column list of
// text rows drawn one row height apart, with a hover and a selection bar, scrolled through a linked
// scroll bar. Base of CNIFTextBox. Bases CNIFWnd at +0 and CNLinkedScroll at +0x348 (the bar's position
// is the first visible row, the content extent the row count, the visible extent the rows that fit the
// window). sizeof 0x3A4 (the factory CreateObject 0x483050 allocates 932 bytes). Runtime-class record
// 0x115E0F0 (registered at 0xD64AC0 under CNIFWnd's 0x115DEA0). No message map of its own.
//
// Primary vtable 0xE1899C (51 slots: CNIFWnd's 50 + 1 new); overrides:
//   0 0x483030 GetClassMetadataAddress   1 0x483040 GetClassMetadataValue   2 0x483330 ~CNIFListCtrl
//  10 0x483440 OnCreate                 13 0x483460 DispatchEnabledPhases (draws the rows)
//  17 0x483F20 DispatchInputTree        19 0x484B60 OnWndMessage
//  new: 50 0x483A70 RenderSelectionRect
// Secondary (CNIFTextBoard, 0xE18A6C): only slot 0 0x4854B0 (dtor thunk).
// CNLinkedScroll (0xE18AB4): 0 SetLinkedScroll (inherited), 1 0x484BC0 OnScrollPos, 2 0x484C00
//   GetContentExtent (the row count), 3 0x4841A0 GetVisibleExtent (the rows that fit).
class CNIFListCtrl : public CNIFWnd, public CNLinkedScroll
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x483030): the CNIFListCtrl runtime-class record (0x115E0F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x483040): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x483390 (scalar deleting 0x483330 frees through MemCacheFree).
    virtual ~CNIFListCtrl();
    // slot 10 (0x483440): accept. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x483460): the visible rows clipped to the content area (no CNIFWnd draw): the selection
    // / hover bars and each row's text.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x483F20): hover tracking (mouse move), press / release selection (0x2806E to the
    // parents for rows whose value is not -1), double click (0x2806F).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x484B60): a mouse-leave (0x400A) clears the hover when hover tracking is on; then
    // CNIFWnd's.
    virtual void OnWndMessage(const MSG* pMsg);

    // --- new virtual slot 50 ---
    // slot 50 (0x483A70): a flat bar over [left, right] x [top, bottom] in the selection colour (nKind
    // 0) or the hover colour (nKind 1).
    virtual void RenderSelectionRect(int nLeft, int nRight, int nTop, int nBottom, char nKind);

    // --- CNLinkedScroll slot overrides ---
    // slot 1 (0x484BC0, index name SetFirstVisibleItem): the first row shown (negative -> 0).
    virtual void OnScrollPos(int nPos);
    // slot 2 (0x484C00, index name GetItemCount): the row count.
    virtual int GetContentExtent();
    // slot 3 (0x4841A0, index name GetVisibleRowCount): the window height in rows, rounded to the
    // nearest row.
    virtual int GetVisibleExtent();

public:
    // 0x483200
    CNIFListCtrl();

    // 0x483050: factory create entry of the runtime-class record: MemCacheAlloc(0x3A4) + ctor; NULL
    // when the allocation fails.
    static CNIFListCtrl* CreateObject();
    // 0x4830C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFListCtrl* pObject);

    // --- rows ---
    // 0x4845A0: add a text row (a heap CNGFontTexture with the window's font, the colour dwColor or, for
    // 0, the list's three state colours) at nIndex (negative: append); see InsertItem. Returns its row.
    int   AddItem(int nIndex, LWString strText, DWORD_PTR dwData, DWORD dwColor);
    // 0x484340 (this in EDI): insert *pItem before row nIndex (past the end: append). A negative nIndex
    // appends and gives a group-start row the index as its id. Keeps the first visible row and the
    // selection on their rows, then syncs the scroll bar (or trims). Returns the row (the id for a
    // negative nIndex).
    int   InsertItem(int nIndex, SNIFListItem* pItem);
    // 0x4846E0: delete the first row (its text), move the selection and the first visible row up,
    // then sync the scroll bar, or call itself again while over the item limit. 0 without rows.
    char  RemoveFirstItem(int nUnused);
    // 0x4847F0: delete every row (and its text); no first visible row.
    void  DeleteAllItems();
    // 0x484240: the text of row nIndex into *pOut; 0 without such a row.
    char  GetItemText(int nIndex, LWString* pOut);
    // 0x4842B0: the value of row nIndex into *pOut; 0 without such a row.
    char  GetItemData(int nIndex, DWORD_PTR* pOut);

    // --- selection / hover ---
    // 0x484310 (this in EDI, nRow in ESI): select row nRow (out of range: none, 0).
    char  SetSelectedRow(int nRow);
    // 0x483DD0 (stdcall, this pushed): draw the group of row nRow (from its group start up to the next
    // one) in state nState (0 normal, 1 hover - which also records the hover row, 2 selected). 0.
    int   SetItemGroupState(int nRow, int nState);
    // 0x4849F0 (this in ESI): the hover row back to normal; no hover row.
    void  ClearHover();
    // 0x484A10 (message in EAX, this in ESI): the row under the message's cursor, -1 when none (left
    // of the row's text width, or anywhere in the row when m_bFullRowHitTest).
    int   HitTestItem(const MSG* pMsg);

    // --- options (inlined setters of the original) ---
    // 0x484890 (inlined accessor)
    void  SetRowHeight(int nHeight) { m_nRowHeight = nHeight; }
    int   GetRowHeight() const      { return m_nRowHeight; }
    // the item limit (over it the first row is deleted)
    int   GetMaxItems() const       { return m_nMaxItems; }
    // the rows.
    LList<SNIFListItem>::Type* GetItems() { return &m_items; }

    enum
    {
        MSG_ITEM_SELECTED  = 0x2806E,   // BubbleMessage code of a release on a row
        MSG_ITEM_ACTIVATED = 0x2806F,   // BubbleMessage code of a double click
    };

protected:
    // The scroll bar follows the rows, or the first row goes while over the item limit (the tail of
    // InsertItem / RemoveFirstItem / CNIFTextBox's resize).
    void  SyncScrollBarOrTrim();

public:
    // +0x348 .. +0x34F CNLinkedScroll sub-object (vptr, m_pLinked)
    int             m_nSelectedRow;         // +0x350 -1: none
    int             m_nHoverRow;            // +0x354 -1: none (SetItemGroupState state 1)
    unsigned char   m_bFullRowHitTest;      // +0x358 hits over the full row width
    unsigned char   m_pad359[3];            // +0x359
    int             m_nFirstVisibleRow;     // +0x35C
    unsigned char   m_bFullRowHeightRect;   // +0x360 bars a row height tall (else the text height)
    unsigned char   m_bTextWidthRect;       // +0x361 bars the text width + margin wide (else the window)
    unsigned char   m_bShowHoverRect;       // +0x362 draw the hover bar
    unsigned char   m_bShowSelectionRect;   // +0x363 draw the selection bar
    unsigned char   m_by364;                // +0x364 (ctor 0; not read here)
    unsigned char   m_pad365[3];            // +0x365
    DWORD           m_dwDefaultTextColor;   // +0x368 state slot 5 of colour-0 rows (-1)
    DWORD           m_dwSelectedTextColor;  // +0x36C state slot 2 (-1)
    DWORD           m_dwHoverTextColor;     // +0x370 state slot 1 (-1)
    int             m_nRowHeight;           // +0x374 (23)
    int             m_nMaxItems;            // +0x378 rows kept; more delete the first (0x7FFFFFFF)
    int             m_nMaxVisibleRows;      // +0x37C rows drawn (0x7FFFFFFF)
    unsigned char   m_bBottomAlign;         // +0x380 fewer rows than m_nMaxVisibleRows sit at the bottom
    unsigned char   m_bTextHitTest;         // +0x381 a release selects only over the row's text
    unsigned char   m_bTrackHover;          // +0x382 mouse moves set the hover row
    unsigned char   m_pad383;               // +0x383
    int             m_nTextOffsetX;         // +0x384
    int             m_nTextOffsetY;         // +0x388
    LList<SNIFListItem>::Type m_items;      // +0x38C the rows (36-byte nodes)
    int             m_nItemCount;           // +0x398
    DWORD           m_dwSelectionRectColor; // +0x39C (0xFF0686C2)
    DWORD           m_dwHoverRectColor;     // +0x3A0 (0)

private:
    CNIFListCtrl(const CNIFListCtrl&);            // not defined
    CNIFListCtrl& operator=(const CNIFListCtrl&); // not defined
};

C_ASSERT(sizeof(CNIFListCtrl) == 0x3A4);
C_ASSERT(offsetof(CNIFListCtrl, m_pLinked)            == 0x34C);
C_ASSERT(offsetof(CNIFListCtrl, m_nSelectedRow)        == 0x350);
C_ASSERT(offsetof(CNIFListCtrl, m_nHoverRow)           == 0x354);
C_ASSERT(offsetof(CNIFListCtrl, m_bFullRowHitTest)     == 0x358);
C_ASSERT(offsetof(CNIFListCtrl, m_nFirstVisibleRow)    == 0x35C);
C_ASSERT(offsetof(CNIFListCtrl, m_bFullRowHeightRect)  == 0x360);
C_ASSERT(offsetof(CNIFListCtrl, m_bShowSelectionRect)  == 0x363);
C_ASSERT(offsetof(CNIFListCtrl, m_dwDefaultTextColor)  == 0x368);
C_ASSERT(offsetof(CNIFListCtrl, m_dwHoverTextColor)    == 0x370);
C_ASSERT(offsetof(CNIFListCtrl, m_nRowHeight)          == 0x374);
C_ASSERT(offsetof(CNIFListCtrl, m_nMaxItems)           == 0x378);
C_ASSERT(offsetof(CNIFListCtrl, m_nMaxVisibleRows)     == 0x37C);
C_ASSERT(offsetof(CNIFListCtrl, m_bBottomAlign)        == 0x380);
C_ASSERT(offsetof(CNIFListCtrl, m_bTrackHover)         == 0x382);
C_ASSERT(offsetof(CNIFListCtrl, m_nTextOffsetX)        == 0x384);
C_ASSERT(offsetof(CNIFListCtrl, m_items)               == 0x38C);
C_ASSERT(offsetof(CNIFListCtrl, m_nItemCount)          == 0x398);
C_ASSERT(offsetof(CNIFListCtrl, m_dwSelectionRectColor) == 0x39C);
C_ASSERT(offsetof(CNIFListCtrl, m_dwHoverRectColor)    == 0x3A0);

// 0x0115E0F0: the CNIFListCtrl runtime-class record (defined in CNIFListCtrl.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFListCtrlRuntimeClass;
