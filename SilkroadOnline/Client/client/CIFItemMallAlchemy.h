#pragma once

#include <windows.h>
#include "CIFItemMallShop.h"

struct SGWndRuntimeClass;
class CIFItemMallShopSlot;

// CIFItemMallAlchemy (RTTI .?AVCIFItemMallAlchemy@@): the alchemy page (tab 0 astral, tab 1 athanasia goods) of the old item mall - the goods of the
// RefShop "MALL_ARCHEMY" (shop kind 4) in six slots per page (controls 61 .. 66, layout section
// "ShopSlot"), with the description and the page manager. No own members: sizeof 0x428 (the factory
// CreateObject 0x7C6DF0 allocates 1064 bytes). Runtime-class record 0xEEC388 (registered at 0xD723F0,
// deleter 0x7C6700), base CIFItemMallShop.
//
// Primary vtable 0xDC988C (CIFItemMallShop's 55 slots); overrides:
//   0 0x7C6790 GetClassMetadataAddress   1 0x7C6900 GetClassMetadataValue   2 0x7C6910 ~CIFItemMallAlchemy
//  10 0x7C6E60 OnCreate  50 0x7C6990 SelectTab  54 0x7C7310 RefreshPage
// Secondary (CTextBoard): only the destructor thunk. The message map is CIFItemMallShop's.
class CIFItemMallAlchemy : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT          = 6,
        CONTROL_SLOT_FIRST  = 61,
        SHOP_TYPE           = 4,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7C6790): the CIFItemMallAlchemy runtime-class record (0xEEC388).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C6900): the record's +0x0C dword (0xEEC394, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C6720 (scalar deleting 0x7C6910 frees through MemCacheFree).
    virtual ~CIFItemMallAlchemy();
    // slot 10 (0x7C6E60): CIFItemMallShop's create, the shop kind, the slot layout, the description
    // and the page manager, the six slots with their action labels, then the goods. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7C6990): CIFItemMallShop's selection, then the tab's description; the page refreshed again.
    virtual void SelectTab(BYTE byTab);
    // slot 54 (0x7C7310): the slots show the goods of the selected tab's current page; the slots
    // past the last goods (or all, when the tab has none) are hidden.
    virtual void RefreshPage();

public:
    // 0x7C6A40: the shop name "MALL_ARCHEMY".
    CIFItemMallAlchemy();

    // 0x7C6DF0: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallAlchemy* CreateObject();
    // 0x7C6700: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallAlchemy* pObject);

private:
    CIFItemMallShopSlot* GetSlot(int nIndex) const
    {
        return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex];
    }

private:
    CIFItemMallAlchemy(const CIFItemMallAlchemy&);            // not defined
    CIFItemMallAlchemy& operator=(const CIFItemMallAlchemy&); // not defined
};

C_ASSERT(sizeof(CIFItemMallAlchemy) == 0x428);

// 0xEEC388: the CIFItemMallAlchemy runtime-class record (defined in CIFItemMallAlchemy.cpp).
extern SGWndRuntimeClass g_CIFItemMallAlchemyRuntimeClass;
