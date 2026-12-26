#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFWnd.h"
#include "CLinkedScroll.h"
#include "SVScrollColumn.h"

struct SGWndRuntimeClass;
class CIFVerticalScroll;

// CIFVScrollColumnView (RTTI .?AVCIFVScrollColumnView@@): a vertically scrolled view of side-by-side
// columns; each column shows one of its page windows (SVScrollColumn). A CIFVerticalScroll (control 2)
// at the right edge scrolls the pages by whole lines (m_nLineHeight pixels); the mouse wheel moves it
// too. Bases CIFWnd at +0 and CLinkedScroll at +0x36C (the bar's position is the first line shown, the
// content extent the tallest page, the visible extent the view's height). sizeof 0x3A0 (the factory
// CreateObject 0x62EC10 allocates 928 bytes). Runtime-class record 0xEE9450 (registered at 0xD6A530,
// deleter 0x62DCF0), base CIFWnd.
//
// Primary vtable 0xD9A6D4 (50 slots: CIFWnd's 49 + 1 new); overrides:
//   0 0x62EAA0 GetClassMetadataAddress   1 0x62EAD0 GetClassMetadataValue   2 0x62EBF0 ~CIFVScrollColumnView
//   3 0x62DD10 GetSharedDispatchMetadata 10 0x62DD20 OnCreate         12 0x62EAE0 UpdateChildrenAndOrder
//  13 0x62E530 DispatchEnabledPhases     14 0x62EAB0 OnPhaseMiddle (empty) 36 0x62E6E0 OnMouseWheel
//  new: 49 0x62E5C0 RefreshLayout
// Secondary (CTextBoard, 0xD9A68C): only slot 0 0x62EAC0 (dtor thunk).
// CLinkedScroll: 0 SetScrollBar (inherited), 1 0x62E640 OnScrollPos, 2 0x62DDD0 GetContentExtent,
//   3 0x62DDE0 GetVisibleExtent.
class CIFVScrollColumnView : public CIFWnd, public CLinkedScroll
{
public:
    typedef LVector<SVScrollColumn>::Type ColumnVector;

    enum
    {
        CONTROL_SCROLL_BAR  = 2,
        SCROLL_BAR_WIDTH    = 18,
        DEFAULT_LINE_HEIGHT = 20,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x62EAA0): the CIFVScrollColumnView runtime-class record (0xEE9450).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x62EAD0): the record's +0x0C dword (0xEE945C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x62EA10 (scalar deleting 0x62EBF0 frees through MemCacheFree).
    virtual ~CIFVScrollColumnView();
    // slot 3 (0x62DD10): the message map 0xD9A66C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x62DD20): the scroll bar (control 2) along the right edge, linked to this view. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x62EAE0): the shown pages' own update (CGWndBase's, not virtual).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x62E530): the shown pages clipped to the view, then the scroll bar.
    virtual int DispatchEnabledPhases();
    // slot 14 (0x62EAB0, an empty function): the children are drawn by slot 13.
    virtual int OnPhaseMiddle();
    // slot 36 (0x62E6E0): the wheel moves the bar one line up / down; the pages follow. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // --- new virtual slot 49 ---
    // slot 49 (0x62E5C0): the columns placed again; the bar's range is the hidden lines, back to the
    // top.
    virtual void RefreshLayout();

    // --- CLinkedScroll slot overrides ---
    // slot 1 (0x62E640): the pages move up by nPos lines.
    virtual void OnScrollPos(int nPos);
    // slot 2 (0x62DDD0): the tallest shown page.
    virtual int GetContentExtent();
    // slot 3 (0x62DDE0): the view's height.
    virtual int GetVisibleExtent();

public:
    // 0x62EB40
    CIFVScrollColumnView();

    // 0x62EC10: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFVScrollColumnView* CreateObject();
    // 0x62DCF0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFVScrollColumnView* pObject);

    // 0x62E0F0: the scroll bar's track picture.
    void SetScrollBarTexture(const char* pszTexture);
    // 0x62E150: the scroll bar's up / down / thumb pictures (nothing without a bar).
    void SetScrollBarTextures(const char* pszUp, const char* pszDown, const char* pszThumb);
    // 0x62E470: the shown pages side by side from the view's position; the content width / height
    // taken from them.
    void LayoutColumns();
    // 0x7DC940: a new column nWidth wide right of the last one; its index.
    int AddColumn(int nWidth);
    // 0x7DBAE0: pWnd becomes a page of column nColumn (by its control id); with bShow, or when the
    // column shows nothing yet, it is shown instead of the current page and the view laid out again,
    // else it is hidden. NULL for a bad column or no window.
    CIFWnd* AddColumnControl(UINT nColumn, CIFWnd* pWnd, BOOL bShow);
    // 0x7DBBF0: column nColumn shows page nPageId; the view laid out again. NULL for a bad column.
    CIFWnd* SelectColumnPage(UINT nColumn, int nPageId);
    // 0x7E2F80: the page of column nColumn with pWnd's control id (if any) is scheduled for deletion
    // and taken out of the column. nUnused is not read.
    void RemoveColumnControl(UINT nColumn, CIFWnd* pWnd, int nUnused);

public:
    ColumnVector        m_vecColumns;       // +0x374
    int                 m_nContentWidth;    // +0x384 LayoutColumns
    int                 m_nContentHeight;   // +0x388 the tallest shown page
    int                 m_n38C;             // +0x38C (ctor 0, not read)
    int                 m_nLineHeight;      // +0x390 pixels per scroll step (ctor 20)
    int                 m_n394;             // +0x394 (ctor 0, not read)
    int                 m_nScrollOffset;    // +0x398 pixels the pages are moved up
    CIFVerticalScroll*  m_pVScroll;         // +0x39C control 2

private:
    // The shown pages' tops m_nScrollOffset above the view's top (the loop OnScrollPos and
    // OnMouseWheel share).
    void MovePagesToScrollOffset();

    CIFVScrollColumnView(const CIFVScrollColumnView&);            // not defined
    CIFVScrollColumnView& operator=(const CIFVScrollColumnView&); // not defined
};

C_ASSERT(sizeof(CIFVScrollColumnView) == 0x3A0);
C_ASSERT(offsetof(CIFVScrollColumnView, m_vecColumns)     == 0x374);
C_ASSERT(offsetof(CIFVScrollColumnView, m_nContentWidth)  == 0x384);
C_ASSERT(offsetof(CIFVScrollColumnView, m_nContentHeight) == 0x388);
C_ASSERT(offsetof(CIFVScrollColumnView, m_nLineHeight)    == 0x390);
C_ASSERT(offsetof(CIFVScrollColumnView, m_nScrollOffset)  == 0x398);
C_ASSERT(offsetof(CIFVScrollColumnView, m_pVScroll)       == 0x39C);

// 0x00EE9450: the CIFVScrollColumnView runtime-class record (defined in CIFVScrollColumnView.cpp).
extern SGWndRuntimeClass g_CIFVScrollColumnViewRuntimeClass;
