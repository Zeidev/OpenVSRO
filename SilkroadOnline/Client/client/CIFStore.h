#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFMainFrame.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFSelectableArea;
class CIFSpinButtonCtrl;

// CIFStore (RTTI .?AVCIFStore@@): the item NPC store window (interface window 15, layout
// resinfo\ifstore.txt). Up to four tabs (selectable areas 200..203) of 2 pages x 30 item slots
// (CIFSlotWithHelp controls 100..129, slot kind 15) with a page spinner (14), the five buy-back slots of
// the items sold to the NPC (controls 50..54) and the sell / repair-all buttons (11 / 12). The goods are
// kept as CSOItem copies (m_aItems). sizeof 0x1BB30 (the factory 0x6D1F80 allocates 113456 bytes).
// Runtime-class record 0xEEAD90 (registered at 0xD6CFB0, deleter 0x6CE9D0), base CIFMainFrame.
//
// Primary vtable 0xDA8C84 (CIFMainFrame's slots); overrides:
//   0 0x6D1E40 GetClassMetadataAddress   1 0x6D1E60 GetClassMetadataValue   2 0x6D1F60 ~CIFStore
//   3 0x6CEA00 GetSharedDispatchMetadata 4 0x6CEA10 ReturnMinusOneForArgument (tab ids)
//  10 0x6CF5A0 OnCreate                 12 0x6CEAB0 UpdateChildrenAndOrder 13 0x6CEA40 DispatchEnabledPhases
//  17 0x6CEAA0 DispatchInputTree        23 0x6CFF20 SetVisible             28 0x6D1400 DefaultReject
// Secondary (CTextBoard): only slot 0 0x6D1E50 (dtor thunk).
// Message map 0xDA8B78 (entries filled by the dynamic initializer 0xD6CFC0): OnTabClicked (0x6CF9E0,
// tabs 200..), OnSellClicked (0x6CEA60), OnRepairAllClicked (0x6CFC00), OnPageChanged (0x6CFCD0).
// The store filling (LoadShopItems 0x6D2310, CompactPage 0x6D20C0, GetItemPrice 0x6D1910) has no
// caller in the original (the package store CIFStoreForPackage replaced it); its helpers below are
// kept for the window's completeness.
class CIFStore : public CIFMainFrame
{
public:
    enum
    {
        TAB_COUNT       = 4,
        PAGES_PER_TAB   = 2,
        SLOTS_PER_PAGE  = 30,
        BUYBACK_SLOTS   = 5
    };

    enum
    {
        CONTROL_PURCHASE_1 = 11,
        CONTROL_PURCHASE_2 = 12,
        CONTROL_PAGE_SPIN  = 14,
        CONTROL_BUYBACK    = 50,     // 50 .. 54
        CONTROL_ITEM       = 100,    // 100 .. 129
        CONTROL_TAB        = 200     // 200 .. 203
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6D1E40): the CIFStore runtime-class record (0xEEAD90).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6D1E60): the record's +0x0C dword (0xEEAD9C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6D1D50 (scalar deleting 0x6D1F60 frees through MemCacheFree).
    virtual ~CIFStore();
    // slot 3 (0x6CEA00): the message map 0xDA8B78.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6CEA10): the four tab ids 200..203 share the message-map id 200; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6CF5A0): CIFMainFrame's, the layout, the purchase buttons, the spinner, the four tabs
    // (56 x 24 from x 16, short tab pictures), the 30 item slots and the 5 buy-back slots. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6CEAB0): CIFWnd's (a jump thunk in the original).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6CEA40): CIFFrame's frame, then the 0x20 style bit.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x6CEAA0): every input message counts as handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x6CFF20): shown: the first tab and page, its items and the buy-back items; hidden: the
    // sell cursor ends. Then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x6D1400): pSource was dropped on the store: an inventory item is sold, a trade pet's
    // goods go to the specialty deal, the rest is refused with a message; a pet summon item (slot kind
    // 39) sells the summoned pet. Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x6D1E70
    CIFStore();

    // 0x6D1F80: factory create entry of the runtime-class record: MemCacheAlloc(0x1BB30) + ctor; NULL
    // when the allocation fails.
    static CIFStore* CreateObject();
    // 0x6CE9D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStore* pObject);

    // 0x6CFDF0: no goods, tab ids or prices; the tabs show " " and the item slots are empty.
    void ClearStore();
    // 0x6D1970: the buy-back slots show the items sold to the NPC, the last sold first.
    void RefreshBuybackItems();
    // 0x6D1FF0: a copy of pItem is the goods item (nTab, nPage, nIndex); its slot shows it when that
    // page is shown.
    void SetItem(int nTab, int nPage, int nIndex, const CSOItem* pItem);
    // 0x6D18B0: the market price of dwRefItemId; -1 when it has none.
    __int64 FindItemPrice(DWORD dwRefItemId);

    // --- message-map handlers ---
    // 0x6CF9E0: a tab with goods was clicked: select it (the first page when it changed) and show the
    // items of the page.
    void OnTabClicked();
    // 0x6CEA60: the sell button: the sell cursor (150) on, or the normal cursor when one is forced.
    void OnSellClicked();
    // 0x6CFC00: the repair-all button: the repair box with the cost of the equipment and the inventory,
    // or the "nothing to repair" line.
    void OnRepairAllClicked();
    // 0x6CFCD0: the spinner page changed: show the items of the page.
    void OnPageChanged();

private:
    // 0x6CF4F0: buy-back slot nSlot shows pItem (wQuantity stacked, shown as number nNumber); the two
    // values go to an empty function.
    void SetBuybackItem(CSOItem* pItem, WORD wQuantity, int nSlot, int nNumber, DWORD dwParam1, DWORD dwParam2);
    // Item slot nIndex shows pItem, or nothing (the inlined slot fill of OnCreate / SetVisible / ...).
    void ShowItemSlot(int nIndex, CSOItem* pItem);
    // The items of the page shown.
    void ShowCurrentPage();
    CSOItem& ItemAt(int nTab, int nPage, int nIndex)  { return m_aItems[nTab][nPage][nIndex]; }

public:
    LMap<DWORD, __int64>::Type m_mapItemPrices;  // +0x7BC trade goods item id -> market price
    BOOL                m_bSellCursor;          // +0x7C8 the sell cursor is on (OnSellClicked)
    DWORD               m_dwReserved7CC;        // +0x7CC
    DWORD               m_dwReserved7D0;        // +0x7D0 0 (ctor); no reader
    CIFWnd*             m_pPurchaseButton1;     // +0x7D4 control 11
    CIFWnd*             m_pPurchaseButton2;     // +0x7D8 control 12
    CIFSpinButtonCtrl*  m_pPageSpin;            // +0x7DC control 14
    CIFSelectableArea** m_apTabs;               // +0x7E0 new [TAB_COUNT]
    CIFSlotWithHelp**   m_apItemSlots;          // +0x7E4 new [SLOTS_PER_PAGE]
    int                 m_nCurTab;              // +0x7E8
    int                 m_nCurPage;             // +0x7EC
    BYTE                m_byReserved7F0;        // +0x7F0 1 (ctor); no reader
    BYTE                m_byReserved7F1;        // +0x7F1 0 (ctor); no reader
    WORD                m_wReserved7F2;
    int                 m_anTabIds[TAB_COUNT];  // +0x7F4 the shop tab of each tab (-1: none)
    DWORD               m_dwReserved804;        // +0x804
    CSOItem             m_aItems[TAB_COUNT][PAGES_PER_TAB][SLOTS_PER_PAGE];   // +0x808 the goods
    CSOItem*            m_apBuybackItems[BUYBACK_SLOTS];   // +0x1BB08
    CIFSlotWithHelp*    m_apBuybackSlots[BUYBACK_SLOTS];   // +0x1BB1C controls 50 .. 54

private:
    CIFStore(const CIFStore&);            // not defined
    CIFStore& operator=(const CIFStore&); // not defined
};

C_ASSERT(sizeof(CIFStore) == 0x1BB30);
C_ASSERT(offsetof(CIFStore, m_mapItemPrices)   == 0x7BC);
C_ASSERT(offsetof(CIFStore, m_bSellCursor)     == 0x7C8);
C_ASSERT(offsetof(CIFStore, m_dwReserved7D0)   == 0x7D0);
C_ASSERT(offsetof(CIFStore, m_pPurchaseButton1) == 0x7D4);
C_ASSERT(offsetof(CIFStore, m_pPageSpin)       == 0x7DC);
C_ASSERT(offsetof(CIFStore, m_apTabs)          == 0x7E0);
C_ASSERT(offsetof(CIFStore, m_apItemSlots)     == 0x7E4);
C_ASSERT(offsetof(CIFStore, m_nCurTab)         == 0x7E8);
C_ASSERT(offsetof(CIFStore, m_nCurPage)        == 0x7EC);
C_ASSERT(offsetof(CIFStore, m_byReserved7F0)   == 0x7F0);
C_ASSERT(offsetof(CIFStore, m_anTabIds)        == 0x7F4);
C_ASSERT(offsetof(CIFStore, m_aItems)          == 0x808);
C_ASSERT(offsetof(CIFStore, m_apBuybackItems)  == 0x1BB08);
C_ASSERT(offsetof(CIFStore, m_apBuybackSlots)  == 0x1BB1C);

// 0x00EEAD90: the CIFStore runtime-class record (defined in CIFStore.cpp).
extern SGWndRuntimeClass g_CIFStoreRuntimeClass;
