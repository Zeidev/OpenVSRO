#include "CIFItemMallConsumption.h"
#include "CIFItemMallShopSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC3C8 (registered at 0xD72450): "CIFItemMallConsumption", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallConsumptionRuntimeClass("CIFItemMallConsumption", CIFItemMallConsumption::CreateObject,
                                                CIFItemMallConsumption::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallConsumption), 0);

namespace
{
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }
}

// 0x7C7CE0
CIFItemMallConsumption::CIFItemMallConsumption()   // : CIFItemMallShop() (0x7CE1E0)
{
    m_strShopName = L"MALL_CONSUME";
}

// 0x7C7AD0: the goods records deleted (ClearShopItems 0x7CD680); then ~CIFItemMallShop (0x7CDFE0).
CIFItemMallConsumption::~CIFItemMallConsumption()
{
    ClearShopItems();
}

// 0x7C7D50
CIFItemMallConsumption* CIFItemMallConsumption::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallConsumption));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallConsumption();
}

// 0x7C7AB0
void CIFItemMallConsumption::DestroyObject(CIFItemMallConsumption* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallConsumption();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C7B40)
void* CIFItemMallConsumption::GetClassMetadataAddress()
{
    return &g_CIFItemMallConsumptionRuntimeClass;
}

// slot 1 (0x7C7B60): the dword at record+0x0C (0xEEC3D4).
INT_PTR CIFItemMallConsumption::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallConsumptionRuntimeClass.pParent;
}

// slot 10 (0x7C7DC0)
char CIFItemMallConsumption::OnCreate(int nParam)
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

// slot 50 (0x7C7B90)
void CIFItemMallConsumption::SelectTab(BYTE byTab)
{
    CIFItemMallShop::SelectTab(byTab);
    switch ( byTab )
    {
    case 0:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_SPECIAL").c_str());
        break;
    case 1:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_ORDER_SHEET").c_str());
        break;
    case 2:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_POTION").c_str());
        break;
    case 3:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_COMMUNITY").c_str());
        break;
    case 4:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_TOOL").c_str());
        break;
    }
}

// slot 54 (0x7C7F00)
void CIFItemMallConsumption::RefreshPage()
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
