#pragma once

#include <stddef.h>           // offsetof
#include "CIFSlot.h"
#include "SStallNetworkEntry.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;

// CIFStallNetworkSlot (RTTI .?AVCIFStallNetworkSlot@@, sriflib): one result row of the CIF stall
// network search window (CIFStallNetwork), built from resinfo\ifstallnetworkslot.txt: the row bar
// (control 10, its picture shows the selection), the row number (11), the item slot (12, a
// CIFSlotWithHelp), the item name (13, red when the item cannot be repaired), the quantity (14), the
// extra value (15) and the price (16, in its gold colour) of the page entry it points at; the CIF
// twin of CNIFStallNetworkSlot. sizeof 0x5C0 (the factory CreateObject 0x6CA8A0 allocates 1472
// bytes). Runtime-class record 0xEEAD30 (registered at 0xD6CE70, deleter 0x6CA580), base CIFSlot.
//
// Primary vtable 0xDA86A4 (CIFSlot's layout); overrides:
//   0 0x6CA800 GetClassMetadataAddress   1 0x6CA820 GetClassMetadataValue   2 0x6CA9B0 ~CIFStallNetworkSlot
//  10 0x6CB2D0 OnCreate
// Secondary (CTextBoard, 0xDA865C): only slot 0 (dtor thunk 0x6CA810).
class CIFStallNetworkSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x6CA800): the CIFStallNetworkSlot runtime-class record (0xEEAD30).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6CA820): the record's +0x0C dword (0xEEAD3C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6CA830 (scalar deleting 0x6CA9B0 frees through MemCacheFree).
    virtual ~CIFStallNetworkSlot();
    // slot 10 (0x6CB2D0): the layout and its controls; the item slot (12) loses flag 0x64. AL=1
    // (CIFSlot's creation is not called).
    virtual char OnCreate(int nParam);

public:
    // 0x6CA780
    CIFStallNetworkSlot();

    // 0x6CA8A0: factory create entry of the runtime-class record: MemCacheAlloc(0x5C0) + ctor; NULL
    // when the allocation fails.
    static CIFStallNetworkSlot* CreateObject();
    // 0x6CA580: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStallNetworkSlot* pObject);

    // 0x6CADA0 (CIFStallNetwork::RefreshPage): show pEntry (number, name, quantity, extra value,
    // price, the item in the slot).
    void SetEntry(SStallNetworkEntry* pEntry);
    // 0x6CB340 (CIFStallNetwork::OnRowClicked): mark the row selected / not selected (the bar's
    // picture). FALSE (nothing changed) when the row shows no entry.
    bool SetSelected(BYTE bSelected);
    // 0x6CB3D0: show nothing (the texts, the bar and the slot empty).
    void ClearEntry();

    // 0x6CA610 (inlined): the row shows an entry.
    BYTE HasEntry() const                                   { return m_bHasEntry; }

private:
    enum
    {
        CONTROL_BAR         = 10,
        CONTROL_NUMBER      = 11,
        CONTROL_ITEM_SLOT   = 12,
        CONTROL_ITEM_NAME   = 13,
        CONTROL_QUANTITY    = 14,
        CONTROL_EXTRA       = 15,
        CONTROL_PRICE       = 16,
    };

public:
    BYTE                    m_abyPad36C[4];
    SStallNetworkEntry      m_entryUnused;      // +0x370 constructed / destroyed only
    CIFSlotWithHelp*        m_pItemSlot;        // +0x5B0 control 12
    SStallNetworkEntry*     m_pEntry;           // +0x5B4 the shown page entry (ctor NULL)
    BYTE                    m_bHasEntry;        // +0x5B8 (ctor 0)
    BYTE                    m_bSelected;        // +0x5B9 (ctor 0)
    BYTE                    m_abyPad5BA[6];

private:
    CIFStallNetworkSlot(const CIFStallNetworkSlot&);            // not defined
    CIFStallNetworkSlot& operator=(const CIFStallNetworkSlot&); // not defined
};

C_ASSERT(offsetof(CIFStallNetworkSlot, m_entryUnused) == 0x370);
C_ASSERT(offsetof(CIFStallNetworkSlot, m_pItemSlot)   == 0x5B0);
C_ASSERT(offsetof(CIFStallNetworkSlot, m_pEntry)      == 0x5B4);
C_ASSERT(offsetof(CIFStallNetworkSlot, m_bHasEntry)   == 0x5B8);
C_ASSERT(offsetof(CIFStallNetworkSlot, m_bSelected)   == 0x5B9);
C_ASSERT(sizeof(CIFStallNetworkSlot) == 0x5C0);

// 0x00EEAD30: the CIFStallNetworkSlot runtime-class record (defined in CIFStallNetworkSlot.cpp).
extern SGWndRuntimeClass g_CIFStallNetworkSlotRuntimeClass;
