#include "CIFItemMallAvata.h"
#include "CIFItemMallShopSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC3A8 (registered at 0xD72420): "CIFItemMallAvata", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallAvataRuntimeClass("CIFItemMallAvata", CIFItemMallAvata::CreateObject,
                                                CIFItemMallAvata::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallAvata), 0);

namespace
{
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }
}

// 0x7C7730
CIFItemMallAvata::CIFItemMallAvata()   // : CIFItemMallShop() (0x7CE1E0)
{
    m_strShopName = L"MALL_AVATAR";
}

// 0x7C7490: the goods records deleted (ClearShopItems 0x7CD680); then ~CIFItemMallShop (0x7CDFE0).
CIFItemMallAvata::~CIFItemMallAvata()
{
    ClearShopItems();
}

// 0x7C77A0
CIFItemMallAvata* CIFItemMallAvata::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallAvata));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallAvata();
}

// 0x7C7470
void CIFItemMallAvata::DestroyObject(CIFItemMallAvata* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallAvata();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C7500)
void* CIFItemMallAvata::GetClassMetadataAddress()
{
    return &g_CIFItemMallAvataRuntimeClass;
}

// slot 1 (0x7C7520): the dword at record+0x0C (0xEEC3B4).
INT_PTR CIFItemMallAvata::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallAvataRuntimeClass.pParent;
}

// slot 10 (0x7C7810)
char CIFItemMallAvata::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    SetShopType(SHOP_TYPE);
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
        ppSlots[i]->SetDefaultActionStates(SHOP_TYPE);
    }
    LoadShopItems();
    return 1;
}

// slot 50 (0x7C7550)
void CIFItemMallAvata::SelectTab(BYTE byTab)
{
    CIFItemMallShop::SelectTab(byTab);
    switch ( byTab )
    {
    case 0:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_FLEAMARKET").c_str());
        for ( int i = 0; i < SLOT_COUNT; ++i )
            GetSlot(i)->SetActionStates(1, 2, 1, 2, 1);
        break;
    case 1:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_DRESS").c_str());
        for ( int i = 0; i < SLOT_COUNT; ++i )
            GetSlot(i)->SetActionStates(2, 2, 1, 2, 1);
        break;
    case 2:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_HAT").c_str());
        for ( int i = 0; i < SLOT_COUNT; ++i )
            GetSlot(i)->SetActionStates(2, 2, 1, 2, 1);
        break;
    case 3:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_ATTACH").c_str());
        for ( int i = 0; i < SLOT_COUNT; ++i )
            GetSlot(i)->SetActionStates(1, 2, 1, 2, 1);
        break;
    }
    RefreshPage();
}

// slot 54 (0x7C7950)
void CIFItemMallAvata::RefreshPage()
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
