#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFMainFrame.h"
#include "SStallNetworkEntry.h"

struct SGWndRuntimeClass;
class CIFStallNetworkSlot;
class CIFComboBox;
class CIFStatic;
class CIFButton;
class CIFPageManager;
class CStallNetworkData;

// CIFStallNetwork (RTTI .?AVCIFStallNetwork@@, sriflib): the CIF twin of the stall network search
// window (CNIFStallNetwork), built from resinfo\ifstallnetwork.txt (sections Create, StallSearch,
// StallSearchResult): category / sub category / class combos (41 / 42 / 43), search (51, timer 1),
// the 15 result rows (CIFStallNetworkSlot, controls 100 .. 114), six sort buttons (60 .. 65; the
// sixth sorts by nothing), the page control (80), the gold label (55), the seller caption / name
// (57 / 58), whisper (56) and the stall button (50). "Buy" asks through a simple message box
// ("simplemsg_type" 500) instead of a NIF box. The search answer handler (0x88DCA0) fills the NIF
// window; this window's own receive code is dead in this client. sizeof 0x864 (the
// factory CreateObject 0x6C7720 allocates 2148 bytes). Runtime-class record 0xEEAAB0 (registered at
// 0xD6CBF0, deleter 0x6BC550), base CIFMainFrame.
//
// Primary vtable 0xDA83DC (CIFMainFrame's layout); overrides:
//   0 0x6C7570 GetClassMetadataAddress   1 0x6C7590 GetClassMetadataValue   2 0x6C7920 ~CIFStallNetwork
//   3 0x6BC810 GetSharedDispatchMetadata 4 0x6BC820 ReturnMinusOneForArgument (row ids)
//   5 0x6BC8D0 OnTimer                  10 0x6C5550 OnCreate                43 0x6BC8A0 CloseWindow
// Secondary (CTextBoard, 0xDA8394): only slot 0 (dtor thunk 0x6C7580).
// Message map 0xDA80A0 (entries stored by the dynamic initializer around 0xD6CC14 .. 0xD6CC89): OnCategoryChanged
// (0x6C4FD0), OnSubcategoryChanged (0x6C23A0), OnClassChanged (0x6BC850), OnPageChanged (0x6C6DB0),
// OnRowClicked (0x6C2420), OnBuyClicked (0x6C7D70), OnBuyConfirmResult (0x6C8000), OnSearchClicked
// (0x6C9F50), OnWhisperClicked (0x6BF800), OnSortClicked (0x6C6ED0).
// Dead in the original (not ported): 0x6C9A60 (receive an entry), 0x6C8B60 (purchase done),
// 0x6BC8C0 / 0x6BC880 / 0x6BC920 / 0x6BC940 (accessors).
class CIFStallNetwork : public CIFMainFrame
{
public:
    enum
    {
        SLOT_COUNT      = 15,   // result rows (entries per page)
        SORT_KEY_COUNT  = 6,    // sort buttons, keys 1 .. 6 (6 sorts by nothing)
    };

    // The search request modes (SendSearch), as CNIFStallNetwork's.
    enum
    {
        SEARCH_FIRST    = 1,
        SEARCH_NEW      = 2,
        SEARCH_PAGE     = 3,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6C7570): the CIFStallNetwork runtime-class record (0xEEAAB0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6C7590): the record's +0x0C dword (0xEEAABC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6C75A0 (scalar deleting 0x6C7920 frees through MemCacheFree).
    virtual ~CIFStallNetwork();
    // slot 3 (0x6BC810): the message map 0xDA80A0.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6BC820): the row ids 100 .. 114 share the message-map id 100; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x6BC8D0): timer 1 (the search delay) ends: the search button is enabled again.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6C5550): CIFMainFrame's creation, the layout and its controls, the rows, the
    // categories and the gold. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x6BC8A0): CIFWnd's close, then the interface closes the stall network
    // (ToggleStallNetworkWnd(0)). 0.
    virtual char CloseWindow();

public:
    // 0x6C7490
    CIFStallNetwork();

    // 0x6C7720: factory create entry of the runtime-class record: MemCacheAlloc(0x864) + ctor; NULL
    // when the allocation fails.
    static CIFStallNetwork* CreateObject();
    // 0x6BC550: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStallNetwork* pObject);

    // --- message-map handlers ---
    // 0x6C4FD0: combo 41 changed (none selected: the first row): new sub categories, no classes.
    void OnCategoryChanged(const int* pInfo, const void* pArgument);
    // 0x6C23A0: combo 42 changed (none selected: the first row): the classes of the sub category.
    void OnSubcategoryChanged(const int* pInfo, const void* pArgument);
    // 0x6BC850: combo 43 changed: none selected selects the first row.
    void OnClassChanged(const int* pInfo, const void* pArgument);
    // 0x6C6DB0: the page control moved to page pInfo[3] (as CNIFStallNetwork::OnPageChanged).
    void OnPageChanged(const int* pInfo, const void* pArgument);
    // 0x6C2420: a result row was clicked (as CNIFStallNetwork::OnRowClicked).
    void OnRowClicked();
    // 0x6C7D70: "buy": the selected row's entry goes to s_buyEntry; a simple message box asks
    // "UIIT_MSG_WARENETWORK_BUY_CONFIRM" with its name and price.
    void OnBuyClicked();
    // 0x6C8000: a simple message box dwBoxId closed: OK (1) on the buy question (500) sends the
    // selected row's purchase (request 0x7463). The box is closed. 1.
    int  OnBuyConfirmResult(DWORD dwBoxId, int nResult);
    // 0x6C9F50: "search" (as CNIFStallNetwork::OnSearchClicked; s_bSearchRequested is this window's).
    void OnSearchClicked();
    // 0x6BF800: "whisper": the chat input gets the selected seller as whisper target and the focus.
    void OnWhisperClicked();
    // 0x6C6ED0: a sort button (the sender) was clicked: refresh the page sorted by its key (1 .. 6).
    void OnSortClicked();

    // --- members ---
    // 0x6BEDD0: the gold label: the inventory gold (digit groups of 3) and "UIIT_STT_GOLD".
    void UpdateGold();
    // 0x6BF930: show / hide the seller caption and name (the selected row's seller).
    void ShowSellerInfo(bool bShow);
    // 0x6C2220: combo 43: the classes of the selected sub category, or only "all".
    void RefreshClassList(bool bHasClasses);
    // 0x6C24E0: every row shows nothing; no row is selected.
    void ClearRows();
    // 0x6C4990: the top-level categories into m_vecCategories and combo 41.
    void PopulateCategories();
    // 0x6C4B90: combo 42 and m_vecSubcategories from the selected category.
    void PopulateSubcategories();
    // 0x6C5010: request 0x7461 for page m_byCurrentPage (as CNIFStallNetwork::SendSearch).
    void SendSearch(BYTE byMode);
    // 0x6C59A0: m_vecSortedEntries = the current page by key byKey (as CNIFStallNetwork::SortEntries).
    void SortEntries(BYTE byKey);
    // 0x6C6C50: the rows show the current page, sorted by key bySortKey (0: as received).
    void RefreshPage(BYTE bySortKey);
    // 0x6BC930: a search answer is awaited.
    BYTE SetSearchPending(BYTE bPending);
    // 0x6BC950 (handler 0x88DEC0 when the NIF window is closed): the bought item of s_buyEntry shows
    // in the inventory view.
    static void ShowBoughtItemInInventory();

    // 0x6BC890 (inlined, handler 0x88DCA0)
    static BYTE SetSearchRequested(BYTE bRequested) { s_bSearchRequested = bRequested; return bRequested; }

    // 0x00EEA829: a search was sent this session (the next new search is mode 2).
    static BYTE s_bSearchRequested;
    // 0x00EEAAD0: the entry being bought (OnBuyClicked).
    static SStallNetworkEntry s_buyEntry;

private:
    enum
    {
        CONTROL_CATEGORY        = 41,
        CONTROL_SUBCATEGORY     = 42,
        CONTROL_CLASS           = 43,
        CONTROL_STALL           = 50,
        CONTROL_SEARCH          = 51,
        CONTROL_GOLD            = 55,
        CONTROL_WHISPER         = 56,
        CONTROL_SELLER_CAPTION  = 57,
        CONTROL_SELLER_NAME     = 58,
        CONTROL_SORT_FIRST      = 60,   // 60 .. 65
        CONTROL_PAGES           = 80,
        CONTROL_ROW_FIRST       = 100,  // 100 .. 114

