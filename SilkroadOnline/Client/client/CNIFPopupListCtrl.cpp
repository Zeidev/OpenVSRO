#include "CNIFPopupListCtrl.h"
#include "CNIFListCtrl.h"                       // the rows (control 4)
#include "CNIFVerticalScroll.h"                 // the bar (control 5)
#include "CNGFontCharManager.h"                 // SNGFont (the default font's point size)
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E2C0 (registered at 0xD64EA0): "CNIFPopupListCtrl", sizeof 0x7E0, base CNIFPopup.
SGWndRuntimeClass g_CNIFPopupListCtrlRuntimeClass("CNIFPopupListCtrl", CNIFPopupListCtrl::CreateObject,
                                                  CNIFPopupListCtrl::DestroyObject, &g_CNIFPopupRuntimeClass,
                                                  sizeof(CNIFPopupListCtrl), 0);

// 0xE15EC8: the CNIFPopupListCtrl message map {base map 0xE15EC0 (CNIFPopup's), entries 0xEE6318}:
// control 4 code 2 command 0x806F MSGSIG 0x26: OnListActivated; control 4 code 2 command 0x806E:
// OnListSelected; control 5 code 2 command 1: OnScrollPosChanged; the end entry. The handler pointers
// are stored by the dynamic initializer 0xD64EB0; the dispatcher is CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFPopupListCtrl, CNIFPopup)
    MSGMAP_ENTRY(0x2, 0x806F, 4, 4, MSGSIG_V_MESSAGE_HWND, CNIFPopupListCtrl::OnListActivated)   // 0x49B9D0
    MSGMAP_ENTRY(0x2, 0x806E, 4, 4, MSGSIG_V_MESSAGE_HWND, CNIFPopupListCtrl::OnListSelected)    // 0x49B9E0
    MSGMAP_ENTRY(0x2, 0x1, 5, 5, MSGSIG_V_MESSAGE_HWND, CNIFPopupListCtrl::OnScrollPosChanged)   // 0x49BA70
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_LIST = 4,
        CONTROL_BAR  = 5
    };

    enum { MSG_ITEM_SELECTED = 0x2806E };          // what the opener gets (as CNIFListCtrl sends it)

    // What the handlers of the row message get in place of a MSG: two pointers, to an argument and to
    // an info block whose fourth dword is the row (as CNIFListCtrl builds it).
    struct SSelectMessage
    {
        void* pArgument;   // +0x00 an unset local of the original
        int*  pInfo;       // +0x04 pInfo[3] = the selected row
    };
    C_ASSERT(sizeof(SSelectMessage) == 8);

    enum { SEL_INFO_DWORDS = 4, SEL_INFO_ROW = 3 };
    enum { POS_INFO_POSITION = 3 };

    const int   kVisibleRows        = 20;
    const int   kRowPadding         = 4;           // the row height over the default font's point size
    const DWORD kDefaultTextColor   = 0xFFFFFFFF;
    const DWORD kSelectedTextColor  = 0xFF8080FF;
    const DWORD kHoverTextColor     = 0xFFFFFF80;
    const DWORD kHoverRectColor     = 0xFF8080FF;
    const int   kListInset          = 4;           // the list's top-left inside the popup
    const int   kBarWidth           = 20;          // the width the popup gives up without the bar
    const int   kListMargin         = 8;           // the popup minus the list (both inset sides)
    const int   kBarStripWidth      = 16;          // the bar's own width
    const int   kBarTopOffset       = 16;
    const int   kBarHeightCut       = 48;
    const WPARAM kKeyEnter          = 13;
    const WPARAM kKeyEscape         = 27;
}

// (inlined into 0x49B5D0)
CNIFPopupListCtrl::CNIFPopupListCtrl()   // : CNIFPopup() (inlined: CNIFStretchWnd() 0x498E20)
{
}

// 0x49B750 (scalar deleting 0x49B720; the strings, then ~CNIFStretchWnd 0x498FD0)
CNIFPopupListCtrl::~CNIFPopupListCtrl()
{
}

// 0x49B5D0
CNIFPopupListCtrl* CNIFPopupListCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFPopupListCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFPopupListCtrl();
}

// 0x49B640
void CNIFPopupListCtrl::DestroyObject(CNIFPopupListCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFPopupListCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x49B5B0)
void* CNIFPopupListCtrl::GetClassMetadataAddress()
{
    return &g_CNIFPopupListCtrlRuntimeClass;
}

// slot 1 (0x49B5C0): the dword at record+0x0C (0x115E2CC).
INT_PTR CNIFPopupListCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFPopupListCtrlRuntimeClass.pParent;
}

// slot 3 (0x49B660)
void* CNIFPopupListCtrl::GetSharedDispatchMetadata()
{
    return &g_CNIFPopupListCtrlMessageMap;
}

CNIFListCtrl* CNIFPopupListCtrl::GetList()
{
    return static_cast<CNIFListCtrl*>(GetChildById(CONTROL_LIST));
}

CNIFVerticalScroll* CNIFPopupListCtrl::GetScrollBar()
{
    return static_cast<CNIFVerticalScroll*>(GetChildById(CONTROL_BAR));
}

