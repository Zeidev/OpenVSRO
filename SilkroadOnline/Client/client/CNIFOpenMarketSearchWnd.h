#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFWnd.h"
#include "SMarketEntry.h"

struct SGWndRuntimeClass;
class CNIFOpenMarketSearchSlot;
class CNIFOpenMarketSearchPriceMsgBox;
class CNIFComboBox;
class CNIFStatic;
class CNIFEdit;
class CNIFButton;
class CNIFPageManager;
class CStallNetworkData;
class CMsgStreamBuffer;

// CNIFOpenMarketSearchWnd (RTTI .?AVCNIFOpenMarketSearchWnd@@, sriflib): the search page of the open
// market (CNIFOpenMarket control 191), the twin of the stall network search (CNIFStallNetwork): a
// category, a sub category and a class (combos 5/80, 5/81, 5/82, from fmncategorytreedata), an item
// name (edit 5/70/24, none or at least four characters), the result pages of 10 (rows
// CNIFOpenMarketSearchSlot, 100 .. 109; request 0x750C per page), five sort buttons, the seller of the
// selected row with a whisper button (17), the inventory gold and a purchase box (NIF 199, request
// 0x750A). sizeof 0x40C (the factory CreateObject 0x5F3480 allocates 1036 bytes). Runtime-class record
// 0xEE8E94 (registered at 0xD68F10, deleter 0x5E7820), base CNIFWnd.
//
// Primary vtable 0xD95664 (CNIFWnd's layout); overrides:
//   0 0x5F0EA0 GetClassMetadataAddress   1 0x5F0EC0 GetClassMetadataValue
//   2 0x5F0ED0 ~CNIFOpenMarketSearchWnd  3 0x5E7880 GetSharedDispatchMetadata
//   4 0x5E7890 ReturnMinusOneForArgument 5 0x5E7910 OnTimer
// Secondary (CNIFTextBoard): only the destructor thunk (0x5F0EB0).
// Message map 0xD9542C (entries stored by the dynamic initializer 0xD68F40): OnBindControls
// (0x5EFCC0), OnKeyDown (0x5F34F0), OnSortClicked (0x5F0B60, six entries), OnPageChanged (0x5F0BA0),
// OnCategoryChanged (0x5EF960), OnSubcategoryChanged (0x5ED200), OnClassChanged (0x5E78B0),
// OnSearchClicked (0x5F2CE0), OnRowClicked (0x5ED280, the row id 100), OnWhisperClicked (0x5EA7C0),
// OnBuyClicked (0x5F1150).
class CNIFOpenMarketSearchWnd : public CNIFWnd
{
public:
    enum
    {
        SLOT_COUNT      = 10,   // result rows (entries per page)
        SORT_KEY_COUNT  = 5,    // sort buttons, keys 1 .. 5
    };
    // The search request modes (RequestSearch).
    enum
    {
        SEARCH_FIRST    = 1,    // the session's first search
        SEARCH_NEW      = 2,    // a later new search
        SEARCH_PAGE     = 3,    // another page of the last search (keeps m_dwSearchGroupId)
    };

    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5F0EA0): the CNIFOpenMarketSearchWnd runtime-class record (0xEE8E94).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5F0EC0): the record's +0x0C dword (0xEE8EA0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5F0D00 (scalar deleting 0x5F0ED0 frees through MemCacheFree).
    virtual ~CNIFOpenMarketSearchWnd();
    // slot 3 (0x5E7880): the message map 0xD9542C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x5E7890): the row ids (100 .. 109) share the message-map id 100; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x5E7910): timer 1 (the search delay) ends: the search button is enabled again.
    virtual void OnTimer(DWORD dwTimerId);

