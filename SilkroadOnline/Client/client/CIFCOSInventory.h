#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFStatic;
class CIFMessageBox;
class CIFSpinButtonCtrl;
class CSOItem;

// CIFCOSInventory (RTTI .?AVCIFCOSInventory@@, IFCOSInventory.cpp): the item window of a pet (COS) -
// a grid of 7 x 4 item slots (slot kind 122) over the COS's pages of 28 (resinfo\ifcosinventory.txt), a
// page label and a page spinner. Slots past the COS's slot count show the pt_block picture. For a
// trade pet (COS type 1, the specialty goods carrier) the layout section "TradeInfo" adds the total
// value of the carried goods and the five trade grade stars, and the "sell all" button sells the
// goods one stack at a time to the open specialty store (the next sale starts when the server answers
// the previous one; a 5 s timer gives up). sizeof 0x870 (the factory CreateObject 0x7A6D40 allocates
// 2160 bytes). Runtime-class record 0xEEC0C8 (registered at 0xD71460, deleter 0x7A6730), base CIFFrame.
//
// Primary vtable 0xDBAE3C (CIFFrame's 50 slots); overrides:
//   0 0x7A6800 GetClassMetadataAddress   1 0x7A6D30 GetClassMetadataValue   2 0x7A6DB0 ~CIFCOSInventory
//   3 0x7A6750 GetSharedDispatchMetadata 5 0x7A6DD0 OnTimer                10 0x7A7450 OnCreate
//  28 0x7A7780 DefaultReject (an item dropped on a slot)
// Secondary (CTextBoard, 0xDBADF4): only slot 0 0x7A6D20 (dtor thunk).
// Message map 0xDBADE4 (entries 0xEBE680.., filled by the dynamic initializer 0xD71470):
//   0x8074 OnQuantityBoxResult (0x7A6AF0)        0x8076 OnQuantityToInventoryResult (0x7A6C40)
//   0x8077 OnSimpleMsgBoxResult (0x7A7600)       1 OnPageChanged (0x7A8050)   1 OnSellAllClicked (0x7A79F0)
class CIFCOSInventory : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x7A6800): the CIFCOSInventory runtime-class record (0xEEC0C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A6D30): the record's +0x0C dword (0xEEC0D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A6810 (scalar deleting 0x7A6DB0 frees through MemCacheFree).
    virtual ~CIFCOSInventory();
    // slot 3 (0x7A6750): the message map 0xDBADE4.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x7A6DD0): timer 1 (no answer to a sale for 5 s) ends the sell-all.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7A7450): CIFFrame's, the layout, the page label (6) and the 28 slots laid out 7 per
    // row (32 x 32, 36 apart) from the place of control 15. AL=1.
    virtual char OnCreate(int nParam);
    // slot 28 (0x7A7780): pSource was dropped on the slot pTarget (arg2): a specialty package from the
    // store is bought into a trade pet, a COS item moves inside the COS, an inventory item that may be
    // stored in a pet moves into it; the refused source gets its alpha back. Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x7A6760
    CIFCOSInventory();

    // 0x7A6D40: factory create entry of the runtime-class record: MemCacheAlloc(0x870) + ctor; NULL
    // when the allocation fails.
    static CIFCOSInventory* CreateObject();
    // 0x7A6730: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOSInventory* pObject);

    // 0x7A6960 (inlined): the page shown.
    int  GetCurrentPage() const        { return m_nCurPage; }
    // 0x7A6A50 (inlined): the sell-all runs.
    BYTE IsSellingAll() const          { return m_bSellingAll; }

    // 0x7A80D0 (CGInterface 0x79FCD0, packet 0x89F710): show the COS dwCosId: its type, for a trade pet
    // the "TradeInfo" controls and the player's trade grade stars, the page spinner, its slot count
    // and items.
    void SetPet(DWORD dwCosId);
    // 0x7A6970 (also packet 0x880970): a trade pet shows byGrade (at most 5) stars in the grade colour.
    void SetGradeStars(BYTE byGrade);
    // 0x7A8080 (also packet 0x8AA340): the COS has nSlotCount slots (7 pages at most); the pages are
    // laid out again.
    void SetSlotCount(int nSlotCount);
    // 0x7A7C10 (packet 0x87BA20): show the item of slot nIndex on page nPage when that page is shown;
    // bRefreshValue also recounts the goods value.
    void RefreshSlot(int nPage, int nIndex, bool bRefreshValue);
    // 0x7A7D20 (packet 0x87BA20): RefreshSlot by the COS slot number nSlot (page * 28 + index).
    void RefreshSlotByIndex(int nSlot, bool bRefreshValue);
    // 0x7A7D60: show the items of the page (enabled slots only); bRefreshValue recounts the value.
    void RefreshAllSlots(bool bRefreshValue);
    // 0x7A7B40: the total price of the carried goods of a trade pet; then the sell-all button.
    void UpdateInventoryValue();
    // 0x7A7970 (also the specialty store 0x6D1740 / 0x6D4670): the sell-all button is enabled for a
    // trade pet with goods while the specialty trade is on, unless bForceDisable.
    void UpdateSellAllButton(bool bForceDisable);
    // 0x7A70E0 (also packet 0x87BA20, the answer to a sale): sell the next carried stack to the
    // specialty store and wait for the answer (timer 1, 5 s); 0 when nothing is left (the sell-all
    // stops) or no sell-all runs.
    bool SellNextItem();
    // 0x7A6D00 (the slot's left-button release 0x680FA0): pItem may be stored in a pet (its record's
    // CanBorrow bit 7); 0 for no item. The window itself is not read.
    char CanStoreItem(CSOItem* pItem);
    // 0x7A6E00 (the specialty store 0x6D1400 / 0x6D4D10): a COS slot dropped on the specialty store:
    // the deal window sells its goods (COS slot -> store).
    void OpenSellItemDialog(CIFSlotWithHelp* pSlot, int nSlotKind);

    // --- message-map handlers ---
    // 0x7A6AF0 (0x8074): the quantity box closed: "ok" with a quantity buys the dragged store item
    // into the COS (mode 1) or sells the dragged COS item to the store (mode 2). The box is deleted.
    int  OnQuantityBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x7A6C40 (0x8076): the quantity box closed: "ok" moves the dragged COS item to the first free
    // inventory slot while the inventory and the COS window are open. The box is deleted.
    int  OnQuantityToInventoryResult(CIFMessageBox* pBox, int nResult);
    // 0x7A7600 (0x8077): the sell-all boxes closed: "yes" in the question starts the sell-all (and
    // shows the progress box), "cancel" in the progress box stops it.
    int  OnSimpleMsgBoxResult(DWORD wParam, int nResult);
    // 0x7A8050: the spinner page changed: lay the page out and show its items.
    void OnPageChanged();
    // 0x7A79F0: the sell-all button: ask first (while the specialty trade is on and no deal window or
    // other box is open).
    void OnSellAllClicked();

    enum
    {
        PAGE_COUNT_MAX  = 7,     // the spinner runs to page 6
        SLOTS_PER_PAGE  = 28,
        SLOTS_PER_ROW   = 7,
        GRADE_STARS     = 5
    };
    enum
    {
        CONTROL_PAGE_LABEL = 6,
        CONTROL_GRID_ORIGIN = 15,
        CONTROL_PAGE_SPIN  = 17,
        CONTROL_TRADE_VALUE = 23,
        CONTROL_GRADE_STAR = 26,    // 26 .. 30
        CONTROL_SELL_ALL   = 35,
        CONTROL_SLOT_BASE  = 100    // 100 .. 127
    };
    enum { TIMER_SELL_TIMEOUT = 1 };
    enum { SELL_TIMEOUT_MS = 5000 };
    enum { COS_TYPE_TRADE = 1 };

private:
    // 0x7A6890 (only the dead 0x7A7240 calls it): the quantity box (CIFMessageBox 308 x 148), centred;
    // 0 when one is open.
    bool CreateQuantityDialog();
    // 0x7A6910: delete the quantity box.
    void DestroyQuantityDialog();
    // 0x7A6A60: the sell-all starts at the first slot.
    int  BeginSellAll();
    // 0x7A6A80: stop the sell-all: timer 1, the cursor, the sell-all boxes.
    void StopSellAll();
    // 0x7A6EE0: a specialty package dropped from the store on a COS slot: the deal window buys it
    // (store -> COS).
    void OpenBuyItemDialog(CGWnd* pSlot, int nSlotKind);
    // 0x7A75A0: every slot empty.
    void ClearSlots();
    // 0x7A7E90: the slots of the page: open ones enabled, the rest blocked; the items; the page label
    // "<title> (<page>/<pages>)".
    void UpdatePageLayout();

public:
    int                 m_nPageCount;          // +0x7B0 the COS's pages (RefreshAllSlots)
    int                 m_nCurPage;            // +0x7B4 the page shown (the spinner's value)
    DWORD               m_dwCosId;             // +0x7B8 the COS shown (SetPet)
    BYTE                m_byCosType;           // +0x7BC its type (ctor 0xFF; COS_TYPE_TRADE)
    BYTE                abyReserved7BD[3];
    int                 m_nSlotCount;          // +0x7C0 the COS's slots (SetSlotCount)
    CIFSlotWithHelp*    m_apSlots[SLOTS_PER_PAGE];   // +0x7C4 controls 100 .. 127
    CIFStatic*          m_pPageLabel;          // +0x834 control 6
    BYTE                m_byGradeStars;        // +0x838 the stars shown
    BYTE                abyReserved839[3];
    CIFMessageBox*      m_pQuantityDialog;     // +0x83C the quantity box (CreateQuantityDialog)
    int                 m_nDraggedSlot;        // +0x840 the COS slot of the quantity box (ctor -1)
    DWORD               m_dwSimpleMsgBoxId;    // +0x844 the open sell-all box
    BYTE                m_bSellingAll;         // +0x848
    BYTE                abyReserved849[3];
    int                 m_nSellPage;           // +0x84C the sell-all cursor (ctor -1)
    int                 m_nSellIndex;          // +0x850
    CIFStatic*          m_pTradeValue;         // +0x854 control 23 (trade pet)
    CIFWnd*             m_apGradeStars[GRADE_STARS];   // +0x858 controls 26 .. 30 (trade pet)
    CIFSpinButtonCtrl*  m_pPageSpin;           // +0x86C control 17