// slot 10 (0x49B820)
char CNIFPopupListCtrl::OnCreate(int nParam)
{
    CNIFPopup::OnCreate(nParam);   // inlined: SetCapture (0xB9D980)

    RECT rc = { kListInset, kListInset, 0, 0 };
    CNIFListCtrl* pList = static_cast<CNIFListCtrl*>(CGWnd::CreateWnd(this, &g_CNIFListCtrlRuntimeClass, &rc,
                                                                      CONTROL_LIST, 0));
    pList->SetLayoutValue2(0);
    pList->SetLayoutValue1(0);
    pList->m_nMaxVisibleRows = kVisibleRows;
    const SNGFont* pFont = reinterpret_cast<const SNGFont*>(g_pMainFrame->GetFontHandle(0));
    pList->m_nRowHeight = pFont->pointSize + kRowPadding;
    // (an empty hook 0xB8F4C0 is called on the list here)
    pList->m_dwDefaultTextColor = kDefaultTextColor;
    pList->m_dwSelectedTextColor = kSelectedTextColor;
    pList->m_dwHoverTextColor = kHoverTextColor;
    pList->m_bFullRowHitTest = 1;
    pList->m_bShowHoverRect = 1;
    pList->m_dwHoverRectColor = kHoverRectColor;
    pList->m_bTrackHover = 1;

    CGWnd* pBar = CGWnd::CreateWnd(this, &g_CNIFVerticalScrollRuntimeClass, &rc, CONTROL_BAR, 0);
    pBar->SetVisible(0);
    return 1;
}

// slot 11 (0x49B910)
char CNIFPopupListCtrl::OnDestroy()
{
    return 1;
}

// slot 22 (0x49B920)
int CNIFPopupListCtrl::SetExtent(int cx, int cy)
{
    CNIFListCtrl* pList = GetList();
    const int nVisibleRows = pList->m_nMaxVisibleRows;
    bool bAllRowsFit = false;
    if ( pList->GetContentExtent() <= nVisibleRows )
    {
        cx -= kBarWidth;
        bAllRowsFit = true;
    }
    SetExtentAlias(cx, cy);
    int nListWidth = cx - kListMargin;
    if ( !bAllRowsFit )
        nListWidth -= kBarWidth;
    pList->SetExtent(nListWidth, cy - kListMargin);
    LayoutScrollBar();
    return 0;   // the original returns the residue of the bar layout
}

// 0x49BBA0
void CNIFPopupListCtrl::LayoutScrollBar()
{
    CNIFVerticalScroll* pBar = GetScrollBar();
    CNIFListCtrl* pList = GetList();
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    const int nVisibleRows = pList->m_nMaxVisibleRows;
    if ( pList->GetContentExtent() <= nVisibleRows )
    {
        pBar->SetVisible(0);
        pBar->SetupVertical((short)rc.bottom, 0, 0, 1);
        return;
    }

    pBar->SetVisible(1);
    const int x = rc.left + rc.right - kBarStripWidth;
    const int y = rc.top + kBarTopOffset;
    const int nHeight = rc.bottom - kBarHeightCut;
    pBar->SetExtentAlias(kBarStripWidth, nHeight);
    pBar->MoveTo(x, y);
    const int nHiddenRows = pList->GetContentExtent() - pList->m_nMaxVisibleRows;
    pBar->SetupVertical((short)nHeight, 0, nHiddenRows, 1);
}

// 0x49B9F0
void CNIFPopupListCtrl::CommitSelection()
{
    const int nRow = GetList()->m_nSelectedRow;
    // +0x7A0 holds the opener's window id (CNIFComboBox::OpenDropDown stores GetWindowId() there).
    CGWnd* pOpener = CGWnd::GetWindowById(m_dwOwnerId);
    if ( pOpener )
    {
        int nArgument;                    // passed unset
        int anInfo[SEL_INFO_DWORDS];      // only the row is set
        anInfo[SEL_INFO_ROW] = nRow;
        SSelectMessage msg;
        msg.pArgument = &nArgument;
        msg.pInfo = anInfo;
        s_pMessageSender = NULL;
        pOpener->BubbleMessage(GetControlId(), MSG_ITEM_SELECTED, reinterpret_cast<const MSG*>(&msg), NULL);
    }
    CGWnd::ScheduleWindowDelete(this);
}

// 0x49B9D0
void CNIFPopupListCtrl::OnListActivated(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CommitSelection();
}

// 0x49B9E0
void CNIFPopupListCtrl::OnListSelected(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CommitSelection();
}

// 0x49BA70
void CNIFPopupListCtrl::OnScrollPosChanged(const int* pInfo, const void* /*pArgument*/)
{
    GetList()->OnScrollPos(pInfo[POS_INFO_POSITION]);
}

// slot 36 (0x49BA90)
int CNIFPopupListCtrl::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    CNIFVerticalScroll* pBar = GetScrollBar();
    if ( nWheel > 0 )
        pBar->SetPos(pBar->m_nPos - pBar->m_nLineStep);
    else if ( nWheel < 0 )
        pBar->SetPos(pBar->m_nLineStep + pBar->m_nPos);
    return 1;
}

// slot 17 (0x49BAF0)
char CNIFPopupListCtrl::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_KEYUP )
    {
        if ( pMsg->wParam == kKeyEnter )
            CommitSelection();
        else if ( pMsg->wParam == kKeyEscape )
            CGWnd::ScheduleWindowDelete(this);
    }
    else if ( pMsg->message == WM_LBUTTONUP && !HitTestPoint(pMsg->pt.x, pMsg->pt.y) )
    {
        CGWnd::ScheduleWindowDelete(this);
        return 1;
    }
    if ( HitTestPoint(pMsg->pt.x, pMsg->pt.y) && !m_bDispatching )
    {
        m_bDispatching = TRUE;
        CGWndBase::DispatchInputTree(pMsg);
        m_bDispatching = FALSE;
    }
    return 1;
}
