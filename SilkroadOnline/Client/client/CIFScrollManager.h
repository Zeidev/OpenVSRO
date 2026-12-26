#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "CIFFrame.h"
#include "CIFVerticalScroll.h"

// CIFScrollManager (RTTI .?AVCIFScrollManager@@): a framed list of child windows laid out in a grid
// (m_nColumnCount columns of m_nColumnWidth, rows of m_nRowHeight) with a vertical scroll bar (layout
// resinfo\ifscrollmanager.txt, control 10) on the right; m_nVisibleItems of them are shown at a time.
// sizeof 0x7E4 (the factory CreateObject 0x8126F0 allocates 2020 bytes). Runtime-class record
// 0xEECAD4 (registered at 0xD740D0, deleter 0x812360), base CIFFrame.
//
// Primary vtable 0xDD1A6C (CIFFrame's 50 slots); overrides:
//   0 0x8125E0 GetClassMetadataAddress   1 0x812600 GetClassMetadataValue   2 0x812610 ~CIFScrollManager
//   3 0x812380 GetSharedDispatchMetadata 10 0x812760 OnCreate             12 0x812390 UpdateChildrenAndOrder
//  23 0x812BB0 SetVisible               36 0x8123A0 OnMouseWheel
// Secondary (CTextBoard): only slot 0 0x8125F0 (dtor thunk).
// Message map 0xDD1A18 (entries 0xEC2060, filled by the dynamic initializer 0xD740E0): OnScrollChanged
// (0x812820).
class CIFScrollManager : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x8125E0): the CIFScrollManager runtime-class record (0xEECAD4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x812600): the record's +0x0C dword (0xEECAE0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x8125A0 (scalar deleting 0x812610 frees through MemCacheFree).
    virtual ~CIFScrollManager();
    // slot 3 (0x812380): the message map 0xDD1A18.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x812760): CIFFrame's, the layout (the scroll bar, control 10), no margins; AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x812390): nothing (the children are not updated by the window itself).
    virtual void UpdateChildrenAndOrder();
    // slot 23 (0x812BB0): CIFWnd's; unless m_bKeepItemVisibility, every item is shown / hidden with it.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x8123A0): the wheel scrolls one line up (forward) or down; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x812630
    CIFScrollManager();

    // 0x8126F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7E4) + ctor; NULL
    // when the allocation fails.
    static CIFScrollManager* CreateObject();
    // 0x812360: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFScrollManager* pObject);

    // 0x8123E0 (inlined): the scroll bar back to the top.
    void ResetScroll() { m_pScrollBar->SetPos(0); }
    // 0x8123F0: how many items are shown at a time (5).
    int  SetVisibleItemCount(int nCount)     { m_nVisibleItems = nCount; return nCount; }
    // 0x812420: the margins of the grid; the scroll bar goes along the right edge.
    void ConfigureMargins(int nMarginX, int nMarginY);
    // 0x8124C0
    int  SetRowHeight(int nHeight)           { m_nRowHeight = nHeight; return nHeight; }
    // 0x8124D0
    CIFVerticalScroll* GetScrollBar() const  { return m_pScrollBar; }
    // 0x8124E0 (no reader in the client)
    BYTE SetLayoutFlag(BYTE bFlag)           { m_bLayoutFlag = bFlag; return bFlag; }
    // 0x8124F0: SetVisible leaves the items alone.
    BYTE SetKeepItemVisibility(BYTE bKeep)   { m_bKeepItemVisibility = bKeep; return bKeep; }
    // 0x812500: extra space above the grid (also shortens the scroll bar).
    int  SetTopOffset(int nOffset)           { m_nTopOffset = nOffset; return nOffset; }
    // 0x812510: show the scroll bar even when every item fits.
    BYTE SetAlwaysShowScrollBar(BYTE bShow)  { m_bAlwaysShowScrollBar = bShow; return bShow; }
    // 0x812530
    int  SetColumnCount(int nCount)          { m_nColumnCount = nCount; return nCount; }
    // 0x812540
    int  SetColumnWidth(int nWidth)          { m_nColumnWidth = nWidth; return nWidth; }
    // 0x812560 / 0x812580 (same body): forget every item (the windows stay).
    void ClearItems();
    void ClearItemList();
    // 0x812970: size the scroll bar to the items beyond one page and place every item on the grid
    // (the first page shown); the scroll bar back to its minimum.
    void ArrangeItems();
    // 0x812C20: add pItem (nMode 1 at the end, 2 at the front, 3 before / 4 after the nRef-th item
    // (1-based), 5 before / 6 after the item with control id nRef), then ArrangeItems.
    void InsertItem(CIFWnd* pItem, int nMode, int nRef);
    // 0x812ED0: take pItem out of the list, then ArrangeItems.
    void RemoveItem(CIFWnd* pItem);

    // --- message-map handler ---
    // 0x812820 (scroll bar 10, position changed): the scroll bar moved: the rows of the scrolled-to page are shown and placed, the
    // others hidden.
    void OnScrollChanged(const int* pInfo, const void* pArgument);

    enum
    {
        INSERT_BACK         = 1,
        INSERT_FRONT        = 2,
        INSERT_BEFORE_INDEX = 3,
        INSERT_AFTER_INDEX  = 4,
        INSERT_BEFORE_ID    = 5,
        INSERT_AFTER_ID     = 6
    };
    enum { CONTROL_SCROLL_BAR = 10 };

