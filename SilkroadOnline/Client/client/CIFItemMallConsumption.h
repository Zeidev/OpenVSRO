#pragma once

#include <windows.h>
#include "CIFItemMallShop.h"

struct SGWndRuntimeClass;
class CIFItemMallShopSlot;

// CIFItemMallConsumption (RTTI .?AVCIFItemMallConsumption@@): the consumables page (tabs: special, order sheet, potion, community, tool) of the old item mall - the goods of the
// RefShop "MALL_CONSUME" (shop kind 0) in six slots per page (controls 61 .. 66, layout section
// "ShopSlot"), with the description and the page manager. No own members: sizeof 0x428 (the factory
// CreateObject 0x7C7D50 allocates 1064 bytes). Runtime-class record 0xEEC3C8 (registered at 0xD72450,
// deleter 0x7C7AB0), base CIFItemMallShop.
//
// Primary vtable 0xDC9E6C (CIFItemMallShop's 55 slots); overrides:
//   0 0x7C7B40 GetClassMetadataAddress   1 0x7C7B60 GetClassMetadataValue   2 0x7C7B70 ~CIFItemMallConsumption
//  10 0x7C7DC0 OnCreate  50 0x7C7B90 SelectTab  54 0x7C7F00 RefreshPage
// Secondary (CTextBoard): only the destructor thunk. The message map is CIFItemMallShop's.
class CIFItemMallConsumption : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT          = 6,
        CONTROL_SLOT_FIRST  = 61,
        SHOP_TYPE           = 0,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7C7B40): the CIFItemMallConsumption runtime-class record (0xEEC3C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C7B60): the record's +0x0C dword (0xEEC3D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C7AD0 (scalar deleting 0x7C7B70 frees through MemCacheFree).
    virtual ~CIFItemMallConsumption();
    // slot 10 (0x7C7DC0): CIFItemMallShop's create, the shop kind, the slot layout, the description
    // and the page manager, the six slots with their action labels, then the goods. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7C7B90): CIFItemMallShop's selection, then the tab's description.
    virtual void SelectTab(BYTE byTab);
    // slot 54 (0x7C7F00): the slots show the goods of the selected tab's current page; the slots
    // past the last goods (or all, when the tab has none) are hidden.
    virtual void RefreshPage();

public:
    // 0x7C7CE0: the shop name "MALL_CONSUME".
    CIFItemMallConsumption();

    // 0x7C7D50: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallConsumption* CreateObject();
    // 0x7C7AB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallConsumption* pObject);

private:
    CIFItemMallShopSlot* GetSlot(int nIndex) const
    {
        return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex];
    }

private:
    CIFItemMallConsumption(const CIFItemMallConsumption&);            // not defined
    CIFItemMallConsumption& operator=(const CIFItemMallConsumption&); // not defined
};

C_ASSERT(sizeof(CIFItemMallConsumption) == 0x428);

// 0xEEC3C8: the CIFItemMallConsumption runtime-class record (defined in CIFItemMallConsumption.cpp).
extern SGWndRuntimeClass g_CIFItemMallConsumptionRuntimeClass;
