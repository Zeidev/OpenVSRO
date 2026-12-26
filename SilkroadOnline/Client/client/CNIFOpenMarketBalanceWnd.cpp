#include "CNIFOpenMarketBalanceWnd.h"
#include "CNIFOpenMarketBalanceSlot.h"
#include "CNIFOpenMarket.h"                     // the market's balance page (RemoveEntry)
#include "CNIFButton.h"
#include "CNIFStatic.h"
#include "CNIFPageManager.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "client/MsgStreamBuffer.h"             // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8930 (registered at 0xD68970): "CNIFOpenMarketBalanceWnd", sizeof 0x3EC, base CNIFWnd.
SGWndRuntimeClass g_CNIFOpenMarketBalanceWndRuntimeClass("CNIFOpenMarketBalanceWnd",
                                                         CNIFOpenMarketBalanceWnd::CreateObject,
                                                         CNIFOpenMarketBalanceWnd::DestroyObject,
                                                         &g_CNIFWndRuntimeClass,
                                                         sizeof(CNIFOpenMarketBalanceWnd), 0);

// 0xD94A70: the CNIFOpenMarketBalanceWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketBalanceWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketBalanceWnd::OnBindControls)   // 0x5D3EF0
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSortClicked)                   // 0x5DAB50
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSortClicked)                   // 0x5DAB50
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSortClicked)                   // 0x5DAB50
    MSGMAP_ENTRY(0x1, 0x0, 44, 44, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSortClicked)                   // 0x5DAB50
    MSGMAP_ENTRY(0x1, 0x0, 45, 45, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSortClicked)                   // 0x5DAB50
    MSGMAP_ENTRY(0x1, 0x0, 46, 46, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSortClicked)                   // 0x5DAB50
    MSGMAP_ENTRY(0x2, 0x8071, 62, 62, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketBalanceWnd::OnPageChanged)   // 0x5DAB90
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CNIFOpenMarketBalanceWnd::OnSettleClicked)                 // 0x5D92E0
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    // 0x00EE8950 (dynamic initializer 0xD68AD0, destroyed at exit by 0xD7C1A0): an entry of the
    // balance source file that nothing else uses.
    SMarketEntry s_unusedBalanceEntry;

    const wchar_t* const s_szTextGold = L"UIIT_STT_GOLD";

    const DWORD NIF_OPEN_MARKET_WND = 190;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }

    // One total label: the amount (digit groups of 3) and "UIIT_STT_GOLD".
    void SetTotalText(CNIFStatic* pLabel, __int64 n64Amount)
    {
        LWString strAmount;
        FormatInt64Grouped(&strAmount, n64Amount, 3, NULL);
        pLabel->SetTextFormatted(L"%s %s", strAmount.c_str(), g_TextStringManager.GetText(s_szTextGold)->c_str());
    }
}

// 0x5D3DF0
DWORD GetGoldAmountColor(__int64 n64Gold)
{
    if ( n64Gold / 10000 == 0 )
        return 0xFFFFFFFF;
    if ( n64Gold / 100000 == 0 )
        return 0xFFFFFA85;
    if ( n64Gold / 1000000 == 0 )
        return 0xFFFFD348;
    if ( n64Gold / 10000000 == 0 )
        return 0xFFFFAD5C;
    if ( n64Gold / 100000000 == 0 )
        return 0xFFFF9AA1;
    if ( n64Gold / 1000000000 == 0 )
        return 0xFFEBA1FF;
    if ( n64Gold / 10000000000LL == 0 )
        return 0xFFB8BBFF;
    if ( n64Gold / 100000000000LL == 0 )
        return 0xFF95DEFF;
    return 0xFF8BFFE5;
}

