#include "ItemSerialHistoryDlg.h"

#include <commctrl.h>
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "resource.h"

using namespace ServerFramework;

// 0x10010D30
void ItemHistoryRow::Read(CMassiveMsg& reply)
{
    reply >> nSerial >> time >> dwItem >> dwData >> byStorage >> byOperation >> byFrom >> byTo;
    ReadMassiveString(&reply, strPosition);
    ReadMassiveString(&reply, strDescription);
    reply >> nGold;
}

// Display the decoded fields until the event and item-reference formatters are available.
void ItemHistoryRow::Append(HWND hList) const
{
    const int nRow = (int)ListView_AppendItemText(hList, "", 0);
    ListView_SetItemTextF(hList, nRow, 0, "%I64d", nSerial);
    ListView_SetItemTextF(hList, nRow, 1, "%d", byOperation);
    ListView_SetItemTextF(hList, nRow, 2, "%d", byStorage);
    ListView_SetItemTextF(hList, nRow, 3, "%d", byFrom);
    ListView_SetItemTextF(hList, nRow, 4, "%d", byTo);
    ListView_SetItemTextF(hList, nRow, 5, "%u", dwItem);
    ListView_SetItemTextF(hList, nRow, 6, "%s", strDescription.c_str());
    ListView_SetItemTextF(hList, nRow, 7, "%s", Timestamp_Format(&time).c_str());
    ListView_SetItemTextF(hList, nRow, 8, "%s", strPosition.c_str());
}

// Columns from 0x10011C50 and 0x10020540.
int ItemHistory_InsertColumns(HWND hList, bool bSerialDialog)
{
    const char* const names[] = {"Serial", "Operation", "Storage", "Slot From", "Slot To",
        "ItemName", "Description", "Time", "Position"};
    const int widths[] = {110, 100, bSerialDialog ? 80 : 120, 80, 80, 250, 350, 150, 200};
    for (size_t i = 0; i < _countof(names); ++i)
        ListView_InsertColumnA_2(hList, (int)i, names[i], widths[i], i ? LVCFMT_LEFT : LVCFMT_RIGHT);
    return _countof(names);
}

CItemSerialHistoryDlg::CItemSerialHistoryDlg(HINSTANCE hInstance, CWindowBase* pParent,
                                           const std::vector<ItemHistoryRow>& rows)
    : CWin32Dialog((UINT_PTR)hInstance, 104, pParent), m_Rows(rows), m_nColumns(0)
{
}

// 0x10010C40 (deleting destructor thunk).
CItemSerialHistoryDlg::~CItemSerialHistoryDlg()
{
}

// 0x10020540
LRESULT CItemSerialHistoryDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    const HWND hList = GetItem(IDC_1007);
    SendMessageA(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_HEADERDRAGDROP);
    m_nColumns = ItemHistory_InsertColumns(hList, true);
    InsertCommandHandler(IDC_1000, &CItemSerialHistoryDlg::OnRequestAll);
    InsertCommandHandler(IDC_1006, &CItemSerialHistoryDlg::OnCopy);
    for (size_t i = 0; i < m_Rows.size(); ++i)
        m_Rows[i].Append(hList);
    return 0;
}

LRESULT CItemSerialHistoryDlg::OnCopy(WPARAM, LPARAM)
{
    ListView_CopyAllToClipboard(GetItem(IDC_1007), m_nColumns);
    return 0;
}

// 0x10020820 closes the modal and requests an unbounded date range.
LRESULT CItemSerialHistoryDlg::OnRequestAll(WPARAM, LPARAM)
{
    return EndDialogWith(RequestAll);
}
