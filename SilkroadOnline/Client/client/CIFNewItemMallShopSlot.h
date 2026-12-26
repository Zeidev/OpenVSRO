#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LList, LVector, LSet, LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
struct SMallItemMenuListRecord;
class CIFSlotView;
class CIFVScrollColumnView;
class CIFNewItemMallShopMainSlot;
class CIFNewItemMallShopSubSlot;
class CMallItemData;
class CSOPackageItem;

// CIFNewItemMallShopSlot (RTTI .?AVCIFNewItemMallShopSlot@@, IFNewItemMall.cpp): the shop panel of the
// new item mall (control 105 of CIFNewItemMall). A CIFVScrollColumnView (control 301) holds two columns:
// the category bar (a CIFSlotView, control 303, 124 wide) with one CIFNewItemMallShopMainSlot tab per
// item mall menu row and the CIFNewItemMallShopSubSlot buttons of the opened tab under it, and the item
// column (424 wide) whose pages are CIFSlotViews of CIFNewItemMallShopItemSlot tiles (two per row): one
// page per shop tab of a menu's shop, one per special list (update / best seller / sale /
// recommendation / advertising), one per hot store list, the basket page and the search result page.
// The basket menu ("UIIT_STT_SILKMALL_SHOPPING_BASKET_LIST") gets the lump-buy and empty-basket
// buttons, the hot store menu ("UIIT_STT_SILKMALL_HOT_STORE") the special lists. sizeof 0x9D8 (the
// factory CreateObject 0x7E6050 allocates 2520 bytes). Runtime-class record 0xEEC6A8 (registered at
// 0xD72FA0, deleter 0x7E0410), base CIFWnd.
//
// Primary vtable 0xDCCE1C (CIFWnd's 49 slots); overrides:
//   0 0x7E5B00 GetClassMetadataAddress   1 0x7E5B20 GetClassMetadataValue   2 0x7E5E90 ~CIFNewItemMallShopSlot
//   3 0x7E04C0 GetSharedDispatchMetadata 4 0x7E04D0 ReturnMinusOneForArgument 10 0x7E5EB0 OnCreate
// Secondary (CTextBoard, 0xDCCDD4): only slot 0 0x7E5B10 (dtor thunk).
// Message map 0xDCCD44: OnMainSlotClicked 0x7E4A50 (a tab, 0x2806C), OnSubSlotClicked 0x7E4A70 (a
// button, 0x2806D); every child id but 302 dispatches as 304.
class CIFNewItemMallShopSlot : public CIFWnd
{
public:
    typedef LVector<CMallItemData*>::Type                       MallItemVector;
    typedef LMap<DWORD, CMallItemData*>::Type                   SlotItemMap;        // slot -> record
    typedef LMap<DWORD, SlotItemMap>::Type                      ShopItemMap;        // shop tab id -> slots
    typedef LMap<DWORD, MallItemVector*>::Type                  SpecialListMap;     // sale tag bit -> list
    typedef LMap<int, CIFNewItemMallShopMainSlot*>::Type        MainTabMap;         // control id -> tab

    enum
    {
        CONTROL_SCROLL_VIEW     = 301,
        CONTROL_DISPATCH_EXCEPT = 302,      // the one child id ReturnMinusOneForArgument keeps
        CONTROL_TAB_BAR         = 303,
        CONTROL_DISPATCH        = 304,      // the message-map id of every other child
        CONTROL_SEARCH_COLUMN   = 0x1FFFFFF,
        CONTROL_SEARCH_TILE_FIRST = 400,

        TAB_BAR_WIDTH           = 124,
        ITEM_COLUMN_WIDTH       = 424,
        TILES_PER_ROW           = 2,
        SPECIAL_LIST_COUNT      = 6,
        TAB_COLUMN_COUNT        = 256,
        HOT_COLUMN_COUNT        = 6,
    };

    // The sale tag bits of a package (SRefPackageItemData::wSaleTag) = the special lists.
    enum
    {
        SALE_TAG_UPDATE         = 0x01,
        SALE_TAG_BEST_SELLER    = 0x02,
        SALE_TAG_SALE           = 0x04,
        SALE_TAG_RECOMMENDATION = 0x08,
        SALE_TAG_ADVERTISING    = 0x10,
        SALE_TAG_LIMITED_PERIOD = 0x20,     // sold inside its stock period only
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7E5B00): the CIFNewItemMallShopSlot runtime-class record (0xEEC6A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7E5B20): the record's +0x0C dword (0xEEC6B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7E5740 (scalar deleting 0x7E5E90 frees through MemCacheFree).
    virtual ~CIFNewItemMallShopSlot();
    // slot 3 (0x7E04C0): the message map 0xDCCD44.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7E04D0): every child id but 302 dispatches as 304; 302 gets -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7E5EB0): the scroll view, its bar, the category bar and the item column; the pending
    // actions dropped; the categories built. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7E5B30
    CIFNewItemMallShopSlot();

    // 0x7E6050: factory create entry of the runtime-class record: MemCacheAlloc(0x9D8) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallShopSlot* CreateObject();
    // 0x7E0410: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallShopSlot* pObject);

    // --- message-map handlers ---
    // 0x7E4A50: a category tab was clicked: SelectMainCategory(its control id).
    void OnMainSlotClicked(const int* pInfo, const void* pArgument);
    // 0x7E4A70: a sub-category button was clicked: SelectSubcategory(its control id).
    void OnSubSlotClicked(const int* pInfo, const void* pArgument);

    // 0x7E04F0: no main category and no sub-category selected.
    void ResetSelection();
    // 0x7E28E0: the record sold in shop dwShopId, tab byTab, slot bySlot; NULL if none.
    CMallItemData* FindMallItem(DWORD dwShopId, BYTE byTab, BYTE bySlot);
    // 0x7E32D0: a non-empty strKeyword: a new search page with every sellable record whose name holds
    // it, shown instead of the selection.
    void SearchItems(LWString strKeyword);
    // 0x7E4070: the hot store column (control nHotTabIndex << 16 | counter) with its lists.
    void CreateCategoryItemColumn(int nHotTabIndex);
    // 0x7E4660: open / close the category tab nTabId: its buttons listed under it (the basket tab
    // rebuilds and shows the basket page).
    void SelectMainCategory(int nTabId);
    // 0x7E4840: the button nSubTabId of the opened tab lights up and its page is shown; the lump-buy
    // button opens the lump-buy dialog (a non-empty basket), the empty-basket button empties it.
    void SelectSubcategory(int nSubTabId);
    // 0x7E4590: the basket page rebuilt and shown.
    void RefreshBasket();

private:
    // 0x7E0510 (stdcall): pPackageItem can be sold now (not NULL; a limited-period package only
    // inside its stock period, by the server clock).
    static bool IsMallItemAvailable(CSOPackageItem* pPackageItem);

    // 0x7E13B0: the basket's two buttons (lump-buy, empty-basket) under pBasketTab.
    void CreateBasketButtons(CIFNewItemMallShopMainSlot* pBasketTab);
    // 0x7E2720: the shown buttons forgotten, every owned window (the tabs, the basket tiles)
    // scheduled for deletion, no tabs.
    void ClearCategories();
    // 0x7E2810: the shown buttons taken out of the category bar and hidden; the lit button and the
    // opened tab (+0x9D4) turned off.
    void ClearVisibleItems();
    // 0x7E3660: back to the start view: the category bar cleared, no category selected, the column
    // view on page m_nHotColumnId of column 1, laid out again.
public:   // CIFNewItemMall resets the shop view
    void ResetView();
private:
    // 0x7E3090: the shop m_dwShopId has a shop tab with goods.
    BOOL IsCategoryAvailable();
    // 0x7E3220: the basket page (hidden), its id kept on pBasketTab.
    void CreateBasketColumn(CIFNewItemMallShopMainSlot* pBasketTab);
    // 0x7E36A0: one of pItems is sellable and not listed yet (m_setListedPackages).
    BOOL HasUnlistedItem(const MallItemVector* pItems);
    // 0x7E38F0: one button + page per non-empty special list under the hot store tab pHotTab.
    void BuildSpecialCategories(CIFNewItemMallShopMainSlot* pHotTab);
    // 0x7E3C00: the hot store column: one stacked list per hot item row (its header text, its
    // sellable records not listed before), then the column shown.
    void BuildHotItems();
    // 0x7E4190: the basket tiles made again from the interface's basket; records that cannot be sold
    // any more are taken out of the basket.
    void RebuildBasketItems();
    // 0x7E4A90: one button + page per shop tab of the menu's shop (m_strShopName) under pMainTab; the
    // records made (m_mapShopItems) and filed in the special lists.
    void BuildSubcategoryItems(CIFNewItemMallShopMainSlot* pMainTab);
    // 0x7E5160: one tab per item mall menu row (the basket / hot store / shop menus), then the special
    // lists.
    void BuildShopCategories();

public:
    DWORD                       m_dw36C;                // +0x36C (not accessed)
    BYTE                        m_bMenuEnabled;         // +0x370 the menu being built can be used (ctor 1)
    BYTE                        m_abyPad371[3];         // +0x371
    int                         m_nSelectedMainCategory;// +0x374 read by CIFNewItemMall::RefreshPreview
    int                         m_nSelectedSubCategory; // +0x378
    MainTabMap                  m_mapMainTabs;          // +0x37C
    LList<CIFWnd*>::Type        m_listOwnedWnds;        // +0x388 deleted by ClearCategories
    LList<CIFNewItemMallShopSubSlot*>::Type m_listShownSubSlots;    // +0x394 the opened tab's buttons
    LList<CIFWnd*>::Type        m_listBasketTiles;      // +0x3A0
    CIFSlotView*                m_pShownSearchColumn;   // +0x3AC the search page in the item column
    CIFVScrollColumnView*       m_pScrollView;          // +0x3B0 control 301
    CIFNewItemMallShopMainSlot* m_pBasketTab;           // +0x3B4
    CIFNewItemMallShopSubSlot*  m_pSelectedSubSlot;     // +0x3B8
    DWORD                       m_dw3BC;                // +0x3BC (not accessed)
    int                         m_nOpenedTabId;         // +0x3C0 the opened tab's control id
    LWString                    m_strShopName;          // +0x3C4 the shop of the menu being built
    DWORD                       m_adw3E0[2];            // +0x3E0 (not accessed)
    LVector<DWORD>::Type        m_vecTabIndices;        // +0x3E8 one entry per shop tab built (not read)
    ShopItemMap                 m_mapShopItems;         // +0x3F8 the records of the shop tabs (owned,
                                                        //        see the destructor)
    DWORD                       m_dw404;                // +0x404 (not accessed)
    SMallItemMenuListRecord*    m_pMenu;                // +0x408 the menu row being built
    DWORD                       m_dwShopId;             // +0x40C its shop (SRefShopData::nID)
    DWORD                       m_adw410[3];            // +0x410 (not accessed)
    CIFSlotView*                m_pTabBarHost;          // +0x41C control 303, the category bar
    CIFSlotView*                m_apTabColumns[TAB_COLUMN_COUNT];       // +0x420 BuildSubcategoryItems'
                                                        //        pages from [1] (scratch)
    CIFSlotView*                m_apSpecialColumns[SPECIAL_LIST_COUNT]; // +0x820
    CIFSlotView*                m_apHotColumns[HOT_COLUMN_COUNT];       // +0x838
    CIFSlotView*                m_pSearchColumn;        // +0x850 control 0x1FFFFFF
    CIFSlotView*                m_pHotColumn;           // +0x854
    CIFSlotView*                m_pBasketColumn;        // +0x858
    int                         m_nMainTabId;           // +0x85C m_nMainTabIndex << 16
    int                         m_nMainTabIndex;        // +0x860 tabs built (every menu row)
    int                         m_nSubIdCounter;        // +0x864
    int                         m_nLastSubTabId;        // +0x868
    int                         m_nLastTileId;          // +0x86C
    int                         m_nLastColumnId;        // +0x870
    int                         m_nHotIdCounter;        // +0x874
    int                         m_nHotTabIndex;         // +0x878
    int                         m_nHotColumnId;         // +0x87C
    int                         m_nBasketTabId;         // +0x880
    int                         m_nLastBasketButtonId;  // +0x884
    int                         m_nBasketColumnId;      // +0x888
    int                         m_nBasketIdCounter;     // +0x88C
    int                         m_nLumpBuyButtonId;     // +0x890
    int                         m_nEmptyBasketButtonId; // +0x894
    DWORD                       m_dw898;                // +0x898 (not accessed)
    int                         m_nSpecialTabIndex;     // +0x89C the hot store tab's index
    int                         m_nSpecialIdCounter;    // +0x8A0
    SpecialListMap              m_mapSpecialLists;      // +0x8A4 sale tag bit -> m_avecSpecial entry
    SpecialListMap              m_mapSpecialListsB;     // +0x8B0 (constructed / destroyed only)
    MallItemVector              m_avecSpecial[SPECIAL_LIST_COUNT];      // +0x8BC ([5] stays empty)
    LSet<DWORD>::Type           m_setListedPackages;    // +0x91C package ids already in a hot list
    LWString                    m_astrSpecialNames[SPECIAL_LIST_COUNT]; // +0x928 text keys (5 set)
    DWORD                       m_dw9D0;                // +0x9D0 (not accessed)
    CIFNewItemMallShopMainSlot* m_pSelectedMainTab;     // +0x9D4 the opened tab

private:
    CIFNewItemMallShopSlot(const CIFNewItemMallShopSlot&);            // not defined
    CIFNewItemMallShopSlot& operator=(const CIFNewItemMallShopSlot&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallShopSlot) == 0x9D8);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_bMenuEnabled)          == 0x370);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_nSelectedMainCategory) == 0x374);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_mapMainTabs)           == 0x37C);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_listOwnedWnds)         == 0x388);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_listShownSubSlots)     == 0x394);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_listBasketTiles)       == 0x3A0);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_pShownSearchColumn)    == 0x3AC);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_pScrollView)           == 0x3B0);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_nOpenedTabId)          == 0x3C0);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_strShopName)           == 0x3C4);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_vecTabIndices)         == 0x3E8);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_mapShopItems)          == 0x3F8);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_pMenu)                 == 0x408);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_pTabBarHost)           == 0x41C);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_apTabColumns)          == 0x420);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_apSpecialColumns)      == 0x820);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_apHotColumns)          == 0x838);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_pSearchColumn)         == 0x850);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_nMainTabId)            == 0x85C);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_nBasketTabId)          == 0x880);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_nSpecialTabIndex)      == 0x89C);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_mapSpecialLists)       == 0x8A4);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_avecSpecial)           == 0x8BC);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_setListedPackages)     == 0x91C);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_astrSpecialNames)      == 0x928);
C_ASSERT(offsetof(CIFNewItemMallShopSlot, m_pSelectedMainTab)      == 0x9D4);

// 0x00EEC6A8: the CIFNewItemMallShopSlot runtime-class record (defined in CIFNewItemMallShopSlot.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallShopSlotRuntimeClass;
