#include "CIFItemMallShop.h"
#include "CIFPageManager.h"
#include "CIFSelectableArea.h"
#include "CGInterface.h"                        // g_pCGInterface (the queued / pending actions)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the shops, the stock keys)
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender (the stock request)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CMallItemData.h"
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "Data/CRefPackageItemData.h"
#include "Data/CRefShopGroupData.h"
#include "Data/CRefShopdata.h"
#include "Data/CRefShopTabGroupData.h"
#include "Data/CRefShopTabData.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdarg.h>                             // va_list
#include <stdlib.h>                             // free
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC468 (registered at 0xD72540): "CIFItemMallShop", sizeof 0x428, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallShopRuntimeClass("CIFItemMallShop",
                                                CIFItemMallShop::CreateObject,
                                                CIFItemMallShop::DestroyObject,
                                                &g_CIFWndRuntimeClass,
                                                sizeof(CIFItemMallShop), 0);

// 0xDCA968: the CIFItemMallShop message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFItemMallShop, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CIFItemMallShop::SelectTabByFocus)              // 0x7CBE00
    MSGMAP_ENTRY(0x2, 0x8070, 74, 74, MSGSIG_V_MESSAGE_HWND, CIFItemMallShop::OnPageChanged)   // 0x7CBD80
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout       = "resinfo\\ifitemmallshop.txt";
    const char* const s_szTabDisabled  = "interface\\ifcommon\\com_tab_disable.ddj";
    const char* const s_szTabOff       = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn        = "interface\\ifcommon\\com_tab_on.ddj";

    const int  kTabFirstX      = 18;
    const int  kTabStepX       = 62;
    const int  kTabY           = 6;
    const int  kTabWidth       = 60;
    const int  kTabHeight      = 24;
    const RECT kTabMargins     = { 4, 7, 6, 0 };
    const int  kPageButtons    = 4;     // CIFPageManager::ConfigurePageButtons
    const int  kPageButtonStep = 20;
}

// 0x7CE1E0
CIFItemMallShop::CIFItemMallShop()   // : CIFWnd() (0x654520), the string, the containers
    : m_ppTabs(NULL)
    , m_byTabCount(0)
    , m_bySelectedTab(0)
    , m_byFirstTabWithItems(NO_TAB)
    , m_p390(NULL)
    , m_dwShopGroupId(0)
    , m_pDescription(NULL)
    , m_pPageManager(NULL)
    , m_dw41C(0)
    , m_pSilkInquiryContent(NULL)
{
    // m_byShopType, m_pWishListButton and m_pSilkInquiryButton are set before they are read, as in
    // the original.
}

// 0x7CDFE0 (scalar deleting 0x7CE360)
CIFItemMallShop::~CIFItemMallShop()
{
    // The goods records are not deleted here (ClearShopItems); the containers and the string go
    // implicitly, then ~CIFWnd (0x653720).
    if ( m_p390 )
    {
        free(m_p390);
        m_p390 = NULL;
    }
}

// 0x7CE380
CIFItemMallShop* CIFItemMallShop::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallShop));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallShop();
}

// 0x7CBD00
void CIFItemMallShop::DestroyObject(CIFItemMallShop* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallShop();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7CE1B0)
void* CIFItemMallShop::GetClassMetadataAddress()
{
    return &g_CIFItemMallShopRuntimeClass;
}

// slot 1 (0x7CE1D0): the dword at record+0x0C (0xEEC474).
INT_PTR CIFItemMallShop::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallShopRuntimeClass.pParent;
}

// slot 3 (0x7CBD20)
void* CIFItemMallShop::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallShopMessageMap;
}

// slot 4 (0x7CBD30)
int CIFItemMallShop::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < m_byTabCount; ++i )
    {
        if ( nId == CONTROL_TAB_FIRST + i )
            return CONTROL_TAB_FIRST;
    }
    return -1;
}

// slot 10 (0x7CC790)
char CIFItemMallShop::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_dwShopGroupId = 0;
    m_byFirstTabWithItems = NO_TAB;
    return 1;
}

// slot 12 (0x7CBD70)
void CIFItemMallShop::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
}

// slot 49 (0x7CD040)
BYTE CIFItemMallShop::HasShopItems()
{
    LVector<CRefShopdata*>::Type* pShops = g_GlobalDataManager.FindItemMallShopGroup()->GetShops();
    for ( LVector<CRefShopdata*>::Type::iterator itShop = pShops->begin(); itShop != pShops->end(); ++itShop )
    {
        if ( (*itShop)->GetData()->nID != (int)m_dwShopGroupId )
            continue;
        LVector<CRefShopTabGroupData*>::Type* pGroups = (*itShop)->GetTabGroups();
        for ( LVector<CRefShopTabGroupData*>::Type::iterator itGroup = pGroups->begin();
              itGroup != pGroups->end(); ++itGroup )
        {
            LVector<CRefShopTabData*>::Type& tabs = (*itGroup)->m_Data.vecTabs;      // 0x985A40 (inline)
            for ( LVector<CRefShopTabData*>::Type::iterator itTab = tabs.begin(); itTab != tabs.end(); ++itTab )
            {
                if ( !(*itTab)->m_Data.vecGoods.empty() )                           // 0x9849B0 (inline)
                    return 1;
            }
        }
    }
    return 0;
}

// slot 50 (0x7CCE20)
void CIFItemMallShop::SelectTab(BYTE byTab)
{
    for ( int i = 0; i < m_byTabCount; ++i )
    {
        if ( i != byTab )
        {
            m_ppTabs[i]->SetSelected(0);
            continue;
        }
        m_ppTabs[i]->SetSelected(1);
        m_bySelectedTab = byTab;
        UpdatePageCount(byTab);
        if ( !m_vecPages.empty() )
            m_vecPages.at(m_bySelectedTab).nCurrentPage = 0;
        RefreshPage();
    }
}

// slot 51 (0x7CCEE0)
void CIFItemMallShop::ResetPages()
{
    for ( int i = 0; i < m_byTabCount; ++i )
        m_vecPages.at(i).nCurrentPage = 0;
    SelectTab(m_byFirstTabWithItems);
}

// slot 52 (0x7CCF40)
void CIFItemMallShop::UpdatePageCount(BYTE byTab)
{
    if ( m_pPageManager )
        m_pPageManager->SetPages(0, m_vecPages.at(byTab).nPageCount);
}

// slot 53 (0x7CCF80)
void CIFItemMallShop::SetCurrentPage(int nPage, int /*nUnused*/)
{
    m_vecPages.at(m_bySelectedTab).nCurrentPage = nPage;
    RefreshPage();
}

// slot 54 (0x7CB0C0)
void CIFItemMallShop::RefreshPage()
{
}

// 0x7CBD80
void CIFItemMallShop::OnPageChanged(const BYTE* pMsg, int /*nParam*/)
{
    // The page manager's notification: its +0x0C and +0x14 dwords.
    struct SPageNotify
    {
        DWORD dwReserved[3];
        int   nPage;            // +0x0C
        DWORD dwReserved10;
        int   nParam;           // +0x14
    };
    const SPageNotify* pNotify = reinterpret_cast<const SPageNotify*>(pMsg);
    if ( m_pPageManager )
        SetCurrentPage(pNotify->nPage, pNotify->nParam);
}

// 0x7CBDB0
void CIFItemMallShop::ReleaseTabArray()
{
    if ( m_ppTabs )
    {
        free(m_ppTabs);     // operator new maps to malloc in this CRT
        m_ppTabs = NULL;
    }
}

// 0x7CBE00
void CIFItemMallShop::SelectTabByFocus()
{
    const DWORD dwSender = (DWORD)CGWnd::GetMessageSenderId();
    if ( !m_ppTabs )
        return;
    for ( int i = 0; i < m_byTabCount; ++i )
    {
        if ( m_ppTabs[i]->GetWindowId() != dwSender )
            continue;
        if ( m_bySelectedTab != i )
            SelectTab((BYTE)i);
        return;
    }
}

// 0x7CC7F0
void CIFItemMallShop::CreateTabs(BYTE byCount)
{
    ReleaseTabArray();
    m_byTabCount = byCount;
    m_ppTabs = static_cast<CIFSelectableArea**>(::operator new(sizeof(CIFSelectableArea*) * byCount));
    for ( int i = 0; i < byCount; ++i )
    {
        RECT rcTab = { kTabFirstX + kTabStepX * i, kTabY, kTabWidth, kTabHeight };
        RECT rcMargins = kTabMargins;
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_FIRST + i, 0));
        m_ppTabs[i] = pTab;
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(s_szTabDisabled));
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(0);
        pTab->SetShadow(1);
        pTab->SetSelected(0);
    }
}

// 0x7CCA00
void __cdecl CIFItemMallShop::CreateLabeledTabs(BYTE byCount, ...)
{
    va_list args;
    va_start(args, byCount);
    ReleaseTabArray();
    m_byTabCount = byCount;
    m_ppTabs = static_cast<CIFSelectableArea**>(::operator new(sizeof(CIFSelectableArea*) * byCount));
    for ( int i = 0; i < byCount; ++i )
    {
        RECT rcTab = { kTabFirstX + kTabStepX * i, kTabY, kTabWidth, kTabHeight };
        RECT rcMargins = kTabMargins;
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_FIRST + i, 0));
        m_ppTabs[i] = pTab;
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(s_szTabDisabled));
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(0);
        pTab->SetShadow(1);
        const wchar_t* pszLabel = va_arg(args, const wchar_t*);
        if ( pszLabel )
            pTab->SetText(pszLabel);
        pTab->SetSelected(0);
    }
    va_end(args);
}

// 0x7CCC30
void CIFItemMallShop::CreateWishListButton()
{
    m_resource.CreateControlsFromLayout(LString("ShopZzimBtn"), this);
    m_pWishListButton = m_resource.FindValueByKey(CONTROL_WISH_LIST_BUTTON, true);
}

// 0x7CCC80
void CIFItemMallShop::CreateDescription()
{
    m_resource.CreateControlsFromLayout(LString("ShopDescription"), this);
    m_pDescription = m_resource.FindValueByKey(CONTROL_DESCRIPTION, true);
}

// 0x7CCCD0
void CIFItemMallShop::CreatePageManager()
{
    m_resource.CreateControlsFromLayout(LString("PageManager"), this);
    m_pPageManager = static_cast<CIFPageManager*>(m_resource.FindValueByKey(CONTROL_PAGE_MANAGER, true));
}

// 0x7CCD20
void CIFItemMallShop::CreateSilkInquiryButton()
{
    m_resource.CreateControlsFromLayout(LString("SilkInquiryBtn"), this);
    m_pSilkInquiryButton = m_resource.FindValueByKey(CONTROL_SILK_INQUIRY_BUTTON, true);
}

// 0x7CCD70
void CIFItemMallShop::CreateSilkInquiryContent()
{
    m_resource.CreateControlsFromLayout(LString("SilkInquiryContent"), this);
    m_pSilkInquiryContent = m_resource.FindValueByKey(CONTROL_SILK_INQUIRY_CONTENT, true);
}

// 0x7CD1D0
CMallItemData* CIFItemMallShop::FindShopItem(BYTE byTab, BYTE bySlot)
{
    ShopItemMap::iterator itTab = m_mapShopItems.find(byTab);
    if ( itTab == m_mapShopItems.end() )
        return NULL;
    SlotItemMap::iterator itSlot = itTab->second.find(bySlot);
    if ( itSlot == itTab->second.end() )
        return NULL;
    return itSlot->second;
}

// 0x7CD680
void CIFItemMallShop::ClearShopItems()
{
    for ( ShopItemMap::iterator itTab = m_mapShopItems.begin(); itTab != m_mapShopItems.end(); ++itTab )
    {
        SlotItemMap& slots = itTab->second;
        for ( SlotItemMap::iterator itSlot = slots.begin(); itSlot != slots.end(); ++itSlot )
            delete itSlot->second;                          // the scalar deleting destructor (slot 0)
        slots.clear();
    }
    m_mapShopItems.clear();
    m_vecTabIndices.clear();
    m_vecPages.clear();
    ReleaseTabArray();
}

// 0x7CD8B0
void CIFItemMallShop::LoadShopItems()
{
    ClearShopItems();
    CRefShopdata* pShop = g_GlobalDataManager.FindShopByName(m_strShopName);
    if ( !pShop )
        return;
    m_dwShopGroupId = pShop->GetData()->nID;

    // The stock of the mall group is asked for when the group has stock records.
    CRefShopGroupData* pShopGroup = g_GlobalDataManager.FindItemMallShopGroup();
    if ( g_GlobalDataManager.m_setStockQuantityKey.find(pShopGroup->GetData()->wGroupID)
         != g_GlobalDataManager.m_setStockQuantityKey.end() )
        g_InterfaceNetSender.SendItemMallStockRequest(pShopGroup->GetData()->wGroupID);

    // The original also builds (and drops) an unused local list here.
    CRefShopTabGroupData* pTabGroup = pShop->GetTabGroups()->at(0);
    LVector<CRefShopTabData*>::Type& tabs = pTabGroup->m_Data.vecTabs;   // 0x985A40 (inline)
    CreateTabs((BYTE)tabs.size());

    int nTab = 0;
    for ( LVector<CRefShopTabData*>::Type::iterator itTab = tabs.begin(); itTab != tabs.end(); ++itTab, ++nTab )
    {
        CRefShopTabData* pTab = *itTab;
        m_vecTabIndices.push_back((DWORD)nTab);
        m_ppTabs[nTab]->SetText(g_TextStringManager.GetText(pTab->m_Data.strNameStrID)->c_str());

        // One record per goods slot that sells a package.
        SlotItemMap slots;
        int nSlot = 0;
        LVector<CSOPackageItem*>::Type& goods = pTab->m_Data.vecGoods;   // 0x9849B0 (inline)
        for ( LVector<CSOPackageItem*>::Type::iterator itGoods = goods.begin(); itGoods != goods.end(); ++itGoods )
        {
            CSOPackageItem* pGoods = *itGoods;
            if ( !pGoods )
                continue;
            CRefPackageItemData* pPackage = pGoods->GetPackage();
            CMallItemData* pItem = new CMallItemData();
            pItem->SetMallValues(m_dwShopGroupId, pShopGroup->GetData()->wGroupID, (BYTE)nTab, (BYTE)nSlot, pGoods, 0);
            slots.insert(SlotItemMap::value_type(nSlot, pItem));
            ++nSlot;
            g_pCGInterface->UpdateQueuedAction(pItem->GetPackageItem()->GetPackage()->GetData()->nID, (INT_PTR)pItem);
            if ( pPackage->GetData()->wSaleTag )
                g_pCGInterface->AddPendingAction(pItem->GetPackageItem()->GetPackage()->GetData()->nID, (INT_PTR)pItem);
            // The original reads the package's first scrap entry (checked) and drops it; the first item of
            // the goods is marked valid.
            pGoods->GetPackage()->GetItems()->at(0);
            pGoods->GetItems()->at(0)->m_bValid = 1;
        }

        m_ppTabs[nTab]->SetVisible(nSlot ? 1 : 0);
        m_mapShopItems.insert(ShopItemMap::value_type(nTab, slots));
        if ( m_byFirstTabWithItems == NO_TAB )
            m_byFirstTabWithItems = (BYTE)nTab;
        SPageState page;
        page.nCurrentPage = 0;
        page.nPageCount = nSlot / GOODS_PER_PAGE + ((nSlot % GOODS_PER_PAGE) ? 1 : 0);
        m_vecPages.push_back(page);
    }

    if ( m_pPageManager )
    {
        m_pPageManager->ConfigurePageButtons(m_vecPages.at(m_byFirstTabWithItems).nPageCount,
                                             kPageButtons, kPageButtonStep);
        m_pPageManager->AlignButtons(CIFPageManager::ALIGN_CENTER);
    }
}
