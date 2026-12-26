#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFSlotWithHelpForPackage;
class CIFSelectableArea;
class CIFSpinButtonCtrl;
class CSOItem;
class CSOPackageItem;

// CIFStoreForPackage (RTTI .?AVCIFStoreForPackage@@): the NPC store window of the package shops
// (interface window 15, layout resinfo\ifstore.txt). Up to four tabs (selectable areas 200..203, one
// per shop tab of the NPC's tab group) of 8 pages x 30 package slots (CIFSlotWithHelpForPackage,
// controls 100..129) with a page spinner (14), the five buy-back slots of the items sold to the NPC
// (controls 50..54), the sell / repair-all buttons (11 / 12 purchase buttons). For the specialty
// (trade) goods it keeps the market sell price of each goods item (m_mapItemPrices, the server
// updates it). sizeof 0x2634 (the factory CreateObject 0x6D5490 allocates 9780 bytes). Runtime-class
// record 0xEEADB0 (registered at 0xD6D080, deleter 0x6D2710), base CIFMainFrame.
//
// Primary vtable 0xDA8DAC (CIFMainFrame's 50 slots); overrides:
//   0 0x6D5390 GetClassMetadataAddress   1 0x6D53B0 GetClassMetadataValue   2 0x6D5470 ~CIFStoreForPackage
//   3 0x6D2740 GetSharedDispatchMetadata 4 0x6D2750 ReturnMinusOneForArgument (tab ids)
//  10 0x6D2C70 OnCreate                 12 0x6D2780 UpdateChildrenAndOrder 13 0x6D2790 DispatchEnabledPhases
//  23 0x6D30F0 SetVisible               28 0x6D4D10 DefaultReject (an item dropped on the store)
//  43 0x6D2800 CloseWindow
// Secondary (CTextBoard, 0xDA8D64): only slot 0 0x6D53A0 (dtor thunk).
// Message map 0xDA8D58 (entries filled by the dynamic initializer 0xD6D090): OnTabClicked (0x6D34D0,
// tabs 200..), OnSellClicked (0x6D28D0), OnRepairAllClicked (0x6D36C0), OnPageChanged (0x6D3790).
class CIFStoreForPackage : public CIFMainFrame
{
public:
    enum
    {
        TAB_COUNT       = 4,
        PAGES_PER_TAB   = 8,
        SLOTS_PER_PAGE  = 30,
        BUYBACK_SLOTS   = 5
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6D5390): the CIFStoreForPackage runtime-class record (0xEEADB0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6D53B0): the record's +0x0C dword (0xEEADBC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6D52E0 (scalar deleting 0x6D5470 frees through MemCacheFree).
    virtual ~CIFStoreForPackage();
    // slot 3 (0x6D2740): the message map 0xDA8D58.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6D2750): the four tab ids 200..203 share the message-map id 200; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6D2C70): CIFMainFrame's, the layout, the purchase buttons, the spinner, the four tabs
    // (56 x 24 from x 16, short tab pictures), the 30 package slots and the 5 buy-back slots. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6D2780): CIFWnd's (a jump thunk in the original).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6D2790): CIFFrame's frame, then the 0x20 style bit.
    virtual int DispatchEnabledPhases();
    // slot 23 (0x6D30F0): shown: the first tab and page, the packages and the buy-back items; hidden:
    // the sell cursor ends. Then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x6D4D10): pSource was dropped on the store: an inventory item is sold (asks first for
    // a buy-back-less item), a trade pet's goods go to the specialty deal, the rest is refused with a
    // message; a pet summon item (slot kind 39) sells the summoned pet. Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x6D2800): while the interface closes stores itself (m_by7B4): the close sound and the
    // NPC trade windows; 0. Else 1.
    virtual char CloseWindow();

public:
    // 0x6D53C0
    CIFStoreForPackage();

    // 0x6D5490: factory create entry of the runtime-class record: MemCacheAlloc(0x2634) + ctor; NULL
    // when the allocation fails.
    static CIFStoreForPackage* CreateObject();
    // 0x6D2710: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStoreForPackage* pObject);

