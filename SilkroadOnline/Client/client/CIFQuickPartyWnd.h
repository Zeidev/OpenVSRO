#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFButton;
class CIFQuickPartySlot;

// CIFQuickPartyWnd (RTTI .?AVCIFQuickPartyWnd@@, IFQuickPartyWnd.cpp): the quick party bar, interface
// window 24. One CIFQuickPartySlot per other party member, stacked downwards and wrapping into a new
// column near the bottom of the screen; the slot of the selected target is framed, a far member's
// face gets a distance overlay, and slots dragged onto each other swap the members. A lock button
// (control 10, shown from three members on) fixes the slots in place. sizeof 0x388 (the factory
// CreateObject 0x6DB220 allocates 904 bytes). Runtime-class record 0xEEAE30 (deleter 0x6D95C0), base
// CIFWnd.
//
// Primary vtable 0xDA9674 (CIFWnd's 49 slots); overrides:
//   0 0x6D9E10 GetClassMetadataAddress   1 0x6D9E30 GetClassMetadataValue   2 0x6D9E70 ~CIFQuickPartyWnd
//   3 0x6D95F0 GetSharedDispatchMetadata 10 0x6DB290 OnCreate             12 0x6DB380 UpdateChildrenAndOrder
//  17 0x6D9600 DispatchInputTree        28 0x6DB5E0 DefaultReject
// Message map 0xDA961C (entries 0xEB94C0): control 10 -> OnLockButton (0x6DA9D0).
class CIFQuickPartyWnd : public CIFWnd
{
public:
    typedef LVector<CIFQuickPartySlot*>::Type SlotVector;

    enum
    {
        CONTROL_LOCK_BUTTON = 10,
        SLOT_WIDTH          = 122,
        SLOT_HEIGHT         = 40,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6D9E10): the CIFQuickPartyWnd runtime-class record (0xEEAE30).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6D9E30): the record's +0x0C dword (0xEEAE3C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6D9D50 (scalar deleting 0x6D9E70 frees through MemCacheFree): the lock
    // button is scheduled for deletion.
    virtual ~CIFQuickPartyWnd();
    // slot 3 (0x6D95F0): the message map 0xDA961C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6DB290): the slots for the party, the lock button (hidden, unlocked). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6DB380): the target's slot is framed; every slot's distance overlay follows the
    // member's distance; the lock button is shown from three members on. The base update is not called.
    virtual void UpdateChildrenAndOrder();
    // slot 17 (0x6D9600): the bar itself takes no input (0).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 28 (0x6DB5E0): a quick party slot dropped on another one swaps the two members. Always 1.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x6DAE00
    CIFQuickPartyWnd();

    // 0x6DB220: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFQuickPartyWnd* CreateObject();
    // 0x6D95C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuickPartyWnd* pObject);

    // --- message-map handler ---
    // 0x6DA9D0 (control 10): the lock toggles; every slot follows it.
    void OnLockButton();

    // 0x6DAE90: the slots follow the party: one per other member (created as needed, laid out from
    // the bar's corner), the rest deleted; no party: every slot is deleted.
    void RefreshQuickPartySlots();
    // 0x6DAA50: every slot is deleted and the lock button hidden.
    void RemoveAllSlots();
    // 0x6DAB10: the slot of the member dwPlayerId, NULL.
    CIFQuickPartySlot* FindSlotByPlayerId(DWORD dwPlayerId);
    // 0x6DA850: the slot nIndex, NULL past the last one.
    CIFQuickPartySlot* GetSlotAt(int nIndex);
    // 0x6DAB90: only the slot of the member dwPlayerId is framed.
    void SelectSlotByPlayerId(DWORD dwPlayerId);
    // 0x6DAC10: no slot is framed.
    void ClearSelection();
    // 0x6DB1A0: the slot of the party member whose character has the id dwGid is framed (none: no frame).
    void SelectTargetSlot(DWORD dwGid);
    // 0x6DA450: the lock state (the lock button follows).
    void SetMoveLocked(BYTE bLocked);

private:
    // 0x6DA110: a new slot window with the control id nSlotNumber (its slot number is nSlotNumber - 1).
    CIFQuickPartySlot* CreateSlot(int nSlotNumber);
    // 0x6DA210: the lock button's picture and tooltip follow the lock state.
    void RefreshLockButton();

public:
    SlotVector  m_vecSlots;         // +0x36C the slots, in party order
    DWORD       m_dwTargetGid;      // +0x37C the selected target (its slot is framed; 0 none)
    CIFButton*  m_pLockButton;      // +0x380 control 10
    BYTE        m_bMoveLocked;      // +0x384
    BYTE        m_pad385[3];        // +0x385

private:
    CIFQuickPartyWnd(const CIFQuickPartyWnd&);            // not defined
    CIFQuickPartyWnd& operator=(const CIFQuickPartyWnd&); // not defined
};

C_ASSERT(sizeof(CIFQuickPartyWnd) == 0x388);
C_ASSERT(offsetof(CIFQuickPartyWnd, m_vecSlots)    == 0x36C);
C_ASSERT(offsetof(CIFQuickPartyWnd, m_dwTargetGid) == 0x37C);
C_ASSERT(offsetof(CIFQuickPartyWnd, m_pLockButton) == 0x380);
C_ASSERT(offsetof(CIFQuickPartyWnd, m_bMoveLocked) == 0x384);

// 0x00EEAE30: the CIFQuickPartyWnd runtime-class record (defined in CIFQuickPartyWnd.cpp).
extern SGWndRuntimeClass g_CIFQuickPartyWndRuntimeClass;
