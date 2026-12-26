#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"
#include "SMarketEntry.h"
#include "CIFSlotWithHelpEx.h"

struct SGWndRuntimeClass;
class CNIFStatic;
class CIFSlotWithHelp;
class CSOItem;

// CNIFOpenMarketRegistrationSlot (RTTI .?AVCNIFOpenMarketRegistrationSlot@@, sriflib): one row of the
// open market's registration page (CNIFOpenMarketRegistrationWnd). A row either shows a registration
// of the page (SetEntry: number, item, level, quantity, price, the minutes left / sold / expired) or
// holds an inventory item dropped on it that waits to be registered (the item, its quantity and the
// asking price; m_bySourceSlot is its inventory slot). The row bar (control 9) shows the selection;
// control 21 is the details button shown while the mouse is over the item. The row registers with
// the registration page when it binds and passes item drops on to it. sizeof 0x5E8 (the factory
// CreateObject 0x5F4BA0 allocates 1512 bytes). Runtime-class record 0xEE9158 (registered at 0xD692B0,
// deleter 0x5F36E0), base CNIFSlot.
//
// Primary vtable 0xD95C5C (CNIFSlot's layout); overrides:
//   0 0x5F45E0 GetClassMetadataAddress   1 0x5F4600 GetClassMetadataValue
//   2 0x5F4A70 ~CNIFOpenMarketRegistrationSlot   3 0x5F37D0 GetSharedDispatchMetadata
//   10 0x5F37E0 OnCreate   19 0x5F3F70 OnWndMessage   28 0x5F39A0 DefaultReject
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD95810 (entries stored by the dynamic initializer at 0xD692E1): OnBindControls
// (0x5F37F0), OnDetailsClicked (0x5F4710).
class CNIFOpenMarketRegistrationSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x5F45E0): the CNIFOpenMarketRegistrationSlot runtime-class record (0xEE9158).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5F4600): the record's +0x0C dword (0xEE9164, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5F4570 (scalar deleting 0x5F4A70 frees through MemCacheFree).
    virtual ~CNIFOpenMarketRegistrationSlot();
    // slot 3 (0x5F37D0): the message map 0xD95810.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5F37E0): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);
    // slot 19 (0x5F3F70): while the row shows a registration, the details button is shown exactly
    // while the mouse is over the item or the button.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 28 (0x5F39A0): a drop on the row goes to the registration page (the grandparent) with this
    // row as the target. Its answer.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x5F49D0
    CNIFOpenMarketRegistrationSlot();

    // 0x5F4BA0: factory create entry of the runtime-class record: MemCacheAlloc(0x5E8) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketRegistrationSlot* CreateObject();
    // 0x5F36E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketRegistrationSlot* pObject);

    // --- message-map handlers ---
    // 0x5F37F0: bind the item host (20, its slot loses flag 0x64) and the labels (10 .. 15), register
    // with the registration page (the grandparent), hide the details button (21). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5F4710: the details button: request 0x7506 (1, no seller, the entry's id and item id) for
    // the shown registration; without one the button hides.
    void OnDetailsClicked();

    // --- members (called by CNIFOpenMarketRegistrationWnd) ---
    // 0x5F38A0: the row's index (0 .. 9), also the hosted slot's source index.
    void SetSlotIndex(int nIndex);
    // 0x5F3970: the item id of the waiting item; 0 without one.
    DWORD GetWaitingItemRefId();
    // 0x5F3A00: the quantity of the waiting item (label 13).
    void SetQuantity(DWORD dwQuantity);
    // 0x5F3D70: the row shows a registration and the mouse is over the item (20) or the details
    // button (21).
    bool IsMouseOverItem();
    // 0x5F3E50: the state label shows "UIIT_STT_OPEN_MARKET_WAITING".
    void ShowWaitingText();
    // 0x5F3EA0: the name of the waiting item (red when it cannot be repaired); the row then holds a
    // waiting item (or none when the slot is empty).
    void RefreshItemName();
    // 0x5F4610: the asking price of the waiting item (label 14, in its gold colour).
    void SetPrice(__int64 n64Price);
    // 0x5F4F70 (CNIFOpenMarketRegistrationWnd::RefreshPage): show pEntry (number, name, quantity,
    // level, price, the state, the item).
    void SetEntry(SMarketEntry* pEntry);
    // 0x5F5AF0: mark the row selected / not selected (the bar's picture). FALSE (nothing changed)
    // when the row shows neither a registration nor a waiting item.
    bool SetSelected(BYTE bSelected);
    // 0x5F5B90: show nothing (the texts, the bar, the item and the button hidden).
    void ClearEntry();
    // 0x5F5D20: drop the waiting item (no source slot, the name, icon, quantity and price empty).
    void ResetWaitingItem();

    // --- inlined accessors ---
    // 0x5F3910
    BYTE  SetHasEntry(BYTE bHasEntry)               { m_bHasEntry = bHasEntry; return bHasEntry; }
    // 0x5F3920: the hosted item slot.
    CIFSlotWithHelp* GetItemSlot() const            { return m_pItemSlotHost->m_pSlot; }
    // 0x5F3930 / 0x5F3940: the inventory slot of the waiting item (0xFF none).
    BYTE  GetSourceSlot() const                     { return m_bySourceSlot; }
    BYTE  SetSourceSlot(BYTE bySlot)                { m_bySourceSlot = bySlot; return bySlot; }
    // 0x5F3950
    __int64 GetPrice() const                        { return m_n64Price; }
    // 0x5F3960
    DWORD GetQuantity() const                       { return m_dwQuantity; }
    // 0x5F39D0 / 0x5F39E0
    BYTE  SetHasWaitingItem(BYTE bHas)              { m_bHasWaitingItem = bHas; return bHas; }
    BYTE  HasWaitingItem() const                    { return m_bHasWaitingItem; }
    // 0x5F39F0
    BYTE  HasEntry() const                          { return m_bHasEntry; }
    // 0x5F3A30: the waiting item into the hosted slot (a copy).
    void  SetItem(const CSOItem* pItem);
    // 0x5F44B0: the row shows the registration.
    bool  IsShowing(const SMarketEntry& entry) const { return m_pEntry->IsSameRegistration(entry); }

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
        CONTROL_DETAILS     = 21,
        OPCODE_ITEM_DETAILS = 0x7506,
    };

    CNIFOpenMarketRegistrationSlot(const CNIFOpenMarketRegistrationSlot&);            // not defined
    CNIFOpenMarketRegistrationSlot& operator=(const CNIFOpenMarketRegistrationSlot&); // not defined

public:
    SMarketEntry            m_entryUnused;      // +0x348 constructed / destroyed only
    CNIFWnd*                m_pDetailsButton;   // +0x5A8 control 21 (ctor NULL)
    CNIFStatic*             m_pNumberLabel;     // +0x5AC control 10
    CNIFStatic*             m_pLevelLabel;      // +0x5B0 control 11
    CIFSlotWithHelpEx*      m_pItemSlotHost;    // +0x5B4 control 20
    SMarketEntry*           m_pEntry;           // +0x5B8 the shown page entry (ctor NULL)
    DWORD                   m_dwReserved5BC;    // +0x5BC
    CNIFStatic*             m_pNameLabel;       // +0x5C0 control 12
    CNIFStatic*             m_pQuantityLabel;   // +0x5C4 control 13
    CNIFStatic*             m_pPriceLabel;      // +0x5C8 control 14
    CNIFStatic*             m_pStateLabel;      // +0x5CC control 15
    int                     m_nSlotIndex;       // +0x5D0 (SetSlotIndex)
    BYTE                    m_bHasWaitingItem;  // +0x5D4 (ctor 0)
    BYTE                    m_bHasEntry;        // +0x5D5 (ctor 0)
    BYTE                    m_bSelected;        // +0x5D6 (ctor 0)
    BYTE                    m_bySourceSlot;     // +0x5D7 inventory slot of the waiting item
    __int64                 m_n64Price;         // +0x5D8 asking price of the waiting item (ctor 0)
    DWORD                   m_dwQuantity;       // +0x5E0 quantity of the waiting item (ctor 0)
    DWORD                   m_dwPad5E4;

};

C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_entryUnused)    == 0x348);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_pDetailsButton) == 0x5A8);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_pItemSlotHost)  == 0x5B4);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_pEntry)         == 0x5B8);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_pNameLabel)     == 0x5C0);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_pStateLabel)    == 0x5CC);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_nSlotIndex)     == 0x5D0);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_bHasWaitingItem)== 0x5D4);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_bySourceSlot)   == 0x5D7);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_n64Price)       == 0x5D8);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationSlot, m_dwQuantity)     == 0x5E0);
C_ASSERT(sizeof(CNIFOpenMarketRegistrationSlot) == 0x5E8);

// 0x00EE9158: the CNIFOpenMarketRegistrationSlot runtime-class record (defined in
// CNIFOpenMarketRegistrationSlot.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketRegistrationSlotRuntimeClass;
