#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

class CIFItemMallInventory;
class CIFItemMallStorageRoom;

struct SGWndRuntimeClass;

// CIFItemMallTrunk (RTTI .?AVCIFItemMallTrunk@@): the item mall's trunk panel
// (resinfo\ifitemmalltrunk.txt sections "Create", "Inventory", "StorageRoom"): the mall inventory page
// (control 51, shown) and the mall storage page (control 52, hidden). sizeof 0x374 (the factory
// CreateObject 0x7D3490 allocates 884 bytes). Runtime-class record 0xEEC548 (registered at 0xD72920,
// deleter 0x7D33D0), base CIFWnd.
//
// Primary vtable 0xDCB584 (CIFWnd's 49 slots); overrides:
//   0 0x7D3420 GetClassMetadataAddress   1 0x7D3480 GetClassMetadataValue   2 0x7D3500 ~CIFItemMallTrunk
//  10 0x7D3520 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x7D3470).
class CIFItemMallTrunk : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7D3420): the CIFItemMallTrunk runtime-class record (0xEEC548).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D3480): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D3430 (scalar deleting 0x7D3500 frees through MemCacheFree).
    virtual ~CIFItemMallTrunk();
    // slot 10 (0x7D3520): the layout with its inventory and storage pages; the inventory shown, the storage hidden. (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D33F0
    CIFItemMallTrunk();

    // 0x7D3490: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallTrunk* CreateObject();
    // 0x7D33D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallTrunk* pObject);

    enum { CONTROL_INVENTORY = 51, CONTROL_STORAGE = 52 };

    // 0x7D3450 (CIFInventory): the mall inventory page.
    CIFItemMallInventory* GetInventoryWindow() const { return m_pInventory; }
    // 0x7D3460 (dead in the original): the mall storage page.
    CIFItemMallStorageRoom* GetStorageWindow() const { return m_pStorage; }

public:
    CIFItemMallInventory*   m_pInventory;   // +0x36C control 51 (OnCreate; ctor NULL)
    CIFItemMallStorageRoom* m_pStorage;     // +0x370 control 52 (OnCreate; ctor NULL)

private:
    CIFItemMallTrunk(const CIFItemMallTrunk&);            // not defined
    CIFItemMallTrunk& operator=(const CIFItemMallTrunk&); // not defined
};

C_ASSERT(sizeof(CIFItemMallTrunk) == 0x374);
C_ASSERT(offsetof(CIFItemMallTrunk, m_pInventory) == 0x36C);
C_ASSERT(offsetof(CIFItemMallTrunk, m_pStorage)   == 0x370);

// 0xEEC548: the CIFItemMallTrunk runtime-class record (defined in CIFItemMallTrunk.cpp).
extern SGWndRuntimeClass g_CIFItemMallTrunkRuntimeClass;
