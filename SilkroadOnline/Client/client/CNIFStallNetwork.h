#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFMainFrame.h"
#include "SStallNetworkEntry.h"

struct SGWndRuntimeClass;
class CNIFStallNetworkSlot;
class CNIFStallNetworkMsgBox;
class CNIFComboBox;
class CNIFStatic;
class CNIFButton;
class CNIFPageManager;
class CStallNetworkData;
class CMsgStreamBuffer;

// CNIFStallNetwork (RTTI .?AVCNIFStallNetwork@@, sriflib): the stall network search window (NIF 150,
// res_ui\stallnetwork.2dt, opened by CGInterface::ToggleStallNetworkWnd in a town). The player picks
// a category (combo 6, the top-level rows of fmncategorytreedata.txt), a sub category (combo 7, the
// rows whose parent is the category) and, where the sub category has classes, a class (combo 8),
// then searches (button 4, disabled for 10 s by timer 1): request 0x7461 (mode 1 the first search of
// the session, 2 later, 3 another page of the same search). The answer (handler 0x88DCA0) fills one
// page of at most 15 entries (SStallNetworkEntry); the page control (16) asks for the other pages.
// The 15 result rows (CNIFStallNetworkSlot, controls 120 ..) register themselves; five sort buttons
// order the page by row number, item name, quantity, the extra value or price (a second click
// reverses). A selected row shows the seller (13 / 14) and enables "whisper" (17); "buy" opens the
// confirmation box (NIF 44, CNIFStallNetworkMsgBox) whose OK sends request 0x7463. The gold label
// (22) shows the inventory gold. sizeof 0x850 (factory CreateObject 0x6C7940 allocates 2128 bytes).
// Runtime-class record 0xEEA82C (registered at 0xD6C940, deleter 0x6BC510), base CNIFMainFrame.
//
// Primary vtable 0xDA81AC (CNIFMainFrame's 51 slots); overrides:
//   0 0x6C7410 GetClassMetadataAddress   1 0x6C7430 GetClassMetadataValue   2 0x6C78A0 ~CNIFStallNetwork
//   3 0x6BC590 GetSharedDispatchMetadata 4 0x6BC5A0 ReturnMinusOneForArgument (row ids)
//   5 0x6BC6E0 OnTimer                  10 0x6BC650 OnCreate                43 0x6BC6B0 CloseWindow
// Secondary (CNIFTextBoard): only slot 0 (dtor thunk 0x6C7420).
// Message map 0xDA8090 (entries stored by the dynamic initializer at 0xD6C950 .. 0xD6C9D9): OnBindControls
// (0x6C5140), OnCategoryChanged (0x6C4830), OnSubcategoryChanged (0x6C2050), OnClassChanged
// (0x6BC660), OnPageChanged (0x6C70D0), OnRowClicked (0x6C20D0), OnBuyClicked (0x6C83B0),
// OnSearchClicked (0x6C9D70), OnWhisperClicked (0x6BF560), OnSortClicked (0x6C71F0, five entries).
class CNIFStallNetwork : public CNIFMainFrame
{
public:
    enum
    {
        SLOT_COUNT      = 15,   // result rows (entries per page)
        SORT_KEY_COUNT  = 5,    // sort buttons, keys 1 .. 5
    };

    // The search request modes (SendSearch).
    enum
    {
        SEARCH_FIRST    = 1,    // the session's first search
        SEARCH_NEW      = 2,    // a later new search
        SEARCH_PAGE     = 3,    // another page of the last search (keeps m_dwSearchGroupId)
    };

    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x6C7410): the CNIFStallNetwork runtime-class record (0xEEA82C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6C7430): the record's +0x0C dword (0xEEA838, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6C7260 (scalar deleting 0x6C78A0 frees through MemCacheFree).
    virtual ~CNIFStallNetwork();
    // slot 3 (0x6BC590): the message map 0xDA8090.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6BC5A0): the row ids (120, 129, 137, ... 234) share the message-map id 120; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x6BC6E0): timer 1 (the search delay) ends: the search button is enabled again.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6BC650): CNIFMainFrame's creation, then accept (1).
    virtual char OnCreate(int nParam);
    // slot 43 (0x6BC6B0): CNIFWnd's close, then the interface closes the window
    // (ToggleStallNetworkWnd(0)). 0.
    virtual char CloseWindow();

public:
    // 0x6C7790
    CNIFStallNetwork();

    // 0x6C7940: factory create entry of the runtime-class record: MemCacheAlloc(0x850) + ctor; NULL
    // when the allocation fails.
    static CNIFStallNetwork* CreateObject();
    // 0x6BC510: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFStallNetwork* pObject);

    // --- message-map handlers ---
    // 0x6C5140: bind the controls, fill the combos and the category list, the gold, the confirmation
    // box (NIF 44, loaded from res_ui\nifstallnetworkmsgbox.2dt when missing, hidden). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x6C4830: combo 6 changed (none selected: the first row): new sub categories, no classes.
    void OnCategoryChanged(const int* pInfo, const void* pArgument);
    // 0x6C2050: combo 7 changed (none selected: the first row): the classes of the sub category.
    void OnSubcategoryChanged(const int* pInfo, const void* pArgument);
    // 0x6BC660: combo 8 changed: none selected selects the first row.
    void OnClassChanged(const int* pInfo, const void* pArgument);
    // 0x6C70D0: the page control moved to page pInfo[3]: show it, or ask the server for it (mode 3)
    // when it is neither loaded nor asked for yet; every fourth page extends the page control.
    void OnPageChanged(const int* pInfo, const void* pArgument);
    // 0x6C20D0: a result row was clicked: it becomes the selected row (when it shows an entry); the
    // whisper button and the seller follow.
    void OnRowClicked();
    // 0x6C83B0: "buy": the selected row's entry is copied to s_buyEntry and the centred confirmation
    // box shows it.
    void OnBuyClicked();
    // 0x6C9D70: "search": with a sub category (and a class where it has classes) the pages are
    // dropped and the first page is asked for (mode 1 the first time in the session, then 2).
    void OnSearchClicked();
    // 0x6BF560: "whisper": the chat input gets the selected seller as whisper target and the focus.
    void OnWhisperClicked();
    // 0x6C71F0: a sort button (the sender) was clicked: refresh the page sorted by its key (1 .. 5).
    void OnSortClicked();

    // --- members (also called by the packet handlers 0x88DCA0 / 0x88DEC0 and CGInterface) ---
    // 0x6BECB0: the gold label: the inventory gold (digit groups of 3) and "UIIT_STT_GOLD".
    void UpdateGold();
    // 0x6BF690: show / hide the seller caption and name (the selected row's seller).
    void ShowSellerInfo(bool bShow);
    // 0x6C1ED0: empty combo 8; with bHasClasses the classes 1 .. byClassCount of the selected sub
    // category follow a "select" row, else only the "all" row. The first row is selected.
    void RefreshClassList(bool bHasClasses);
    // 0x6C2180: every row shows nothing; no row is selected.
    void ClearRows();
    // 0x6C21D0 (handler 0x88DCA0): the number of entries of the current page.
    int  GetCurrentPageEntryCount();
    // 0x6C40E0 (CNIFStallNetworkSlot::OnBindControls): a result row registers; the row vector is
    // rebuilt from the registration list.
    void RegisterSlot(CNIFStallNetworkSlot* pSlot);
    // 0x6C41F0: the top-level categories into m_vecCategories and combo 6; the three combos select
    // their first row.
    void PopulateCategories();
    // 0x6C43F0: combo 7 and m_vecSubcategories from the selected category (none: only "all").
    void PopulateSubcategories();
    // 0x6C4870: request 0x7461 for page m_byCurrentPage (byMode SEARCH_*; a new search takes the
    // group of the selected sub category), the page is remembered as asked for. The window waits.
    void SendSearch(BYTE byMode);
    // 0x6C6310: m_vecSortedEntries = the current page by key byKey (1 row number, 2 item name, 3
    // quantity, 4 extra value, 5 price), ascending, or descending when the key repeats the last one.
    void SortEntries(BYTE byKey);
    // 0x6C6F70: the rows show the current page m_byCurrentPage, sorted by key bySortKey (0: as
    // received).
    void RefreshPage(BYTE bySortKey);
    // 0x6C7C20 (CNIFStallNetworkMsgBox::OnConfirmClicked): request 0x7463 for the selected row's
    // entry; the confirmation box hides.
    void SendBuyRequest();
    // 0x6C89F0 (handler 0x88DEC0): the purchase went through: the bought entry leaves its page, its
    // item shows in the inventory view; the page and the gold are refreshed.
    void OnBuySucceeded();
    // 0x6C8F80 (handler 0x88DCA0): the current page's entries are dropped.
    void ClearCurrentPage();
    // 0x6C98E0 (handler 0x88DCA0): read one entry from pMsg (row number nIndex on the current page)
    // and append it to the current page.
    void ReceiveEntry(CMsgStreamBuffer* pMsg, int nIndex);
    // 0x6CA500 (handler 0x88DCA0): the search answer has byPageCount pages.
    void ResizePages(BYTE byPageCount);
    // 0x6BC710 (CGInterface 0x79BE20): enable / disable button 18 (disabled while the own stall
    // window is open).
    void SetStallButtonEnabled(BYTE bEnable);

    // --- inlined accessors (handler 0x88DCA0) ---
    // 0x6BC730
    BYTE     GetCurrentPage() const                { return m_byCurrentPage; }
    // 0x6BC740
    BYTE     SetSearchPending(BYTE bPending)       { m_bSearchPending = bPending; return bPending; }
    // 0x6BC750
    BYTE     SetPageCount(BYTE byCount)            { m_byPageCount = byCount; return byCount; }
    // 0x6BC6D0
    CNIFPageManager* GetPageManager() const        { return m_pPageManager; }
    // 0x6BC690 / 0x6BC6A0 (CGInterface::ToggleStallNetworkWnd, handler 0x88DCA0)
    static BYTE IsSearchRequested()                { return s_bSearchRequested; }
    static BYTE SetSearchRequested(BYTE bRequested){ s_bSearchRequested = bRequested; return bRequested; }

    // 0x00EEA828: a search was sent this session (the next new search is mode 2; closing the window
    // cancels it with request 0x7462).
    static BYTE s_bSearchRequested;
    // 0x00EEA850: the entry being bought (OnBuyClicked; the confirmation box shows it; OnBuySucceeded
    // finds its row).
    static SStallNetworkEntry s_buyEntry;

private:
    enum
    {
        CONTROL_SEARCH          = 4,
        CONTROL_CATEGORY        = 6,
        CONTROL_SUBCATEGORY     = 7,
        CONTROL_CLASS           = 8,
        CONTROL_SELLER_CAPTION  = 13,
        CONTROL_SELLER_NAME     = 14,
        CONTROL_PAGES           = 16,
        CONTROL_WHISPER         = 17,
        CONTROL_STALL           = 18,
        CONTROL_GOLD            = 22,
        CONTROL_SORT_BY_NAME    = 1393,
        CONTROL_SORT_BY_QUANTITY = 1394,
        CONTROL_SORT_BY_PRICE   = 1395,
        CONTROL_SORT_BY_NUMBER  = 1397,
        CONTROL_SORT_BY_EXTRA   = 1398,

        NIF_BUY_BOX             = 44,
        NIF_REMOVED_ON_DESTROY  = 300,  // the destructor removes NIF 300 (sic)
        TIMER_SEARCH_DELAY      = 1,
        SEARCH_DELAY_MS         = 10000,
        ROW_MESSAGE_ID          = 120,
    };

public:
    LVector<CStallNetworkData*>::Type       m_vecCategories;    // +0x798 combo 6 rows 1.. (top-level categories)
    LVector<CStallNetworkData*>::Type       m_vecSubcategories; // +0x7A8 combo 7 rows 1..
    LVector<CNIFStallNetworkSlot*>::Type    m_vecSlots;         // +0x7B8 the result rows (rebuilt by RegisterSlot)
    LList<CNIFStallNetworkSlot*>::Type      m_listSlots;        // +0x7C8 the rows last registered first
    StallNetworkPage*                       m_pCurrentPage;     // +0x7D4 &m_vecPages[m_byCurrentPage] (RefreshPage)
    LVector<StallNetworkPage>::Type         m_vecPages;         // +0x7D8 the result pages
    LVector<BYTE>::Type                     m_vecRequestedPages;// +0x7E8 pages asked for (SendSearch)
    LVector<SStallNetworkEntry*>::Type      m_vecSortedEntries; // +0x7F8 the current page sorted (SortEntries)
    CNIFStallNetworkSlot*                   m_pSelectedSlot;    // +0x808
    CNIFComboBox*                           m_pCategoryCombo;   // +0x80C control 6
    CNIFComboBox*                           m_pSubcategoryCombo;// +0x810 control 7
    CNIFComboBox*                           m_pClassCombo;      // +0x814 control 8
    CNIFStatic*                             m_pGoldLabel;       // +0x818 control 22
    CNIFPageManager*                        m_pPageManager;     // +0x81C control 16
    DWORD                                   m_dwReserved820;    // +0x820 OnBindControls: 0
    CNIFButton*                             m_apSortButtons[SORT_KEY_COUNT];  // +0x824 keys 1 .. 5
    CNIFStatic*                             m_pSellerCaption;   // +0x838 control 13
    CNIFStatic*                             m_pSellerName;      // +0x83C control 14
    CNIFStallNetworkMsgBox*                 m_pBuyBox;          // +0x840 NIF 44
    BYTE                                    m_byCurrentPage;    // +0x844
    BYTE                                    m_byLastSortKey;    // +0x845 0 after a reversed sort
    BYTE                                    m_byPageCount;      // +0x846 pages of the search answer
    BYTE                                    m_byPad847;
    DWORD                                   m_dwSearchGroupId;  // +0x848 the selected sub category's group (column 5)
    BYTE                                    m_bSearchPending;   // +0x84C a search answer is awaited
    BYTE                                    m_abyPad84D[3];

private:
    CNIFStallNetwork(const CNIFStallNetwork&);            // not defined
    CNIFStallNetwork& operator=(const CNIFStallNetwork&); // not defined
};

C_ASSERT(offsetof(CNIFStallNetwork, m_vecCategories)     == 0x798);
C_ASSERT(offsetof(CNIFStallNetwork, m_vecSubcategories)  == 0x7A8);
C_ASSERT(offsetof(CNIFStallNetwork, m_vecSlots)          == 0x7B8);
C_ASSERT(offsetof(CNIFStallNetwork, m_listSlots)         == 0x7C8);
C_ASSERT(offsetof(CNIFStallNetwork, m_pCurrentPage)      == 0x7D4);
C_ASSERT(offsetof(CNIFStallNetwork, m_vecPages)          == 0x7D8);
C_ASSERT(offsetof(CNIFStallNetwork, m_vecRequestedPages) == 0x7E8);
C_ASSERT(offsetof(CNIFStallNetwork, m_vecSortedEntries)  == 0x7F8);
C_ASSERT(offsetof(CNIFStallNetwork, m_pSelectedSlot)     == 0x808);
C_ASSERT(offsetof(CNIFStallNetwork, m_pGoldLabel)        == 0x818);
C_ASSERT(offsetof(CNIFStallNetwork, m_apSortButtons)     == 0x824);
C_ASSERT(offsetof(CNIFStallNetwork, m_pBuyBox)           == 0x840);
C_ASSERT(offsetof(CNIFStallNetwork, m_byCurrentPage)     == 0x844);
C_ASSERT(offsetof(CNIFStallNetwork, m_dwSearchGroupId)   == 0x848);
C_ASSERT(offsetof(CNIFStallNetwork, m_bSearchPending)    == 0x84C);
C_ASSERT(sizeof(CNIFStallNetwork) == 0x850);

// 0x00EEA82C: the CNIFStallNetwork runtime-class record (defined in CNIFStallNetwork.cpp).
extern SGWndRuntimeClass g_CNIFStallNetworkRuntimeClass;

// 0x00DA8090: the CNIFStallNetwork message map (CNIFStallNetwork.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CNIFStallNetworkMessageMap;
