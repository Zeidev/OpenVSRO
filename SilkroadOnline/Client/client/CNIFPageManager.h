#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

struct SGWndRuntimeClass;
class CNIFButton;
class CNIFStatic;

// CNIFPageManager (RTTI .?AVCNIFPageManager@@, sriflib): the page selector of the NIF list windows
// (layout type 14, CNInterfaceManager; the stall network search, the open market, the silk lists
// ...): a group of numbered page buttons (controls 50 .., m_byGroupSize of them, 4 by default) between
// "[" and "]" marks, with the previous / next group arrows (controls 1 / 2,
// interface\mall\mall_page_prev / _next.ddj). Selecting a page reports message 0x28071 up the window
// chain with pInfo[3] = the page and pInfo[5] = the page count. sizeof 0x384 (the factory
// CreateObject 0x4854E0 allocates 900 bytes). Runtime-class record 0x115E110 (registered at
// 0xD64AF0, deleter 0x485550), base CNIFWnd.
//
// Primary vtable 0xE18B34 (CNIFWnd's layout); overrides:
//   0 0x4854C0 GetClassMetadataAddress   1 0x4854D0 GetClassMetadataValue   2 0x485600 ~CNIFPageManager
//   3 0x485570 GetSharedDispatchMetadata 10 0x485690 OnCreate              19 0x4858C0 OnWndMessage
//  35 0x485E40 StubReturnZero35 (mouse move)
// Secondary (CNIFTextBoard, 0xE18C04): only slot 0 (dtor thunk 0x486990).
// Message map 0xE15F00 (entries stored by the dynamic initializer at 0xD64B00 ..): OnPrevGroupClicked
// (0x485940, control 1), OnNextGroupClicked (0x485B60, control 2), OnPageButton0Clicked ..
// OnPageButton9Clicked (0x485DA0 .. 0x485E30, controls 50 .. 59).
class CNIFPageManager : public CNIFWnd
{
public:
    enum
    {
        MSG_PAGE_SELECTED = 0x28071,   // BubbleMessage code of a page change
        PAGE_INFO_PAGE    = 3,         // pInfo index of the selected page
        PAGE_INFO_COUNT   = 5,         // pInfo index of the page count
    };

    // The alignments of LayoutButtons.
    enum
    {
        ALIGN_LEFT   = 0,
        ALIGN_CENTER = 1,
        ALIGN_RIGHT  = 2,
    };

    // --- CNIFWnd slot overrides ---
    // slot 0 (0x4854C0): the CNIFPageManager runtime-class record (0x115E110).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4854D0): the record's +0x0C dword (0x115E11C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (the scalar deleting 0x485600 frees the page buttons array, ~CNIFWnd,
    // then MemCacheFree).
    virtual ~CNIFPageManager();
    // slot 3 (0x485570): the message map 0xE15F00.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x485690): the arrows and the marks (sized by the previous-arrow picture), hidden. 1.
    virtual char OnCreate(int nParam);
    // slot 19 (0x4858C0): leaving (0x400A) drops the hover look of the page buttons; then CNIFWnd's.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 35 (0x485E40): the mouse moved to (x, y): the page button under it (not the current one)
    // gets the hover look. 1.
    virtual int StubReturnZero35(int nFlags, int x, int y);

public:
    // 0x485580
    CNIFPageManager();

    // 0x4854E0: factory create entry of the runtime-class record: MemCacheAlloc(0x384) + ctor; NULL
    // when the allocation fails.
    static CNIFPageManager* CreateObject();
    // 0x485550: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFPageManager* pObject);

    // --- message-map handlers ---
    // 0x485940: the previous group of pages; its last page becomes the current one (reported).
    void OnPrevGroupClicked();
    // 0x485B60: the next group of pages (when there is one); its first page becomes the current one.
    void OnNextGroupClicked();
    // 0x485DA0 .. 0x485E30 (each "SelectPage(n)"): page button n of the group was clicked.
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

    // 0x485EE0 (CNInterfaceManager, layout type 14): ten pages in groups of four 20-pixel buttons
    // (controls 50 ..), page 1 current; the window widens to the buttons; the marks and the arrows
    // around them.
    void InitializePageButtons();
    // 0x4863A0: place the arrows, the marks and the buttons in the window by byAlign (ALIGN_*).
    BYTE LayoutButtons(BYTE byAlign);
    // 0x4865B0: page button nButton of the group becomes the current page (reported).
    void SelectPage(int nButton);
    // 0x4866C0: nPageCount pages, nPage current (its group shown); not before InitializePageButtons.
    void SetPages(unsigned int nPage, unsigned int nPageCount);

private:
    // 0x4858F0 (edi = this): every shown page button but the current one loses the hover look.
    void ClearPageHover();
    // The look of page button nButton (the current page: selected colour and bold, else normal).
    void ApplyButtonLook(int nButton);
    // Show the arrows by the group position: previous when a group lies before, next after.
    void UpdateArrows();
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
    unsigned int    m_nPageCount;       // +0x348 (InitializePageButtons: 10)
    unsigned int    m_nFirstPage;       // +0x34C the first page of the shown group (0-based)
    unsigned int    m_nCurrentPage;     // +0x350 (0-based)
    BYTE            m_byGroupSize;      // +0x354 page buttons per group (4)
    BYTE            m_byShownButtons;   // +0x355 page buttons shown in the group
    BYTE            m_byAlign;          // +0x356 LayoutButtons' alignment
    BYTE            m_byPad357;
    int             m_nButtonWidth;     // +0x358 (20)
    DWORD           m_dwNormalColor;    // +0x35C (ctor 0xFFFFFFFF)
    DWORD           m_dwHoverColor;     // +0x360 (ctor 0xFFFF9951)
    DWORD           m_dwSelectedColor;  // +0x364 (ctor 0xFFFF9951)
    CNIFButton*     m_pPrevButton;      // +0x368 control 1
    CNIFButton*     m_pNextButton;      // +0x36C control 2
    CNIFStatic*     m_pFirstMark;       // +0x370 control 10 ("[")
    CNIFStatic*     m_pLastMark;        // +0x374 control 11 ("]")
    CNIFButton**    m_ppPageButtons;    // +0x378 m_byGroupSize buttons (operator new / free)
    DWORD           m_dwReserved37C;
    DWORD           m_dwReserved380;

private:
    CNIFPageManager(const CNIFPageManager&);            // not defined
    CNIFPageManager& operator=(const CNIFPageManager&); // not defined
};

C_ASSERT(offsetof(CNIFPageManager, m_nPageCount)    == 0x348);
C_ASSERT(offsetof(CNIFPageManager, m_byGroupSize)   == 0x354);
C_ASSERT(offsetof(CNIFPageManager, m_nButtonWidth)  == 0x358);
C_ASSERT(offsetof(CNIFPageManager, m_dwNormalColor) == 0x35C);
C_ASSERT(offsetof(CNIFPageManager, m_pPrevButton)   == 0x368);
C_ASSERT(offsetof(CNIFPageManager, m_ppPageButtons) == 0x378);
C_ASSERT(sizeof(CNIFPageManager) == 0x384);

// 0x0115E110: the CNIFPageManager runtime-class record (defined in CNIFPageManager.cpp).
extern SGWndRuntimeClass g_CNIFPageManagerRuntimeClass;
