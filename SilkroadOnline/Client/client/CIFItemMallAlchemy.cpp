#include "CIFItemMallAlchemy.h"
#include "CIFItemMallShopSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC388 (registered at 0xD723F0): "CIFItemMallAlchemy", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallAlchemyRuntimeClass("CIFItemMallAlchemy", CIFItemMallAlchemy::CreateObject,
                                                CIFItemMallAlchemy::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallAlchemy), 0);

namespace
{
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }
}

// 0x7C6A40
CIFItemMallAlchemy::CIFItemMallAlchemy()   // : CIFItemMallShop() (0x7CE1E0)
{
    m_strShopName = L"MALL_ARCHEMY";
}

// 0x7C6720: the goods records deleted (ClearShopItems 0x7CD680); then ~CIFItemMallShop (0x7CDFE0).
CIFItemMallAlchemy::~CIFItemMallAlchemy()
{
    ClearShopItems();
}

// 0x7C6DF0
CIFItemMallAlchemy* CIFItemMallAlchemy::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallAlchemy));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallAlchemy();
}

// 0x7C6700
void CIFItemMallAlchemy::DestroyObject(CIFItemMallAlchemy* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallAlchemy();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C6790)
void* CIFItemMallAlchemy::GetClassMetadataAddress()
{
    return &g_CIFItemMallAlchemyRuntimeClass;
}

// slot 1 (0x7C6900): the dword at record+0x0C (0xEEC394).
INT_PTR CIFItemMallAlchemy::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallAlchemyRuntimeClass.pParent;
}

// slot 10 (0x7C6E60)
char CIFItemMallAlchemy::OnCreate(int nParam)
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

// slot 50 (0x7C6990)
void CIFItemMallAlchemy::SelectTab(BYTE byTab)
{
    CIFItemMallShop::SelectTab(byTab);
    switch ( byTab )
    {
    case 0:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_SUB_ARCHEMY_ASTRAL").c_str());
        break;
    case 1:
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_SUB_ARCHEMY_ATHANASIA").c_str());
        break;
    }
    RefreshPage();
}

// slot 54 (0x7C7310)
void CIFItemMallAlchemy::RefreshPage()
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
