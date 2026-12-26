#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CSOItem;
class CSOPackageItem;
class CIFSlotWithHelp;
class CIFSelectableArea;
class CIFStatic;
class CIFMessageBox;

// CIFInventory (RTTI .?AVCIFInventory@@, IFInventory.cpp): the inventory panel of the main popup
// (resinfo\ifinventory.txt): pages ("tabs") of 32 item slots (4 x 8, slot kind 70) - the first tab and
// up to two extension tabs - and the gold line (control 10). The inventory keeps one CSOItem per slot;
// the packets fill them through RefreshSlot. Items dropped on a slot are moved, sold, bought, stored or
// put on a stall through the item dialog (a CIFMessageBox store layout); its answer comes back as
// command 0x8074 (OnItemDialogResult) or 0x8076 (OnSplitStackConfirmed). sizeof 0x3F0 (the factory
// CreateObject 0x6B6590 allocates 1008 bytes). Runtime-class record 0xEEA7C8 (registered at 0xD6C6C0,
// deleter 0x6AEE90), base CIFWnd.
//
// Primary vtable 0xDA775C (CIFWnd's 49 slots); overrides:
//   0 0x6B5860 GetClassMetadataAddress   1 0x6B5880 GetClassMetadataValue   2 0x6B6600 ~CIFInventory
//   3 0x6AEF10 GetSharedDispatchMetadata 4 0x6AF4E0 ReturnMinusOneForArgument (tab ids)
//  10 0x6B2440 OnCreate                 12 0x6AF5B0 UpdateChildrenAndOrder 28 0x6B5B80 DefaultReject
// Secondary (CTextBoard, 0xDA7714): only slot 0 0x6B5870 (dtor thunk).
// Message map 0xDA7650 (entries 0xEB8470.., filled by the dynamic initializer 0xD6C6D0):
//   80 OnTabClicked (0x6B45B0, the tabs 80.. share id 80)   11 OnGoldButtonClicked (0x6B2E10)
//   0x8074 OnItemDialogResult (0x6B4610)                    0x8076 OnSplitStackConfirmed (0x6B62D0)
class CIFInventory : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6B5860): the CIFInventory runtime-class record (0xEEA7C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6B5880): the record's +0x0C dword (0xEEA7D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6B5890 (scalar deleting 0x6B6600 frees through MemCacheFree).
    virtual ~CIFInventory();
    // slot 3 (0x6AEF10): the message map 0xDA7650.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6AF4E0): the tab ids 80 .. 80 + tabs - 1 share the message-map id 80; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6B2440): the layout, the gold line (10, owned by this window) and control 11. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6AF5B0): a selected slot is released unless the forced cursor is 166; then CIFWnd's.
    virtual void UpdateChildrenAndOrder();
    // slot 28 (0x6B5B80): pSource was dropped on the inventory slot arg2: by the kind of its window the
    // item is moved in, bought, taken out of a storage, sold back from a stall ... Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x6B5770
    CIFInventory();

    // 0x6B6590: factory create entry of the runtime-class record: MemCacheAlloc(0x3F0) + ctor; NULL
    // when the allocation fails.
    static CIFInventory* CreateObject();
    // 0x6AEE90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFInventory* pObject);

    // --- the item list ---
    // 0x6B6620 (CICPlayer, the character data): rebuild the panel for byInventorySize slots (one tab
    // per 32, 3 at most): every item reset, the tabs and slots created again (slots past the size show
    // pt_block, disabled), one empty CSOItem per slot, and the gold n64Gold.
    void      InitializeInventory(BYTE byInventorySize, __int64 n64Gold);
    // 0x6B7020 (the inventory extension packet): grow to bySlotCount slots (at most 99): new tabs and
    // slots, the new slots get an empty item and are enabled; then the item mall inventory follows.
    void      SetSlotCount(BYTE bySlotCount);
    // 0x6B7770: copy pItem into the inventory item nSlot (-1: the first empty one) and show it; a COS
    // summon scroll also loads its COS records; the item mall and Ghacha windows follow.
    void      RefreshSlot(int nSlot, CSOItem* pItem);
    // 0x6B8020: every item reset, then the items the player keeps until the panel exists
    // (CICPlayer::m_mapTempInvenItem) are shown and that list is emptied.
    void      RefreshInventory();
    // 0x6B03A0: the gold amount, shown thousands-grouped in its colour.
    void      SetGold(__int64 n64Gold);
    // 0x6AF600: the slots of the inventory (the item list's size).
    BYTE      GetItemListSize() const        { return (BYTE)m_vecItems.size(); }
    // 0x6AF5E0 (inlined): the tabs.
    int       GetTabCount() const            { return (int)m_vecTabs.size(); }
    // 0x6AF620 (inlined): the slot windows.
    int       GetSlotCount() const           { return (int)m_vecSlots.size(); }
    // 0x6B3E50: the item of slot nSlot, NULL out of range.
    CSOItem*  GetItemAt(int nSlot);
    // 0x6B3EA0: the slot window nSlot, NULL out of range.
    CIFSlotWithHelp* GetSlotWnd(int nSlot);
    // 0x6B6050: the repair cost of every repairable equipment item (not the 1/3/5 and 1/3/12 kinds).
    int       SumRepairCost();
    // 0x6B6130: the stack count of all items of the record dwRefItemId.
    int       CountItemQuantity(DWORD dwRefItemId);
    // 0x6B61B0: the item that summons the COS dwCosUniqueId; NULL.
    CSOItem*  FindItemByCosUniqueId(DWORD dwCosUniqueId);
    // 0x6B6230: the empty slots.
    int       CountEmptySlots();
    // 0x6B6280: the first empty slot, -1 when full.
    int       FindFirstEmptySlotIndex();
    // 0x6B43E0 (CCOSDataMgr, a job / trade COS): the summon item of slot nSlot learns its COS.
    void      SetPetItemInfo(int nSlot, DWORD dwCosUniqueId, DWORD dwCosRefObjId, LWString strName);

    // --- the slot windows ---
    // 0x6B3D00: show tab byTab (its 32 slots) and select its tab button.
    void      SetCurrentTab(BYTE byTab);
    // 0x6B3DF0: every slot's tooltip context.
    void      SetSlotTooltipContext(int nContext);
    // 0x6B3F00 / 0x6B3F40: slot nSlot / every slot takes items (CIFSlotWithHelp::m_bSlotEnabled).
    void      SetSlotEnabled(int nSlot, BYTE bEnabled);
    void      SetAllSlotsEnabled(BYTE bEnabled);
    // 0x6B4390: the slot state of slot nSlot (only while it has an item).
    void      ApplySlotStateAt(int nSlot, BYTE byState);
    // 0x6B44A0 / 0x6B44D0 / 0x6B4500: the flash timers of slot nSlot.
    void      FlashSlot1(int nSlot);
    void      FlashSlot2(int nSlot);
    void      StartSlotTimer5(int nSlot);
    // 0x6B4530: the slots of the items whose reinforce charge ran out are refreshed.
    void      RefreshChangedItems();
    // 0x6AEF90 / 0x6AEF80 (inlined): the selected slot (-1 none).
    int       GetSelectedSlot() const        { return m_nSelectedSlot; }
    void      SetSelectedSlot(int nSlot)     { m_nSelectedSlot = nSlot; }

    // --- the item dialog (the CIFMessageBox store layouts) ---
    // 0x6B0520: the buy-back of a sold item (pItem of the store's sold slot pSlot).
    void      OpenBuybackDialog(CSOItem* pItem, CIFSlotWithHelp* pSlot);
    // 0x6B07D0 (the store 0x6D....): an inventory slot dropped on the store: sell it.
    void      OpenSellDialog(CIFSlotWithHelp* pSlot, int nSlotKind);
    // 0x6B0E90: an inventory slot pSlot dropped on the storage slot pTarget (storage 19 or guild 145).
    void      OpenStorageDepositDialog(CIFSlotWithHelp* pSlot, CIFSlotWithHelp* pTarget);
    // 0x6B15B0: a storage slot pSlot dropped on the inventory slot pTarget.
    void      OpenStorageWithdrawDialog(CIFSlotWithHelp* pSlot, CIFSlotWithHelp* pTarget);
    // 0x6B1980 (CIFExchange): an inventory slot dropped on the exchange window.
    void      OpenExchangeDialog(CIFSlotWithHelp* pSlot, int nUnused);
    // 0x6B1CE0 (CIFStall): an inventory slot dropped on the stall row byRow: its price and quantity.
    void      OpenStallSellDialog(CIFSlotWithHelp* pSlot, int nUnused, BYTE byRow);
    // 0x6B2070: a stall slot of another player dropped on the inventory: buy it.
    void      OpenStallBuyDialog(CIFSlotWithHelp* pSlot);
    // 0x6B2620 / 0x6B2800 / 0x6B29F0 / 0x6B2C30: the gold amount dialog: drop gold (at most 100 000 000),
    // deposit it in the (guild) storage / take it out (1 000 000 000), give it in the exchange.
    void      OpenGoldDropDialog();
    void      OpenGoldDepositDialog();
    void      OpenGoldWithdrawDialog();
    void      OpenExchangeGoldDialog();
    // 0x6B3FA0: split the stack of slot nSlot (a pet scroll: its COS's count).
    void      OpenSplitStackDialog(int nSlot);
    // 0x6B2570 (also CIFSlotWithHelpForPackage): a specialty package of the store dropped on the
    // inventory: remember it and ask (ShowBuyConfirmation).
    void      PreparePackagePurchase(CGWnd* pPackageSlot, int nSlotKind);
    // 0x6B24C0: show (load "ConfirmBuy", control 400) or remove the purchase question.
    void      ShowBuyConfirmation(bool bShow);
    // 0x6AEFA0: remember the guild storage window (145).
    void      CacheGuildStorageWnd();

    // --- message-map handlers ---
    // 0x6B45B0 (id 80): the tab of the clicked tab button.
    void      OnTabClicked();
    // 0x6B2E10 (id 11): the gold button: the deposit dialog while the storage is open, else the drop
    // dialog (not while the exchange or a stall is shown, nor in state m_by7B5).
    void      OnGoldButtonClicked();
    // 0x6B4610 (0x8074): the item dialog closed: "ok" with a quantity sends the move / gold request of
    // its message type. The dialog is deleted.
    int       OnItemDialogResult(CIFMessageBox* pBox, int nResult);
    // 0x6B62D0 (0x8076): the split dialog closed: "ok" moves the split part to the first empty slot.
    int       OnSplitStackConfirmed(CIFMessageBox* pBox, int nResult);

    enum
    {
        SLOTS_PER_TAB      = 32,
        SLOTS_PER_ROW      = 4,
        TAB_COUNT_MAX      = 3,     // MAX_INVENTORY_TAB_NUM
        SLOT_COUNT_MAX     = 99
    };
    enum
    {
        CONTROL_GOLD_TEXT    = 10,
        CONTROL_GOLD_BUTTON  = 11,
        CONTROL_TAB_BASE     = 80,
        CONTROL_SLOT_BASE    = 100,
        CONTROL_CONFIRM_BUY  = 400
    };

private:
    // 0x6AF530: a new item dialog (CIFMessageBox 308 x 148 in the main popup), centred.
    void      CreateItemDialog();
public:   // CGInterface closes it
    // 0x6AEF20: delete the item dialog.
    void      DestroyItemDialog();
private:
    // The tab button nTab (inlined in InitializeInventory / SetSlotCount): the first tab is a long tab
    // (selected), the extension tabs short ones; NULL when the window could not be created.
    CIFSelectableArea* CreateTab(int nTab);
    // The slot window nSlot at its place on its tab (inlined there too); bBlocked shows pt_block.
    CIFSlotWithHelp*   CreateSlot(int nSlot, bool bBlocked);
    // The item dialog's icon: the picture of pItem's record.
    void      SetDialogItem(CSOItem* pItem);

public:
    CIFWnd*                       m_pNpcStoreWnd;    // +0x36C the NPC store window (15; CGInterface hands it over)
    CIFWnd*                       m_pStorageRoom;    // +0x370 the storage window (19) the deposit reads
    DWORD                         m_dw374;           // +0x374
    __int64                       m_n64Gold;         // +0x378 SetGold
    int                           m_nSelectedSlot;   // +0x380 (ctor -1)
    int                           m_nSplitSlot;      // +0x384 the slot of the split dialog (ctor -1)
    CIFStatic*                    m_pGoldText;       // +0x388 control 10
    DWORD                         m_dw38C;           // +0x38C
    CIFMessageBox*                m_pItemDialog;     // +0x390 CreateItemDialog
    BYTE                          m_bItemDialogOpen; // +0x394
    BYTE                          m_ab395[3];        // +0x395
    CIFWnd*                       m_pGoldButton;     // +0x398 control 11
    LVector<CSOItem*>::Type       m_vecItems;        // +0x39C one per slot (MemCacheAlloc, owned)
    LVector<CIFSlotWithHelp*>::Type m_vecSlots;      // +0x3AC controls 100 ..
    LVector<CIFSelectableArea*>::Type m_vecTabs;     // +0x3BC controls 80 ..
    BYTE                          m_byCurTab;        // +0x3CC SetCurrentTab
    BYTE                          m_ab3CD[3];        // +0x3CD
    CIFWnd*                       m_pGuildStorage;   // +0x3D0 CacheGuildStorageWnd (window 145)
    CSOPackageItem*               m_pPurchasePackage;   // +0x3D4 PreparePackagePurchase: the package
    WORD                          m_wPurchaseShopGroup; // +0x3D8 the store's shop group
    WORD                          m_w3DA;            // +0x3DA
    int                           m_nPurchasePage;   // +0x3DC the store page
    int                           m_nPurchaseTab;    // +0x3E0 the store's shop tab
    int                           m_nPurchaseIndex;  // +0x3E4 the package's slot number on its page
    int                           m_nPurchasePackageIndex;   // +0x3E8 CIFStoreForPackage::FindPackageIndex
    DWORD                         m_dw3EC;           // +0x3EC

private:
    CIFInventory(const CIFInventory&);            // not defined
    CIFInventory& operator=(const CIFInventory&); // not defined
};

C_ASSERT(sizeof(CIFInventory) == 0x3F0);
C_ASSERT(offsetof(CIFInventory, m_pNpcStoreWnd)        == 0x36C);
C_ASSERT(offsetof(CIFInventory, m_pStorageRoom)        == 0x370);
C_ASSERT(offsetof(CIFInventory, m_n64Gold)             == 0x378);
C_ASSERT(offsetof(CIFInventory, m_nSelectedSlot)       == 0x380);
C_ASSERT(offsetof(CIFInventory, m_nSplitSlot)          == 0x384);
C_ASSERT(offsetof(CIFInventory, m_pGoldText)           == 0x388);
C_ASSERT(offsetof(CIFInventory, m_pItemDialog)         == 0x390);
C_ASSERT(offsetof(CIFInventory, m_bItemDialogOpen)     == 0x394);
C_ASSERT(offsetof(CIFInventory, m_pGoldButton)         == 0x398);
C_ASSERT(offsetof(CIFInventory, m_vecItems)            == 0x39C);
C_ASSERT(offsetof(CIFInventory, m_vecSlots)            == 0x3AC);
C_ASSERT(offsetof(CIFInventory, m_vecTabs)             == 0x3BC);
C_ASSERT(offsetof(CIFInventory, m_byCurTab)            == 0x3CC);
C_ASSERT(offsetof(CIFInventory, m_pGuildStorage)       == 0x3D0);
C_ASSERT(offsetof(CIFInventory, m_pPurchasePackage)    == 0x3D4);
C_ASSERT(offsetof(CIFInventory, m_wPurchaseShopGroup)  == 0x3D8);
C_ASSERT(offsetof(CIFInventory, m_nPurchasePage)       == 0x3DC);
C_ASSERT(offsetof(CIFInventory, m_nPurchaseTab)        == 0x3E0);
C_ASSERT(offsetof(CIFInventory, m_nPurchaseIndex)      == 0x3E4);
C_ASSERT(offsetof(CIFInventory, m_nPurchasePackageIndex) == 0x3E8);
C_ASSERT(offsetof(CIFInventory, m_dw3EC)               == 0x3EC);

// 0x00EEA7C8: the CIFInventory runtime-class record (defined in CIFInventory.cpp).
extern SGWndRuntimeClass g_CIFInventoryRuntimeClass;