// 0x5DC320
CNIFOpenMarketBalanceWnd::CNIFOpenMarketBalanceWnd()   // : CNIFWnd() (0x46C3D0)
    : m_pSelectedSlot(NULL)
    , m_byCurrentPage(0)
{
    // (The pages vector is cleared once more here - it is empty already.)
    m_vecPages.clear();
    m_pCurrentPage = NULL;
    m_byPageCount = 0;
}

// 0x5DACB0: the vectors, the pages, the row list, then ~CNIFWnd (0x46C690) - implicit.
CNIFOpenMarketBalanceWnd::~CNIFOpenMarketBalanceWnd()
{
}

// 0x5DC760
CNIFOpenMarketBalanceWnd* CNIFOpenMarketBalanceWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketBalanceWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketBalanceWnd();
}

// 0x5D3DD0
void CNIFOpenMarketBalanceWnd::DestroyObject(CNIFOpenMarketBalanceWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketBalanceWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5DAE50)
void* CNIFOpenMarketBalanceWnd::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketBalanceWndRuntimeClass;
}

// slot 1 (0x5DAE70): the dword at record+0x0C (0xEE893C).
INT_PTR CNIFOpenMarketBalanceWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketBalanceWndRuntimeClass.pParent;
}

// slot 3 (0x5D3ED0)
void* CNIFOpenMarketBalanceWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketBalanceWndMessageMap;
}

// slot 5 (0x5D3FC0)
void CNIFOpenMarketBalanceWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SETTLE_DELAY )
    {
        static_cast<CNIFButton*>(ChildWnd(this, CONTROL_TOTALS)->FindChildById(CONTROL_SETTLE))->SetEnabled(true);
        KillTimer(TIMER_SETTLE_DELAY);
    }
}

// slot 10 (0x5D3EE0)
char CNIFOpenMarketBalanceWnd::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x5D3EF0
int CNIFOpenMarketBalanceWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static const int s_anSortButtonIds[SORT_KEY_COUNT] = { 40, 41, 43, 44, 45 };

    CNIFWnd* pSortGroup = ChildWnd(this, CONTROL_SORT_GROUP);
    m_dwReserved3C8 = 0;
    for ( int nKey = 0; nKey < SORT_KEY_COUNT; ++nKey )
        m_apSortButtons[nKey] = static_cast<CNIFButton*>(pSortGroup->FindChildById(s_anSortButtonIds[nKey]));
    m_pPageManager = static_cast<CNIFPageManager*>(FindChildById(CONTROL_PAGES));
    m_pPageManager->SetPages(4, 1);
    m_pPageManager->SetVisible(0);
    return 0;
}

// 0x5DAB50
void CNIFOpenMarketBalanceWnd::OnSortClicked()
{
    int nSenderId = CGWnd::GetMessageSenderId();
    for ( int nKey = 1; nKey <= SORT_KEY_COUNT; ++nKey )
    {
        if ( (int)m_apSortButtons[nKey - 1]->GetWindowId() == nSenderId )
        {
            RefreshPage((BYTE)nKey);
            return;
        }
    }
}

// 0x5D92E0
void CNIFOpenMarketBalanceWnd::OnSettleClicked()
{
    BYTE byCount = 0;
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        byCount = (BYTE)(byCount + m_pCurrentPage->size());
    }

    if ( byCount && BeginNetRequest(OPCODE_SETTLE, FALSE) )
    {
        CMsgStreamBuffer msg((WORD)OPCODE_SETTLE);
        msg.BeginWrite();
        msg.WriteBytes(&byCount, 1);
        for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
        {
            m_pCurrentPage = &m_vecPages[nPage];
            for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
            {
                DWORD dwId = it->dwId;
                msg.WriteBytes(&dwId, 4);
            }
        }
        msg.BeginRead();
        SendNetMessage(&msg);
    }

    static_cast<CNIFButton*>(ChildWnd(this, CONTROL_TOTALS)->FindChildById(CONTROL_SETTLE))->SetEnabled(false);
    AddTimer(TIMER_SETTLE_DELAY, SETTLE_DELAY_MS);
}

