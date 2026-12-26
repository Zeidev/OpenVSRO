#pragma once

#include <stddef.h>           // offsetof
#include "CIFItemMallShop.h"

class CIFItemMallShopSlot;

// CIFItemMallHotStore (RTTI .?AVCIFItemMallHotStore@@): the "hot store" page of the old item mall:
// three tabs (new goods, favourites, event goods) listing the mall's pending goods
// (CGInterface::m_listPendingActions) whose package sale tag has the tab's bit, six goods slots
// (controls 61 .. 66) per page. The page's goods table only points into that list. sizeof 0x428 (no
// fields of its own; registration call 0xD72480, factory 0x7C8470, deleter 0x7C8090). Runtime-class
// record 0xEEC3E8, base CIFItemMallShop.
//
// Primary vtable 0xDCA1E4 (CIFItemMallShop's 55 slots); overrides:
//   0 0x7C80D0 GetClassMetadataAddress   1 0x7C8460 GetClassMetadataValue   2 0x7CAFB0 ~CIFItemMallHotStore
//   10 0x7CA210 OnCreate   50 0x7CAFD0 SelectTab   51 0x7C9580 ResetPages   54 0x7C9E40 RefreshPage
// Secondary (CTextBoard) 0xDCA19C: only the dtor thunk 0x7C8450. The message map is CIFItemMallShop's.
class CIFItemMallHotStore : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT         = 6,
        CONTROL_SLOT_FIRST = 61,
        TAB_COUNT          = 3,
        TAB_NEW_ITEM       = 0,     // sale tag bit 0x01
        TAB_FAVORITE       = 1,     // sale tag bit 0x02
        TAB_EVENT          = 2,     // sale tag bit 0x04
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7C80D0): the CIFItemMallHotStore runtime-class record (0xEEC3E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C8460): the record's +0x0C dword (0xEEC3F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7CAB30 (scalar deleting 0x7CAFB0 frees through MemCacheFree): the goods
    // table is emptied without deleting the goods (the list owns them).
    virtual ~CIFItemMallHotStore();
    // slot 10 (0x7CA210): the shop page, its six slots and three tabs. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7CAFD0): the tab's description and goods, then CIFItemMallShop's.
    virtual void SelectTab(BYTE byTab);
    // slot 51 (0x7C9580): every tab back to page 0; the first tab selected.
    virtual void ResetPages();
    // slot 54 (0x7C9E40): the six slots show the goods of the selected tab's page.
    virtual void RefreshPage();

public:
    // 0x7C80B0
    CIFItemMallHotStore();

    // 0x7C8470: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallHotStore* CreateObject();
    // 0x7C8090: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallHotStore* pObject);

    // 0x7CAC00: the goods table of tab byTab from the pending goods with the tab's sale tag bit; its
    // page count (the current page kept in range) and the description.
    void RebuildCategoryItems(BYTE byTab);

    // The six goods slots (m_p390).
    CIFItemMallShopSlot* GetSlot(int nIndex) const   { return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex]; }

private:
    CIFItemMallHotStore(const CIFItemMallHotStore&);            // not defined
    CIFItemMallHotStore& operator=(const CIFItemMallHotStore&); // not defined
};

C_ASSERT(sizeof(CIFItemMallHotStore) == 0x428);

// 0x00EEC3E8: the CIFItemMallHotStore runtime-class record (defined in CIFItemMallHotStore.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFItemMallHotStoreRuntimeClass;
