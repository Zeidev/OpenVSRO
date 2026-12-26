#include "SR_Statistics.h"

#include <commctrl.h>
#include <stdlib.h>
#include "BSLib/Util/DateTimeUtil.h"
#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "resource.h"

using namespace ServerFramework;

namespace
{
const WORD StatisticsRequest = 0x4005;
const WORD StatisticsReply = 0x8005;
const WORD RelayRequest = 0x7203;
const WORD RelayFailure = 0xB203;

struct StatisticsTarget
{
    BYTE byID;
    const char* pszName;
    int anWidths[6];
    const char* apszColumns[6];
};

const StatisticsTarget Targets[] =
{
    {1,  "GoldAmount", {150, 150}, {"GoldAmount", "Avg ( GoldAmount ) "}},
    {2,  "Level Distribution", {50, 50, 150}, {"Begin", "End", "Count"}},
    {3,  "Char LastLogout", {150, 150, 80, 80, 150, 150},
        {"Begin Time", "End Time", "Begin Level", "End Level", "Logout Count", "Total Count"}},
    {4,  "Level Ranking(Top100)", {60, 150, 80, 80, 150},
        {"Ranking", "CharName", "CurLevel", "MaxLevel", "Exp Offset"}},
    {25, "Training Camp Ranking", {50, 150, 50}, {"Ranking", "Mentor Name", "Buff Rank"}},
    {5,  "GoldAmount by LevelBound", {50, 50, 150, 150, 100},
        {"Begin", "End", "GoldAmount", "GoldAverage", "CharCount"}},
    {6,  "Guild", {40, 200, 150}, {"Num", "GuildName", "GuildMemberCount"}},
    {7,  "Char Gold Ranking(Top100)", {60, 150, 150}, {"Ranking", "CharName", "GoldAmount"}},
    {10, "User Gold Ranking(Top100)", {60, 150, 150}, {"Ranking", "AccountID", "GoldAmount"}},
    {8,  "Cash Item Ranking", {60, 200, 150}, {"Ranking", "CashItemName", "Sold Amount"}},
    {9,  "Char Type Distribution", {60, 100, 250, 50, 50},
        {"Ranking", "CharType", "CodeName", "Sex", "Count"}},
    {11, "Current Trijob Rewards", {150, 200}, {"JobGuild", "Reward"}},
    {13, "Gold Increment by Trade", {150, 150, 100, 100, 100, 100},
        {"Begin Time", "End Time", "Paid", "Income", "HunterProfit", "Increment"}},
};

#pragma pack(push, 1)
struct GoldRow { __int64 nGold, nAverageGold; };
struct LevelRow { BYTE byMin, byMax; int nCount; };
struct LogoutRow { TIMESTAMP_STRUCT begin, end; BYTE byMin, byMax; int nActive, nTotal; };
struct RankRow { char szName[64]; BYTE byLevel, byMaxLevel; __int64 nExperience; };
struct LevelGoldRow { BYTE byMin, byMax; __int64 nGold, nAverageGold; int nCount; };
struct GuildRow { char szName[64]; int nCount; };
struct CharacterGoldRow { char szName[64]; __int64 nGold; };
struct AccountGoldRow { char szName[128]; __int64 nGold; };
struct ObjectCountRow { DWORD dwRefID; int nCount; };
struct JobRow { BYTE byJob; __int64 nReward; };
struct TradeRow { TIMESTAMP_STRUCT begin, end; __int64 nStart, nEnd, nExpense; };
struct TrainingRow { int nRank; char szName[64]; BYTE byCount; };
#pragma pack(pop)

C_ASSERT(sizeof(LogoutRow) == 42);
C_ASSERT(sizeof(RankRow) == 74);
C_ASSERT(sizeof(LevelGoldRow) == 22);
C_ASSERT(sizeof(TradeRow) == 56);
C_ASSERT(sizeof(TrainingRow) == 69);

const char* QueryErrorText(BYTE byError)
{
    switch (byError)
    {
    case 2: return "unknown";
    case 3: return "invalid operation";
    case 4: return "cannot find target";
    case 5:
    case 7: return "db query failed";
    case 6: return "cannot find character";
    case 8: return "invalid session id";
    case 9: return "invalid overlap id";
    case 12: return "invalid storage type";
    }
    return NULL;
}
}

// 0x10001850
CStatisticsWindow::CStatisticsWindow()
    : m_hShard(NULL), m_hTarget(NULL), m_hList(NULL), m_nColumns(0)
{
}

// 0x100018B0
CStatisticsWindow::~CStatisticsWindow()
{
}

// 0x100018C0
bool CStatisticsWindow::Create(HINSTANCE hInstance)
{
    if (!CWin32Dialog::Create(hInstance, 107, (HWND)NULL))
        return false;

    m_hShard = GetItem(IDC_1045);
    m_hTarget = GetItem(IDC_1058);
    m_hList = GetItem(IDC_1060);
    SendMessageA(m_hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    AddAnchor(m_hList, 0xF);
    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        const CERT_SHARD& shard = **it;
        ComboBox_AddStringFmtWithData(m_hShard, shard.wID, "%s", shard.szName);
    }
    for (size_t i = 0; i < _countof(Targets); ++i)
        ComboBox_AddStringFmtWithData(m_hTarget, Targets[i].byID, "%s", Targets[i].pszName);
    SendMessageA(m_hShard, CB_SETCURSEL, 0, 0);
    SendMessageA(m_hTarget, CB_SETCURSEL, 0, 0);

    InsertMsgHandler(WM_SIZE, &CStatisticsWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CStatisticsWindow::OnCustomDraw);
    InsertCommandHandler(IDC_1001, &CStatisticsWindow::OnQuery);
    InsertCommandHandler(IDC_1053, &CStatisticsWindow::OnCopy);
    InsertCommandHandlerWithCode(this, IDC_1058, CBN_SELCHANGE, &CStatisticsWindow::OnTargetChanged);

    ShowTargetControls(1);
    const int hidden[] = {IDC_1086, IDC_1095, IDC_1096};
    for (size_t i = 0; i < _countof(hidden); ++i)
        ShowWindow(GetItem(hidden[i]), SW_HIDE);
    ShowWindow(GetItem(IDC_1085), SW_SHOWNORMAL);
    m_ReferenceData.Load();
    return true;
}

// 0x10001BE0
void CStatisticsWindow::ReleaseReferenceData()
{
    m_ReferenceData.Clear();
}

// 0x10001C20
LRESULT CStatisticsWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x10003C70
void CStatisticsWindow::ShowTargetControls(BYTE byTarget)
{
    const bool bRange = byTarget == 8 || byTarget == 13;
    const bool bDistribution = byTarget == 2;
    const bool bResolution = byTarget == 13;
    const int start[] = {IDC_1079, IDC_1063};
    const int range[] = {IDC_1064, IDC_1080, IDC_1065, IDC_1066};
    const int distribution[] = {IDC_1081, IDC_1077, IDC_1084};
    const int resolution[] = {IDC_1082, IDC_1098};

    for (size_t i = 0; i < _countof(start); ++i)
        ShowWindow(GetItem(start[i]), bRange || byTarget == 3 ? SW_SHOW : SW_HIDE);
    for (size_t i = 0; i < _countof(range); ++i)
        ShowWindow(GetItem(range[i]), bRange ? SW_SHOW : SW_HIDE);
    for (size_t i = 0; i < _countof(distribution); ++i)
        ShowWindow(GetItem(distribution[i]), bDistribution ? SW_SHOW : SW_HIDE);
    for (size_t i = 0; i < _countof(resolution); ++i)
        ShowWindow(GetItem(resolution[i]), bResolution ? SW_SHOW : SW_HIDE);
}

// 0x10001C30
LRESULT CStatisticsWindow::OnTargetChanged(WPARAM, LPARAM)
{
    const BYTE byTarget = (BYTE)ComboBox_GetCurSelData(m_hTarget);
    ShowTargetControls(byTarget);
    if (byTarget == 2)
        SetItemText(IDC_1077, "5");
    else if (byTarget == 13)
        SetItemText(IDC_1098, "10");
    return 0;
}

// 0x10003650 (enabled state).
void CStatisticsWindow::SetQueryEnabled(bool bEnabled)
{
    EnableItem(IDC_1045, bEnabled);
    EnableItem(IDC_1058, bEnabled);
    EnableItem(IDC_1001, bEnabled);
}

