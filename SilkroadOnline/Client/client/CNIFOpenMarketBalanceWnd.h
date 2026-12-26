#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFWnd.h"
#include "SMarketEntry.h"

struct SGWndRuntimeClass;
class CNIFOpenMarketBalanceSlot;
class CNIFButton;
class CNIFPageManager;

// 0x5D3DF0 (NIFOpenMarketBalanceWnd.cpp, used by every gold label): the text colour of a gold amount,
// by its number of digits (white below 10 000, then yellow .. purple tones up to 100 000 000 000).
DWORD GetGoldAmountColor(__int64 n64Gold);

// CNIFOpenMarketBalanceWnd (RTTI .?AVCNIFOpenMarketBalanceWnd@@, sriflib): the settlement page of the
// open market (CNIFOpenMarket control 193): the local player's sold and expired registrations, 10 per
// page (rows CNIFOpenMarketBalanceSlot), sortable by five columns, with the totals (sales, commission,
// deposits, net) and a "settle" button that asks the server to pay them out (request 0x750B). The
// market packet handler (0x8A38A0) fills the pages. sizeof 0x3EC (the factory CreateObject 0x5DC760
// allocates 1004 bytes). Runtime-class record 0xEE8930 (registered at 0xD68970, deleter 0x5D3DD0),
// base CNIFWnd.
//
// Primary vtable 0xD94AD4 (CNIFWnd's layout); overrides:
//   0 0x5DAE50 GetClassMetadataAddress   1 0x5DAE70 GetClassMetadataValue   2 0x5DAE80 ~CNIFOpenMarketBalanceWnd
//   3 0x5D3ED0 GetSharedDispatchMetadata 5 0x5D3FC0 OnTimer   10 0x5D3EE0 OnCreate
// Secondary (CNIFTextBoard) 0xD94A8C: only the destructor thunk.
// Message map 0xD94A70 (entries stored by the dynamic initializer 0xD689A0): OnBindControls
// (0x5D3EF0), OnSortClicked (0x5DAB50, six entries), OnSettleClicked (0x5D92E0), OnPageChanged
// (0x5DAB90).
class CNIFOpenMarketBalanceWnd : public CNIFWnd
{
public:
    enum
    {
        SLOT_COUNT      = 10,   // rows (entries per page)
        SORT_KEY_COUNT  = 5,    // sort buttons, keys 1 .. 5
    };

    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5DAE50): the CNIFOpenMarketBalanceWnd runtime-class record (0xEE8930).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5DAE70): the record's +0x0C dword (0xEE893C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5DACB0 (scalar deleting 0x5DAE80 frees through MemCacheFree).
    virtual ~CNIFOpenMarketBalanceWnd();
    // slot 3 (0x5D3ED0): the message map 0xD94A70.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x5D3FC0): timer 1 (the settle delay) ends: the settle button is enabled again.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x5D3EE0): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);

public:
    // 0x5DC320
    CNIFOpenMarketBalanceWnd();

    // 0x5DC760: factory create entry of the runtime-class record: MemCacheAlloc(0x3EC) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketBalanceWnd* CreateObject();
    // 0x5D3DD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketBalanceWnd* pObject);

    // --- message-map handlers ---
    // 0x5D3EF0: the sort buttons (40, 41, 43, 44, 45 of group 140), the page control (62, 4 pages of 1,
    // hidden). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5DAB50: a sort button (the sender) was clicked: refresh the page sorted by its key (1 .. 5).
    void OnSortClicked();
    // 0x5D92E0: "settle": request 0x750B with the ids of every entry of every page; the settle button
    // is disabled for a second (timer 1).
    void OnSettleClicked();
    // 0x5DAB90: the page control moved to page pInfo[3]: show it (every fourth page extends the page
    // control); a page past the last shows nothing.
    void OnPageChanged(const int* pInfo, const void* pArgument);

    // --- members (also called by the market packet handlers and CNIFOpenMarket) ---
    // 0x5D7E50: every row shows nothing; no row is selected.
    void ClearRows();
    // 0x5D9570 (CNIFOpenMarket::OnCalculateClicked): the totals of all pages: sales (72), commission
    // (73), deposits (74) and the net amount (75, in its gold colour) with "UIIT_STT_GOLD".
    void UpdateTotalsTexts();
    // 0x5D99B0: count the entries of all pages into m_byEntryCount; that count.
    BYTE RecountEntries();
    // 0x5D9D70 (CNIFOpenMarketBalanceSlot::OnBindControls): a row registers; the row vector is rebuilt
    // from the registration list.
    void RegisterSlot(CNIFOpenMarketBalanceSlot* pSlot);
    // 0x5DA040: m_vecSortedEntries = the current page by key byKey (1 row number, 2 byReserved4C, 3
    // item name, 4 wReserved4A, 5 price), ascending, or descending when the key repeats the last one.
    void SortEntries(BYTE byKey);
    // 0x5DA980: the rows show the current page m_byCurrentPage, sorted by key bySortKey (0: as added).
    void RefreshPage(BYTE bySortKey);
    // 0x5DAAF0 (the market packet handler): byCount / 10 pages, the first one shown, the page control
    // visible.
    void SetEntryCount(BYTE byCount);
    // 0x5DAC70 (CGInterface::ShowOpenMarketWindow): back to the first page.
    void ResetPages();
    // 0x5DB510 (the market packet handler): drop the entry dwId from every page (the first match of
    // each page).
    void RemoveEntry(DWORD dwId);
    // 0x5DC0F0 (the market packet handler, CNIFOpenMarketRegistrationWnd::MoveEntryToBalance): append
    // a copy of entry, numbered dwRowNumber, to page (dwRowNumber - 1) / 10.
    void AddEntry(SMarketEntry entry, DWORD dwRowNumber);
    // 0x5DC8F0 (the market packet handler): byPageCount pages.
    void ResizePages(BYTE byPageCount);
    // 0x5D39C0 (inlined into CNIFOpenMarketAlramWnd::RebuildMarketLists): a copy of the pages.
    LVector<MarketPage>::Type GetPages() const      { return m_vecPages; }

private:
    enum
    {
        CONTROL_SORT_GROUP      = 140,
        CONTROL_PAGES           = 62,
        CONTROL_TOTALS          = 7,    // the totals / settle group
        CONTROL_SETTLE          = 55,   // in group 7
        CONTROL_SALES_TOTAL     = 72,   // in group 7, each holding its label 20
        CONTROL_COMMISSION      = 73,
        CONTROL_DEPOSIT_TOTAL   = 74,
        CONTROL_NET_TOTAL       = 75,
        CONTROL_TOTAL_LABEL     = 20,
        TIMER_SETTLE_DELAY      = 1,
        SETTLE_DELAY_MS         = 1000,
        OPCODE_SETTLE           = 0x750B,
    };

    CNIFOpenMarketBalanceWnd(const CNIFOpenMarketBalanceWnd&);            // not defined
    CNIFOpenMarketBalanceWnd& operator=(const CNIFOpenMarketBalanceWnd&); // not defined

public:
    DWORD                                   m_dwReserved348;    // +0x348 (no access)
    LVector<void*>::Type                    m_vecUnused34C;     // +0x34C (no access but the destructor)
    LVector<void*>::Type                    m_vecUnused35C;     // +0x35C (no access but the destructor)
    LVector<CNIFOpenMarketBalanceSlot*>::Type m_vecSlots;       // +0x36C the rows (rebuilt by RegisterSlot)
    LList<CNIFOpenMarketBalanceSlot*>::Type m_listSlots;        // +0x37C the rows last registered first
    MarketPage*                             m_pCurrentPage;     // +0x388 the page last walked
    LVector<MarketPage>::Type               m_vecPages;         // +0x38C the pages
    LVector<BYTE>::Type                     m_vecUnused39C;     // +0x39C (no access but the destructor)
    LVector<SMarketEntry*>::Type            m_vecSortedEntries; // +0x3AC the current page sorted (SortEntries)
    CNIFOpenMarketBalanceSlot*              m_pSelectedSlot;    // +0x3BC (ClearRows clears it)
    DWORD                                   m_dwReserved3C0;    // +0x3C0
    CNIFPageManager*                        m_pPageManager;     // +0x3C4 control 62
    DWORD                                   m_dwReserved3C8;    // +0x3C8 OnBindControls: 0
    CNIFButton*                             m_apSortButtons[SORT_KEY_COUNT];  // +0x3CC keys 1 .. 5
    BYTE                                    m_byEntryCount;     // +0x3E0 (RecountEntries)
    BYTE                                    m_byCurrentPage;    // +0x3E1
    BYTE                                    m_byLastSortKey;    // +0x3E2 0 after a reversed sort
    BYTE                                    m_byPageCount;      // +0x3E3
    DWORD                                   m_adwReserved3E4[2];// +0x3E4
};

C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_vecUnused34C)     == 0x34C);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_vecSlots)         == 0x36C);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_listSlots)        == 0x37C);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_pCurrentPage)     == 0x388);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_vecPages)         == 0x38C);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_vecUnused39C)     == 0x39C);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_vecSortedEntries) == 0x3AC);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_pSelectedSlot)    == 0x3BC);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_pPageManager)     == 0x3C4);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_apSortButtons)    == 0x3CC);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_byEntryCount)     == 0x3E0);
C_ASSERT(offsetof(CNIFOpenMarketBalanceWnd, m_byPageCount)      == 0x3E3);
C_ASSERT(sizeof(CNIFOpenMarketBalanceWnd) == 0x3EC);

// 0x00EE8930: the CNIFOpenMarketBalanceWnd runtime-class record (defined in CNIFOpenMarketBalanceWnd.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketBalanceWndRuntimeClass;
