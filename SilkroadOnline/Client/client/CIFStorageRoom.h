#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFMainFrame.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFSpinButtonCtrl;
class CIFStatic;

// CIFStorageRoom (RTTI .?AVCIFStorageRoom@@, IFStorageRoom.cpp): the storage window "(resinfo\"
// ifstorageroom.txt): pages ("tabs", the spin control 13) of 30 item slots (controls 100..129) over
// the storage's items, the gold line (10) and the gold button (11, take gold out). The same class
// serves the NPC storage (interface window 19), the guild storage (145) and the storages of the
// other servers that the NPC window opens (control 82, one per server id). Items dropped on a slot
// are moved by item operation requests (CGInterface::SendItemMovePacket) or deposited through the
// inventory's dialog. sizeof 0x808 (the factory CreateObject 0x6CD820 allocates 2056 bytes).
// Runtime-class record 0xEEAD70 (registered at 0xD6CF20, deleter 0x6CBFB0), base CIFMainFrame.
//
// Primary vtable 0xDA89B4 (CIFMainFrame's 50 slots); overrides:
//   0 0x6CC690 GetClassMetadataAddress   1 0x6CC6B0 GetClassMetadataValue   2 0x6CC6C0 ~CIFStorageRoom
//   3 0x6CC000 GetSharedDispatchMetadata 10 0x6CC780 OnCreate             12 0x6CC030 UpdateChildrenAndOrder
//  13 0x6CC010 DispatchEnabledPhases    25 0x6CC6E0 OnDragBegin          28 0x6CD350 DefaultReject
//  43 0x6CC080 CloseWindow
// Secondary (CTextBoard, 0xDA896C): only slot 0 0x6CC6A0 (dtor thunk).
// Message map 0xDA8960 (entries 0xEB8F18, handlers filled by the dynamic initializer 0xD6CF30):
//   control 11 clicked -> OnGoldButtonClicked (0x6CC060), control 13 -> OnTabChanged (0x6CCF80).
class CIFStorageRoom : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6CC690): the CIFStorageRoom runtime-class record (0xEEAD70).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6CC6B0): the record's +0x0C dword (0xEEAD7C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6CC600 (scalar deleting 0x6CC6C0 frees through MemCacheFree).
    virtual ~CIFStorageRoom();
    // slot 3 (0x6CC000): the message map 0xDA8960.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6CC780): CIFMainFrame::OnCreate, the layout, the 30 slots (kind: the window's control
    // id, enabled, source index 0..29, empty). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6CC030): CIFWnd's update (the visibility is read and dropped).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6CC010): CIFFrame's frame drawing; returns the window's style bit 0x20.
    virtual int DispatchEnabledPhases();
    // slot 25 (0x6CC6E0): a slot (nParam) starts dragging: its page / index are kept and the drag
    // picture (window 99) takes its icon. 0 without a slot.
    virtual char OnDragBegin(INT_PTR nParam);
    // slot 28 (0x6CD350): pSource was dropped on the slot arg2: by its kind an inventory item is
    // deposited, a storage item moved inside the storage / between the servers' storages / inside the
    // guild storage. Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x6CC080): the storage (19) hides the server storages, the guild storage closes, any
    // other hides; while the interface keeps an NPC trade window the trade window closes. 1.
    virtual char CloseWindow();

public:
    // 0x6CD780
    CIFStorageRoom();

    // 0x6CD820: factory create entry of the runtime-class record: MemCacheAlloc(0x808) + ctor; NULL
    // when the allocation fails.
    static CIFStorageRoom* CreateObject();
    // 0x6CBFB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStorageRoom* pObject);

    // --- message-map handlers ---
    // 0x6CC060 (control 11): the inventory's gold withdraw dialog.
    void OnGoldButtonClicked();
    // 0x6CCF80 (control 13): the page of the spin control is shown.
    void OnTabChanged();

    // --- the items ---
    // 0x6CE720: the storage holds bySlotCount slots (pages of 30, the last one partial); new slots
    // get empty items. A smaller count asserts.
    char SetSlotCount(BYTE bySlotCount);
    // 0x6CDA30: copy pItem into the item nSlot of page nTab and show it when the page is shown.
    void SetItem(int nTab, int nSlot, CSOItem* pItem);
    // 0x6CCD00: the item nSlot of page nTab.
    CSOItem* GetItem(int nTab, int nSlot);
    // 0x6CCBF0: every item emptied, every slot cleared.
    void ClearAllSlots();
    // 0x6CCD60: the first empty slot (storage index) of page nTab; -1.
    int  FindEmptySlot(int nTab);
    // 0x6CCE10: nSlot when it is empty, else the first empty slot of its page (nSlot when full).
    unsigned int FindEmptySlotNear(unsigned int nSlot);
    // 0x6CD220: no item in the storage.
    char IsEmpty();
    // 0x6CCF00: the items whose reinforce charge ran out are refreshed (their slots on the page shown).
    void RefreshChangedItems();
    // 0x6CC470: the gold, shown thousands-grouped in its colour.
    void SetGold(__int64 n64Gold);
    // 0x6CC040: the storage data arrived (the window takes items).
    BYTE IsActive() const                     { return m_bActive; }
    // 0x6CC120: a single-server storage hides the gold line / button and the page controls (10, 11,
    // 12, 14).
    void HidePageControls();
    // 0x6CC190: pItem may be stored (bit 7 of its record's CanBorrow byte).
    char CanStoreItem(CSOItem* pItem);

    enum
    {
        SLOTS_PER_TAB        = 30,
        CONTROL_GOLD_TEXT    = 10,
        CONTROL_GOLD_BUTTON  = 11,
        CONTROL_12           = 12,
        CONTROL_TAB_SPIN     = 13,
        CONTROL_14           = 14,
        CONTROL_SLOT_BASE    = 100,
        // The windows of the class (their control ids are the slot kinds).
        WND_STORAGE          = 19,
        WND_SERVER_STORAGE   = 82,
        WND_GUILD_STORAGE    = 145,
    };

public:
    BYTE                     m_bActive;         // +0x7BC the storage data arrived (IsActive)
    BYTE                     pad7BD[3];
    __int64                  m_n64Gold;         // +0x7C0 the gold in the storage
    DWORD                    m_dwStorageNpcId;  // +0x7C8 the guild storage NPC (the selected object; the guild storage requests send it)
    CIFSpinButtonCtrl*       m_pTabSpin;        // +0x7CC control 13
    CIFSlotWithHelp**        m_ppSlots;         // +0x7D0 the 30 slot windows (operator new, freed by the dtor)
    CIFStatic*               m_pGoldText;       // +0x7D4 control 10
    CIFWnd*                  m_pGoldButton;     // +0x7D8 control 11
    int                      m_nDragTab;        // +0x7DC the page the dragged item came from ("DraggedPage")
    int                      m_nDragSlot;       // +0x7E0 its slot on that page
    int                      m_nCurTab;         // +0x7E4 the page shown ("StorageRoomPage")
    BYTE                     m_by7E8;           // +0x7E8 (1; not read)
    BYTE                     pad7E9;
    WORD                     m_wServerId;       // +0x7EA the server of a server storage (CIF_NPCWindow; -1)
    int                      m_nSlotCount;      // +0x7EC the slots
    int                      m_nTabCount;       // +0x7F0 the pages
    int                      m_nLastTabSlots;   // +0x7F4 the slots of a partial last page (0: full)
    LVector<CSOItem>::Type   m_vecItems;        // +0x7F8 one item per slot

private:
    CIFStorageRoom(const CIFStorageRoom&);            // not defined
    CIFStorageRoom& operator=(const CIFStorageRoom&); // not defined
};

C_ASSERT(sizeof(CIFStorageRoom) == 0x808);
C_ASSERT(offsetof(CIFStorageRoom, m_bActive)     == 0x7BC);
C_ASSERT(offsetof(CIFStorageRoom, m_n64Gold)     == 0x7C0);
C_ASSERT(offsetof(CIFStorageRoom, m_pTabSpin)    == 0x7CC);
C_ASSERT(offsetof(CIFStorageRoom, m_ppSlots)     == 0x7D0);
C_ASSERT(offsetof(CIFStorageRoom, m_pGoldText)   == 0x7D4);
C_ASSERT(offsetof(CIFStorageRoom, m_nDragTab)    == 0x7DC);
C_ASSERT(offsetof(CIFStorageRoom, m_nCurTab)     == 0x7E4);
C_ASSERT(offsetof(CIFStorageRoom, m_wServerId)   == 0x7EA);
C_ASSERT(offsetof(CIFStorageRoom, m_nSlotCount)  == 0x7EC);
C_ASSERT(offsetof(CIFStorageRoom, m_vecItems)    == 0x7F8);

// 0x00EEAD70: the CIFStorageRoom runtime-class record (defined in CIFStorageRoom.cpp).
extern SGWndRuntimeClass g_CIFStorageRoomRuntimeClass;
