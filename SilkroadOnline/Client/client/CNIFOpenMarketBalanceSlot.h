#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"
#include "SMarketEntry.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelpEx;

// CNIFOpenMarketBalanceSlot (RTTI .?AVCNIFOpenMarketBalanceSlot@@, sriflib): one row of the open
// market's settlement page (CNIFOpenMarketBalanceWnd): the row bar (control 9), the row number (10),
// the item level (11), the item name (12), the quantity (13), the price (14, in its gold colour), the
// state caption (15) and the item icon (20, a CIFSlotWithHelpEx host) of the page entry it points at.
// The row registers with the balance page when it binds. sizeof 0x5B8 (the factory CreateObject
// 0x5F4C10 allocates 1464 bytes). Runtime-class record 0xEE9178 (registered at 0xD69360, deleter
// 0x5F3700), base CNIFSlot.
//
// Primary vtable 0xD95D74 (CNIFSlot's layout); overrides:
//   0 0x5F48F0 GetClassMetadataAddress   1 0x5F4910 GetClassMetadataValue   2 0x5F4B10 ~CNIFOpenMarketBalanceSlot
//   3 0x5F3A50 GetSharedDispatchMetadata 10 0x5F3A60 OnCreate
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD95818 (entry stored by the dynamic initializer at 0xD69373): OnBindControls (0x5F3A70).
class CNIFOpenMarketBalanceSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x5F48F0): the CNIFOpenMarketBalanceSlot runtime-class record (0xEE9178).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5F4910): the record's +0x0C dword (0xEE9184, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5F4880 (scalar deleting 0x5F4B10 frees through MemCacheFree).
    virtual ~CNIFOpenMarketBalanceSlot();
    // slot 3 (0x5F3A50): the message map 0xD95818.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5F3A60): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);

public:
    // 0x5F4A90
    CNIFOpenMarketBalanceSlot();

    // 0x5F4C10: factory create entry of the runtime-class record: MemCacheAlloc(0x5B8) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketBalanceSlot* CreateObject();
    // 0x5F3700: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketBalanceSlot* pObject);

    // --- message-map handler ---
    // 0x5F3A70: bind the item icon host (20, its slot loses flag 0x64) and register with the balance
    // page (the grandparent). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x5F53D0 (CNIFOpenMarketBalanceWnd::RefreshPage): show pEntry (number, name, quantity, level,
    // price, "complete", the item icon).
    void SetEntry(SMarketEntry* pEntry);
    // 0x5F5DE0: show nothing (the texts, the bar and the icon empty).
    void ClearEntry();
    // 0x5F44C0 (inlined): the row shows the balance entry.
    bool IsShowing(const SMarketEntry& entry) const   { return m_pEntry->IsSameBalanceEntry(entry); }

private:
    enum
    {
        CONTROL_BAR         = 9,
        CONTROL_NUMBER      = 10,
        CONTROL_LEVEL       = 11,
        CONTROL_ITEM_NAME   = 12,
        CONTROL_QUANTITY    = 13,
        CONTROL_PRICE       = 14,
        CONTROL_STATE       = 15,
        CONTROL_ITEM_SLOT   = 20,
    };

public:
    SMarketEntry            m_entryUnused;      // +0x348 constructed / destroyed only
    CIFSlotWithHelpEx*      m_pItemSlotHost;    // +0x5A8 control 20
    SMarketEntry*           m_pEntry;           // +0x5AC the shown page entry (ctor NULL)
    BYTE                    m_bHasEntry;        // +0x5B0 (ctor 0)
    BYTE                    m_bSelected;        // +0x5B1 (ctor 0; only cleared)
    BYTE                    m_abyPad5B2[6];

private:
    CNIFOpenMarketBalanceSlot(const CNIFOpenMarketBalanceSlot&);            // not defined
    CNIFOpenMarketBalanceSlot& operator=(const CNIFOpenMarketBalanceSlot&); // not defined
};

C_ASSERT(offsetof(CNIFOpenMarketBalanceSlot, m_entryUnused)   == 0x348);
C_ASSERT(offsetof(CNIFOpenMarketBalanceSlot, m_pItemSlotHost) == 0x5A8);
C_ASSERT(offsetof(CNIFOpenMarketBalanceSlot, m_pEntry)        == 0x5AC);
C_ASSERT(offsetof(CNIFOpenMarketBalanceSlot, m_bHasEntry)     == 0x5B0);
C_ASSERT(offsetof(CNIFOpenMarketBalanceSlot, m_bSelected)     == 0x5B1);
C_ASSERT(sizeof(CNIFOpenMarketBalanceSlot) == 0x5B8);

// 0x00EE9178: the CNIFOpenMarketBalanceSlot runtime-class record (defined in CNIFOpenMarketBalanceSlot.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketBalanceSlotRuntimeClass;
