#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CSOItem;
class CIFInventory;
class CIFButton;
class CIFSpinButtonCtrl;
class CIFSlotWithHelp;
class CIFSelectableArea;
class CIFItemMallTrunkExpandBar;

// CIFItemMallInventory (RTTI .?AVCIFItemMallInventory@@, IFItemMallInventory.cpp): the "inventory" pane of
// the item mall trunk (resinfo\ifitemmallinventory.txt): a mirror of the player's inventory (CIFInventory)
// with one slot window per inventory slot (32 per page, 4 columns), the page tabs and the three
// "expand inventory" bars. sizeof 0x3A0 (the factory CreateObject 0x7D2620 allocates 928 bytes).
// Runtime-class record 0xEEC508 (registered at 0xD72810, deleter 0x7D22A0), base CIFWnd.
//
// Primary vtable 0xDCB224 (CIFWnd's 49 slots); overrides:
//   0 0x7D25F0 GetClassMetadataAddress   1 0x7D2610 GetClassMetadataValue   2 0x7D27B0 ~CIFItemMallInventory
//   3 0x7D22C0 GetSharedDispatchMetadata 4 0x7D22D0 ReturnMinusOneForArgument (tab ids)
//  10 0x7D27D0 OnCreate
// Message map 0xDCB1D0 (entry table 0xEC0000, filled by the dynamic initializer 0xD72820): one entry, the
// handler RefreshSelectedPage (0x7D2540).
class CIFItemMallInventory : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7D25F0): the CIFItemMallInventory runtime-class record (0xEEC508).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D2610): the record's +0x0C dword (0xEEC514, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D2690 (scalar deleting 0x7D27B0 frees through MemCacheFree).
    virtual ~CIFItemMallInventory();
    // slot 3 (0x7D22C0): the message map 0xDCB1D0.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7D22D0): the tab ids 80 .. 80 + tabs - 1 share the message-map id 80; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7D27D0): the layout ("Create", "ExpandInven"), the three expand bars, the page spinner
    // and one slot window per inventory slot. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D2560
    CIFItemMallInventory();

    // 0x7D2620: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallInventory* CreateObject();
    // 0x7D22A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallInventory* pObject);

    // 0x7D2340: show the 32 slot windows of page byPage, hide every other slot window.
    void ShowInventoryPage(BYTE byPage);
    // 0x7D23D0: show pItem (an existing item: its icon, the item as the slot's object; else the empty
    // picture and no object) in the slot window nSlot; nothing past the last slot window.
    void SetInventorySlot(int nSlot, CSOItem* pItem);
    // 0x7D2540: message-map handler, the page spinner changed: show the page it names.
    void RefreshSelectedPage();
    // 0x7D2B60 (called by CIFInventory::SetSlotCount): the inventory grew; create the missing tabs and
    // slot windows and show the items again.
    void RefreshInventoryCapacity();

public:
    CIFInventory*                      m_pInventory;       // +0x36C the player's inventory (main popup window 70)
    CIFButton*                         m_pExpandButton;    // +0x370 control 11 (disabled)
    CIFSpinButtonCtrl*                 m_pPageSpin;        // +0x374 control 12, maximum = tabs - 1
    CIFItemMallTrunkExpandBar**        m_ppExpandBars;     // +0x378 three CIFItemMallTrunkExpandBar (controls 51..53), operator new(12)
    LVector<CIFSlotWithHelp*>::Type    m_vecSlots;         // +0x37C one slot window per inventory slot (ids 100+)
    BYTE                               m_byCurrentPage;    // +0x38C (ctor 0; read by RefreshInventoryCapacity)
    BYTE                               m_abyPadding38D[3];
    LVector<CIFSelectableArea*>::Type  m_vecTabs;          // +0x390 the page tab buttons (ids 80+)

private:
    CIFItemMallInventory(const CIFItemMallInventory&);            // not defined
    CIFItemMallInventory& operator=(const CIFItemMallInventory&); // not defined
};

C_ASSERT(sizeof(CIFItemMallInventory) == 0x3A0);
C_ASSERT(offsetof(CIFItemMallInventory, m_pInventory)    == 0x36C);
C_ASSERT(offsetof(CIFItemMallInventory, m_pExpandButton) == 0x370);
C_ASSERT(offsetof(CIFItemMallInventory, m_pPageSpin)     == 0x374);
C_ASSERT(offsetof(CIFItemMallInventory, m_ppExpandBars)  == 0x378);
C_ASSERT(offsetof(CIFItemMallInventory, m_vecSlots)      == 0x37C);
C_ASSERT(offsetof(CIFItemMallInventory, m_byCurrentPage) == 0x38C);
C_ASSERT(offsetof(CIFItemMallInventory, m_vecTabs)       == 0x390);

// 0x00EEC508: the CIFItemMallInventory runtime-class record (defined in CIFItemMallInventory.cpp).
extern SGWndRuntimeClass g_CIFItemMallInventoryRuntimeClass;
