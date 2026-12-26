#include "CIFNewItemMallShopSlot.h"
#include "CIFNewItemMall.h"
#include "CIFNewItemMallMessageBox.h"
#include "CIFNewItemMallShopItemSlot.h"
#include "CIFNewItemMallShopMainSlot.h"
#include "CIFNewItemMallShopSubSlot.h"
#include "CIFNewItemSlotPopupWnd.h"
#include "CIFSlotView.h"
#include "CIFVScrollColumnView.h"
#include "CIFVerticalScroll.h"
#include "CIFButton.h"
#include "CGInterface.h"                        // g_pCGInterface (the basket, the pending actions)
#include "CGame.h"                              // g_Game (the server clock)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the mall menus, the shops)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CMallItemData.h"
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "SMallHotItem.h"
#include "Data/MallItemMenuListData.h"
#include "Data/CRefPackageItemData.h"
#include "Data/CRefShopGroupData.h"
#include "Data/CRefShopdata.h"
#include "Data/CRefShopTabGroupData.h"
#include "Data/CRefShopTabData.h"
#include "Data/CShopItemStockPeriod.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // _countof
#include <string.h>                             // memset
#include <time.h>                               // _mktime32
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC6A8 (registered at 0xD72FA0): "CIFNewItemMallShopSlot", sizeof 0x9D8, base CIFWnd.
SGWndRuntimeClass g_CIFNewItemMallShopSlotRuntimeClass("CIFNewItemMallShopSlot",
                                                       CIFNewItemMallShopSlot::CreateObject,
                                                       CIFNewItemMallShopSlot::DestroyObject,
                                                       &g_CIFWndRuntimeClass,
                                                       sizeof(CIFNewItemMallShopSlot), 0);

// 0xDCCD44: the CIFNewItemMallShopSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemMallShopSlot, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806C, 304, 304, MSGSIG_V_MESSAGE_HWND, CIFNewItemMallShopSlot::OnMainSlotClicked)   // 0x7E4A50
    MSGMAP_ENTRY(0x2, 0x806D, 304, 304, MSGSIG_V_MESSAGE_HWND, CIFNewItemMallShopSlot::OnSubSlotClicked)    // 0x7E4A70
END_MSGMAP()


namespace
{
    const char* const s_szScrollUp     = "interface\\mall\\mall_scroll_up.ddj";
    const char* const s_szScrollDown   = "interface\\mall\\mall_scroll_down.ddj";
    const char* const s_szScrollBar    = "interface\\mall\\mall_scroll_bar.ddj";
    const char* const s_szNoPicture    = "";      // 0xE16204
    const char* const s_szMenuBar      = "interface\\mall\\mall_menu_bar.ddj";

    // The menu rows with their own pages (SMallItemMenuListRecord::strColumn4StrID).
    const wchar_t* const s_szBasketMenu   = L"UIIT_STT_SILKMALL_SHOPPING_BASKET_LIST";   // off_DC8C68
    const wchar_t* const s_szHotStoreMenu = L"UIIT_STT_SILKMALL_HOT_STORE";              // off_DC9000
    // The basket's buttons.
    const wchar_t* const s_szLumpBuy      = L"UIIT_STT_SILKMALL_ZZIM_LUMP_BUY";          // off_D9B400
    const wchar_t* const s_szEmptyBasket  = L"UIIT_CTL_SILKMALL_DELETE_BASKET_ALL";      // off_DCCD60
    // The special lists' names, in sale tag bit order (the sixth is never set).
    const wchar_t* const s_aszSpecialNames[] =
    {
        L"UIIT_STT_SILKMALL_UPDATE_ITEM",
        L"UIIT_STT_SILKMALL_BESTSELLER_ITEM",
        L"UIIT_STT_SILKMALL_SALE_ITEM",
        L"UILM_STT_DIVISION_RECOMMENDATION",
        L"UIIT_STT_SILKMALL_POPUP_ADVERTISING",
    };

    const RECT  kScrollViewRect   = { 5, 3, 541, 507 };
    const RECT  kTabBarRect       = { 0, 0, 124, 0 };
    const RECT  kColumnRect       = { 0, 0, 400, 0 };
    const RECT  kMainTabRect      = { 0, 0, 116, 32 };
    const RECT  kSubTabRect       = { 0, 0, 116, 23 };
    const RECT  kTileRect         = { 0, 0, 199, 81 };
    const RECT  kLumpBuyRect      = { 0, 0, 376, 272 };
    const int   CONTROL_LUMP_BUY_DIALOG = 306;

    const int   kScrollBarInsetX      = 15;
    const int   kScrollBarShorter     = 8;
    const int   kThumbWidth           = 14;
    const int   kThumbHeight          = 28;
    const int   kDownButtonOffsetY    = 10;
    const int   kItemColumn           = 1;      // the item column of the scroll view

    CIFNewItemMall* NewItemMall()
    {
        return static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
    }

    DWORD PackageIdOf(CSOPackageItem* pPackageItem)
    {
        return pPackageItem->GetPackage()->GetData()->nID;
    }

    CIFSlotView* CreateColumn(CGWnd* pParent, int nControlId)
    {
        return static_cast<CIFSlotView*>(CGWnd::CreateWnd(pParent, &g_CIFSlotViewRuntimeClass, &kColumnRect,
                                                          nControlId, 0));
    }

    CIFNewItemMallShopItemSlot* CreateTile(CIFSlotView* pColumn, int nControlId)
    {
        return static_cast<CIFNewItemMallShopItemSlot*>(CGWnd::CreateWnd(pColumn, &g_CIFNewItemMallShopItemSlotRuntimeClass,
                                                                         &kTileRect, nControlId, 0));
    }

    CIFNewItemMallShopSubSlot* CreateSubTab(CIFSlotView* pTabBar, int nControlId)
    {
        return static_cast<CIFNewItemMallShopSubSlot*>(CGWnd::CreateWnd(pTabBar, &g_CIFNewItemMallShopSubSlotRuntimeClass,
                                                                        &kSubTabRect, nControlId, 0));
    }
}

// 0x7E5B30
CIFNewItemMallShopSlot::CIFNewItemMallShopSlot()   // : CIFWnd() (0x654520), the containers
    : m_bMenuEnabled(1)
    , m_pShownSearchColumn(NULL)
    , m_pSelectedSubSlot(NULL)
    , m_nOpenedTabId(0)
    , m_dwShopId(0)
    , m_pTabBarHost(NULL)
    , m_nMainTabId(0)
    , m_nMainTabIndex(0)
    , m_nSubIdCounter(0)
    , m_nLastSubTabId(0)
    , m_nLastTileId(0)
    , m_nLastColumnId(0)
    , m_nHotIdCounter(0)
    , m_nHotTabIndex(0)
    , m_nHotColumnId(0)
    , m_nBasketTabId(0)
    , m_nLastBasketButtonId(0)
    , m_nBasketColumnId(0)
    , m_nBasketIdCounter(0)
    , m_nLumpBuyButtonId(0)
    , m_nEmptyBasketButtonId(0)
    , m_nSpecialTabIndex(0)
    , m_nSpecialIdCounter(0)
    , m_pSelectedMainTab(NULL)
{
    // The other fields (the scroll view, the columns, the menu) are set before they are read, as in the
    // original. The original also empties m_setListedPackages once more here.
    m_setListedPackages.clear();
    ResetSelection();
    for ( int i = 0; i < _countof(s_aszSpecialNames); ++i )
        m_astrSpecialNames[i] = s_aszSpecialNames[i];
}

// 0x7E5740 (scalar deleting 0x7E5E90)
CIFNewItemMallShopSlot::~CIFNewItemMallShopSlot()
{
    // The containers (in reverse order), then ~CIFWnd (0x653720) - implicit. The windows are children
    // of the panel and go with it.
    // Not in the original (fix): the records of m_mapShopItems (new'd by BuildSubcategoryItems) are
    // deleted; the original leaks them (its clean-up 0x7E5540 has no caller). A record the basket
    // still points to stays: the basket outlives the panel and takes the new record only when the next
    // panel builds one for the package.
    for ( ShopItemMap::iterator itTab = m_mapShopItems.begin(); itTab != m_mapShopItems.end(); ++itTab )
    {
        for ( SlotItemMap::iterator it = itTab->second.begin(); it != itTab->second.end(); ++it )
        {
            const INT_PTR nRecord = reinterpret_cast<INT_PTR>(it->second);
            bool bInBasket = false;
            if ( g_pCGInterface )   // NULL while the interface itself is destroyed
            {
                typedef LList<SGInterfaceValuePair>::Type PairList;
                PairList& basket = g_pCGInterface->m_listQueuedActions;
                for ( PairList::iterator itPair = basket.begin(); itPair != basket.end(); ++itPair )
                    bInBasket = bInBasket || itPair->nSecond == nRecord;
                PairList& pending = g_pCGInterface->m_listPendingActions;
                for ( PairList::iterator itPair = pending.begin(); itPair != pending.end(); )
                {
                    if ( itPair->nSecond == nRecord )
                        itPair = pending.erase(itPair);
                    else
                        ++itPair;
                }
            }
            if ( !bInBasket )
                delete it->second;
        }
    }
}

// 0x7E6050
CIFNewItemMallShopSlot* CIFNewItemMallShopSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallShopSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallShopSlot();
}

// 0x7E0410
void CIFNewItemMallShopSlot::DestroyObject(CIFNewItemMallShopSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallShopSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7E5B00)
void* CIFNewItemMallShopSlot::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallShopSlotRuntimeClass;
}

// slot 1 (0x7E5B20): the dword at record+0x0C (0xEEC6B4).
INT_PTR CIFNewItemMallShopSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallShopSlotRuntimeClass.pParent;
}

// slot 3 (0x7E04C0)
void* CIFNewItemMallShopSlot::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemMallShopSlotMessageMap;
}

// slot 4 (0x7E04D0)
int CIFNewItemMallShopSlot::ReturnMinusOneForArgument(void* pId)
{
    return (int)(INT_PTR)pId != CONTROL_DISPATCH_EXCEPT ? CONTROL_DISPATCH : -1;
}

// slot 10 (0x7E5EB0)
char CIFNewItemMallShopSlot::OnCreate(int /*nParam*/)
{
    m_pScrollView = static_cast<CIFVScrollColumnView*>(CGWnd::CreateWnd(this, &g_CIFVScrollColumnViewRuntimeClass,
                                                                        &kScrollViewRect, CONTROL_SCROLL_VIEW, 0));
    m_pScrollView->SetScrollBarTexture(s_szNoPicture);
    m_pScrollView->SetScrollBarTextures(s_szScrollUp, s_szScrollDown, s_szScrollBar);

    // The bar: a 14 x 28 thumb, 15 pixels in from the view's right edge, 8 pixels shorter; the down
    // arrow 10 pixels lower.
    CIFVerticalScroll* pScroll = m_pScrollView->m_pVScroll;
    pScroll->m_pThumbButton->SetExtentAlias(kThumbWidth, kThumbHeight);
    RECT rcView;
    m_pScrollView->GetRect(&rcView);    // {x, y, cx, cy}
    pScroll->FitVerticalTrack(rcView.right + rcView.left - kScrollBarInsetX, rcView.top,
                              (short)(rcView.bottom - kScrollBarShorter), 0, 0, 0, 0, 0);
    RECT rcDown;
    pScroll->m_pDownButton->GetRect(&rcDown);
    pScroll->m_pDownButton->MoveTo(rcDown.left, rcDown.top + kDownButtonOffsetY);

    // The category bar (first column) and the item column.
    m_pTabBarHost = static_cast<CIFSlotView*>(CGWnd::CreateWnd(m_pScrollView, &g_CIFSlotViewRuntimeClass,
                                                               &kTabBarRect, CONTROL_TAB_BAR, 0));
    m_pScrollView->AddColumnControl(m_pScrollView->AddColumn(TAB_BAR_WIDTH), m_pTabBarHost, FALSE);
    m_pScrollView->AddColumn(ITEM_COLUMN_WIDTH);

    g_pCGInterface->ClearPendingActions();
    BuildShopCategories();
    return 1;
}

// 0x7E4A50
void CIFNewItemMallShopSlot::OnMainSlotClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    SelectMainCategory(CGWnd::GetMessageSenderControlId());
}

// 0x7E4A70
void CIFNewItemMallShopSlot::OnSubSlotClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    SelectSubcategory(CGWnd::GetMessageSenderControlId());
}

// 0x7E04F0
void CIFNewItemMallShopSlot::ResetSelection()
{
    m_nSelectedMainCategory = 0;
    m_nSelectedSubCategory = 0;
}

// 0x7E0510
bool CIFNewItemMallShopSlot::IsMallItemAvailable(CSOPackageItem* pPackageItem)
{
    if ( !pPackageItem )
        return false;
    const SRefPackageItemData* pPackage = pPackageItem->GetPackage()->GetData();
    if ( !(pPackage->wSaleTag & SALE_TAG_LIMITED_PERIOD) )
        return true;

    struct tm tmBegin;
    struct tm tmEnd;
    memset(&tmBegin, 0, sizeof(tmBegin));
    memset(&tmEnd, 0, sizeof(tmEnd));
    CShopItemStockPeriod* pPeriod = g_GlobalDataManager.FindStockPeriod(pPackage->nID);
    if ( pPeriod )
    {
        tmBegin = pPeriod->GetData()->tmBegin;
        tmEnd = pPeriod->GetData()->tmEnd;
    }
    --tmBegin.tm_mon;
    --tmEnd.tm_mon;
    tmBegin.tm_year -= 1900;
    tmEnd.tm_year -= 1900;
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    g_Game.GetCurrentServerTime(&tmNow);
    const __time32_t tBegin = _mktime32(&tmBegin);
    const __time32_t tEnd = _mktime32(&tmEnd);
    const __time32_t tNow = _mktime32(&tmNow);
    return tNow > tBegin && tNow < tEnd;
}

// 0x7E13B0
void CIFNewItemMallShopSlot::CreateBasketButtons(CIFNewItemMallShopMainSlot* pBasketTab)
{
    m_nSubIdCounter = 0;
    for ( int i = 0; i < 2; ++i )
    {
        m_nLastBasketButtonId = ++m_nBasketIdCounter | m_nBasketTabId;
        CIFNewItemMallShopSubSlot* pButton = CreateSubTab(m_pTabBarHost, m_nLastBasketButtonId);
        pButton->SetVisible(0);
        if ( i == 0 )
        {
            m_nLumpBuyButtonId = m_nLastBasketButtonId;
            pButton->SetSpecialText(LWString(s_szLumpBuy));
        }
        else
        {
            m_nEmptyBasketButtonId = m_nLastBasketButtonId;
            pButton->SetSpecialText(LWString(s_szEmptyBasket));
        }
        pBasketTab->AddSubSlot(pButton);
    }
}

// 0x7E2720
void CIFNewItemMallShopSlot::ClearCategories()
{
    m_listShownSubSlots.clear();
    for ( LList<CIFWnd*>::Type::iterator it = m_listOwnedWnds.begin(); it != m_listOwnedWnds.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    m_listOwnedWnds.clear();
    m_mapMainTabs.clear();
}

// 0x7E2810
void CIFNewItemMallShopSlot::ClearVisibleItems()
{
    for ( LList<CIFNewItemMallShopSubSlot*>::Type::iterator it = m_listShownSubSlots.begin();
          it != m_listShownSubSlots.end(); ++it )
    {
        m_pTabBarHost->RemoveSlot(*it);
        (*it)->SetVisible(0);
    }
    m_listShownSubSlots.clear();
    if ( m_pSelectedSubSlot )
        m_pSelectedSubSlot->SetHighlighted(0);
    if ( m_pSelectedMainTab )
    {
        // 0x7E28B5..0x7E28C3: the receiver is the selected main tab at this +0x9D4.
        m_pSelectedMainTab->SetSelected(0);
    }
}

// 0x7E28E0
CMallItemData* CIFNewItemMallShopSlot::FindMallItem(DWORD dwShopId, BYTE byTab, BYTE bySlot)
{
    for ( ShopItemMap::iterator itTab = m_mapShopItems.begin(); itTab != m_mapShopItems.end(); ++itTab )
    {
        SlotItemMap& slots = itTab->second;
        for ( SlotItemMap::iterator it = slots.begin(); it != slots.end(); ++it )
        {
            CMallItemData* pItem = it->second;
            const SMallItemSlotKey* pKey = pItem->GetSlotKey();
            if ( pKey->dwShopId == dwShopId && pKey->byTab == byTab && pKey->bySlot == bySlot )
                return pItem;
        }
    }
    return NULL;
}

// 0x7E3090
BOOL CIFNewItemMallShopSlot::IsCategoryAvailable()
{
    LVector<CRefShopdata*>::Type* pShops =
        g_GlobalDataManager.FindItemMallShopGroup()->GetShops();
    for ( LVector<CRefShopdata*>::Type::iterator itShop = pShops->begin(); itShop != pShops->end(); ++itShop )
    {
        if ( (*itShop)->GetData()->nID != (int)m_dwShopId )
            continue;
        LVector<CRefShopTabGroupData*>::Type* pGroups = (*itShop)->GetTabGroups();
        for ( LVector<CRefShopTabGroupData*>::Type::iterator itGroup = pGroups->begin();
              itGroup != pGroups->end(); ++itGroup )
        {
            LVector<CRefShopTabData*>::Type& tabs = (*itGroup)->m_Data.vecTabs;      // 0x985A40 (inline)
            for ( LVector<CRefShopTabData*>::Type::iterator itTab = tabs.begin(); itTab != tabs.end(); ++itTab )
            {
                if ( !(*itTab)->m_Data.vecGoods.empty() )                           // 0x9849B0 (inline)
                    return TRUE;
            }
        }
    }
    return FALSE;
}

// 0x7E3220
void CIFNewItemMallShopSlot::CreateBasketColumn(CIFNewItemMallShopMainSlot* pBasketTab)
{
    m_nBasketColumnId = ++m_nBasketIdCounter | m_nBasketTabId;
    m_pBasketColumn = CreateColumn(m_pScrollView, m_nBasketColumnId);
    m_pScrollView->AddColumnControl(kItemColumn, m_pBasketColumn, FALSE);
    m_pBasketColumn->SetVisible(0);
    m_pBasketColumn->LayoutSlots();
    pBasketTab->m_nColumnPageId = m_nBasketColumnId;
}

// 0x7E32D0
void CIFNewItemMallShopSlot::SearchItems(LWString strKeyword)
{
    if ( strKeyword.empty() )
        return;
    ClearVisibleItems();
    ResetSelection();
    if ( m_pShownSearchColumn )
        m_pScrollView->RemoveColumnControl(kItemColumn, m_pShownSearchColumn, 0);
    m_pSearchColumn = CreateColumn(m_pScrollView, CONTROL_SEARCH_COLUMN);
    m_pScrollView->AddColumnControl(kItemColumn, m_pSearchColumn, FALSE);
    m_pSearchColumn->LayoutSlots();

    // The tiles of one shop tab share one control id (400 + the tab's index).
    CIFNewItemMallShopItemSlot* pPrevious = NULL;
    int nTileId = CONTROL_SEARCH_TILE_FIRST;
    for ( ShopItemMap::iterator itTab = m_mapShopItems.begin(); itTab != m_mapShopItems.end(); ++itTab, ++nTileId )
    {
        SlotItemMap& slots = itTab->second;
        for ( SlotItemMap::iterator it = slots.begin(); it != slots.end(); ++it )
        {
            CMallItemData* pItem = it->second;
            const SRefPackageItemData* pPackage = pItem->GetPackageItem()->GetPackage()->GetData();
            const LWString strNameKey = pPackage->strNameStrID;
            const DWORD dwPackageId = pPackage->nID;
            if ( !IsMallItemAvailable(pItem->GetPackageItem()) )
                continue;
            if ( g_TextStringManager.GetText(strNameKey)->find(strKeyword.c_str(), 0, strKeyword.size()) == LWString::npos )
                continue;
            CIFNewItemMallShopItemSlot* pTile = CreateTile(m_pSearchColumn, nTileId);
            pTile->SetItem(dwPackageId, pItem, 0);
            m_pSearchColumn->m_nColumns = TILES_PER_ROW;
            m_pSearchColumn->AddSlot(pTile, (INT_PTR)pPrevious);
            pPrevious = pTile;
        }
    }
    m_pShownSearchColumn = m_pSearchColumn;
    m_pScrollView->SelectColumnPage(kItemColumn, m_pSearchColumn->GetControlId());
    m_pSearchColumn->LayoutSlots();
    m_pScrollView->RefreshLayout();
}

// 0x7E36A0
BOOL CIFNewItemMallShopSlot::HasUnlistedItem(const MallItemVector* pItems)
{
    for ( MallItemVector::const_iterator it = pItems->begin(); it != pItems->end(); ++it )
    {
        CSOPackageItem* pPackageItem = (*it)->GetPackageItem();
        const DWORD dwPackageId = PackageIdOf(pPackageItem);
        if ( IsMallItemAvailable(pPackageItem)
             && m_setListedPackages.find(dwPackageId) == m_setListedPackages.end() )
            return TRUE;
    }
    return FALSE;
}

// 0x7E38F0
void CIFNewItemMallShopSlot::BuildSpecialCategories(CIFNewItemMallShopMainSlot* pHotTab)
{
    CIFNewItemMallShopItemSlot* pPrevious = NULL;   // not reset between the lists, as in the original
    int nList = 0;
    for ( SpecialListMap::iterator it = m_mapSpecialLists.begin(); it != m_mapSpecialLists.end(); ++it, ++nList )
    {
        MallItemVector* pItems = it->second;
        if ( pItems->empty() || !HasUnlistedItem(pItems) )
            continue;

        // The button gets the odd id, the page the next one.
        const int nHigh = m_nSpecialTabIndex << 16;
        const int nButtonId = (m_nSpecialIdCounter + 1) | nHigh;
        m_nSpecialIdCounter += 2;
        const int nColumnId = nHigh | m_nSpecialIdCounter;
        CIFSlotView* pColumn = CreateColumn(m_pScrollView, nColumnId);
        m_apSpecialColumns[nList] = pColumn;
        m_pScrollView->AddColumnControl(kItemColumn, pColumn, FALSE);
        pColumn->SetVisible(0);
        pColumn->LayoutSlots();

        CIFNewItemMallShopSubSlot* pButton = CreateSubTab(m_pTabBarHost, nButtonId);
        pButton->m_nColumnPageId = nColumnId;
        pButton->SetVisible(0);
        pButton->SetSpecialText(m_astrSpecialNames[nList]);
        pHotTab->AddSubSlot(pButton);

        for ( MallItemVector::iterator itItem = pItems->begin(); itItem != pItems->end(); ++itItem )
        {
            CMallItemData* pItem = *itItem;
            const DWORD dwShopId = pItem->GetSlotKey()->dwShopId;
            if ( !IsMallItemAvailable(pItem->GetPackageItem()) )
                continue;
            const int nTileId = ++m_nSpecialIdCounter | (m_nSpecialTabIndex << 16);
            CIFNewItemMallShopItemSlot* pTile = CreateTile(pColumn, nTileId);
            pTile->SetItem(dwShopId, pItem, 0);
            pColumn->m_nColumns = TILES_PER_ROW;
            pColumn->AddSlot(pTile, (INT_PTR)pPrevious);
            pPrevious = pTile;
        }
    }
}

// 0x7E3C00
void CIFNewItemMallShopSlot::BuildHotItems()
{
    m_nSelectedMainCategory = m_nHotTabIndex;
    m_nSelectedSubCategory = 0;
    m_setListedPackages.clear();

    CIFSlotView* pPreviousList = NULL;
    CIFSlotView** ppList = m_apHotColumns;
    LMap<WORD, SMallHotItem*>::Type& hotItems = g_GlobalDataManager.m_mapMallHotItem;   // 0x8CB8E0 (inline)
    for ( LMap<WORD, SMallHotItem*>::Type::iterator itHot = hotItems.begin(); itHot != hotItems.end();
          ++itHot, ++ppList )
    {
        // Six list slots: the rows after them are left out (the original writes past them).
        if ( ppList >= m_apHotColumns + HOT_COLUMN_COUNT )
            break;
        if ( m_mapSpecialLists.empty() )
            return;
        SMallHotItem* pHotItem = itHot->second;
        SpecialListMap::iterator itList = m_mapSpecialLists.find(pHotItem->dwValue);
        if ( itList == m_mapSpecialLists.end() )
            continue;
        MallItemVector* pItems = itList->second;
        if ( pItems->empty() || !HasUnlistedItem(pItems) )
            continue;

        // The list: its header (the hot item row's text on the menu bar), its tiles.
        const int nListId = ++m_nHotIdCounter | (m_nHotTabIndex << 16);
        CIFSlotView* pList = CreateColumn(m_pHotColumn, nListId);
        *ppList = pList;
        pList->CreateHeader(*g_TextStringManager.GetText(pHotItem->strCodeName), 0, LString(s_szMenuBar));
        CIFNewItemMallShopItemSlot* pPrevious = NULL;
        for ( MallItemVector::iterator it = pItems->begin(); it != pItems->end(); ++it )
        {
            CMallItemData* pItem = *it;
            const DWORD dwShopId = pItem->GetSlotKey()->dwShopId;
            CSOPackageItem* pPackageItem = pItem->GetPackageItem();
            const DWORD dwPackageId = PackageIdOf(pPackageItem);
            if ( !IsMallItemAvailable(pPackageItem)
                 || m_setListedPackages.find(dwPackageId) != m_setListedPackages.end() )
                continue;
            const int nTileId = ++m_nHotIdCounter | (m_nHotTabIndex << 16);
            CIFNewItemMallShopItemSlot* pTile = CreateTile(pList, nTileId);
            pTile->SetItem(dwShopId, pItem, 0);
            pList->m_nColumns = TILES_PER_ROW;
            pList->AddSlot(pTile, (INT_PTR)pPrevious);
            pPrevious = pTile;
            m_setListedPackages.insert(dwPackageId);
        }
        m_pHotColumn->InsertStackedWindow(pList, pPreviousList, TRUE);
        pPreviousList = pList;
    }
    m_pScrollView->SelectColumnPage(kItemColumn, m_nHotColumnId);
    m_pHotColumn->LayoutSlots();
    m_pScrollView->RefreshLayout();
}

// 0x7E4070
void CIFNewItemMallShopSlot::CreateCategoryItemColumn(int nHotTabIndex)
{
    ++m_nHotIdCounter;
    m_nHotTabIndex = nHotTabIndex;
    m_nHotColumnId = m_nHotIdCounter | (nHotTabIndex << 16);
    m_pHotColumn = CreateColumn(m_pScrollView, m_nHotColumnId);
    m_pScrollView->AddColumnControl(kItemColumn, m_pHotColumn, FALSE);
    m_pHotColumn->LayoutSlots();
    BuildHotItems();
}

// 0x7E4190
void CIFNewItemMallShopSlot::RebuildBasketItems()
{
    for ( LList<CIFWnd*>::Type::iterator it = m_listBasketTiles.begin(); it != m_listBasketTiles.end(); ++it )
    {
        m_pBasketColumn->RemoveSlot(*it);
        CGWnd::ScheduleWindowDelete(*it);
    }
    CIFNewItemSlotPopupWnd* pPopup = NewItemMall()->m_pSlotPopup;
    pPopup->SetSourceSlot(NULL);
    pPopup->SetVisible(0);
    m_listBasketTiles.clear();

    // The basket: {package id, record}. Every tile shares one control id.
    LVector<DWORD>::Type vecUnsellable;
    int nIndex = 0;
    CIFNewItemMallShopItemSlot* pPrevious = NULL;
    LList<SGInterfaceValuePair>::Type& basket = g_pCGInterface->m_listQueuedActions;     // 0x778EB0 (inline)
    for ( LList<SGInterfaceValuePair>::Type::iterator it = basket.begin(); it != basket.end(); ++it, ++nIndex )
    {
        CMallItemData* pItem = reinterpret_cast<CMallItemData*>(it->nSecond);
        CSOPackageItem* pPackageItem = pItem->GetPackageItem();
        if ( IsMallItemAvailable(pPackageItem) )
        {
            CIFNewItemMallShopItemSlot* pTile = CreateTile(m_pBasketColumn, m_nBasketTabId | m_nBasketIdCounter);
            pTile->SetItem(nIndex, pItem, 1);
            m_pBasketColumn->m_nColumns = TILES_PER_ROW;
            m_pBasketColumn->AddSlot(pTile, (INT_PTR)pPrevious);
            m_listBasketTiles.push_back(pTile);
            m_listOwnedWnds.push_back(pTile);
            pPrevious = pTile;
        }
        else
        {
            vecUnsellable.push_back(PackageIdOf(pPackageItem));
        }
    }
    for ( LVector<DWORD>::Type::iterator it = vecUnsellable.begin(); it != vecUnsellable.end(); ++it )
        g_pCGInterface->RemoveQueuedAction(*it);
    vecUnsellable.clear();
    m_pBasketColumn->LayoutSlots();
    m_pScrollView->RefreshLayout();
}

// 0x7E4590
void CIFNewItemMallShopSlot::RefreshBasket()
{
    RebuildBasketItems();
    m_pScrollView->SelectColumnPage(kItemColumn, m_pBasketTab->m_nColumnPageId);
}

// 0x7E4660
void CIFNewItemMallShopSlot::SelectMainCategory(int nTabId)
{
    m_nSelectedMainCategory = nTabId;
    NewItemMall()->m_bBuyFromBasket = 0;
    MainTabMap::iterator itTab = m_mapMainTabs.find(nTabId);
    if ( itTab == m_mapMainTabs.end() )
        return;
    if ( !itTab->second->IsExactKindOf(&g_CIFNewItemMallShopMainSlotRuntimeClass) )
        return;
    CIFNewItemMallShopMainSlot* pTab = itTab->second;
    if ( pTab->IsSelected() )
    {
        // An opened tab closes.
        ClearVisibleItems();
        pTab->SetSelected(0);
    }
    else
    {
        ClearVisibleItems();
        if ( m_pSelectedMainTab )
            m_pSelectedMainTab->SetSelected(0);
        pTab->SetSelected(1);
        m_nOpenedTabId = pTab->GetControlId();
        // Its buttons go under it in the category bar.
        CIFWnd* pAfter = pTab;
        for ( CIFNewItemMallShopMainSlot::SubSlotList::iterator it = pTab->m_listSubSlots.begin();
              it != pTab->m_listSubSlots.end(); ++it )
        {
            m_pTabBarHost->InsertStackedWindow(*it, pAfter, FALSE);
            m_listShownSubSlots.push_back(*it);
            pAfter = *it;
        }
        if ( m_nBasketTabId == nTabId )
        {
            RebuildBasketItems();
            m_pScrollView->SelectColumnPage(kItemColumn, pTab->m_nColumnPageId);
            NewItemMall()->m_bBuyFromBasket = 1;
        }
        m_pSelectedMainTab = pTab;
    }
    m_pTabBarHost->LayoutSlots();
    m_pScrollView->RefreshLayout();
}

// 0x7E4840
void CIFNewItemMallShopSlot::SelectSubcategory(int nSubTabId)
{
    m_nSelectedSubCategory = nSubTabId;
    MainTabMap::iterator itTab = m_mapMainTabs.find(m_nOpenedTabId);
    if ( itTab == m_mapMainTabs.end() )
        return;
    CIFNewItemMallShopMainSlot* pTab = itTab->second;
    CIFNewItemMallShopSubSlot* pButton = NULL;
    for ( CIFNewItemMallShopMainSlot::SubSlotList::iterator it = pTab->m_listSubSlots.begin();
          it != pTab->m_listSubSlots.end(); ++it )
    {
        if ( (*it)->GetControlId() == nSubTabId )
            pButton = *it;
        else
            (*it)->SetHighlighted(0);
    }
    if ( pButton )
    {
        if ( m_pSelectedSubSlot && m_pSelectedSubSlot != pButton )
            m_pSelectedSubSlot->SetHighlighted(0);
        pButton->SetHighlighted(1);
        if ( nSubTabId == m_nLumpBuyButtonId )
        {
            // The lump-buy dialog of a non-empty basket.
            if ( !g_pCGInterface->m_listQueuedActions.empty() )
            {
                CIFNewItemMall* pMall = NewItemMall();
                if ( !pMall->m_bModalActive && !pMall->m_dwPendingPurchase )
                {
                    CIFNewItemMallMessageBox* pDialog = static_cast<CIFNewItemMallMessageBox*>(
                        CGWnd::CreateWnd(pMall, &g_CIFNewItemMallMessageBoxRuntimeClass, &kLumpBuyRect,
                                         CONTROL_LUMP_BUY_DIALOG, 0));
                    g_pCGInterface->CenterWndOnScreen(pDialog, 0);
                    pDialog->RequestTailReorder();
                    pDialog->ShowBasketPurchaseSummary();
                    NewItemMall()->m_bModalActive = 1;
                }
            }
        }
        else if ( nSubTabId == m_nEmptyBasketButtonId )
        {
            CIFNewItemMall* pMall = NewItemMall();
            if ( !pMall->m_bModalActive && !pMall->m_dwPendingPurchase )
            {
                g_pCGInterface->ClearQueuedActions();
                RefreshBasket();
            }
        }
        else
        {
            m_pScrollView->SelectColumnPage(kItemColumn, pButton->m_nColumnPageId);
            m_pTabBarHost->LayoutSlots();
        }
        m_pSelectedSubSlot = pButton;
    }
    m_pScrollView->RefreshLayout();
}

// 0x7E4A90
void CIFNewItemMallShopSlot::BuildSubcategoryItems(CIFNewItemMallShopMainSlot* pMainTab)
{
    CRefShopdata* pShop = g_GlobalDataManager.FindShopByName(m_strShopName);
    if ( !pShop )
        return;
    CRefShopGroupData* pShopGroup = g_GlobalDataManager.FindItemMallShopGroup();
    CRefShopTabGroupData* pTabGroup = pShop->GetTabGroups()->at(0);
    m_nLastSubTabId = 0;
    m_nSubIdCounter = 0;
    CIFNewItemMallShopItemSlot* pPrevious = NULL;   // not reset between the tabs, as in the original

    LVector<CRefShopTabData*>::Type& tabs = pTabGroup->m_Data.vecTabs;   // 0x985A40 (inline)
    CIFSlotView** ppColumn = &m_apTabColumns[1];
    int nTabIndex = 0;
    for ( LVector<CRefShopTabData*>::Type::iterator itTab = tabs.begin(); itTab != tabs.end();
          ++itTab, ++nTabIndex, ++ppColumn )
    {
        m_nLastSubTabId = ++m_nSubIdCounter | (m_nMainTabIndex << 16);
        CRefShopTabData* pTab = *itTab;
        m_vecTabIndices.push_back(nTabIndex);
        SlotItemMap slots;

        // The tab's page (hidden).
        m_nLastColumnId = ++m_nSubIdCounter | (m_nMainTabIndex << 16);
        *ppColumn = CreateColumn(m_pScrollView, m_nLastColumnId);
        m_pScrollView->AddColumnControl(kItemColumn, *ppColumn, FALSE);
        (*ppColumn)->SetVisible(0);
        (*ppColumn)->LayoutSlots();

        // One record and tile per sellable goods slot.
        int nShown = 0;
        int nSlot = 0;
        LVector<CSOPackageItem*>::Type& goods = pTab->m_Data.vecGoods;   // 0x9849B0 (inline)
        for ( LVector<CSOPackageItem*>::Type::iterator itGoods = goods.begin(); itGoods != goods.end();
              ++itGoods, ++nSlot )
        {
            CSOPackageItem* pGoods = *itGoods;
            if ( !pGoods || !IsMallItemAvailable(pGoods) )
                continue;
            ++nShown;
            CRefPackageItemData* pPackage = pGoods->GetPackage();
            CMallItemData* pItem = new CMallItemData();
            pItem->SetMallValues(m_dwShopId, pShopGroup->GetData()->wGroupID, (BYTE)nTabIndex, (BYTE)nSlot, pGoods,
                                 pTab->GetData()->nID);
            slots.insert(SlotItemMap::value_type(nSlot, pItem));
            g_pCGInterface->UpdateQueuedAction(pPackage->GetData()->nID, reinterpret_cast<INT_PTR>(pItem));

            // The special lists of its sale tags.
            const WORD wSaleTag = pPackage->GetData()->wSaleTag;
            if ( wSaleTag )
            {
                if ( wSaleTag & SALE_TAG_UPDATE )
                    m_avecSpecial[0].push_back(pItem);
                if ( wSaleTag & SALE_TAG_BEST_SELLER )
                    m_avecSpecial[1].push_back(pItem);
                if ( wSaleTag & SALE_TAG_SALE )
                    m_avecSpecial[2].push_back(pItem);
                if ( wSaleTag & SALE_TAG_RECOMMENDATION )
                    m_avecSpecial[3].push_back(pItem);
                // The limited-period goods share the list of the limited-quantity ones ("limited sale" in
                // the game data). Not in the original (fix): goods with both tags are listed once.
                if ( wSaleTag & (SALE_TAG_ADVERTISING | SALE_TAG_LIMITED_PERIOD) )
                    m_avecSpecial[4].push_back(pItem);
                g_pCGInterface->AddPendingAction(PackageIdOf(pItem->GetPackageItem()), reinterpret_cast<INT_PTR>(pItem));
            }
            // The original reads the package's first scrap entry (checked) and drops it; the first
            // item of the goods is marked valid.
            pGoods->GetPackage()->GetItems()->at(0);
            pGoods->GetItems()->at(0)->m_bValid = 1;

            m_nLastTileId = ++m_nSubIdCounter | (m_nMainTabIndex << 16);
            CIFNewItemMallShopItemSlot* pTile = CreateTile(*ppColumn, m_nLastTileId);
            pTile->SetItem(nSlot, pItem, 0);
            (*ppColumn)->m_nColumns = TILES_PER_ROW;
            (*ppColumn)->AddSlot(pTile, (INT_PTR)pPrevious);
            pPrevious = pTile;
        }

        // The tab's button (with a sellable goods slot only).
        if ( nShown )
        {
            CIFNewItemMallShopSubSlot* pButton = CreateSubTab(m_pTabBarHost, m_nLastSubTabId);
            pButton->m_nColumnPageId = m_nLastColumnId;
            pButton->SetVisible(0);
            pButton->SetShopTab(pTab->GetData()->nID, 0);
            pMainTab->AddSubSlot(pButton);
        }
        m_mapShopItems.insert(ShopItemMap::value_type(pTab->GetData()->nID, slots));
    }
    m_pScrollView->RefreshLayout();
}

// 0x7E5160
void CIFNewItemMallShopSlot::BuildShopCategories()
{
    ClearCategories();
    m_nMainTabId = 0;
    m_nMainTabIndex = 0;
    m_nSubIdCounter = 0;
    CIFNewItemMallShopMainSlot* pHotTab = NULL;
    LMap<WORD, CMallItemMenuListData*>::Type& menus = g_GlobalDataManager.m_mapMallItemMenu;   // 0x8CB8C0 (inline)
    for ( LMap<WORD, CMallItemMenuListData*>::Type::iterator it = menus.begin(); it != menus.end(); ++it )
    {
        // The menu's shop (column 3): usable when it has a tab with goods.
        m_pMenu = &it->second->m_Data;                                   // GetData 0x97FAD0 (inline)
        m_strShopName = m_pMenu->strColumn3StrID;
        CRefShopdata* pShop = g_GlobalDataManager.FindShopByName(m_strShopName);
        m_dwShopId = 0;
        m_bMenuEnabled = 1;
        if ( !m_strShopName.empty() )
        {
            if ( pShop )
            {
                m_dwShopId = pShop->GetData()->nID;
                m_bMenuEnabled = (BYTE)IsCategoryAvailable();
            }
            else
            {
                m_bMenuEnabled = 0;
            }
        }
        m_nMainTabId = ++m_nMainTabIndex << 16;
        if ( !m_bMenuEnabled )
            continue;

        // Its tab: name, tab picture (column 5) and icon (column 6).
        CIFNewItemMallShopMainSlot* pTab = static_cast<CIFNewItemMallShopMainSlot*>(
            CGWnd::CreateWnd(m_pTabBarHost, &g_CIFNewItemMallShopMainSlotRuntimeClass, &kMainTabRect, m_nMainTabId, 0));
        m_pTabBarHost->InsertStackedWindow(pTab, NULL, TRUE);
        pTab->SetMenu((BYTE)m_pMenu->dwID, m_bMenuEnabled, m_pMenu->strColumn5Path, m_pMenu->strColumn6Path);
        m_listOwnedWnds.push_back(pTab);
        m_mapMainTabs.insert(MainTabMap::value_type(m_nMainTabId, pTab));

        const LWString& strKind = m_pMenu->strColumn4StrID;
        if ( strKind.compare(0, strKind.size(), s_szBasketMenu) == 0 )
        {
            m_nBasketTabId = m_nMainTabId;
            m_pBasketTab = pTab;
            CreateBasketButtons(pTab);
            CreateBasketColumn(pTab);
        }
        else if ( strKind.compare(0, strKind.size(), s_szHotStoreMenu) == 0 )
        {
            m_nSpecialTabIndex = m_nMainTabIndex;
            pHotTab = pTab;
        }
        else
        {
            BuildSubcategoryItems(pTab);
        }
    }

    // The special lists by sale tag bit (the limited-period goods are in the advertising list).
    m_mapSpecialLists.insert(SpecialListMap::value_type(SALE_TAG_UPDATE, &m_avecSpecial[0]));
    m_mapSpecialLists.insert(SpecialListMap::value_type(SALE_TAG_BEST_SELLER, &m_avecSpecial[1]));
    m_mapSpecialLists.insert(SpecialListMap::value_type(SALE_TAG_ADVERTISING, &m_avecSpecial[4]));
    m_mapSpecialLists.insert(SpecialListMap::value_type(SALE_TAG_SALE, &m_avecSpecial[2]));
    m_mapSpecialLists.insert(SpecialListMap::value_type(SALE_TAG_RECOMMENDATION, &m_avecSpecial[3]));
    BuildSpecialCategories(pHotTab);
    m_pTabBarHost->LayoutSlots();
    m_pScrollView->RefreshLayout();
}

// 0x7E3660
void CIFNewItemMallShopSlot::ResetView()
{
    ClearVisibleItems();
    ResetSelection();
    m_pScrollView->SelectColumnPage(1, m_nHotColumnId);
    m_pScrollView->RefreshLayout();
}
