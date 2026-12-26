#include "CIFItemMallHotStore.h"
#include "CIFItemMallShopSlot.h"
#include "CIFPageManager.h"
#include "CGInterface.h"                        // g_pCGInterface: the pending goods
#include "CMallItemData.h"
#include "CSOPackageItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGInterfaceValuePair.h"
#include "Data/CRefPackageItemData.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC3E8 (registration call 0xD72480): "CIFItemMallHotStore", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallHotStoreRuntimeClass("CIFItemMallHotStore", CIFItemMallHotStore::CreateObject,
                                                    CIFItemMallHotStore::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                    sizeof(CIFItemMallHotStore), 0);

namespace
{
    const BYTE  SHOP_TYPE_HOT_STORE   = 5;
    const BYTE  ACTION_STATES_HOT     = 5;     // CIFItemMallShopSlot::SetDefaultActionStates
    const BYTE  PAGE_BUTTONS          = 5;
    const int   PAGE_BUTTON_WIDTH     = 20;

    const wchar_t* const s_apszTabText[CIFItemMallHotStore::TAB_COUNT] =
    {
        L"UIIT_STT_SILKMALL_NEW_ITEM",
        L"UIIT_STT_SILKMALL_FAVORITE",
        L"UIIT_STT_SILKMALL_EVENT",
    };

    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }

    // A pending goods entry carries its CMallItemData in the pair's second value.
    CMallItemData* PendingItem(const SGInterfaceValuePair& entry)
    {
        return reinterpret_cast<CMallItemData*>(entry.nSecond);
    }

    // The description of tab byTab (tabs past the third keep theirs).
    void ShowTabDescription(CIFWnd* pDescription, BYTE byTab)
    {
        if ( byTab < CIFItemMallHotStore::TAB_COUNT )
            pDescription->SetText(Text(s_apszTabText[byTab]).c_str());
    }
}

// 0x7C80B0
CIFItemMallHotStore::CIFItemMallHotStore()   // : CIFItemMallShop() (0x7CE1E0)
{
}

// 0x7CAB30 (scalar deleting 0x7CAFB0, CTextBoard thunk 0x7C8450)
CIFItemMallHotStore::~CIFItemMallHotStore()
{
    m_mapShopItems.clear();     // the goods belong to the pending list
    m_vecPages.clear();
    ReleaseTabArray();
    // ~CIFItemMallShop (0x7CDFE0) - implicit.
}

// 0x7C8470
CIFItemMallHotStore* CIFItemMallHotStore::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallHotStore));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallHotStore();
}

// 0x7C8090
void CIFItemMallHotStore::DestroyObject(CIFItemMallHotStore* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallHotStore();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C80D0)
void* CIFItemMallHotStore::GetClassMetadataAddress()
{
    return &g_CIFItemMallHotStoreRuntimeClass;
}

// slot 1 (0x7C8460): the dword at record+0x0C (0xEEC3F4).
INT_PTR CIFItemMallHotStore::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallHotStoreRuntimeClass.pParent;
}

// slot 10 (0x7CA210)
char CIFItemMallHotStore::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    SetShopType(SHOP_TYPE_HOT_STORE);
    m_resource.CreateControlsFromLayout(LString("ShopSlot"), this);
    CreateDescription();
    CreatePageManager();
    m_pDescription->SetLayoutValue1(1);
    m_pDescription->SetLayoutValue2(1);

    CIFItemMallShopSlot** ppSlots = static_cast<CIFItemMallShopSlot**>(::operator new(sizeof(CIFItemMallShopSlot*) * SLOT_COUNT));
    m_p390 = ppSlots;
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        ppSlots[i] = static_cast<CIFItemMallShopSlot*>(m_resource.FindValueByKey(CONTROL_SLOT_FIRST + i, true));
        ppSlots[i]->SetActionLabels(Text(L"UIIT_STT_SILKMALL_PUT_ON"), Text(L"UIIT_STT_SILKMALL_BUY"),
                                    Text(L"UIIT_STT_SILKMALL_PRESENT"), Text(L"UIIT_STT_SILKMALL_ZZIM"),   // 0xD9B5D8
                                    Text(L"UIIT_STT_SILKMALL_BOOK_MARK"));
        ppSlots[i]->SetDefaultActionStates(ACTION_STATES_HOT);
    }

    CreateLabeledTabs(TAB_COUNT, Text(s_apszTabText[TAB_NEW_ITEM]).c_str(), Text(s_apszTabText[TAB_FAVORITE]).c_str(),
                      Text(s_apszTabText[TAB_EVENT]).c_str());
    SPageState page = { 0, 0 };
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_vecPages.push_back(page);
    m_byFirstTabWithItems = 0;
    if ( m_pPageManager )
    {
        m_pPageManager->ConfigurePageButtons(m_vecPages.at(0).nPageCount, PAGE_BUTTONS, PAGE_BUTTON_WIDTH);
        m_pPageManager->AlignButtons(CIFPageManager::ALIGN_CENTER);
    }
    return 1;
}

// slot 51 (0x7C9580)
void CIFItemMallHotStore::ResetPages()
{
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_vecPages.at(i).nCurrentPage = 0;
    SelectTab(m_byFirstTabWithItems);
}

// slot 54 (0x7C9E40)
void CIFItemMallHotStore::RefreshPage()
{
    const int nFirstSlot = GOODS_PER_PAGE * m_vecPages.at(m_bySelectedTab).nCurrentPage;
    ShopItemMap::iterator itTab = m_mapShopItems.find(m_bySelectedTab);
    if ( itTab == m_mapShopItems.end() )
    {
        for ( int i = 0; i < SLOT_COUNT; ++i )
            GetSlot(i)->SetVisible(0);
        return;
    }
    SlotItemMap& slots = itTab->second;
    SlotItemMap::iterator itSlot = slots.find(nFirstSlot);
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( itSlot == slots.end() )
        {
            GetSlot(i)->SetVisible(0);
            continue;
        }
        GetSlot(i)->SetVisible(1);
        GetSlot(i)->SetItem(m_byShopType, itSlot->second);
        ++itSlot;
    }
}

// 0x7CAC00
void CIFItemMallHotStore::RebuildCategoryItems(BYTE byTab)
{
    if ( m_mapShopItems.size() )
        m_mapShopItems.clear();     // the goods belong to the pending list

    SlotItemMap slots;
    int nCount = 0;
    LList<SGInterfaceValuePair>::Type* pPending = g_pCGInterface->GetPendingActionList();
    for ( LList<SGInterfaceValuePair>::Type::iterator it = pPending->begin(); it != pPending->end(); ++it )
    {
        if ( byTab >= TAB_COUNT )
            continue;
        CMallItemData* pItem = PendingItem(*it);
        const WORD wSaleTag = pItem->GetPackageItem()->GetPackage()->GetData()->wSaleTag;
        if ( (BYTE)wSaleTag & (1 << byTab) )
            slots.insert(std::make_pair(nCount++, pItem));
    }
    m_mapShopItems.insert(std::make_pair((int)byTab, slots));

    int nPageCount = nCount / GOODS_PER_PAGE;
    if ( nCount % GOODS_PER_PAGE )
        ++nPageCount;
    m_vecPages.at(byTab).nPageCount = nPageCount;
    if ( m_vecPages.at(byTab).nCurrentPage >= nPageCount )
        m_vecPages.at(byTab).nCurrentPage = nPageCount ? nPageCount - 1 : 0;

    ShowTabDescription(m_pDescription, byTab);
}

// slot 50 (0x7CAFD0)
void CIFItemMallHotStore::SelectTab(BYTE byTab)
{
    ShowTabDescription(m_pDescription, byTab);
    RebuildCategoryItems(byTab);
    CIFItemMallShop::SelectTab(byTab);
}