    // 0x6D4750 (CGInterface 0x778810): fill the store from the shop group of the NPC dwNpcId: the
    // shop tabs of the tab group nTabGroupId (their names, the goods packages, the trade goods prices),
    // the page count, the buy-back items. The third argument is not used.
    void LoadStoreData(DWORD dwNpcId, int nTabGroupId, int nUnused);
    // 0x6D3390: no packages, tabs, prices or pending sale.
    void ClearStore();
    // 0x6D4360 (also the item packets 0x87F370): the buy-back slots show the items sold to the NPC,
    // the last sold first.
    void RefreshBuybackSlots();
    // 0x6D2840 (packet 0x88B200): nFlags 0 hides both purchase buttons, bit 0 shows them.
    void SetPurchaseButtonsVisible(int nFlags);
    // 0x6D2910 (0x68A6C0 / 0x6B2570): the slot of pPackage on the goods page (nTab, nPage); -1.
    int  FindPackageIndex(int nTab, int nPage, CSOPackageItem* pPackage);
    // 0x6D2950 (packets 0x87BA20 / 0x87F370): the goods package of slot (nPage, nIndex) of the tab with
    // the id nTabId (the first tab when no tab has it).
    CSOPackageItem* GetGoodsSlot(int nTabId, int nPage, int nIndex);
    // 0x6D29A0 (packet 0x888E30): a trade pet trades at this store (its goods are listed).
    bool SetCosTradeMode(bool bOn)                   { m_bCosTradeMode = bOn; return bOn; }
    // 0x6D29C0 / 0x6D29D0 (inlined by CGInterface 0x79DBD0)
    BYTE IsCosTradeMode() const                      { return m_bCosTradeMode; }
    BOOL HasTradeGoods() const                       { return m_bHasTradeGoods; }
    // 0x6D29E0 (CIFSlotWithHelp 0x680FA0): the slot whose sale waits for a confirmation.
    CGWnd* SetPendingSellSlot(CGWnd* pSlot)          { m_pPendingSellSlot = pSlot; return pSlot; }
    // 0x6D2A90 (CGInterface 0x79DBD0): the caption.
    void SetTitleText(const LWString& strTitle);
    // 0x6D4670 (CGInterface 0x79DBD0, the NPC trade windows close; the store is not used): during the
    // specialty trade (interface state 12 or 13) the trade pet leaves the store trade and its item
    // window's sell-all button is disabled.
    void UpdateSellAllButtonForCos();
    // 0x6D4510 (packet 0x881600): the market price of the trade goods item dwRefItemId.
    void SetItemPrice(DWORD dwRefItemId, __int64 n64Price);
    // 0x6D45A0 (CIFSlotWithHelp 0x6784A0): the market price of dwRefItemId; -1 when it has none.
    __int64 FindItemPrice(DWORD dwRefItemId);
    // 0x6D4600 (CIFSpecialtyDeal 0x74F430): the market price of a trade goods item (3/3/8/2) when known,
    // else the record's sell price.
    __int64 GetItemPrice(DWORD dwRefItemId);

    // --- message-map handlers ---
    // 0x6D34D0: a tab with goods was clicked: select it (the first page when it changed) and show the
    // packages of the page.
    void OnTabClicked();
    // 0x6D28D0: the sell button: the sell cursor (150) on, or the normal cursor when one is forced.
    void OnSellClicked();
    // 0x6D36C0: the repair-all button: the repair box with the cost of the equipment and the inventory,
    // or the "nothing to repair" line.
    void OnRepairAllClicked();
    // 0x6D3790: the spinner page changed: show the packages of the page.
    void OnPageChanged();

    enum
    {
        CONTROL_PURCHASE_1 = 11,
        CONTROL_PURCHASE_2 = 12,
        CONTROL_PAGE_SPIN  = 14,
        CONTROL_BUYBACK    = 50,     // 50 .. 54
        CONTROL_PACKAGE    = 100,    // 100 .. 129
        CONTROL_TAB        = 200     // 200 .. 203
    };

private:
    // 0x6D28A0: the goods package of goods slot (nTab, nPage, nIndex).
    void SetGoodsSlot(int nTab, int nPage, int nIndex, CSOPackageItem* pPackage);
    // 0x6D2BC0: the package shown at (nTab, nPage, nIndex); its slot shows it when that page is shown.
    void SetShopItem(int nTab, int nPage, int nIndex, CSOPackageItem* pPackage);
    // 0x6D2B00: buy-back slot nSlot shows pItem (wQuantity stacked, shown as number nNumber).
    void SetBuybackSlotItem(CSOItem* pItem, WORD wQuantity, int nSlot, int nNumber, DWORD dwParam1, DWORD dwParam2);
    // The packages of the page shown (the slots of OnTabClicked / OnPageChanged / SetVisible).
    void ShowPackageSlot(int nIndex, CSOPackageItem* pPackage);
    // The buy-back slots empty (the first part of OnCreate / RefreshBuybackSlots).
    void ResetBuybackSlots();

public:
    CIFSelectableArea** m_apTabs;               // +0x7BC new [TAB_COUNT]
    CIFSlotWithHelpForPackage** m_apPackageSlots; // +0x7C0 new [SLOTS_PER_PAGE]
    LMap<DWORD, __int64>::Type m_mapItemPrices;  // +0x7C4 trade goods item id -> market price
    CSOPackageItem*     m_apPackages[TAB_COUNT][PAGES_PER_TAB][SLOTS_PER_PAGE];   // +0x7D0 shown, packed
    CSOPackageItem*     m_apGoods[TAB_COUNT][PAGES_PER_TAB][SLOTS_PER_PAGE];      // +0x16D0 by goods slot
    BOOL                m_bSellCursor;          // +0x25D0 the sell cursor is on (OnSellClicked)
    DWORD               m_dwReserved25D4;       // +0x25D4
    int                 m_nCurTab;              // +0x25D8
    int                 m_nCurPage;             // +0x25DC
    WORD                m_wShopGroupId;         // +0x25E0 the NPC's shop group (LoadStoreData)
    WORD                wReserved25E2;
    CIFWnd*             m_pPurchaseButton1;     // +0x25E4 control 11
    CIFWnd*             m_pPurchaseButton2;     // +0x25E8 control 12
    CIFSpinButtonCtrl*  m_pPageSpin;            // +0x25EC control 14
    BYTE                m_bCosTradeMode;        // +0x25F0 a trade pet trades here (SetCosTradeMode)
    BYTE                abyReserved25F1[3];
    BOOL                m_bHasTradeGoods;       // +0x25F4 the goods are trade goods (3/3/8/2; LoadStoreData)
    int                 m_anTabIds[TAB_COUNT];  // +0x25F8 the shop tab of each tab (-1: none)
    CIFSlotWithHelp*    m_apBuybackSlots[BUYBACK_SLOTS];   // +0x2608 controls 50 .. 54
    CSOItem*            m_apBuybackItems[BUYBACK_SLOTS];   // +0x261C
    CGWnd*              m_pPendingSellSlot;     // +0x2630 the slot of the confirmed sale

private:
    CIFStoreForPackage(const CIFStoreForPackage&);            // not defined
    CIFStoreForPackage& operator=(const CIFStoreForPackage&); // not defined
};

C_ASSERT(sizeof(CIFStoreForPackage) == 0x2634);
C_ASSERT(offsetof(CIFStoreForPackage, m_apTabs)          == 0x7BC);
C_ASSERT(offsetof(CIFStoreForPackage, m_apPackageSlots)  == 0x7C0);
C_ASSERT(offsetof(CIFStoreForPackage, m_mapItemPrices)   == 0x7C4);
C_ASSERT(offsetof(CIFStoreForPackage, m_apPackages)      == 0x7D0);
C_ASSERT(offsetof(CIFStoreForPackage, m_apGoods)         == 0x16D0);
C_ASSERT(offsetof(CIFStoreForPackage, m_bSellCursor)     == 0x25D0);
C_ASSERT(offsetof(CIFStoreForPackage, m_nCurTab)         == 0x25D8);
C_ASSERT(offsetof(CIFStoreForPackage, m_nCurPage)        == 0x25DC);
C_ASSERT(offsetof(CIFStoreForPackage, m_wShopGroupId)    == 0x25E0);
C_ASSERT(offsetof(CIFStoreForPackage, m_pPurchaseButton1) == 0x25E4);
C_ASSERT(offsetof(CIFStoreForPackage, m_pPageSpin)       == 0x25EC);
C_ASSERT(offsetof(CIFStoreForPackage, m_bCosTradeMode)       == 0x25F0);
C_ASSERT(offsetof(CIFStoreForPackage, m_bHasTradeGoods)     == 0x25F4);
C_ASSERT(offsetof(CIFStoreForPackage, m_anTabIds)        == 0x25F8);
C_ASSERT(offsetof(CIFStoreForPackage, m_apBuybackSlots)  == 0x2608);
C_ASSERT(offsetof(CIFStoreForPackage, m_apBuybackItems)  == 0x261C);
C_ASSERT(offsetof(CIFStoreForPackage, m_pPendingSellSlot) == 0x2630);

// 0x00EEADB0: the CIFStoreForPackage runtime-class record (defined in CIFStoreForPackage.cpp).
extern SGWndRuntimeClass g_CIFStoreForPackageRuntimeClass;