public:
    // 0x5F2B50
    CNIFOpenMarketSearchWnd();

    // 0x5F3480: factory create entry of the runtime-class record: MemCacheAlloc(0x40C) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketSearchWnd* CreateObject();
    // 0x5E7820: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketSearchWnd* pObject);

    // --- message-map handlers ---
    // 0x5EFCC0: bind the controls, fill the combos and the category list, the gold, the page control
    // (60, hidden), the seller caption (bold, hidden); the whisper button disabled. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5F34F0: Enter searches while the search button is enabled; 1 when Enter, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5F0B60: a sort button (the sender) was clicked: refresh the page sorted by its key (1 .. 5).
    void OnSortClicked();
    // 0x5F0BA0: the page control moved to page pInfo[3]: show it, or ask the server for it (mode 3)
    // when it is neither loaded nor asked for yet; a page past the last shows nothing.
    void OnPageChanged(const int* pInfo, const void* pArgument);
    // 0x5EF960: combo 80 changed (none selected: the first row): new sub categories, no classes.
    void OnCategoryChanged(const int* pInfo, const void* pArgument);
    // 0x5ED200: combo 81 changed (none selected: the first row): the classes of the sub category.
    void OnSubcategoryChanged(const int* pInfo, const void* pArgument);
    // 0x5E78B0: combo 82 changed: none selected selects the first row.
    void OnClassChanged(const int* pInfo, const void* pArgument);
    // 0x5F2CE0: "search": checked (a sub category, a class where it has classes, no name of 1 .. 3
    // characters); the pages are dropped and the first page is asked for (mode 1 the first time in the
    // session, then 2); the search button rests 10 seconds.
    void OnSearchClicked();
    // 0x5ED280: a result row was clicked: it becomes the selected row (when it shows an entry); the
    // whisper button and the seller follow.
    void OnRowClicked();
    // 0x5EA7C0: "whisper": the chat input gets the selected seller as whisper target and the focus.
    void OnWhisperClicked();
    // 0x5F1150: "buy": the selected row's entry is copied to s_buyEntry and the purchase box (NIF 199)
    // shows it.
    void OnBuyClicked();

    // --- members (also called by the market packet handlers and CGInterface) ---
    // 0x5E9EA0: the gold label: the inventory gold (digit groups of 3) and "UIIT_STT_GOLD".
    void UpdateGold();
    // 0x5EA8F0: show / hide the seller caption and name (the selected row's seller).
    void ShowSellerInfo(bool bShow);
    // 0x5ED080: empty combo 82; with bHasClasses the classes 1 .. byClassCount of the selected sub
    // category follow a "select" row, else only the "all" row. The first row is selected.
    void RefreshClassList(bool bHasClasses);
    // 0x5ED360: every row shows nothing; no row is selected; the whisper button and the seller hidden.
    void ClearRows();
    // 0x5ED400 (the market packet handler): the number of entries of the current page.
    int  GetCurrentPageEntryCount();
    // 0x5ED450 (the market packet handler): a result's item changed: read it from pMsg into the entry
    // (seller and id read before it) and show its row again.
    void UpdateEntryItem(CMsgStreamBuffer* pMsg);
    // 0x5EF210 (CNIFOpenMarketSearchSlot::OnBindControls): a result row registers; the row vector is
    // rebuilt from the registration list.
    void RegisterSlot(CNIFOpenMarketSearchSlot* pSlot);
    // 0x5EF320: the top-level categories into m_vecCategories and combo 80; the three combos select
    // their first row.
    void PopulateCategories();
    // 0x5EF520: combo 81 and m_vecSubcategories from the selected category (none: only "all").
    void PopulateSubcategories();
    // 0x5EFA20: request 0x750C for page m_byCurrentPage (byMode SEARCH_*; a new search takes the group
    // of the selected sub category) with the class and the item name; the page is remembered as
    // asked for and the window waits.
    void RequestSearch(BYTE byMode);
    // 0x5F0060: m_vecSortedEntries = the current page by key byKey (1 row number, 2 byReserved4C, 3
    // item name, 4 quantity, 5 price), ascending, or descending when the key repeats the last one.
    void SortEntries(BYTE byKey);
    // 0x5F0A00: the rows show the current page m_byCurrentPage, sorted by key bySortKey (0: as
    // received).
    void RefreshPage(BYTE bySortKey);
    // 0x5F1480 (CNIFOpenMarketSearchPriceMsgBox::OnConfirmClicked): request 0x750A (the seller, the id
    // and the item id) for the selected row's entry.
    void SendBuyRequest();
    // 0x5F1BA0 (the purchase answer 0x89AC00): the bought entry (s_buyEntry) leaves its page, its item
    // shows in its inventory slot; the page and the gold are refreshed. Without a page only the item
    // is shown (ShowBoughtItem).
    void OnBuySucceeded();
    // 0x5F2880 (the search answer): read one result from pMsg (row nIndex of the current page) and
    // append it to the current page.
    void AddSearchResultRow(CMsgStreamBuffer* pMsg, int nIndex);
    // 0x5F30A0 (CGInterface::ShowOpenMarketWindow): the combos to their first rows, the pages
    // dropped, the page control reset and hidden.
    void ResetSearch();
    // 0x5F3650 (the search answer): byPageCount pages.
    void ResizePages(BYTE byPageCount);
    // 0x5E7970 (free; OnBuySucceeded, the purchase answer): the bought item (s_buyEntry.item) shows in
    // the inventory's info view.
    static void ShowBoughtItem();

    // --- inlined accessors (the market packet handlers, CGInterface) ---
    // 0x5E7940
    BYTE GetCurrentPage() const                     { return m_byCurrentPage; }
    // 0x5E7950
    BYTE SetSearchPending(BYTE bPending)            { m_bSearchPending = bPending; return bPending; }
    // 0x5E7960
    BYTE SetPageCount(BYTE byCount)                 { m_byPageCount = byCount; return byCount; }
    // 0x5E78E0 / 0x5E78F0
    static BYTE IsSearchRequested()                 { return s_bSearchRequested; }
    static BYTE SetSearchRequested(BYTE bRequested) { s_bSearchRequested = bRequested; return bRequested; }

    // 0x00EE8E90: a search was sent this session (the next new search is mode 2).
    static BYTE s_bSearchRequested;
    // 0x00EE8EB8: the entry being bought (OnBuyClicked; the purchase answer fills byItemSlot and the
    // item; OnBuySucceeded finds its row).
    static SMarketEntry s_buyEntry;

private:
    enum
    {
        CONTROL_SORT_GROUP      = 120,
        CONTROL_GOLD            = 22,
        CONTROL_PAGES           = 60,
        CONTROL_SEARCH_GROUP    = 5,
        CONTROL_CATEGORY        = 80,   // in group 5
        CONTROL_SUBCATEGORY     = 81,   // in group 5
        CONTROL_CLASS           = 82,   // in group 5
        CONTROL_SELLER_CAPTION  = 23,   // in group 5
        CONTROL_SELLER_NAME     = 24,   // in group 5
        CONTROL_SEARCH          = 50,   // in group 5
        CONTROL_NAME_GROUP      = 70,   // in group 5
        CONTROL_NAME_EDIT       = 24,   // in group 70
        CONTROL_WHISPER         = 17,
        CONTROL_SEARCH_WND      = 191,  // this window in CNIFOpenMarket
        CONTROL_FIRST_ROW       = 100,  // rows 100 .. 109
        NIF_PURCHASE_BOX        = 199,
        TIMER_SEARCH_DELAY      = 1,
        SEARCH_DELAY_MS         = 10000,
        COMBO_VISIBLE_ROWS      = 12,
        NAME_EDIT_MAX_LENGTH    = 26,
        MIN_NAME_LENGTH         = 4,
        INVENTORY_SLOT_OFFSET   = 13,   // inventory slot = item slot - 13
    };

    CNIFOpenMarketSearchWnd(const CNIFOpenMarketSearchWnd&);            // not defined
    CNIFOpenMarketSearchWnd& operator=(const CNIFOpenMarketSearchWnd&); // not defined

