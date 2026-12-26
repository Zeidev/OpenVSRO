#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"
#include "SMarketEntry.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelpEx;

// CNIFOpenMarketSearchSlot (RTTI .?AVCNIFOpenMarketSearchSlot@@, sriflib): one result row of the open
// market search page (CNIFOpenMarketSearchWnd): the row bar (control 9), the row number (10), the
// item level (11), the item name (12), the quantity (13), the price (14, in its gold colour) and the
// item (20, a CIFSlotWithHelpEx host) of the page entry it points at; control 21 is the details
// button shown while the mouse is over the item. The row registers with the search page when it
// binds. sizeof 0x5B8 (the factory CreateObject 0x5F4B30 allocates 1464 bytes). Runtime-class record
// 0xEE9138 (registered at 0xD69220, deleter 0x5F36C0), base CNIFSlot.
//
// Primary vtable 0xD95B44 (CNIFSlot's layout); overrides:
//   0 0x5F4540 GetClassMetadataAddress   1 0x5F4560 GetClassMetadataValue   2 0x5F49B0 ~CNIFOpenMarketSearchSlot
//   3 0x5F3740 GetSharedDispatchMetadata 10 0x5F3750 OnCreate   19 0x5F3E10 OnWndMessage
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD95808 (entries stored by the dynamic initializer at 0xD69251): OnBindControls
// (0x5F3760), OnDetailsClicked (0x5F5870).
class CNIFOpenMarketSearchSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x5F4540): the CNIFOpenMarketSearchSlot runtime-class record (0xEE9138).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5F4560): the record's +0x0C dword (0xEE9144, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5F44D0 (scalar deleting 0x5F49B0 frees through MemCacheFree).
    virtual ~CNIFOpenMarketSearchSlot();
    // slot 3 (0x5F3740): the message map 0xD95808.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5F3750): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);
    // slot 19 (0x5F3E10): while the row shows an entry, the details button is shown exactly while the
    // mouse is over the item or the button.
    virtual void OnWndMessage(const MSG* pMsg);

public:
    // 0x5F4920
    CNIFOpenMarketSearchSlot();

    // 0x5F4B30: factory create entry of the runtime-class record: MemCacheAlloc(0x5B8) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketSearchSlot* CreateObject();
    // 0x5F36C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketSearchSlot* pObject);

    // --- message-map handlers ---
    // 0x5F3760: bind the item host (20, its slot loses flag 0x64), register with the search page (the
    // grandparent), hide the details button (21). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5F5870: the details button: request 0x7506 (1, the seller, the entry's id and item id) for
    // the shown entry; without one the button hides.
    void OnDetailsClicked();

    // 0x5F3CF0: the row shows an entry and the mouse is over the item (20) or the details button (21).
    bool IsMouseOverItem();
    // 0x5F4C80 (CNIFOpenMarketSearchWnd::RefreshPage): show pEntry (number, name, quantity, level,
    // price, the item).
    void SetEntry(SMarketEntry* pEntry);
    // 0x5F5690: mark the row selected / not selected (the bar's picture). FALSE (nothing changed) when
    // the row shows no entry.
    bool SetSelected(BYTE bSelected);
    // 0x5F5710: show nothing (the texts, the bar, the item and the button hidden).
    void ClearEntry();
    // 0x5F37C0 (inlined)
    BYTE HasEntry() const                              { return m_bHasEntry; }
    // 0x5F44A0: the row shows the search result.
    bool IsShowing(const SMarketEntry& entry) const    { return m_pEntry->IsSameSearchResult(entry); }

private:
    enum
    {
        CONTROL_BAR         = 9,
        CONTROL_NUMBER      = 10,
        CONTROL_LEVEL       = 11,
        CONTROL_ITEM_NAME   = 12,
        CONTROL_QUANTITY    = 13,
        CONTROL_PRICE       = 14,
        CONTROL_ITEM_SLOT   = 20,
        CONTROL_DETAILS     = 21,
        OPCODE_ITEM_DETAILS = 0x7506,
    };

    CNIFOpenMarketSearchSlot(const CNIFOpenMarketSearchSlot&);            // not defined
    CNIFOpenMarketSearchSlot& operator=(const CNIFOpenMarketSearchSlot&); // not defined

public:
    SMarketEntry            m_entryUnused;      // +0x348 constructed / destroyed only
    CIFSlotWithHelpEx*      m_pItemSlotHost;    // +0x5A8 control 20 (ctor NULL)
    CNIFWnd*                m_pDetailsButton;   // +0x5AC control 21 (ctor NULL)
    SMarketEntry*           m_pEntry;           // +0x5B0 the shown page entry (ctor NULL)
    BYTE                    m_bHasEntry;        // +0x5B4 (ctor 0)
    BYTE                    m_bSelected;        // +0x5B5 (ctor 0)
    BYTE                    m_abyPad5B6[2];
};

C_ASSERT(offsetof(CNIFOpenMarketSearchSlot, m_entryUnused)    == 0x348);
C_ASSERT(offsetof(CNIFOpenMarketSearchSlot, m_pItemSlotHost)  == 0x5A8);
C_ASSERT(offsetof(CNIFOpenMarketSearchSlot, m_pDetailsButton) == 0x5AC);
C_ASSERT(offsetof(CNIFOpenMarketSearchSlot, m_pEntry)         == 0x5B0);
C_ASSERT(offsetof(CNIFOpenMarketSearchSlot, m_bHasEntry)      == 0x5B4);
C_ASSERT(offsetof(CNIFOpenMarketSearchSlot, m_bSelected)      == 0x5B5);
C_ASSERT(sizeof(CNIFOpenMarketSearchSlot) == 0x5B8);

// 0x00EE9138: the CNIFOpenMarketSearchSlot runtime-class record (defined in CNIFOpenMarketSearchSlot.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketSearchSlotRuntimeClass;
