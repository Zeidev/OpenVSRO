#include "CIFItemMallPet.h"
#include "CIFItemMallShopSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC428 (registered at 0xD724E0): "CIFItemMallPet", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallPetRuntimeClass("CIFItemMallPet", CIFItemMallPet::CreateObject,
                                                CIFItemMallPet::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallPet), 0);

namespace
{
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }
}

// 0x7CB470
CIFItemMallPet::CIFItemMallPet()   // : CIFItemMallShop() (0x7CE1E0)
{
    m_strShopName = L"MALL_PET";
}

// 0x7CB320: the goods records deleted (ClearShopItems 0x7CD680); then ~CIFItemMallShop (0x7CDFE0).
CIFItemMallPet::~CIFItemMallPet()
{
    ClearShopItems();
}

// 0x7CB4E0
CIFItemMallPet* CIFItemMallPet::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallPet));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallPet();
}

// 0x7CB300
void CIFItemMallPet::DestroyObject(CIFItemMallPet* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallPet();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7CB390)
void* CIFItemMallPet::GetClassMetadataAddress()
{
    return &g_CIFItemMallPetRuntimeClass;
}

// slot 1 (0x7CB3B0): the dword at record+0x0C (0xEEC434).
INT_PTR CIFItemMallPet::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallPetRuntimeClass.pParent;
}

// slot 10 (0x7CB550)
char CIFItemMallPet::OnCreate(int nParam)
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

// slot 50 (0x7CB3E0)
void CIFItemMallPet::SelectTab(BYTE byTab)
{
    CIFItemMallShop::SelectTab(byTab);
    switch ( byTab )
    {
    case 0:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_CONSUMPTION_SUBTITLE_COSETC").c_str());
        break;
    case 1:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_PET_CONSUME").c_str());
        break;
    }
}

// slot 54 (0x7CB690)
void CIFItemMallPet::RefreshPage()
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
