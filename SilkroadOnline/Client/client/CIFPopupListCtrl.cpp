#include "CIFPopupListCtrl.h"
#include "CIFListCtrl.h"                        // the rows (control 4)
#include "CIFVerticalScroll.h"                  // the bar (control 5)
#include "CNGFontCharManager.h"                 // SNGFont (the default font's point size)
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE96A0 (registered at 0xD6AEA0): "CIFPopupListCtrl", sizeof 0x804, base CIFPopup.
SGWndRuntimeClass g_CIFPopupListCtrlRuntimeClass("CIFPopupListCtrl", CIFPopupListCtrl::CreateObject,
                                                 CIFPopupListCtrl::DestroyObject, &g_CIFPopupRuntimeClass,
                                                 sizeof(CIFPopupListCtrl), 0);

// 0xD9DBFC: the CIFPopupListCtrl message map {base map 0xD9DAD4 (CIFPopup's), entries 0xEB66F8}: control
// 4 MSGSIG 0x26: OnListActivated; control 4 code 2 command 0x806D: OnListSelected; control 5 code 2
// command 1: CIFPopup::OnListScrollMessage; the end entry. The handler pointers are stored by the
// dynamic initializer 0xD6AEB0; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFPopupListCtrl, CIFPopup)
    MSGMAP_ENTRY(0x2, 0x806E, 4, 4, MSGSIG_V_MESSAGE_HWND, CIFPopupListCtrl::OnListActivated)   // 0x64C990
    MSGMAP_ENTRY(0x2, 0x806D, 4, 4, MSGSIG_V_MESSAGE_HWND, CIFPopupListCtrl::OnListSelected)    // 0x64C9A0
    MSGMAP_ENTRY(0x2, 0x1, 5, 5, MSGSIG_V_MESSAGE_HWND, CIFPopup::OnListScrollMessage)          // 0x64C6E0
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_LIST = 4,
        CONTROL_BAR  = 5
    };

    enum { MSG_ITEM_SELECTED = 0x2806D };          // what the opener gets (CIFComboBox::OnDropDownSelect)

    // What the handlers of the row message get in place of a MSG: two pointers, to an argument and to
    // an info block whose fourth dword is the row.
    struct SSelectMessage
    {
        void* pArgument;   // +0x00 an unset local of the original
        int*  pInfo;       // +0x04 pInfo[3] = the selected row
    };
    C_ASSERT(sizeof(SSelectMessage) == 8);

    enum { SEL_INFO_DWORDS = 4, SEL_INFO_ROW = 3 };

    const int    kVisibleRows       = 20;
    const int    kRowPadding        = 4;           // the row height over the default font's point size
    const DWORD  kDefaultTextColor  = 0xFFFFFFFF;
    const DWORD  kSelectedTextColor = 0xFF8080FF;
    const DWORD  kHoverTextColor    = 0xFFFFFF80;
    const DWORD  kHoverRectColor    = 0xFF8080FF;
    const int    kListInset         = 4;           // the list's top-left inside the popup
    const int    kBarWidth          = 20;          // the width the popup gives up without the bar
    const int    kListMargin        = 8;           // the popup minus the list (both inset sides)
    const int    kBarStripWidth     = 16;          // the bar's own width
    const int    kBarTopOffset      = 16;
    const int    kBarHeightCut      = 48;
    const WPARAM kKeyEnter          = 13;
    const WPARAM kKeyEscape         = 27;
}

// 0x64C9B0
CIFPopupListCtrl::CIFPopupListCtrl()   // : CIFPopup() (0x64C400)
{
}

// 0x64CA30 (scalar deleting 0x64CB30, CTextBoard thunk 0x64CA10; the strings, then ~CIFStretchWnd 0x8192B0)
CIFPopupListCtrl::~CIFPopupListCtrl()
{
}

// 0x64CAC0
CIFPopupListCtrl* CIFPopupListCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPopupListCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPopupListCtrl();
}

// 0x64C580
void CIFPopupListCtrl::DestroyObject(CIFPopupListCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPopupListCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64CA00)
void* CIFPopupListCtrl::GetClassMetadataAddress()
{
    return &g_CIFPopupListCtrlRuntimeClass;
}

// slot 1 (0x64CA20): the dword at record+0x0C (0xEE96AC).
INT_PTR CIFPopupListCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPopupListCtrlRuntimeClass.pParent;
}

// slot 3 (0x64C5A0)
void* CIFPopupListCtrl::GetSharedDispatchMetadata()
{
    return &g_CIFPopupListCtrlMessageMap;
}

// 0x64C6C0
CIFListCtrl* CIFPopupListCtrl::GetList()
{
    return static_cast<CIFListCtrl*>(GetChildById(CONTROL_LIST));
}

// 0x64C6D0
CIFVerticalScroll* CIFPopupListCtrl::GetScrollBar()
{
    return static_cast<CIFVerticalScroll*>(GetChildById(CONTROL_BAR));
}

// slot 10 (0x64C5B0)
char CIFPopupListCtrl::OnCreate(int nParam)
{
    CIFPopup::OnCreate(nParam);   // SetCapture

    RECT rc = { kListInset, kListInset, 0, 0 };
    CIFListCtrl* pList = static_cast<CIFListCtrl*>(CGWnd::CreateWnd(this, &g_CIFListCtrlRuntimeClass, &rc,
                                                                    CONTROL_LIST, 0));
    pList->SetLayoutValue2(0);
    pList->SetLayoutValue1(0);
    pList->m_nMaxVisibleRows = kVisibleRows;
    const SNGFont* pFont = reinterpret_cast<const SNGFont*>(g_pMainFrame->GetFontHandle(0));
    pList->SetRowHeight(pFont->pointSize + kRowPadding);
    // (an empty hook 0xB8F4C0 is called on the list here)
    pList->SetStateTextColors(kDefaultTextColor, kSelectedTextColor, kHoverTextColor);
    pList->SetFullRowHitTest(1);
    pList->SetShowHoverRect(1);
    pList->SetHoverRectColor(kHoverRectColor);
    pList->SetTrackHover(1);

    CGWnd* pBar = CGWnd::CreateWnd(this, &g_CIFVerticalScrollRuntimeClass, &rc, CONTROL_BAR, 0);
    pBar->SetVisible(0);
    return 1;
}

// slot 11 (0x64C6B0)
char CIFPopupListCtrl::OnDestroy()
{
    return 1;
}

// slot 22 (0x64C820)
int CIFPopupListCtrl::SetExtent(int cx, int cy)
{
    CIFListCtrl* pList = GetList();
    const int nVisibleRows = pList->m_nMaxVisibleRows;
    bool bAllRowsFit = false;
    if ( pList->GetContentExtent() <= nVisibleRows )
    {
        cx -= kBarWidth;
        bAllRowsFit = true;
    }
    CIFWnd::SetExtent(cx, cy);   // 0x652950
    int nListWidth = cx - kListMargin;
    if ( !bAllRowsFit )
        nListWidth -= kBarWidth;
    pList->SetExtent(nListWidth, cy - kListMargin);
    UpdateScrollBar();
    return 0;   // the original returns the residue of the bar layout
}

// 0x64C740
void CIFPopupListCtrl::UpdateScrollBar()
{
    CIFVerticalScroll* pBar = GetScrollBar();
    CIFListCtrl* pList = GetList();
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    const int nVisibleRows = pList->m_nMaxVisibleRows;
    if ( pList->GetContentExtent() <= nVisibleRows )
    {
        pBar->SetVisible(0);
        pBar->Initialize((short)rc.bottom, 0, 0, 1);
        return;
    }

    pBar->SetVisible(1);
    const int x = rc.left + rc.right - kBarStripWidth;
    const int y = rc.top + kBarTopOffset;
    const int nHeight = rc.bottom - kBarHeightCut;
    pBar->SetExtentAlias(kBarStripWidth, nHeight);
    pBar->MoveTo(x, y);
    const int nHiddenRows = pList->GetContentExtent() - pList->m_nMaxVisibleRows;
    pBar->Initialize((short)nHeight, 0, nHiddenRows, 1);
}

// 0x64C890
void CIFPopupListCtrl::CommitSelection()
{
    const int nRow = GetList()->GetSelectedRow();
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

// 0x64C990
void CIFPopupListCtrl::OnListActivated(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CommitSelection();
}

// 0x64C9A0
void CIFPopupListCtrl::OnListSelected(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CommitSelection();
}

// slot 36 (0x64C700)
int CIFPopupListCtrl::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        GetScrollBar()->ScrollBackward(0);   // one line step
    else if ( nWheel < 0 )
        GetScrollBar()->ScrollBy(0);
    return 1;
}

// slot 17 (0x64C910)
char CIFPopupListCtrl::DispatchInputTree(MSG* pMsg)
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
    if ( HitTestPoint(pMsg->pt.x, pMsg->pt.y) )
        CIFPopup::DispatchInputTree(pMsg);   // 0x64C460: the whole tree, not re-entrantly
    return 1;
}
