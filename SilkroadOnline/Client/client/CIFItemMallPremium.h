#pragma once

#include <windows.h>
#include "CIFItemMallShop.h"

struct SGWndRuntimeClass;
class CIFItemMallShopSlot;

// CIFItemMallPremium (RTTI .?AVCIFItemMallPremium@@): the premium page (tabs: premium, Nasrun guide, other Nasrun guide) of the old item mall - the goods of the
// RefShop "MALL_PREMIUM" (shop kind 3) in six slots per page (controls 61 .. 66, layout section
// "ShopSlot"), with the description and the page manager. No own members: sizeof 0x428 (the factory
// CreateObject 0x7CB9F0 allocates 1064 bytes). Runtime-class record 0xEEC448 (registered at 0xD72510,
// deleter 0x7CB7F0), base CIFItemMallShop.
//
// Primary vtable 0xDCA774 (CIFItemMallShop's 55 slots); overrides:
//   0 0x7CB880 GetClassMetadataAddress   1 0x7CB8A0 GetClassMetadataValue   2 0x7CB8B0 ~CIFItemMallPremium
//  10 0x7CBA60 OnCreate  50 0x7CB8D0 SelectTab  54 0x7CBBA0 RefreshPage
// Secondary (CTextBoard): only the destructor thunk. The message map is CIFItemMallShop's.
class CIFItemMallPremium : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT          = 6,
        CONTROL_SLOT_FIRST  = 61,
        SHOP_TYPE           = 3,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7CB880): the CIFItemMallPremium runtime-class record (0xEEC448).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7CB8A0): the record's +0x0C dword (0xEEC454, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7CB810 (scalar deleting 0x7CB8B0 frees through MemCacheFree).
    virtual ~CIFItemMallPremium();
    // slot 10 (0x7CBA60): CIFItemMallShop's create, the shop kind, the slot layout, the description
    // and the page manager, the six slots with their action labels, then the goods. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7CB8D0): CIFItemMallShop's selection, then the tab's description; the page refreshed again.
    virtual void SelectTab(BYTE byTab);
    // slot 54 (0x7CBBA0): the slots show the goods of the selected tab's current page; the slots
    // past the last goods (or all, when the tab has none) are hidden.
    virtual void RefreshPage();

public:
    // 0x7CB980: the shop name "MALL_PREMIUM".
    CIFItemMallPremium();

    // 0x7CB9F0: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallPremium* CreateObject();
    // 0x7CB7F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallPremium* pObject);

private:
    CIFItemMallShopSlot* GetSlot(int nIndex) const
    {
        return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex];
    }

private:
    CIFItemMallPremium(const CIFItemMallPremium&);            // not defined
    CIFItemMallPremium& operator=(const CIFItemMallPremium&); // not defined
};

C_ASSERT(sizeof(CIFItemMallPremium) == 0x428);

// 0xEEC448: the CIFItemMallPremium runtime-class record (defined in CIFItemMallPremium.cpp).
extern SGWndRuntimeClass g_CIFItemMallPremiumRuntimeClass;