// 0x5DAB90
void CNIFOpenMarketBalanceWnd::OnPageChanged(const int* pInfo, const void* /*pArgument*/)
{
    // pInfo[3]: the page the control moved to.
    int nPage = pInfo[3];
    if ( m_byCurrentPage == nPage )
        return;
    if ( nPage >= m_byPageCount )
    {
        m_byCurrentPage = (BYTE)nPage;
        ClearRows();
        return;
    }
    if ( !m_pPageManager )
        return;

    m_byCurrentPage = (BYTE)nPage;
    // (The original also computes a shortened last group here; it is only used when the next page
    // is not a group start, where SetPages is not called.)
    if ( (nPage + 1) % 4 == 0 && m_byPageCount )
        m_pPageManager->SetPages((BYTE)nPage, m_byPageCount);
    RefreshPage(0);
}

// 0x5D7E50
void CNIFOpenMarketBalanceWnd::ClearRows()
{
    for ( unsigned int nRow = 0; nRow < SLOT_COUNT && nRow < m_vecSlots.size(); ++nRow )
        m_vecSlots[nRow]->ClearEntry();
    if ( m_pSelectedSlot )
        m_pSelectedSlot->ClearEntry();
    m_byEntryCount = 0;
    m_pSelectedSlot = NULL;
}

// 0x5D9570
void CNIFOpenMarketBalanceWnd::UpdateTotalsTexts()
{
    CNIFWnd* pTotals = ChildWnd(this, CONTROL_TOTALS);
    CNIFStatic* pSalesLabel      = static_cast<CNIFStatic*>(ChildWnd(pTotals, CONTROL_SALES_TOTAL)->FindChildById(CONTROL_TOTAL_LABEL));
    CNIFStatic* pCommissionLabel = static_cast<CNIFStatic*>(ChildWnd(pTotals, CONTROL_COMMISSION)->FindChildById(CONTROL_TOTAL_LABEL));
    CNIFStatic* pDepositLabel    = static_cast<CNIFStatic*>(ChildWnd(pTotals, CONTROL_DEPOSIT_TOTAL)->FindChildById(CONTROL_TOTAL_LABEL));
    CNIFStatic* pNetLabel        = static_cast<CNIFStatic*>(ChildWnd(pTotals, CONTROL_NET_TOTAL)->FindChildById(CONTROL_TOTAL_LABEL));

    if ( m_vecPages.empty() )
        return;

    __int64 n64Sales = 0;
    __int64 n64Commission = 0;
    __int64 n64Deposit = 0;
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            n64Sales      += it->n64Price;
            n64Commission += it->n64Commission;
            n64Deposit    += it->n64Deposit;
        }
    }
    __int64 n64Net = n64Sales + n64Deposit - n64Commission;

    SetTotalText(pSalesLabel, n64Sales);
    SetTotalText(pCommissionLabel, n64Commission);
    SetTotalText(pDepositLabel, n64Deposit);
    SetTotalText(pNetLabel, n64Net);
    pNetLabel->m_font.SetAllColorSlots(GetGoldAmountColor(n64Net));
}

// 0x5D99B0
BYTE CNIFOpenMarketBalanceWnd::RecountEntries()
{
    m_byEntryCount = 0;
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        m_byEntryCount = (BYTE)(m_byEntryCount + m_pCurrentPage->size());
    }
    return m_byEntryCount;
}