        TIMER_SEARCH_DELAY      = 1,
        SEARCH_DELAY_MS         = 10000,
        SIMPLE_BOX_BUY          = 500,  // the buy question's "simplemsg_type"
    };

public:
    LVector<CStallNetworkData*>::Type       m_vecCategories;    // +0x7BC combo 41 rows 1..
    LVector<CStallNetworkData*>::Type       m_vecSubcategories; // +0x7CC combo 42 rows 1..
    LVector<CIFStallNetworkSlot*>::Type     m_vecSlots;         // +0x7DC the result rows 100 .. 114
    StallNetworkPage*                       m_pCurrentPage;     // +0x7EC &m_vecPages[m_byCurrentPage]
    LVector<StallNetworkPage>::Type         m_vecPages;         // +0x7F0 the result pages
    LVector<BYTE>::Type                     m_vecRequestedPages;// +0x800 pages asked for
    LVector<SStallNetworkEntry*>::Type      m_vecSortedEntries; // +0x810 the current page sorted
    CIFStallNetworkSlot*                    m_pSelectedSlot;    // +0x820
    CIFComboBox*                            m_pCategoryCombo;   // +0x824 control 41
    CIFComboBox*                            m_pSubcategoryCombo;// +0x828 control 42
    CIFComboBox*                            m_pClassCombo;      // +0x82C control 43
    CIFStatic*                              m_pGoldLabel;       // +0x830 control 55
    CIFPageManager*                         m_pPageManager;     // +0x834 control 80
    CIFButton*                              m_apSortButtons[SORT_KEY_COUNT];  // +0x838 controls 60 .. 65
    CIFStatic*                              m_pSellerCaption;   // +0x850 control 57
    CIFStatic*                              m_pSellerName;      // +0x854 control 58
    BYTE                                    m_byCurrentPage;    // +0x858
    BYTE                                    m_byLastSortKey;    // +0x859
    BYTE                                    m_byPageCount;      // +0x85A
    BYTE                                    m_byPad85B;
    DWORD                                   m_dwSearchGroupId;  // +0x85C
    BYTE                                    m_bSearchPending;   // +0x860
    BYTE                                    m_abyPad861[3];

private:
    CIFStallNetwork(const CIFStallNetwork&);            // not defined
    CIFStallNetwork& operator=(const CIFStallNetwork&); // not defined
};

C_ASSERT(offsetof(CIFStallNetwork, m_vecCategories)     == 0x7BC);
C_ASSERT(offsetof(CIFStallNetwork, m_vecSlots)          == 0x7DC);
C_ASSERT(offsetof(CIFStallNetwork, m_pCurrentPage)      == 0x7EC);
C_ASSERT(offsetof(CIFStallNetwork, m_vecPages)          == 0x7F0);
C_ASSERT(offsetof(CIFStallNetwork, m_vecRequestedPages) == 0x800);
C_ASSERT(offsetof(CIFStallNetwork, m_vecSortedEntries)  == 0x810);
C_ASSERT(offsetof(CIFStallNetwork, m_pSelectedSlot)     == 0x820);
C_ASSERT(offsetof(CIFStallNetwork, m_pGoldLabel)        == 0x830);
C_ASSERT(offsetof(CIFStallNetwork, m_apSortButtons)     == 0x838);
C_ASSERT(offsetof(CIFStallNetwork, m_pSellerCaption)    == 0x850);
C_ASSERT(offsetof(CIFStallNetwork, m_byCurrentPage)     == 0x858);
C_ASSERT(offsetof(CIFStallNetwork, m_dwSearchGroupId)   == 0x85C);
C_ASSERT(offsetof(CIFStallNetwork, m_bSearchPending)    == 0x860);
C_ASSERT(sizeof(CIFStallNetwork) == 0x864);

// 0x00EEAAB0: the CIFStallNetwork runtime-class record (defined in CIFStallNetwork.cpp).
extern SGWndRuntimeClass g_CIFStallNetworkRuntimeClass;
