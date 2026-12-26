#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFWnd.h"
#include "SMarketEntry.h"

struct SGWndRuntimeClass;
class CNIFOpenMarketRegistrationSlot;
class CNIFOpenMarketRegistrationPriceMsgBox;
class CNIFOpenMarketRegistrationCancelMsgBox;
class CNIFOpenMarketRegistrationConfirmationMsgBox;
class CNIFButton;
class CNIFStatic;
class CNIFPageManager;
class CIFSlotWithHelp;
class CSOItem;
class CMsgStreamBuffer;

// CNIFOpenMarketRegistrationWnd (RTTI .?AVCNIFOpenMarketRegistrationWnd@@, sriflib): the registration
// page of the open market (CNIFOpenMarket control 192): the local player's registrations, 10 per page
// (rows CNIFOpenMarketRegistrationSlot, 110 .. 119), sortable by five columns, the inventory gold
// and the total deposit. Inventory items dropped on a free row become waiting items (after the price
// box, NIF 194); "register" sends them (the confirmation box NIF 196, request 0x7508); "cancel" asks
// (NIF 195) and drops waiting items or withdraws registrations (request 0x7509). The market packet
// handlers fill and update the pages. sizeof 0x440 (the factory CreateObject 0x5E7750 allocates
// 1088 bytes). Runtime-class record 0xEE8BB0 (registered at 0xD68AF0, deleter 0x5DC920), base CNIFWnd.
//
// Primary vtable 0xD95274 (CNIFWnd's layout); overrides:
//   0 0x5E4EB0 GetClassMetadataAddress   1 0x5E4ED0 GetClassMetadataValue
//   2 0x5E4EE0 ~CNIFOpenMarketRegistrationWnd   3 0x5DC9F0 GetSharedDispatchMetadata
//   4 0x5DCA00 ReturnMinusOneForArgument   10 0x5DCA20 OnCreate   28 0x5E3FF0 DefaultReject
// Secondary (CNIFTextBoard): only the destructor thunk (0x5E4EC0).
// Message map 0xD94BB8 (entries stored by the dynamic initializer 0xD68B20): OnBindControls
// (0x5DF180), OnSortClicked (0x5E69F0, six entries), OnPageChanged (0x5E6A30), OnRowClicked
// (0x5E17A0, the row id 110), OnRegisterClicked (0x5E34C0), OnCancelClicked (0x5DFAD0).
class CNIFOpenMarketRegistrationWnd : public CNIFWnd
{
public:
    enum
    {
        SLOT_COUNT      = 10,   // rows (entries per page)
        SORT_KEY_COUNT  = 5,    // sort buttons, keys 1 .. 5
    };

    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5E4EB0): the CNIFOpenMarketRegistrationWnd runtime-class record (0xEE8BB0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5E4ED0): the record's +0x0C dword (0xEE8BBC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5E4D10 (scalar deleting 0x5E4EE0 frees through MemCacheFree).
    virtual ~CNIFOpenMarketRegistrationWnd();
    // slot 3 (0x5DC9F0): the message map 0xD94BB8.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x5DCA00): the row ids (110 .. 119) share the message-map id 110; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x5DCA20): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);
    // slot 28 (0x5E3FF0): an item dropped on a registration row (arg2, from the row's own slot 28)
    // opens the price box for that row (OpenRegistrationDialog). 1.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x5E74B0
    CNIFOpenMarketRegistrationWnd();

    // 0x5E7750: factory create entry of the runtime-class record: MemCacheAlloc(0x440) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketRegistrationWnd* CreateObject();
    // 0x5DC920: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketRegistrationWnd* pObject);

    // --- message-map handlers ---
    // 0x5DF180: the sort buttons (40, 41, 43, 44, 45 of group 121), the page control (61, 4 pages of 1,
    // hidden), the gold label (6/71/26) and the total label (6/70/25), the gold, the owner, the ten
    // rows (110 .. 119, indices 0 .. 9) emptied. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5E69F0: a sort button (the sender) was clicked: refresh the page sorted by its key (1 .. 5).
    void OnSortClicked();
    // 0x5E6A30: the page control moved to page pInfo[3]: show it; a later page than the filled ones
    // is refused ("UIIT_STT_OPEN_MARKET_ENTER_PAGE_ERROR"); a page past the last shows nothing.
    void OnPageChanged(const int* pInfo, const void* pArgument);
    // 0x5E17A0: a row was clicked: it becomes the selected row (when it shows something); clicking
    // the selected row deselects it.
    void OnRowClicked();
    // 0x5E34C0: "register": unless the enchant window is open, the confirmation box (NIF 196) shows the
    // fee of the waiting items (1 % of every price of at least 1 000 000).
    void OnRegisterClicked();
    // 0x5DFAD0: "cancel": the cancel box (NIF 195) asks for the selected row (registration: mode 3,
    // waiting item: mode 4) or, without a selection, for every waiting item (mode 1) or every
    // registration (mode 2).
    void OnCancelClicked();

    // --- members (also called by the market packet handlers, the boxes and CNIFOpenMarket) ---
    // 0x5DCA70: every row drops its waiting item.
    void ResetWaitingItems();
    // 0x5DDBD0: every row drops its waiting item (twice); the inventory slots are enabled again.
    void ResetRows();
    // 0x5DEC30: the gold label: the inventory gold (digit groups of 3) and "UIIT_STT_GOLD", in its
    // gold colour.
    void UpdateGold();
    // 0x5DF2A0 (CNIFOpenMarketRegistrationCancelMsgBox::OnConfirmClicked): carry out the cancel
    // question byMode (CNIFOpenMarketRegistrationCancelMsgBox::MODE_*); the gold is refreshed.
    void ExecuteEnterCancelAction(BYTE byMode);
    // 0x5E1830: every row shows nothing (waiting items go back to the inventory); no row is selected.
    void ClearRows();
    // 0x5E1920: row nRow holds the waiting item pItem at the price n64Price.
    void SetWaitingRow(int nRow, __int64 n64Price, CSOItem* pItem);
    // 0x5E19C0 (the market packet handler 0x89AB50): a registration's item changed: read it from pMsg
    // into the entry shown by its row and show the row again.
    void UpdateEntryItem(CMsgStreamBuffer* pMsg);
    // 0x5E3100: the first row after the current page's entries that does not hold a waiting item
    // (10 when every row is taken).
    int  GetFirstFreeRow();
    // 0x5E31B0 (CNIFOpenMarketRegistrationPriceMsgBox::OnConfirmClicked): the item of pSource becomes
    // a waiting item of the first free row at n64Price; its inventory slot is disabled.
    void RegisterDraggedItem(CIFSlotWithHelp* pSource, __int64 n64Price);
    // 0x5E3300: an inventory item dropped on row nRow: checked (owner, free row, a tradable inventory
    // item, no cash item, no waiting item in the row) and shown in the price box (NIF 194). FALSE only
    // when the window belongs to another character.
    bool OpenRegistrationDialog(CIFSlotWithHelp* pSource, int nRow);
    // 0x5E36A0 (CNIFOpenMarketRegistrationConfirmationMsgBox::OnConfirmClicked): request 0x7508 with
    // every waiting item (inventory slot, quantity, item id, type group, price); the gold is refreshed.
    void SendRegistrations();
    // 0x5E3980 (the market packet handler): the registration info.dwId takes the item id, state,
    // commission and expiry time of info.
    void UpdateEntry(SMarketEntry info);
    // 0x5E3AE0 (CNIFOpenMarket::ShowRegistrationPage): the total of the deposits of all pages (label
    // 6/70/25).
    void UpdateTotalDepositText();
    // 0x5E3CA0: count the entries of all pages into m_byEntryCount; that count.
    BYTE RecountEntries();
    // 0x5E4030 (CNIFOpenMarketRegistrationSlot::OnBindControls): a row registers; the row vector is
    // rebuilt from the registration list.
    void RegisterSlot(CNIFOpenMarketRegistrationSlot* pSlot);
    // 0x5E43C0: m_vecSortedEntries = the current page by key byKey (1 row number, 2 byReserved49, 3
    // item name, 4 quantity, 5 price), ascending, or descending when the key repeats the last one.
    void SortEntries(BYTE byKey);
    // 0x5E55A0 (the market packet handler): the registration info.dwId was sold / expired: it moves
    // to the settlement page (as the next balance row).
    void MoveEntryToBalance(SMarketEntry info);
    // 0x5E6360 (the market packet handler): append a copy of entry, numbered dwRowNumber, to page
    // (dwRowNumber - 1) / 10; the first row with a waiting item gives it its price and quantity.
    void AddEntry(SMarketEntry entry, DWORD dwRowNumber);
    // 0x5E64B0: fill the current page up again from the pages after it (one entry per page moves one
    // page back).
    void CompactPages();
    // 0x5E6850: the rows show the current page m_byCurrentPage (renumbered), sorted by key bySortKey
    // (0: as added).
    void RefreshPage(BYTE bySortKey);
    // 0x5E6B90 (CGInterface::ShowOpenMarketWindow): back to the first page.
    void ResetPages();
    // 0x5E6CE0 (the market packet handler): byCount / 10 pages, the first one shown, the page control
    // visible.
    void SetEntryCount(BYTE byCount);
    // 0x5E6EA0 (the market packet handler): a registration was withdrawn: its item (read from pMsg)
    // goes back to the inventory slot read with it, the entry leaves its page.
    void OnEntryRemoved(CMsgStreamBuffer* pMsg);
    // 0x5E77F0 (the market packet handler): byPageCount pages.
    void ResizePages(BYTE byPageCount);
    // 0x5D3990 (inlined into CNIFOpenMarketAlramWnd::RebuildMarketLists): a copy of the pages.
    LVector<MarketPage>::Type GetPages() const      { return m_vecPages; }
    // 0x5DCA50 (inlined)
    BYTE IsRegistrationLocked() const               { return m_bRegistrationLocked; }

