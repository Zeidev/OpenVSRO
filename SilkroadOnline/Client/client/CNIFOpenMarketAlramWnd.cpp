#include "CNIFOpenMarketAlramWnd.h"
#include "CNIFOpenMarketAlramSlot.h"
#include "CNIFOpenMarket.h"
#include "CNIFOpenMarketRegistrationWnd.h"
#include "CNIFOpenMarketBalanceWnd.h"
#include "CNIFVerticalScroll.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8910 (registered at 0xD688C0): "CNIFOpenMarketAlramWnd", sizeof 0x808, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFOpenMarketAlramWndRuntimeClass("CNIFOpenMarketAlramWnd",
                                                       CNIFOpenMarketAlramWnd::CreateObject,
                                                       CNIFOpenMarketAlramWnd::DestroyObject,
                                                       &g_CNIFMainFrameRuntimeClass,
                                                       sizeof(CNIFOpenMarketAlramWnd), 0);

// 0xD94888: the CNIFOpenMarketAlramWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketAlramWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketAlramWnd::OnBindControls)   // 0x5D3D80
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CNIFOpenMarketAlramWnd::OnIgnoredMessage)                // 0x5CCD00
    MSGMAP_ENTRY(0x2, 0x1, 80, 80, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketAlramWnd::OnScrolled)         // 0x5D2310
END_MSGMAP()

// --- unported callees ---
// CGInterface (unported member): show (1) or hide (0) the open market icon (198) of the interface
// window 158.

namespace
{
    const char s_szFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFOpenMarketAlramWnd.cpp";

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }

    // The alarm line of a market entry.
    SMarketAlarm MakeAlarm(const SMarketEntry& entry)
    {
        SMarketAlarm alarm;
        alarm.dwId        = entry.dwId;
        alarm.dwRefItemId = entry.dwRefItemId;
        alarm.byState     = entry.byState;
        alarm.tExpire     = entry.tExpire;
        return alarm;
    }

    // Lines nLine .. of the items of list from byFirstItem on; the next free line, or SLOT_COUNT when
    // the lines are full.
    unsigned int FillItems(LVector<CNIFOpenMarketAlramSlot*>::Type& vecSlots, unsigned int nLine,
                           const LVector<SMarketAlarm>::Type& list, BYTE byFirstItem, BYTE bySection)
    {
        for ( unsigned int nItem = 0; nItem < list.size(); ++nItem )
        {
            if ( nItem < byFirstItem )
                continue;
            SMarketAlarm alarm = list[nItem];
            vecSlots[nLine]->SetAlarmItem(&alarm, bySection);
            if ( ++nLine >= CNIFOpenMarketAlramWnd::SLOT_COUNT )
                return nLine;
        }
        return nLine;
    }
}

// 0x5D16F0
CNIFOpenMarketAlramWnd::CNIFOpenMarketAlramWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_byScrollMax(0)
    , m_bExpanded(0)
    , m_byExpandedSection(CNIFOpenMarketAlramSlot::SECTION_NONE)
{
    // (The three section lists are cleared once more here - they are empty already.)
    m_vecOnSale.clear();
    m_vecSold.clear();
    m_vecExpired.clear();
}

// 0x5CEF60: the lists and vectors, then ~CNIFMainFrame (0x479A30) - implicit.
CNIFOpenMarketAlramWnd::~CNIFOpenMarketAlramWnd()
{
}

// 0x5D22A0
CNIFOpenMarketAlramWnd* CNIFOpenMarketAlramWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketAlramWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketAlramWnd();
}

// 0x5CCC50
void CNIFOpenMarketAlramWnd::DestroyObject(CNIFOpenMarketAlramWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketAlramWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5CF090)
void* CNIFOpenMarketAlramWnd::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketAlramWndRuntimeClass;
}

// slot 1 (0x5CF0B0): the dword at record+0x0C (0xEE891C).
INT_PTR CNIFOpenMarketAlramWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketAlramWndRuntimeClass.pParent;
}

// slot 3 (0x5CCCC0)
void* CNIFOpenMarketAlramWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketAlramWndMessageMap;
}

// slot 4 (0x5CCCD0)
int CNIFOpenMarketAlramWnd::ReturnMinusOneForArgument(void* pId)
{
    unsigned int nId = (unsigned int)(UINT_PTR)pId;
    if ( nId < CONTROL_FIRST_LINE || nId > CONTROL_FIRST_LINE + SLOT_COUNT - 1 )
        return -1;
    return CONTROL_FIRST_LINE;
}

// slot 43 (0x5CCD30)
char CNIFOpenMarketAlramWnd::CloseWindow()
{
    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    if ( pMarket->m_bAlarmPending )
    {
        pMarket->SetStopIconBlink(0);
        g_pCGInterface->ShowOpenMarketIcon(1);
        g_pCGInterface->ToggleOpenMarketResources(0);
    }
    return 1;
}

// 0x5D3D80
int CNIFOpenMarketAlramWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pScroll = static_cast<CNIFVerticalScroll*>(FindChildById(CONTROL_SCROLL));
    for ( int nLine = 0; nLine < SLOT_COUNT; ++nLine )
    {
        m_pLastToggle = ChildWnd(ChildWnd(this, CONTROL_FIRST_LINE + nLine), CONTROL_TOGGLE);
        m_pLastToggle->SetVisible(0);
    }
    RebuildMarketLists();
    return 0;
}

// 0x5D2310
void CNIFOpenMarketAlramWnd::OnScrolled(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CNIFVerticalScroll* pScroll = static_cast<CNIFVerticalScroll*>(FindChildById(CONTROL_SCROLL));
    if ( !pScroll && !BSAssertDialog(133, s_szFile, "OnScrolled - CNIFVerticalScroll == NULL") )
        __debugbreak();
    int nPos = pScroll->m_nPos;
    if ( m_byScrollMax && nPos )
        FillRows(m_bExpanded, m_byExpandedSection, (BYTE)nPos);
}

// 0x5D1860
void CNIFOpenMarketAlramWnd::ClearMarketLists()
{
    for ( LVector<CNIFOpenMarketAlramSlot*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        (*it)->ClearSlot();
    m_vecOnSale.clear();
    m_vecSold.clear();
    m_vecExpired.clear();
}

// 0x5D19C0
void CNIFOpenMarketAlramWnd::FillRows(BYTE bExpanded, BYTE bySection, BYTE byFirstItem)
{
    for ( LVector<CNIFOpenMarketAlramSlot*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        (*it)->ClearSlot();

    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    // The headers show "count / ten times the registration pages" (the settlement pages for section 2).
    BYTE byMaxRegistration = (BYTE)(10 * pMarket->m_pRegistrationWnd->m_byPageCount);
    BYTE byOnSale  = (BYTE)m_vecOnSale.size();
    BYTE bySold    = (BYTE)m_vecSold.size();
    BYTE byExpired = (BYTE)m_vecExpired.size();

    if ( !bExpanded )
    {
        // Collapsed: the three headers.
        if ( m_vecSlots.empty() )
            return;
        m_vecSlots[0]->ShowCollapsedButton();
        m_vecSlots[0]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_ON_SALE, byOnSale, byMaxRegistration);
        if ( m_vecSlots.size() > 1 )
        {
            m_vecSlots[1]->ShowCollapsedButton();
            m_vecSlots[1]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_SOLD, bySold, byMaxRegistration);
            if ( m_vecSlots.size() > 2 )
            {
                m_vecSlots[2]->ShowCollapsedButton();
                m_vecSlots[2]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_EXPIRED, byExpired, byMaxRegistration);
            }
        }
        return;
    }

    unsigned int nLine;
    switch ( bySection )
    {
    case CNIFOpenMarketAlramSlot::SECTION_ON_SALE:
        m_vecSlots[0]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_ON_SALE, byOnSale, byMaxRegistration);
        nLine = FillItems(m_vecSlots, 1, m_vecOnSale, byFirstItem, CNIFOpenMarketAlramSlot::SECTION_ON_SALE);
        if ( nLine >= SLOT_COUNT )
            return;
        m_vecSlots[nLine]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_SOLD, bySold, byMaxRegistration);
        m_vecSlots[nLine]->ShowCollapsedButton();
        if ( ++nLine >= SLOT_COUNT )
            return;
        m_vecSlots[nLine]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_EXPIRED, byExpired, byMaxRegistration);
        m_vecSlots[nLine]->ShowCollapsedButton();
        break;
    case CNIFOpenMarketAlramSlot::SECTION_SOLD:
        m_vecSlots[0]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_ON_SALE, byOnSale, byMaxRegistration);
        m_vecSlots[0]->ShowCollapsedButton();
        m_vecSlots[1]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_SOLD, bySold, byMaxRegistration);
        nLine = FillItems(m_vecSlots, 2, m_vecSold, byFirstItem, CNIFOpenMarketAlramSlot::SECTION_SOLD);
        if ( nLine >= SLOT_COUNT )
            return;
        m_vecSlots[nLine]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_EXPIRED, byExpired, byMaxRegistration);
        m_vecSlots[nLine]->ShowCollapsedButton();
        break;
    case CNIFOpenMarketAlramSlot::SECTION_EXPIRED:
    {
        m_vecSlots[0]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_ON_SALE, byOnSale, byMaxRegistration);
        m_vecSlots[0]->ShowCollapsedButton();
        m_vecSlots[1]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_SOLD, bySold, byMaxRegistration);
        m_vecSlots[1]->ShowCollapsedButton();
        m_vecSlots[2]->SetSectionHeader(CNIFOpenMarketAlramSlot::SECTION_EXPIRED, byExpired, byMaxRegistration);
        FillItems(m_vecSlots, 3, m_vecExpired, byFirstItem, CNIFOpenMarketAlramSlot::SECTION_EXPIRED);
        break;
    }
    }
}

// 0x5D2370
void CNIFOpenMarketAlramWnd::RegisterSlot(CNIFOpenMarketAlramSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFOpenMarketAlramSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5D39F0
void CNIFOpenMarketAlramWnd::RebuildMarketLists()
{
    ClearMarketLists();
    m_byScrollMax = 0;

    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
    CNIFOpenMarketBalanceWnd* pBalanceWnd = pMarket->m_pBalanceWnd;
    LVector<MarketPage>::Type vecRegistrationPages = pRegistrationWnd->GetPages();
    LVector<MarketPage>::Type vecBalancePages = pBalanceWnd->GetPages();

    // Sold: the settlement pages.
    for ( int nPage = 0; nPage < pBalanceWnd->m_byPageCount; ++nPage )
    {
        MarketPage& page = vecBalancePages[nPage];
        for ( MarketPage::iterator it = page.begin(); it != page.end(); ++it )
        {
            if ( it->byState == STATE_SOLD )
                m_vecSold.push_back(MakeAlarm(*it));
        }
    }
    // On sale / expired: the registration pages.
    for ( int nPage = 0; nPage < pRegistrationWnd->m_byPageCount; ++nPage )
    {
        MarketPage& page = vecRegistrationPages[nPage];
        for ( MarketPage::iterator it = page.begin(); it != page.end(); ++it )
        {
            if ( it->byState == STATE_ON_SALE )
                m_vecOnSale.push_back(MakeAlarm(*it));
            else if ( it->byState == STATE_EXPIRED )
                m_vecExpired.push_back(MakeAlarm(*it));
        }
    }

    // An expanded section scrolls when it has more than seven items.
    if ( m_bExpanded )
    {
        LVector<SMarketAlarm>::Type* pList = GetSectionList(m_byExpandedSection);
        if ( pList )
        {
            BYTE byCount = (BYTE)pList->size();
            if ( byCount >= VISIBLE_ITEMS )
            {
                m_byScrollMax = (BYTE)(byCount - VISIBLE_ITEMS);
                m_pScroll->SetRange(0, m_byScrollMax, 1);
            }
            else
            {
                m_pScroll->SetRange(0, 0, 1);
            }
        }
    }
    FillRows(m_bExpanded, m_byExpandedSection, 0);
}

LVector<SMarketAlarm>::Type* CNIFOpenMarketAlramWnd::GetSectionList(BYTE bySection)
{
    switch ( bySection )
    {
    case CNIFOpenMarketAlramSlot::SECTION_ON_SALE:  return &m_vecOnSale;
    case CNIFOpenMarketAlramSlot::SECTION_SOLD:     return &m_vecSold;
    case CNIFOpenMarketAlramSlot::SECTION_EXPIRED:  return &m_vecExpired;
    default:                                        return NULL;
    }
}