// 0x5D9D70
void CNIFOpenMarketBalanceWnd::RegisterSlot(CNIFOpenMarketBalanceSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFOpenMarketBalanceSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5DA040
void CNIFOpenMarketBalanceWnd::SortEntries(BYTE byKey)
{
    typedef LMultiMap<unsigned __int64, SMarketEntry*>::Type NumberOrder;
    typedef LMultiMap<LWString, SMarketEntry*>::Type         NameOrder;

    m_vecSortedEntries.clear();
    if ( !m_pCurrentPage )
        return;

    NumberOrder mapByNumber;
    NameOrder   mapByName;
    bool        bReverse = (m_byLastSortKey == byKey);
    if ( byKey == 3 )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
            mapByName.insert(NameOrder::value_type(it->strItemName, &*it));
        if ( bReverse )
        {
            for ( NameOrder::reverse_iterator it = mapByName.rbegin(); it != mapByName.rend(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
        else
        {
            for ( NameOrder::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
    }
    else if ( byKey >= 1 && byKey <= SORT_KEY_COUNT )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            unsigned __int64 qwKey;
            switch ( byKey )
            {
            case 1:  qwKey = it->dwRowNumber;                    break;
            case 2:  qwKey = it->byReserved4C;                   break;
            case 4:  qwKey = it->wReserved4A;                    break;
            default: qwKey = (unsigned __int64)it->n64Price;     break;
            }
            mapByNumber.insert(NumberOrder::value_type(qwKey, &*it));
        }
        if ( bReverse )
        {
            for ( NumberOrder::reverse_iterator it = mapByNumber.rbegin(); it != mapByNumber.rend(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
        else
        {
            for ( NumberOrder::iterator it = mapByNumber.begin(); it != mapByNumber.end(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
    }
    // A repeated key sorts descending once and forgets the key; another key is remembered.
    m_byLastSortKey = bReverse ? 0 : byKey;
}

// 0x5DA980
void CNIFOpenMarketBalanceWnd::RefreshPage(BYTE bySortKey)
{
    ClearRows();
    if ( !m_byPageCount )
        m_byPageCount = 1;
    if ( m_vecPages.empty() )
        return;
    m_pCurrentPage = &m_vecPages[m_byCurrentPage];

    unsigned int nRow = 0;
    if ( !bySortKey )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it, ++nRow )
        {
            m_vecSlots[nRow]->SetEntry(&*it);
            if ( nRow >= SLOT_COUNT )   // (exact: checked after the row was filled)
                return;
        }
        return;
    }

    SortEntries(bySortKey);
    for ( LVector<SMarketEntry*>::Type::iterator it = m_vecSortedEntries.begin();
          it != m_vecSortedEntries.end(); ++it, ++nRow )
    {
        m_vecSlots[nRow]->SetEntry(*it);
        if ( nRow >= SLOT_COUNT )
            return;
    }
}

// 0x5DAAF0
void CNIFOpenMarketBalanceWnd::SetEntryCount(BYTE byCount)
{
    m_byPageCount = byCount / 10;
    m_byCurrentPage = 0;
    m_pPageManager->SetPages(0, m_byPageCount);
    m_pPageManager->SetVisible(1);
    RefreshPage(0);
}

// 0x5DAC70
void CNIFOpenMarketBalanceWnd::ResetPages()
{
    m_pPageManager->SetPages(0, m_byPageCount);
    m_byCurrentPage = 0;
    RefreshPage(0);
}

// 0x5DB510
void CNIFOpenMarketBalanceWnd::RemoveEntry(DWORD dwId)
{
    if ( m_vecPages.empty() )
        return;
    // (The original recounts the balance page of the market window first.)
    static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND))->m_pBalanceWnd->RecountEntries();
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            if ( it->dwId == dwId )
            {
                m_pCurrentPage->erase(it);
                break;
            }
        }
    }
}

// 0x5DC0F0
void CNIFOpenMarketBalanceWnd::AddEntry(SMarketEntry entry, DWORD dwRowNumber)
{
    entry.dwRowNumber = dwRowNumber;
    entry.bValid = 1;
    m_vecPages[(BYTE)((dwRowNumber - 1) / 10)].push_back(entry);
}

// 0x5DC8F0
void CNIFOpenMarketBalanceWnd::ResizePages(BYTE byPageCount)
{
    m_vecPages.resize(byPageCount);
}
