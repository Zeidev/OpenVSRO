#include "MainWindow.h"

#include <commctrl.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "InsertIPDlg.h"
#include "IPString.h"
#include "resource.h"

using namespace ServerFramework;

// Fill and outline colour of a list cell.
enum
{
    IPBLOCK_CELL_SELECTED   = 0xC8FFFF,
    IPBLOCK_CELL_NORMAL     = 0xFFFFFF,
};

// 0x10009540: the item data of the selected item of the combo box, 0 when none is selected.
static LPARAM ComboBox_GetCurSelData(HWND hCombo)
{
    LRESULT nItem = ComboBox_GetCurSel(hCombo);
    if (nItem == CB_ERR)
        return 0;
    return SendMessageA(hCombo, CB_GETITEMDATA, nItem, 0);
}

// 0x100022D0
CMainWindow::CMainWindow()
{
    m_nColumns = 0;
    memset(m_aHandler, 0, sizeof(m_aHandler));
}

// 0x10002380
CMainWindow::~CMainWindow()
{
}

// 0x10002410
bool CMainWindow::Create(HINSTANCE hInstance, HWND hParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_IPBLOCK, hParent))
        return false;
    m_hIPType = GetItem(IDC_IP_TYPE);
    m_hList = GetItem(IDC_IP_LIST);
    m_hIP = GetItem(IDC_IP);
    SendMessageA(m_hIP, IPM_SETADDRESS, 0, 0);    // 0x465: the original shows 0.0.0.0, not an empty field
    SetLocaleFont(m_hList, 12);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    AddAnchor(m_hList, 0xF);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_IDX, "Idx", 60, 0);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_IP_BEGIN, "IP [Begin]", 120, 0);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_IP_END, "IP [End]", 120, 0);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_GM, "GM", 100, 0);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_ISSUE_DATE, "Issue Date", 130, 0);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_ISP_NAME, "ISP Name", 160, 0);
    ListView_InsertColumnA_2(m_hList, IPBLOCK_COLUMN_DESCRIPTION, "Description", 400, 0);
    m_nColumns = IPBLOCK_COLUMN_COUNT;
    InsertMsgHandler(WM_SIZE, &CMainWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CMainWindow::OnNotify);
    InsertCommandHandler(IDC_QUERY, &CMainWindow::OnQuery);
    InsertCommandHandler(IDC_CLEAR, &CMainWindow::OnClear);
    InsertCommandHandler(IDC_COPY_TO_CLIPBOARD, &CMainWindow::OnCopyToClipboard);
    Show(SW_SHOW);
    Update();
    return true;
}

// 0x100025F0
bool CMainWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_IPBLOCK_MSG_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_IPBLOCK_MSG_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x100025D0
void CMainWindow::Destroy()
{
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
}

// 0x10002630
LRESULT CMainWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10002640: custom drawing of the list's cells (white, light yellow when selected); every
// column but "IP [Begin]" may carry a colour code in the high byte of the row's item data.
LRESULT CMainWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_IP_LIST)
        return 0;
    NMHDR* pHeader = (NMHDR*)lParam;
    if (pHeader->code == NM_RCLICK)
    {
        OnListRClick(IDC_IP_LIST);
        return 0;
    }
    if (pHeader->code != NM_CUSTOMDRAW)
        return 0;

    NMLVCUSTOMDRAW* pDraw = (NMLVCUSTOMDRAW*)lParam;
    DWORD dwStage = pDraw->nmcd.dwDrawStage;
    if (dwStage == CDDS_PREPAINT)
    {
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_NOTIFYSUBITEMDRAW);
        return CDRF_NOTIFYSUBITEMDRAW;
    }
    if (dwStage == CDDS_ITEMPREPAINT)
    {
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_NOTIFYSUBITEMDRAW);
        return CDRF_NOTIFYSUBITEMDRAW;
    }
    if (dwStage != (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
    {
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_DODEFAULT);
        return 0;
    }

    char szText[260];
    LVITEMA item;
    item.mask = LVIF_TEXT | LVIF_STATE | LVIF_PARAM;
    item.iItem = (int)pDraw->nmcd.dwItemSpec;
    item.iSubItem = pDraw->iSubItem;
    item.state = 0;
    item.stateMask = 0;
    item.pszText = szText;
    item.cchTextMax = sizeof(szText);
    item.iImage = 0;
    item.lParam = 0;
    item.iIndent = 0;
    SendMessageA(pHeader->hwndFrom, LVM_GETITEMA, 0, (LPARAM)&item);

    RECT rc;
    rc.left = LVIR_BOUNDS;
    rc.top = item.iSubItem;
    SendMessageA(pHeader->hwndFrom, LVM_GETSUBITEMRECT, item.iItem, (LPARAM)&rc);
    if (SendMessageA(pHeader->hwndFrom, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED))
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, IPBLOCK_CELL_SELECTED, IPBLOCK_CELL_SELECTED);
    else
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, IPBLOCK_CELL_NORMAL, IPBLOCK_CELL_NORMAL);
    if (pDraw->iSubItem == IPBLOCK_COLUMN_IP_BEGIN)
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left + 5, rc.top, 0, "%s", szText);
    else
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left + 5, rc.top, 0, "^%d%s",
                            (int)item.lParam >> 24, szText);
    SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
    return CDRF_SKIPDEFAULT;
}

// 0x10002870
void CMainWindow::OnListRClick(int nCtrlID)
{
    GetItem(nCtrlID);
}

// 0x10002C40
LRESULT CMainWindow::OnCopyToClipboard(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (SendMessageA(m_hList, LVM_GETITEMCOUNT, 0, 0) == 0)
    {
        SMLog(SM_LOG_WARNING, "there is no data at result");
        return 0;
    }
    ListView_CopyAllToClipboard(m_hList, m_nColumns);
    SMLog(SM_LOG_NOTIFY, "IP data copyed to clipboard");
    return 0;
}

// 0x10002CA0
LRESULT CMainWindow::OnClear(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    SendMessageA(m_hIP, IPM_SETADDRESS, 0, 0);    // 0x465: the original shows 0.0.0.0, not an empty field
    SendMessageA(m_hList, LVM_DELETEALLITEMS, 0, 0);
    EnableItem(IDC_IP_TYPE, true);
    return 0;
}

// 0x10002CF0: the request was never written; the values read are dropped.
LRESULT CMainWindow::OnQuery(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    EnableItem(IDC_IP_TYPE, false);
    DWORD dwIP = 0;
    SendMessageA(m_hIP, IPM_GETADDRESS, 0, (LPARAM)&dwIP);
    ComboBox_GetCurSelData(m_hIPType);
    return 0;
}

// 0x10002880
void CMainWindow::InsertIP()
{
    CInsertIPDlg dlg;
    dlg.m_hInstance = m_hInstance;
    dlg.m_hParent = m_hWnd;
    if (dlg.DoModal() != IDOK)
        return;

    DWORD dwBegin = IP_FromString(dlg.m_strIPBegin);
    DWORD dwEnd = IP_FromString(dlg.m_strIPEnd);
    if (dwBegin > dwEnd || !dwBegin || !dwEnd)
    {
        SMLog(SM_LOG_WARNING, "Invalid IP Range! Check it!!");
        return;
    }

    int nCount = (int)SendMessageA(m_hList, LVM_GETITEMCOUNT, 0, 0);
    for (int nItem = 0; nItem < nCount; ++nItem)
    {
        std::string strRowBegin = ListView_GetItemTextString(m_hList, nItem,
                                                             IPBLOCK_COLUMN_IP_BEGIN);
        std::string strRowEnd = ListView_GetItemTextString(m_hList, nItem, IPBLOCK_COLUMN_IP_END);
        DWORD dwRowBegin = IP_FromString(strRowBegin);
        DWORD dwRowEnd = IP_FromString(strRowEnd);
        if ((dwRowBegin <= dwBegin && dwRowEnd >= dwBegin) ||
            (dwRowBegin <= dwEnd && dwRowEnd >= dwEnd) ||
            (dwBegin <= dwRowBegin && dwEnd >= dwRowBegin) ||
            (dwBegin <= dwRowEnd && dwEnd >= dwRowEnd))
        {
            SMLog(SM_LOG_WARNING,
                  "IP Range[%d.%d.%d.%d ~ %d.%d.%d.%d] was Overlapped with "
                  "[%d.%d.%d.%d ~ %d.%d.%d.%d]! Check it!!",
                  dwBegin >> 24, (dwBegin >> 16) & 0xFF, (dwBegin >> 8) & 0xFF, dwBegin & 0xFF,
                  dwEnd >> 24, (dwEnd >> 16) & 0xFF, (dwEnd >> 8) & 0xFF, dwEnd & 0xFF,
                  dwRowBegin >> 24, (dwRowBegin >> 16) & 0xFF, (dwRowBegin >> 8) & 0xFF,
                  dwRowBegin & 0xFF,
                  dwRowEnd >> 24, (dwRowEnd >> 16) & 0xFF, (dwRowEnd >> 8) & 0xFF,
                  dwRowEnd & 0xFF);
            return;
        }
    }
    // The original ends here: the new range is neither added to the list nor sent.
}

// 0x10002B90
DWORD CMainWindow::GetItemIdx(int nItem)
{
    DWORD dwIdx = 0;
    std::string strIdx = ListView_GetItemTextString(m_hList, nItem, IPBLOCK_COLUMN_IDX);
    StringToNumber(strIdx, &dwIdx);
    return dwIdx;
}
