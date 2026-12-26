#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFButton;

// CIFPageManager (RTTI .?AVCIFPageManager@@): the page selector of the CIF list windows (layout
// resinfo\ifpagemanager.txt; the item mall shop, the stall network, the silk lists ...): a group of
// numbered page buttons (CIFButton controls 50 ..) between "[" and "]" marks (controls 10 / 11), with
// the previous / next group arrows (controls 1 / 2). Selecting a page reports message 0x28070 up the
// window chain with pInfo[3] = the page and pInfo[5] = the page count. The CIF twin of
// CNIFPageManager. sizeof 0x3A8 (the factory CreateObject 0x649330 allocates 936 bytes). Runtime-class
// record 0xEE95C0 (registered at 0xD6AC20, deleter 0x648880), base CIFWnd.
//
// Primary vtable 0xD9D88C (CIFWnd's layout); overrides:
//   0 0x648930 GetClassMetadataAddress   1 0x649320 GetClassMetadataValue   2 0x6493A0 ~CIFPageManager
//   3 0x6488A0 GetSharedDispatchMetadata 10 0x649940 OnCreate              19 0x6493C0 OnWndMessage
//  35 0x6489D0 StubReturnZero35 (mouse move)
// Message map 0xD9D838 (entries stored by the dynamic initializer at 0xD6AC30 ..): OnPrevGroupClicked
// (0x6493F0, control 1), OnNextGroupClicked (0x6495A0, control 2), OnPageButton0Clicked ..
// OnPageButton9Clicked (0x6498A0 .. 0x649930, controls 50 .. 59).
class CIFPageManager : public CIFWnd
{
public:
    enum
    {
        MSG_PAGE_SELECTED = 0x28070,   // BubbleMessage code of a page change
        PAGE_INFO_PAGE    = 3,         // pInfo index of the selected page
        PAGE_INFO_COUNT   = 5,         // pInfo index of the page count
    };

    // The alignments of AlignButtons.
    enum
    {
        ALIGN_LEFT   = 0,
        ALIGN_CENTER = 1,
        ALIGN_RIGHT  = 2,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x648930): the CIFPageManager runtime-class record (0xEE95C0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x649320): the record's +0x0C dword (0xEE95CC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x648940 (scalar deleting 0x6493A0 frees through MemCacheFree).
    virtual ~CIFPageManager();
    // slot 3 (0x6488A0): the message map 0xD9D838.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x649940): the layout, the arrows and the marks, hidden. 1 (CIFWnd's is not called).
    virtual char OnCreate(int nParam);
    // slot 19 (0x6493C0): leaving (0x400A) drops the hover look of the page buttons; then CIFWnd's.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 35 (0x6489D0): the mouse moved to (x, y): the page button under it (not the current one)
    // gets the hover look. 1.
    virtual int StubReturnZero35(int nFlags, int x, int y);

public:
    // 0x6488B0
    CIFPageManager();

    // 0x649330: factory create entry of the runtime-class record: MemCacheAlloc(0x3A8) + ctor; NULL
    // when the allocation fails.
    static CIFPageManager* CreateObject();
    // 0x648880: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPageManager* pObject);

    // --- message-map handlers ---
    // 0x6493F0: the previous group of pages; its last page becomes the current one (reported).
    void OnPrevGroupClicked();
    // 0x6495A0: the next group of pages (when there is one); its first page becomes the current one.
    void OnNextGroupClicked();
    // 0x6498A0 .. 0x649930 (each "SelectPage(n)"): page button n of the group was clicked.
    void OnPageButton0Clicked() { SelectPage(0); }
    void OnPageButton1Clicked() { SelectPage(1); }
    void OnPageButton2Clicked() { SelectPage(2); }
    void OnPageButton3Clicked() { SelectPage(3); }
    void OnPageButton4Clicked() { SelectPage(4); }
    void OnPageButton5Clicked() { SelectPage(5); }
    void OnPageButton6Clicked() { SelectPage(6); }
    void OnPageButton7Clicked() { SelectPage(7); }
    void OnPageButton8Clicked() { SelectPage(8); }
    void OnPageButton9Clicked() { SelectPage(9); }

    // 0x648A80: nPageCount pages in groups of byGroupSize (0: all) buttons nButtonWidth (0: 20) pixels
    // wide (controls 50 ..), page 1 current; the window widens to the buttons; the marks and the
    // arrows around them.
    void ConfigurePageButtons(unsigned int nPageCount, BYTE byGroupSize, int nButtonWidth);
    // 0x648F30: place the arrows, the marks and the buttons in the window by byAlign (ALIGN_*).
    BYTE AlignButtons(BYTE byAlign);
    // 0x649790: page button nButton of the group becomes the current page (reported).
    void SelectPage(int nButton);
    // 0x6490F0: nPageCount pages, nPage current (its group shown); not before ConfigurePageButtons.
    void SetPages(unsigned int nPage, unsigned int nPageCount);

private:
    // 0x648980: every shown page button but the current one loses the hover look.
    void ClearPageHover();
    // 0x649090: show the arrows by the group position: previous when a group lies before, next after.
    void UpdatePrevNextButtons();
    // The look and the number of the shown page button nButton (the current page: selected colour and
    // bold, else normal).
    void ShowPageButton(int nButton);
    // Report the current page and the page count (message MSG_PAGE_SELECTED).
    void ReportPage();

    enum
    {
        CONTROL_PREV          = 1,
        CONTROL_NEXT          = 2,
        CONTROL_FIRST_MARK    = 10,
        CONTROL_LAST_MARK     = 11,
        CONTROL_PAGE_FIRST    = 50,
        MSG_MOUSE_LEAVE       = 0x400A,
    };

public:
    unsigned int    m_nPageCount;       // +0x36C
    unsigned int    m_nFirstPage;       // +0x370 the first page of the shown group (0-based)
    unsigned int    m_nCurrentPage;     // +0x374 (0-based)
    BYTE            m_byGroupSize;      // +0x378 page buttons per group
    BYTE            m_byShownButtons;   // +0x379 page buttons shown in the group
    BYTE            m_byAlign;          // +0x37A AlignButtons' alignment
    BYTE            m_byPad37B;
    int             m_nButtonWidth;     // +0x37C (ConfigurePageButtons; not set by the ctor)
    DWORD           m_dwNormalColor;    // +0x380 (ctor 0xFFFFFFFF)
    DWORD           m_dwHoverColor;     // +0x384 (ctor 0xFFFF9951)
    DWORD           m_dwSelectedColor;  // +0x388 (ctor 0xFFFF9951)
    CIFButton*      m_pPrevButton;      // +0x38C control 1
    CIFButton*      m_pNextButton;      // +0x390 control 2
    CIFWnd*         m_pFirstMark;       // +0x394 control 10 ("[")
    CIFWnd*         m_pLastMark;        // +0x398 control 11 ("]")
    CIFButton**     m_ppPageButtons;    // +0x39C m_byGroupSize buttons (operator new / free)
    DWORD           m_dwReserved3A0;
    DWORD           m_dwReserved3A4;

private:
    CIFPageManager(const CIFPageManager&);            // not defined
    CIFPageManager& operator=(const CIFPageManager&); // not defined
};

C_ASSERT(sizeof(CIFPageManager) == 0x3A8);
C_ASSERT(offsetof(CIFPageManager, m_nPageCount)      == 0x36C);
C_ASSERT(offsetof(CIFPageManager, m_byGroupSize)     == 0x378);
C_ASSERT(offsetof(CIFPageManager, m_byAlign)         == 0x37A);
C_ASSERT(offsetof(CIFPageManager, m_nButtonWidth)    == 0x37C);
C_ASSERT(offsetof(CIFPageManager, m_dwNormalColor)   == 0x380);
C_ASSERT(offsetof(CIFPageManager, m_pPrevButton)     == 0x38C);
C_ASSERT(offsetof(CIFPageManager, m_pFirstMark)      == 0x394);
C_ASSERT(offsetof(CIFPageManager, m_ppPageButtons)   == 0x39C);

// 0x00EE95C0: the CIFPageManager runtime-class record (defined in CIFPageManager.cpp).
extern SGWndRuntimeClass g_CIFPageManagerRuntimeClass;
