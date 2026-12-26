#include "CASUtil.h"

#include <stdlib.h>
#include <string.h>
#include <strsafe.h>
#include <time.h>

#include "BSLib/Util/TimeSpan.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "CAS.h"

using namespace ServerFramework;

// 0x100028D0
void ReadMassiveString(CMassiveMsg* pMassive, std::string& str)
{
    WORD wLen = 0;
    pMassive->Read(&wLen, 2);
    if (wLen)
    {
        str.resize(wLen);
        pMassive->Read(&str[0], wLen);
    }
    else
    {
        str.erase(str.begin(), str.end());
    }
}

// 0x10007760
void WriteMassiveString(CMassiveMsg* pMassive, const char* pszText)
{
    pMassive->WriteString(pszText);
}

// 0x1000F620
void WriteMassiveStdString(CMassiveMsg* pMassive, const std::string& str)
{
    WORD wLen = (WORD)str.size();
    pMassive->Write(&wLen, 2);
    if (wLen)
        pMassive->Write(str.c_str(), wLen);
}

// 0x1000A050
std::string CAS_GetCategoryName(BYTE byCategory)
{
    switch (byCategory)
    {
    case 0:
        return std::string("UnableToMove");
    case 1:
        return std::string("Bad-Mannered");
    case 2:
        return std::string("Advertising");
    case 3:
        return std::string("Account-Related");
    case 4:
        return std::string("Bug");
    case 5:
        return std::string("Bot/Hack Program");
    case 6:
        return std::string("Others");
    default:
        return std::string("Unknown");
    }
}

// 0x1000F7B0
std::string CAS_GetStatusName(BYTE byStatus)
{
    switch (byStatus)
    {
    case CAS_STATUS_ISSUED:
        return std::string("^2Issued^0");
    case CAS_STATUS_PROCESSING:
        return std::string("^1Processing^0");
    case CAS_STATUS_COMPLETED:
        return std::string("^4Completed^0");
    case CAS_STATUS_UNABLE:
        return std::string("^8UnableToProcess^0");
    default:
        return std::string("Unknown");
    }
}

// 0x10002EC0
std::string CAS_GetShardName(WORD wShardID)
{
    std::string strName("Unknown");
    CertShardList* pList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        if (pShard->wID == wShardID)
        {
            // The name is the CERT_SHARD's text at +4.
            strName.assign((const char*)pShard + 4);
            break;
        }
    }
    return strName;
}

// 0x10001C00
WORD CAS_GetShardManagerID(WORD wShardID)
{
    CertShardList* pList = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        CERT_SHARD* pShard = *it;
        if (pShard->wID == wShardID)
            return pShard->wManagerID;
    }
    return 0;
}

// Timestamp_Format (0x1000F680 / 0x10004D40) is the shared one of Plugins\Common\PluginUtil.cpp.

// 0x10004EE0
void SystemTime_ToTimestamp(TIMESTAMP_STRUCT* pOut, const SYSTEMTIME* pTime)
{
    memset(pOut, 0, sizeof(*pOut));
    pOut->year = pTime->wYear;
    pOut->month = pTime->wMonth;
    pOut->day = pTime->wDay;
    pOut->hour = pTime->wHour;
    pOut->minute = pTime->wMinute;
    pOut->second = pTime->wSecond;
}

// Inlined in 0x1000A280: the TIMESTAMP_STRUCT as a SYSTEMTIME (day of the week and milliseconds
// 0).
static void Timestamp_ToSystemTime(SYSTEMTIME* pOut, const TIMESTAMP_STRUCT* pTime)
{
    memset(pOut, 0, sizeof(*pOut));
    pOut->wYear = pTime->year;
    pOut->wMonth = pTime->month;
    pOut->wDay = pTime->day;
    pOut->wHour = pTime->hour;
    pOut->wMinute = pTime->minute;
    pOut->wSecond = pTime->second;
}

// 0x1000A280
std::string CAS_FormatDelay(const TIMESTAMP_STRUCT* pBegin, const TIMESTAMP_STRUCT* pEnd)
{
    SYSTEMTIME st;
    Timestamp_ToSystemTime(&st, pEnd);
    CDateTime dtEnd(st, -1);
    Timestamp_ToSystemTime(&st, pBegin);
    CDateTime dtBegin(st, -1);
    int nMinutes = (dtEnd - dtBegin).GetTotalMinutes();
    if (nMinutes < 0)
        nMinutes = 0;

    char szText[256];
    memset(szText, 0, 255);
    if (nMinutes < 60)
        sprintf_s(szText, 255, "%d", nMinutes);
    else if (nMinutes < 120)
        sprintf_s(szText, 255, "^1%d^0", nMinutes);
    else
        sprintf_s(szText, 255, "^2%d^0", nMinutes);
    return std::string(szText);
}

// 0x1000A4D0
std::string CAS_FormatDelayFromNow(const TIMESTAMP_STRUCT* pBegin)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    TIMESTAMP_STRUCT timeNow;
    SystemTime_ToTimestamp(&timeNow, &st);
    return CAS_FormatDelay(pBegin, &timeNow);
}