private:
    // The screen position of item nIndex on row nRow of the grid inside rcWnd {x, y, cx, cy}.
    void PlaceItem(CIFWnd* pItem, const RECT& rcWnd, int nIndex, int nRow);

public:
    int                 m_nColumnCount;          // +0x7B0 (1)
    BYTE                m_bAlwaysShowScrollBar;  // +0x7B4 (1)
    BYTE                m_bKeepItemVisibility;   // +0x7B5
    BYTE                m_bLayoutFlag;           // +0x7B6
    BYTE                byReserved7B7;
    int                 m_nMarginX;              // +0x7B8 ConfigureMargins
    int                 m_nMarginY;              // +0x7BC
    int                 m_nTopOffset;            // +0x7C0
    int                 m_nRowHeight;            // +0x7C4 (not set by the ctor)
    int                 m_nColumnWidth;          // +0x7C8
    int                 m_nVisibleItems;         // +0x7CC (5)
    int                 m_nItemCount;            // +0x7D0
    CIFVerticalScroll*  m_pScrollBar;            // +0x7D4 control 10
    LList<CIFWnd*>::Type m_items;                // +0x7D8

private:
    CIFScrollManager(const CIFScrollManager&);            // not defined
    CIFScrollManager& operator=(const CIFScrollManager&); // not defined
};

C_ASSERT(sizeof(CIFScrollManager) == 0x7E4);
C_ASSERT(offsetof(CIFScrollManager, m_nColumnCount)         == 0x7B0);
C_ASSERT(offsetof(CIFScrollManager, m_bAlwaysShowScrollBar) == 0x7B4);
C_ASSERT(offsetof(CIFScrollManager, m_bLayoutFlag)          == 0x7B6);
C_ASSERT(offsetof(CIFScrollManager, m_nMarginX)             == 0x7B8);
C_ASSERT(offsetof(CIFScrollManager, m_nTopOffset)           == 0x7C0);
C_ASSERT(offsetof(CIFScrollManager, m_nVisibleItems)        == 0x7CC);
C_ASSERT(offsetof(CIFScrollManager, m_nItemCount)           == 0x7D0);
C_ASSERT(offsetof(CIFScrollManager, m_pScrollBar)           == 0x7D4);
C_ASSERT(offsetof(CIFScrollManager, m_items)                == 0x7D8);

// 0x00EECAD4: the CIFScrollManager runtime-class record (defined in CIFScrollManager.cpp).
extern SGWndRuntimeClass g_CIFScrollManagerRuntimeClass;