private:
    CIFCOSInventory(const CIFCOSInventory&);            // not defined
    CIFCOSInventory& operator=(const CIFCOSInventory&); // not defined
};

C_ASSERT(sizeof(CIFCOSInventory) == 0x870);
C_ASSERT(offsetof(CIFCOSInventory, m_nPageCount)       == 0x7B0);
C_ASSERT(offsetof(CIFCOSInventory, m_nCurPage)         == 0x7B4);
C_ASSERT(offsetof(CIFCOSInventory, m_dwCosId)          == 0x7B8);
C_ASSERT(offsetof(CIFCOSInventory, m_byCosType)        == 0x7BC);
C_ASSERT(offsetof(CIFCOSInventory, m_nSlotCount)       == 0x7C0);
C_ASSERT(offsetof(CIFCOSInventory, m_apSlots)          == 0x7C4);
C_ASSERT(offsetof(CIFCOSInventory, m_pPageLabel)       == 0x834);
C_ASSERT(offsetof(CIFCOSInventory, m_byGradeStars)     == 0x838);
C_ASSERT(offsetof(CIFCOSInventory, m_pQuantityDialog)  == 0x83C);
C_ASSERT(offsetof(CIFCOSInventory, m_nDraggedSlot)     == 0x840);
C_ASSERT(offsetof(CIFCOSInventory, m_dwSimpleMsgBoxId) == 0x844);
C_ASSERT(offsetof(CIFCOSInventory, m_bSellingAll)      == 0x848);
C_ASSERT(offsetof(CIFCOSInventory, m_nSellPage)        == 0x84C);
C_ASSERT(offsetof(CIFCOSInventory, m_nSellIndex)       == 0x850);
C_ASSERT(offsetof(CIFCOSInventory, m_pTradeValue)      == 0x854);
C_ASSERT(offsetof(CIFCOSInventory, m_apGradeStars)     == 0x858);
C_ASSERT(offsetof(CIFCOSInventory, m_pPageSpin)        == 0x86C);

// 0x00EEC0C8: the CIFCOSInventory runtime-class record (defined in CIFCOSInventory.cpp).
extern SGWndRuntimeClass g_CIFCOSInventoryRuntimeClass;