public:
    DWORD                                       m_dwReserved348;    // +0x348 (no access)
    LVector<CStallNetworkData*>::Type           m_vecCategories;    // +0x34C combo 80 rows 1.. (top-level categories)
    LVector<CStallNetworkData*>::Type           m_vecSubcategories; // +0x35C combo 81 rows 1..
    LVector<CNIFOpenMarketSearchSlot*>::Type    m_vecSlots;         // +0x36C the result rows (rebuilt by RegisterSlot)
    LList<CNIFOpenMarketSearchSlot*>::Type      m_listSlots;        // +0x37C the rows last registered first
    MarketPage*                                 m_pCurrentPage;     // +0x388 &m_vecPages[m_byCurrentPage] (RefreshPage)
    LVector<MarketPage>::Type                   m_vecPages;         // +0x38C the result pages
    LVector<BYTE>::Type                         m_vecRequestedPages;// +0x39C pages asked for (RequestSearch)
    LVector<SMarketEntry*>::Type                m_vecSortedEntries; // +0x3AC the current page sorted (SortEntries)
    CNIFOpenMarketSearchSlot*                   m_pSelectedSlot;    // +0x3BC
    CNIFComboBox*                               m_pCategoryCombo;   // +0x3C0 control 5/80
    CNIFComboBox*                               m_pSubcategoryCombo;// +0x3C4 control 5/81
    CNIFComboBox*                               m_pClassCombo;      // +0x3C8 control 5/82
    CNIFStatic*                                 m_pGoldLabel;       // +0x3CC control 22
    CNIFPageManager*                            m_pPageManager;     // +0x3D0 control 60
    DWORD                                       m_dwReserved3D4;    // +0x3D4 OnBindControls: 0
    CNIFButton*                                 m_apSortButtons[SORT_KEY_COUNT];  // +0x3D8 keys 1 .. 5
    CNIFStatic*                                 m_pSellerCaption;   // +0x3EC control 5/23
    CNIFStatic*                                 m_pSellerName;      // +0x3F0 control 5/24
    CNIFEdit*                                   m_pNameEdit;        // +0x3F4 control 5/70/24
    CNIFOpenMarketSearchPriceMsgBox*            m_pPurchaseBox;     // +0x3F8 NIF 199 (ctor NULL)
    DWORD                                       m_dwReserved3FC;    // +0x3FC
    BYTE                                        m_byCurrentPage;    // +0x400 (ctor 0)
    BYTE                                        m_byLastSortKey;    // +0x401 0 after a reversed sort
    BYTE                                        m_byPageCount;      // +0x402 pages of the search answer (ctor 0)
    BYTE                                        m_byPad403;
    DWORD                                       m_dwSearchGroupId;  // +0x404 the selected sub category's group (column 5)
    BYTE                                        m_bSearchPending;   // +0x408 a search answer is awaited
    BYTE                                        m_abyPad409[3];
};

C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_vecCategories)     == 0x34C);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_vecSubcategories)  == 0x35C);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_vecSlots)          == 0x36C);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_listSlots)         == 0x37C);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_pCurrentPage)      == 0x388);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_vecPages)          == 0x38C);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_vecRequestedPages) == 0x39C);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_vecSortedEntries)  == 0x3AC);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_pSelectedSlot)     == 0x3BC);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_pGoldLabel)        == 0x3CC);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_apSortButtons)     == 0x3D8);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_pNameEdit)         == 0x3F4);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_byCurrentPage)     == 0x400);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_dwSearchGroupId)   == 0x404);
C_ASSERT(offsetof(CNIFOpenMarketSearchWnd, m_bSearchPending)    == 0x408);
C_ASSERT(sizeof(CNIFOpenMarketSearchWnd) == 0x40C);

// 0x00EE8E94: the CNIFOpenMarketSearchWnd runtime-class record (defined in CNIFOpenMarketSearchWnd.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketSearchWndRuntimeClass;
