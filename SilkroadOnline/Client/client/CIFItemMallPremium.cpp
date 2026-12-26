#include "CIFItemMallPremium.h"
#include "CIFItemMallShopSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC448 (registered at 0xD72510): "CIFItemMallPremium", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallPremiumRuntimeClass("CIFItemMallPremium", CIFItemMallPremium::CreateObject,
                                                CIFItemMallPremium::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallPremium), 0);

namespace
{
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }
}

// 0x7CB980
CIFItemMallPremium::CIFItemMallPremium()   // : CIFItemMallShop() (0x7CE1E0)
{
    m_strShopName = L"MALL_PREMIUM";
}

// 0x7CB810: the goods records deleted (ClearShopItems 0x7CD680); then ~CIFItemMallShop (0x7CDFE0).
CIFItemMallPremium::~CIFItemMallPremium()
{
    ClearShopItems();
}

// 0x7CB9F0
CIFItemMallPremium* CIFItemMallPremium::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallPremium));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallPremium();
}

// 0x7CB7F0
void CIFItemMallPremium::DestroyObject(CIFItemMallPremium* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallPremium();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7CB880)
void* CIFItemMallPremium::GetClassMetadataAddress()
{
    return &g_CIFItemMallPremiumRuntimeClass;
}

// slot 1 (0x7CB8A0): the dword at record+0x0C (0xEEC454).
INT_PTR CIFItemMallPremium::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallPremiumRuntimeClass.pParent;
}

// slot 10 (0x7CBA60)
char CIFItemMallPremium::OnCreate(int nParam)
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

// slot 50 (0x7CB8D0)
void CIFItemMallPremium::SelectTab(BYTE byTab)
{
    CIFItemMallShop::SelectTab(byTab);
    switch ( byTab )
    {
    case 0:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_PREMIUM").c_str());
        break;
    case 1:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_PREMIUM_NASRUN_GUIDE").c_str());
        break;
    case 2:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_PREMIUM_NASRUN_ETC_GUIDE").c_str());
        break;
    }
    RefreshPage();
}

// slot 54 (0x7CBBA0)
void CIFItemMallPremium::RefreshPage()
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