// 0x1000F880
std::string CAS_ITEM::FormatDelay() const
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    TIMESTAMP_STRUCT timeNow;
    switch (byStatus)
    {
    case CAS_STATUS_ISSUED:
        SystemTime_ToTimestamp(&timeNow, &st);
        return CAS_FormatDelay(&timeIssued, &timeNow);
    case CAS_STATUS_PROCESSING:
        SystemTime_ToTimestamp(&timeNow, &st);
        return CAS_FormatDelay(&timeCharge, &timeNow);
    case CAS_STATUS_COMPLETED:
    case CAS_STATUS_UNABLE:
        return CAS_FormatDelay(&timeIssued, &timeCharge);
    default:
        return std::string("-");
    }
}

// 0x1000A160
std::string CAS_StripColorCodes(const char* pszText)
{
    int nLen = (int)strlen(pszText);
    char szText[4096];
    memset(szText, 0, sizeof(szText));
    char* pDst = szText;
    const char* pSrc = pszText;
    for (int i = 0; i < nLen; ++i, ++pSrc)
    {
        if (*pSrc == '^' && (BYTE)(pSrc[1] - '0') <= 9)
        {
            ++pSrc;
            ++i;
        }
        else
        {
            *pDst++ = *pSrc;
        }
    }
    return std::string(szText);
}

// 0x1000F180 / 0x1000F230
template <typename T>
static bool StringToNumberT(const std::string& str, T* pValue)
{
    if (str.find_first_not_of("0123456789") != std::string::npos)
    {
        SMLog(SM_LOG_WARNING, "%s - Not Numeric!", str.c_str());
        return false;
    }
    if (str.compare("0") == 0)
    {
        *pValue = 0;
        return true;
    }
    *pValue = (T)atol(str.c_str());
    return *pValue != 0;
}

// 0x1000F180
bool StringToNumber(const std::string& str, int* pnValue)
{
    return StringToNumberT(str, pnValue);
}

// 0x1000F230
bool StringToNumber(const std::string& str, DWORD* pdwValue)
{
    return StringToNumberT(str, pdwValue);
}

// 0x10021410
__time32_t DateTime_Make(int nYear, int nMonth, int nDay, int nHour, int nMin, int nSec,
                         int nDST)
{
    struct tm t;
    t.tm_sec = nSec;
    t.tm_min = nMin;
    t.tm_hour = nHour;
    t.tm_mday = nDay;
    t.tm_mon = nMonth - 1;
    t.tm_year = nYear - 1900;
    t.tm_isdst = nDST;
    return _mktime32(&t);
}

void InsertCommandHandlerWithCode(CWindowBase* pWindow, WORD wID, WORD wCode,
                                  PFN_WINDOW_HANDLER pfn)
{
    pWindow->m_mapCmdHandler.insert(std::make_pair((UINT)MAKELONG(wID, wCode), pfn));
}

LRESULT CAS_ListCustomDraw(HWND hDlg, NMLVCUSTOMDRAW* pDraw)
{
    DWORD dwStage = pDraw->nmcd.dwDrawStage;
    if (dwStage == CDDS_PREPAINT || dwStage == CDDS_ITEMPREPAINT)
    {
        SetWindowLongPtrA(hDlg, DWLP_MSGRESULT, CDRF_NOTIFYSUBITEMDRAW);
        return CDRF_NOTIFYSUBITEMDRAW;
    }
    if (dwStage != (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
    {
        SetWindowLongPtrA(hDlg, DWLP_MSGRESULT, CDRF_DODEFAULT);
        return 0;
    }

    char szText[260];
    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT | LVIF_STATE | LVIF_PARAM;
    item.iItem = (int)pDraw->nmcd.dwItemSpec;
    item.iSubItem = pDraw->iSubItem;
    item.pszText = szText;
    item.cchTextMax = sizeof(szText);
    SendMessageA(pDraw->nmcd.hdr.hwndFrom, LVM_GETITEMA, 0, (LPARAM)&item);

    RECT rc;
    rc.left = LVIR_BOUNDS;
    rc.top = item.iSubItem;
    SendMessageA(pDraw->nmcd.hdr.hwndFrom, LVM_GETSUBITEMRECT, item.iItem, (LPARAM)&rc);
    if (SendMessageA(pDraw->nmcd.hdr.hwndFrom, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED))
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, CAS_CELL_SELECTED, CAS_CELL_SELECTED);
    else
        Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, CAS_CELL_NORMAL, CAS_CELL_NORMAL);
    if (pDraw->iSubItem == 1)
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left + 5, rc.top, 0, "%s", szText);
    else
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left + 5, rc.top, 0, "^%d%s",
                            (int)item.lParam >> 24, szText);
    SetWindowLongPtrA(hDlg, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
    return CDRF_SKIPDEFAULT;
}
