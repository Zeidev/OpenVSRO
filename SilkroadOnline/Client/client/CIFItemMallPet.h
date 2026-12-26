#pragma once

#include <windows.h>
#include "CIFItemMallShop.h"

struct SGWndRuntimeClass;
class CIFItemMallShopSlot;

// CIFItemMallPet (RTTI .?AVCIFItemMallPet@@): the pet page (tab 0 pet goods, tab 1 pet consumables) of the old item mall - the goods of the
// RefShop "MALL_PET" (shop kind 2) in six slots per page (controls 61 .. 66, layout section
// "ShopSlot"), with the description and the page manager. No own members: sizeof 0x428 (the factory
// CreateObject 0x7CB4E0 allocates 1064 bytes). Runtime-class record 0xEEC428 (registered at 0xD724E0,
// deleter 0x7CB300), base CIFItemMallShop.
//
// Primary vtable 0xDCA584 (CIFItemMallShop's 55 slots); overrides:
//   0 0x7CB390 GetClassMetadataAddress   1 0x7CB3B0 GetClassMetadataValue   2 0x7CB3C0 ~CIFItemMallPet
//  10 0x7CB550 OnCreate  50 0x7CB3E0 SelectTab  54 0x7CB690 RefreshPage
// Secondary (CTextBoard): only the destructor thunk. The message map is CIFItemMallShop's.
class CIFItemMallPet : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT          = 6,
        CONTROL_SLOT_FIRST  = 61,
        SHOP_TYPE           = 2,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7CB390): the CIFItemMallPet runtime-class record (0xEEC428).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7CB3B0): the record's +0x0C dword (0xEEC434, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7CB320 (scalar deleting 0x7CB3C0 frees through MemCacheFree).
    virtual ~CIFItemMallPet();
    // slot 10 (0x7CB550): CIFItemMallShop's create, the shop kind, the slot layout, the description
    // and the page manager, the six slots with their action labels, then the goods. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7CB3E0): CIFItemMallShop's selection, then the tab's description.
    virtual void SelectTab(BYTE byTab);
    // slot 54 (0x7CB690): the slots show the goods of the selected tab's current page; the slots
    // past the last goods (or all, when the tab has none) are hidden.
    virtual void RefreshPage();

public:
    // 0x7CB470: the shop name "MALL_PET".
    CIFItemMallPet();

    // 0x7CB4E0: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallPet* CreateObject();
    // 0x7CB300: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallPet* pObject);

private:
    CIFItemMallShopSlot* GetSlot(int nIndex) const
    {
        return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex];
    }

private:
    CIFItemMallPet(const CIFItemMallPet&);            // not defined
    CIFItemMallPet& operator=(const CIFItemMallPet&); // not defined
};

C_ASSERT(sizeof(CIFItemMallPet) == 0x428);

// 0xEEC428: the CIFItemMallPet runtime-class record (defined in CIFItemMallPet.cpp).
extern SGWndRuntimeClass g_CIFItemMallPetRuntimeClass;