// 0x10001C90
LRESULT CStatisticsWindow::OnQuery(WPARAM, LPARAM)
{
    if (!g_pSMArch->HasPermission("Shard_Statistics"))
    {
        SMLog(SM_LOG_FATAL, "permission denied!!");
        return 0;
    }

    const WORD wShard = (WORD)ComboBox_GetCurSelData(m_hShard);
    const BYTE byTarget = (BYTE)ComboBox_GetCurSelData(m_hTarget);
    if (!byTarget)
    {
        SMLog(SM_LOG_WARNING, "please select target");
        return 0;
    }

    const CERT_SHARD* pShard = g_pSMArch->FindShard(wShard);
    if (!pShard)
        return 0;

    CMsg* pRequest = g_pSMNet->AllocMsg(RelayRequest);
    *pRequest << pShard->wManagerID << StatisticsRequest << byTarget;

    switch (byTarget)
    {
    case 2:
    {
        char szValue[7] = {};
        GetWindowTextA(GetItem(IDC_1077), szValue, _countof(szValue));
        const long nValue = atol(szValue);
        if (nValue < 1 || nValue > 127)
        {
            MessageBoxA(m_hWnd, "Distribution value is 1 ~ 127", "", MB_OK);
            g_pSMNet->ReleaseMsg(pRequest);
            return 0;
        }
        *pRequest << (BYTE)nValue;
        break;
    }
    case 3:
        *pRequest << DateTimePicker_FormatDateTimeString(GetItem(IDC_1063), NULL) << (BYTE)5;
        break;
    case 4: case 7: case 10:
        *pRequest << (BYTE)100;
        break;
    case 5:
        *pRequest << (BYTE)5;
        break;
    case 8: case 13:
        if (byTarget == 13)
        {
            const BYTE byMinutes = (BYTE)atol(GetItemText(IDC_1098).c_str());
            if (byMinutes < 10 || byMinutes > 60)
            {
                MessageBoxA(m_hWnd, "Time Resolution must be 10 ~ 60.", "Time Resolution error", MB_OK);
                g_pSMNet->ReleaseMsg(pRequest);
                return 0;
            }
            *pRequest << byMinutes;
        }
        *pRequest << DateTimePicker_FormatDateTimeString(GetItem(IDC_1063), GetItem(IDC_1064))
                  << DateTimePicker_FormatDateTimeString(GetItem(IDC_1065), GetItem(IDC_1066));
        break;
    }

    g_pSMNet->SendMsg(pRequest);
    SetQueryEnabled(false);
    return 0;
}

// 0x10003C00
LRESULT CStatisticsWindow::OnCopy(WPARAM, LPARAM)
{
    if (m_nColumns && ListView_GetItemCount(m_hList))
    {
        ListView_CopyAllToClipboard(m_hList, m_nColumns);
        SMLog(SM_LOG_NOTIFY, "result data copyed to clipboard");
    }
    else
        SMLog(SM_LOG_WARNING, "there is no data at result");
    return 0;
}

// 0x10003DC0
LRESULT CStatisticsWindow::OnCustomDraw(WPARAM wParam, LPARAM lParam)
{
    if (wParam == IDC_1084)
    {
        NMUPDOWN* pSpin = reinterpret_cast<NMUPDOWN*>(lParam);
        pSpin->iDelta = -pSpin->iDelta;
        return 0;
    }
    NMHDR* pHeader = reinterpret_cast<NMHDR*>(lParam);
    if (wParam != IDC_1060 || pHeader->code != NM_CUSTOMDRAW)
        return 0;

    NMLVCUSTOMDRAW& draw = *reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
    const DWORD dwStage = draw.nmcd.dwDrawStage;
    LRESULT nResult = CDRF_DODEFAULT;
    if (dwStage == CDDS_PREPAINT || dwStage == CDDS_ITEMPREPAINT)
        nResult = CDRF_NOTIFYSUBITEMDRAW;
    else if (dwStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
    {
        char szText[260] = "";
        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_STATE | LVIF_PARAM;
        item.iItem = (int)draw.nmcd.dwItemSpec;
        item.iSubItem = draw.iSubItem;
        item.pszText = szText;
        item.cchTextMax = _countof(szText);
        SendMessageA(m_hList, LVM_GETITEMA, 0, (LPARAM)&item);

        RECT rect = {LVIR_BOUNDS, item.iSubItem, 0, 0};
        SendMessageA(m_hList, LVM_GETSUBITEMRECT, item.iItem, (LPARAM)&rect);
        const COLORREF color = ListView_GetItemState(m_hList, item.iItem, LVIS_SELECTED)
                             ? 0xC8FFFF : 0xFFFFFF;
        Gdi_DrawRectFillOutline(draw.nmcd.hdc, &rect, color, color);
        if (draw.iSubItem == 1)
            Gdi_TextOutColoredf(draw.nmcd.hdc, rect.left + 5, rect.top, 0, "%s", szText);
        else
            Gdi_TextOutColoredf(draw.nmcd.hdc, rect.left + 5, rect.top, 0, "^%d%s",
                                (int)item.lParam >> 24, szText);
        nResult = CDRF_SKIPDEFAULT;
    }
    SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, nResult);
    return nResult;
}

// 0x10004080
bool CStatisticsWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        if (pMsg->GetOpcode() != RelayFailure)
            return false;
        // 0x10004240. Only the failure of a statistics request ({2, body, opcode}, read from the
        // start of the payload: the plugins before may have read it) unlocks Query (the original
        // unlocks it on the failure of any plugin's request).
        const bool bOurs = pMsg->GetWritePos() >= MSG_HEADER_SIZE + 5
            && *(const WORD*)pMsg->PtrAt(MSG_HEADER_SIZE + 3) == StatisticsRequest;
        pMsg->SkipRemaining();
        if (bOurs)
            SetQueryEnabled(true);
        return true;
    }
    if (pMassive)
    {
        if (pMassive->GetOpcode() != StatisticsReply)
            return false;
        ReadReply(*pMassive);
    }
    return true;
}

// 0x10003690
void CStatisticsWindow::ResetColumns(BYTE byTarget)
{
    ListView_DeleteAllItems(m_hList);
    for (int n = 0; n < m_nColumns; ++n)
        ListView_DeleteColumn(m_hList, 0);
    m_nColumns = 0;
    for (size_t i = 0; i < _countof(Targets); ++i)
    {
        if (Targets[i].byID != byTarget)
            continue;
        const StatisticsTarget& target = Targets[i];
        while (m_nColumns < _countof(target.anWidths) && target.anWidths[m_nColumns])
        {
            ListView_InsertColumnA_2(m_hList, m_nColumns, target.apszColumns[m_nColumns],
                                     target.anWidths[m_nColumns], LVCFMT_LEFT);
            ++m_nColumns;
        }
        break;
    }
}

// 0x100040C0 and 0x100021B0 (reply state and row rendering).
void CStatisticsWindow::ReadReply(CMassiveMsg& reply)
{
    BYTE byStatus = 0;
    reply >> byStatus;
    SetQueryEnabled(true);
    if (byStatus == 2)
    {
        BYTE byError = 0;
        reply >> byError;
        const char* pszError = QueryErrorText(byError);
        if (pszError)
            SMLog(SM_LOG_FATAL, "query error : ^2%s", pszError);
        else
            SMLog(SM_LOG_FATAL, "query error : ^2invalid Error Code(%d)", byError);
        return;
    }

    BYTE byTarget = 0;
    reply >> byTarget;
    ResetColumns(byTarget);
    if (!m_nColumns)
        return;

    int nTotal = 0;
    __int64 nStart = 0, nEnd = 0, nExpense = 0;
    BYTE byMore = 0;
    const char* const jobs[] = {"None", "Trader", "Robber", "Hunter"};

    for (reply >> byMore; byMore; reply >> byMore)
    {
        if (byTarget == 8 || byTarget == 9)
        {
            ObjectCountRow row;
            reply >> row;
            if (byTarget == 8)
            {
                const std::string strName = m_ReferenceData.ItemName(row.dwRefID);
                const int n = (int)ListView_AppendItemText(m_hList, "", 0);
                ListView_SetItemTextF(m_hList, n, 0, "%d", n + 1);
                ListView_SetItemTextF(m_hList, n, 1, "%s", strName.c_str());
                ListView_SetItemTextF(m_hList, n, 2, "%d", row.nCount);
            }
            else
            {
                std::string strCode, strType;
                bool bMale = false;
                if (!row.dwRefID || !m_ReferenceData.Character(row.dwRefID, strCode, strType, bMale))
                    continue;
                const int n = (int)ListView_AppendItemText(m_hList, "", 0);
                ListView_SetItemTextF(m_hList, n, 0, "%d", n + 1);
                ListView_SetItemTextF(m_hList, n, 1, "%s", strType.c_str());
                ListView_SetItemTextF(m_hList, n, 2, "%s", strCode.c_str());
                ListView_SetItemTextF(m_hList, n, 3, "%s", bMale ? "Male" : "Female");
                ListView_SetItemTextF(m_hList, n, 4, "%d", row.nCount);
            }
            continue;
        }
        const int n = (int)ListView_AppendItemText(m_hList, "", 0);
        switch (byTarget)
        {
        case 1:
        {
            GoldRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%I64d", row.nGold);
            ListView_SetItemTextF(m_hList, n, 1, "%I64d", row.nAverageGold);
            break;
        }
        case 2:
        {
            LevelRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", row.byMin);
            ListView_SetItemTextF(m_hList, n, 1, "%d", row.byMax);
            ListView_SetItemTextF(m_hList, n, 2, "%d", row.nCount);
            nTotal += row.nCount;
            break;
        }
        case 3:
        {
            LogoutRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%s", Timestamp_Format(&row.begin).c_str());
            ListView_SetItemTextF(m_hList, n, 1, "%s", Timestamp_Format(&row.end).c_str());
            ListView_SetItemTextF(m_hList, n, 2, "%d", row.byMin);
            ListView_SetItemTextF(m_hList, n, 3, "%d", row.byMax);
            ListView_SetItemTextF(m_hList, n, 4, "%d", row.nActive);
            ListView_SetItemTextF(m_hList, n, 5, "%d", row.nTotal);
            break;
        }
        case 4:
        {
            RankRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", n + 1);
            ListView_SetItemTextF(m_hList, n, 1, "%.*s", sizeof(row.szName), row.szName);
            ListView_SetItemTextF(m_hList, n, 2, "%d", row.byLevel);
            ListView_SetItemTextF(m_hList, n, 3, "%d", row.byMaxLevel);
            ListView_SetItemTextF(m_hList, n, 4, "%I64d", row.nExperience);
            break;
        }
        case 5:
        {
            LevelGoldRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", row.byMin);
            ListView_SetItemTextF(m_hList, n, 1, "%d", row.byMax);
            ListView_SetItemTextF(m_hList, n, 2, "%I64d", row.nGold);
            ListView_SetItemTextF(m_hList, n, 3, "%I64d", row.nAverageGold);
            ListView_SetItemTextF(m_hList, n, 4, "%d", row.nCount);
            break;
        }
        case 6:
        {
            GuildRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", n + 1);
            ListView_SetItemTextF(m_hList, n, 1, "%.*s", sizeof(row.szName), row.szName);
            ListView_SetItemTextF(m_hList, n, 2, "%d", row.nCount);
            nTotal += row.nCount;
            break;
        }
        case 7:
        {
            CharacterGoldRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", n + 1);
            ListView_SetItemTextF(m_hList, n, 1, "%.*s", sizeof(row.szName), row.szName);
            ListView_SetItemTextF(m_hList, n, 2, "%I64d", row.nGold);
            break;
        }
        case 10:
        {
            AccountGoldRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", n + 1);
            ListView_SetItemTextF(m_hList, n, 1, "%.*s", sizeof(row.szName), row.szName);
            ListView_SetItemTextF(m_hList, n, 2, "%I64d", row.nGold);
            break;
        }
        case 11:
        {
            JobRow row;
            reply >> row;
            const char* pszJob = row.byJob < _countof(jobs) ? jobs[row.byJob] : "";
            ListView_SetItemTextF(m_hList, n, 0, "%s", pszJob);
            ListView_SetItemTextF(m_hList, n, 1, "%I64d", row.nReward);
            break;
        }
        case 13:
        {
            TradeRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%s", Timestamp_Format(&row.begin).c_str());
            ListView_SetItemTextF(m_hList, n, 1, "%s", Timestamp_Format(&row.end).c_str());
            ListView_SetItemTextF(m_hList, n, 2, "%I64d", row.nStart);
            ListView_SetItemTextF(m_hList, n, 3, "%I64d", row.nEnd);
            ListView_SetItemTextF(m_hList, n, 4, "%I64d", row.nExpense);
            ListView_SetItemTextF(m_hList, n, 5, "%I64d", row.nEnd + row.nExpense - row.nStart);
            nStart += row.nStart;
            nEnd += row.nEnd;
            nExpense += row.nExpense;
            break;
        }
        case 25:
        {
            TrainingRow row;
            reply >> row;
            ListView_SetItemTextF(m_hList, n, 0, "%d", row.nRank);
            ListView_SetItemTextF(m_hList, n, 1, "%.*s", sizeof(row.szName), row.szName);
            ListView_SetItemTextF(m_hList, n, 2, "%d", row.byCount);
            break;
        }
        }
    }

    if (byTarget == 2 || byTarget == 6)
    {
        const int n = (int)ListView_AppendItemText(m_hList, "", 0);
        ListView_SetItemTextF(m_hList, n, 1, "^4Total");
        ListView_SetItemTextF(m_hList, n, 2, "^4%d", nTotal);
    }
    if (byTarget == 13)
    {
        const int n = (int)ListView_AppendItemText(m_hList, "", 0);
        ListView_SetItemTextF(m_hList, n, 0, "TOTAL");
        ListView_SetItemTextF(m_hList, n, 1, "--->");
        ListView_SetItemTextF(m_hList, n, 2, "%I64d", nStart);
        ListView_SetItemTextF(m_hList, n, 3, "%I64d", nEnd);
        ListView_SetItemTextF(m_hList, n, 4, "%I64d", nExpense);
        ListView_SetItemTextF(m_hList, n, 5, "%I64d", nEnd + nExpense - nStart);
    }
}
