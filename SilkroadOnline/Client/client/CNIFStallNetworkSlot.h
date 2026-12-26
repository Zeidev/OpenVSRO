#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"
#include "SStallNetworkEntry.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelpEx;

// CNIFStallNetworkSlot (RTTI .?AVCNIFStallNetworkSlot@@, sriflib): one result row of the stall
// network search window (CNIFStallNetwork): the row bar (control 121, its picture shows the
// selection), the row number (122), the extra value (123), the item slot (124, a CIFSlotWithHelpEx
// host), the item name (125, red when the item cannot be repaired), the quantity (126) and the price
// (127, in its gold colour) of the page entry it points at. The row registers with its parent when it
// binds. sizeof 0x598 (the factory CreateObject 0x6CA9D0 allocates 1432 bytes). Runtime-class record
// 0xEEAD10 (registered at 0xD6CDF0, deleter 0x6CA560), base CNIFSlot.
//
// Primary vtable 0xDA858C (CNIFSlot's layout); overrides:
//   0 0x6CA750 GetClassMetadataAddress   1 0x6CA770 GetClassMetadataValue   2 0x6CA990 ~CNIFStallNetworkSlot
//   3 0x6CA5A0 GetSharedDispatchMetadata 10 0x6CA5B0 OnCreate
// Secondary (CNIFTextBoard): only slot 0 (dtor thunk 0x6CA760).
// Message map 0xDA8538 (entry stored by the dynamic initializer at 0xD6CE03): OnBindControls (0x6CA5C0).
class CNIFStallNetworkSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x6CA750): the CNIFStallNetworkSlot runtime-class record (0xEEAD10).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6CA770): the record's +0x0C dword (0xEEAD1C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6CA6E0 (scalar deleting 0x6CA990 frees through MemCacheFree).
    virtual ~CNIFStallNetworkSlot();
    // slot 3 (0x6CA5A0): the message map 0xDA8538.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6CA5B0): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);

public:
    // 0x6CA910
    CNIFStallNetworkSlot();

    // 0x6CA9D0: factory create entry of the runtime-class record: MemCacheAlloc(0x598) + ctor; NULL
    // when the allocation fails.
    static CNIFStallNetworkSlot* CreateObject();
    // 0x6CA560: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFStallNetworkSlot* pObject);

    // --- message-map handler ---
    // 0x6CA5C0: bind the item slot (124, its slot loses flag 0x64) and register with the parent
    // window. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x6CAA40 (CNIFStallNetwork::RefreshPage): show pEntry (number, name, quantity, extra value,
    // price, the item in the slot).
    void SetEntry(SStallNetworkEntry* pEntry);
    // 0x6CB110 (CNIFStallNetwork::OnRowClicked): mark the row selected / not selected (the bar's
    // picture). FALSE (nothing changed) when the row shows no entry.
    bool SetSelected(BYTE bSelected);
    // 0x6CB190: show nothing (the texts, the bar and the slot empty).
    void ClearEntry();

    // 0x6CA600 (inlined): the row shows an entry.
    BYTE HasEntry() const                                   { return m_bHasEntry; }
    // 0x6CA6C0 (inlined): the row shows the offer entry.
    bool IsShowing(const SStallNetworkEntry& entry) const   { return *m_pEntry == entry; }

private:
    enum
    {
        CONTROL_BAR         = 121,
        CONTROL_NUMBER      = 122,
        CONTROL_EXTRA       = 123,
        CONTROL_ITEM_SLOT   = 124,
        CONTROL_ITEM_NAME   = 125,
        CONTROL_QUANTITY    = 126,
        CONTROL_PRICE       = 127,
    };

public:
    SStallNetworkEntry      m_entryUnused;      // +0x348 constructed / destroyed only
    CIFSlotWithHelpEx*      m_pItemSlotHost;    // +0x588 control 124
    SStallNetworkEntry*     m_pEntry;           // +0x58C the shown page entry (ctor NULL)
    BYTE                    m_bHasEntry;        // +0x590 (ctor 0)
    BYTE                    m_bSelected;        // +0x591 (ctor 0)
    BYTE                    m_abyPad592[6];

private:
    CNIFStallNetworkSlot(const CNIFStallNetworkSlot&);            // not defined
    CNIFStallNetworkSlot& operator=(const CNIFStallNetworkSlot&); // not defined
};

C_ASSERT(offsetof(CNIFStallNetworkSlot, m_entryUnused)   == 0x348);
C_ASSERT(offsetof(CNIFStallNetworkSlot, m_pItemSlotHost) == 0x588);
C_ASSERT(offsetof(CNIFStallNetworkSlot, m_pEntry)        == 0x58C);
C_ASSERT(offsetof(CNIFStallNetworkSlot, m_bHasEntry)     == 0x590);
C_ASSERT(offsetof(CNIFStallNetworkSlot, m_bSelected)     == 0x591);
C_ASSERT(sizeof(CNIFStallNetworkSlot) == 0x598);

// 0x00EEAD10: the CNIFStallNetworkSlot runtime-class record (defined in CNIFStallNetworkSlot.cpp).
extern SGWndRuntimeClass g_CNIFStallNetworkSlotRuntimeClass;