private:
    enum
    {
        CONTROL_SORT_GROUP      = 121,
        CONTROL_PAGES           = 61,
        CONTROL_INFO_GROUP      = 6,
        CONTROL_GOLD_GROUP      = 71,   // in group 6
        CONTROL_GOLD            = 26,   // in group 71
        CONTROL_TOTAL_GROUP     = 70,   // in group 6
        CONTROL_TOTAL           = 25,   // in group 70
        CONTROL_FIRST_ROW       = 110,  // rows 110 .. 119
        NIF_OPEN_MARKET_WND     = 190,
        NIF_PRICE_BOX           = 194,
        NIF_CANCEL_BOX          = 195,
        NIF_CONFIRM_BOX         = 196,
        NIF_ENCHANT             = 168,
        SLOT_KIND_INVENTORY     = 70,
        INVENTORY_SLOT_OFFSET   = 13,   // inventory slot = item slot - 13
        OPCODE_REGISTER         = 0x7508,
        OPCODE_CANCEL           = 0x7509,
        FEE_MIN_PRICE           = 1000000,
        FEE_DIVISOR             = 100,
    };

    CNIFOpenMarketRegistrationWnd(const CNIFOpenMarketRegistrationWnd&);            // not defined
    CNIFOpenMarketRegistrationWnd& operator=(const CNIFOpenMarketRegistrationWnd&); // not defined

public:
    DWORD                                           m_dwReserved348;    // +0x348 (no access)
    LVector<void*>::Type                            m_vecUnused34C;     // +0x34C (no access but the destructor)
    LVector<void*>::Type                            m_vecUnused35C;     // +0x35C (no access but the destructor)
    LVector<CNIFOpenMarketRegistrationSlot*>::Type  m_vecSlots;         // +0x36C the rows (rebuilt by RegisterSlot)
    LList<CNIFOpenMarketRegistrationSlot*>::Type    m_listSlots;        // +0x37C the rows last registered first
    MarketPage*                                     m_pCurrentPage;     // +0x388 the page last walked
    LVector<MarketPage>::Type                       m_vecPages;         // +0x38C the pages
    LVector<BYTE>::Type                             m_vecUnused39C;     // +0x39C (no access but the destructor)
    LVector<SMarketEntry*>::Type                    m_vecSortedEntries; // +0x3AC the current page sorted (SortEntries)
    CNIFOpenMarketRegistrationSlot*                 m_pSelectedSlot;    // +0x3BC
    CNIFStatic*                                     m_pGoldLabel;       // +0x3C0 control 6/71/26
    DWORD                                           m_dwReserved3C4;    // +0x3C4
    CNIFStatic*                                     m_pTotalLabel;      // +0x3C8 control 6/70/25
    CNIFPageManager*                                m_pPageManager;     // +0x3CC control 61
    DWORD                                           m_dwReserved3D0;    // +0x3D0 OnBindControls: 0
    CNIFButton*                                     m_apSortButtons[SORT_KEY_COUNT];  // +0x3D4 keys 1 .. 5
    CNIFOpenMarketRegistrationPriceMsgBox*          m_pPriceBox;        // +0x3E8 NIF 194 (ctor NULL)
    CNIFOpenMarketRegistrationCancelMsgBox*         m_pCancelBox;       // +0x3EC NIF 195 (ctor NULL)
    CNIFOpenMarketRegistrationConfirmationMsgBox*   m_pConfirmBox;      // +0x3F0 NIF 196 (ctor NULL)
    BYTE                                            m_byEntryCount;     // +0x3F4 (RecountEntries)
    BYTE                                            m_abyPad3F5[3];
    DWORD                                           m_dwOwnerGID;       // +0x3F8 the local player when bound
    BYTE                                            m_byCurrentPage;    // +0x3FC (ctor 0)
    BYTE                                            m_byLastSortKey;    // +0x3FD 0 after a reversed sort
    BYTE                                            m_byPageCount;      // +0x3FE (ctor 0)
    BYTE                                            m_abyPad3FF[6];
    BYTE                                            m_bRegistrationLocked; // +0x405 (ctor 0) drops are refused
    BYTE                                            m_abyPad406[2];
    __int64                                         m_n64TotalDeposit;  // +0x408 (UpdateTotalDepositText)
    CNIFOpenMarketRegistrationSlot*                 m_apRows[SLOT_COUNT]; // +0x410 controls 110 .. 119
    DWORD                                           m_adwReserved438[2];// +0x438
};

C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_vecSlots)            == 0x36C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_listSlots)           == 0x37C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_pCurrentPage)        == 0x388);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_vecPages)            == 0x38C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_vecSortedEntries)    == 0x3AC);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_pSelectedSlot)       == 0x3BC);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_pTotalLabel)         == 0x3C8);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_apSortButtons)       == 0x3D4);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_pPriceBox)           == 0x3E8);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_byEntryCount)        == 0x3F4);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_dwOwnerGID)          == 0x3F8);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_byCurrentPage)       == 0x3FC);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_byPageCount)         == 0x3FE);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_bRegistrationLocked) == 0x405);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_n64TotalDeposit)     == 0x408);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationWnd, m_apRows)              == 0x410);
C_ASSERT(sizeof(CNIFOpenMarketRegistrationWnd) == 0x440);

// 0x00EE8BB0: the CNIFOpenMarketRegistrationWnd runtime-class record (defined in
// CNIFOpenMarketRegistrationWnd.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketRegistrationWndRuntimeClass;
