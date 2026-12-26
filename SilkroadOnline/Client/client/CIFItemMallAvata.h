#pragma once

#include <windows.h>
#include "CIFItemMallShop.h"

struct SGWndRuntimeClass;
class CIFItemMallShopSlot;

// CIFItemMallAvata (RTTI .?AVCIFItemMallAvata@@): the avatar page (tabs: flea market, dress, hat, attachment); the slot actions depend on the tab of the old item mall - the goods of the
// RefShop "MALL_AVATAR" (shop kind 1) in six slots per page (controls 61 .. 66, layout section
// "ShopSlot"), with the description and the page manager. No own members: sizeof 0x428 (the factory
// CreateObject 0x7C77A0 allocates 1064 bytes). Runtime-class record 0xEEC3A8 (registered at 0xD72420,
// deleter 0x7C7470), base CIFItemMallShop.
//
// Primary vtable 0xDC9B74 (CIFItemMallShop's 55 slots); overrides:
//   0 0x7C7500 GetClassMetadataAddress   1 0x7C7520 GetClassMetadataValue   2 0x7C7530 ~CIFItemMallAvata
//  10 0x7C7810 OnCreate  50 0x7C7550 SelectTab  54 0x7C7950 RefreshPage
// Secondary (CTextBoard): only the destructor thunk. The message map is CIFItemMallShop's.
class CIFItemMallAvata : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT          = 6,
        CONTROL_SLOT_FIRST  = 61,
        SHOP_TYPE           = 1,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7C7500): the CIFItemMallAvata runtime-class record (0xEEC3A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C7520): the record's +0x0C dword (0xEEC3B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C7490 (scalar deleting 0x7C7530 frees through MemCacheFree).
    virtual ~CIFItemMallAvata();
    // slot 10 (0x7C7810): CIFItemMallShop's create, the shop kind, the slot layout, the description
    // and the page manager, the six slots with their action labels, then the goods. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7C7550): CIFItemMallShop's selection, then the tab's description and the slots' action states; the page refreshed again.
    virtual void SelectTab(BYTE byTab);
    // slot 54 (0x7C7950): the slots show the goods of the selected tab's current page; the slots
    // past the last goods (or all, when the tab has none) are hidden.
    virtual void RefreshPage();

public:
    // 0x7C7730: the shop name "MALL_AVATAR".
    CIFItemMallAvata();

    // 0x7C77A0: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallAvata* CreateObject();
    // 0x7C7470: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallAvata* pObject);

private:
    CIFItemMallShopSlot* GetSlot(int nIndex) const
    {
        return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex];
    }

private:
    CIFItemMallAvata(const CIFItemMallAvata&);            // not defined
    CIFItemMallAvata& operator=(const CIFItemMallAvata&); // not defined
};

C_ASSERT(sizeof(CIFItemMallAvata) == 0x428);

// 0xEEC3A8: the CIFItemMallAvata runtime-class record (defined in CIFItemMallAvata.cpp).
extern SGWndRuntimeClass g_CIFItemMallAvataRuntimeClass;
