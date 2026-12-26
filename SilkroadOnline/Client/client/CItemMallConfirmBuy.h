#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFEdit;
class CIFItemMallConfirmSlot;
class CSOPackageItem;

// CItemMallConfirmBuy (RTTI .?AVCItemMallConfirmBuy@@, ItemMallConfirmBuy.cpp): the buy dialog of the
// old item mall (layout resinfo\ifitemmallconfirmbuy.txt): the package's name (control 40) and
// 64-pixel icon (11), the quantity edit (42) with its up / down buttons (50 / 51), one
// CIFItemMallConfirmSlot row (100 + n, 22 pixels apart) per price of the package (the payment devices
// of its mask: gold (with the NPC talk's discount), silk, gift silk, guild points, silk points, honor
// points, the four tokens, the arena honor medals), the stock left ("StockQuantity", control 7) and the
// buy / cancel buttons (61 / 62). Opened by an item mall tile (CIFItemMallShopSlot, layout
// "ConfirmBuy" control 400: a mall purchase, request 0x7034 op 24) or by the inventory's package store
// (parent CIFInventory: an NPC shop purchase into the inventory). The older twin of
// CNewItemMallConfirmBuy. sizeof 0x840 (the factory CreateObject 0x7C6240 allocates 2112 bytes).
// Runtime-class record 0xEEC348 (registered at 0xD72250, deleter 0x7C2980), base CIFFrame.
//
// Primary vtable 0xDC9614 (CIFFrame's 50 slots); overrides:
//   0 0x7C6080 GetClassMetadataAddress   1 0x7C60A0 GetClassMetadataValue   2 0x7C6220 ~CItemMallConfirmBuy
//   3 0x7C2A00 GetSharedDispatchMetadata 10 0x7C5E30 OnCreate
// Secondary (CTextBoard) 0xDC95CC: only slot 0 0x7C6090 (dtor thunk).
// Message map 0xDC9554: OnBuy 0x7C4880, OnCancel 0x7C2A10, OnQuantityUp 0x7C4ED0, OnQuantityDown
// 0x7C31E0, OnQuantityChanged 0x7C5130, keys OnKey 0x7C5DC0; OnPointButton 0x7C3630.
class CItemMallConfirmBuy : public CIFFrame
{
public:
    typedef LMap<int, CIFItemMallConfirmSlot*>::Type RowMap;      // price kind -> row

    enum
    {
        CONTROL_FRAME           = 4,
        CONTROL_STOCK_QUANTITY  = 7,
        CONTROL_ICON            = 11,
        CONTROL_NAME            = 40,
        CONTROL_QUANTITY_EDIT   = 42,
        CONTROL_POINT_UP        = 50,
        CONTROL_POINT_DOWN      = 51,
        CONTROL_BUY             = 61,
        CONTROL_CANCEL          = 62,
        CONTROL_ROW_FIRST       = 100,
        CONTROL_CONFIRM_POINT   = 400,
        CONTROL_DRAG_AREA       = 401,

        PRICE_KIND_COUNT        = 11,       // PAYMENT_DEVICE_COUNT
        PRICE_KIND_SILK         = 1,
        PRICE_KIND_SILK_POINT   = 4,
        MAX_QUANTITY            = 5,        // non-stackable items and packages
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7C6080): the CItemMallConfirmBuy runtime-class record (0xEEC348).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C60A0): the record's +0x0C dword (0xEEC354, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C5FB0 (scalar deleting 0x7C6220 frees through MemCacheFree).
    virtual ~CItemMallConfirmBuy();
    // slot 3 (0x7C2A00): the message map 0xDC9554.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7C5E30): CIFFrame's, the layout, then the purchase details. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7C60B0
    CItemMallConfirmBuy();

    // 0x7C6240: factory create entry of the runtime-class record: MemCacheAlloc(0x840) + ctor; NULL
    // when the allocation fails.
    static CItemMallConfirmBuy* CreateObject();
    // 0x7C2980: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CItemMallConfirmBuy* pObject);

    // --- message-map handlers ---
    // 0x7C4880: buy: the free inventory slots checked (text 6151), then the mall purchase (the silk,
    // text 6272; the purchase lock) or the NPC shop purchase (the gold, text 6159); the dialog closes.
    void OnBuy();
    // 0x7C2A10: the dialog closes (the parent tile removes its "ConfirmBuy" layout).
    void OnCancel();
    // 0x7C3630: the silk point popup.
    void OnPointButton();
    // 0x7C4ED0: the quantity up by one (at most 5, or the item's stack size).
    void OnQuantityUp();
    // 0x7C31E0: the quantity down by one (not below 0).
    void OnQuantityDown();
    // 0x7C5130: the quantity edit changed: the quantity (clamped) and the rows' values.
    void OnQuantityChanged();
    // 0x7C5DC0: Enter buys, Escape cancels. 1 when handled.
    int OnKey(int nKey, int nParam2, int nParam3);

    // 0x7C3140: show (bShow) / remove the silk point popup (layout "ConfirmPoint", control 400).
    void ShowConfirmPoint(BYTE bShow);
    // 0x7C4D20 (from CIFItemMallConfirmSlot::OnPointAmountSelected): (a package with silk points) spend
    // llPoints silk points, at most the silk price; the silk and point rows updated, the quantity and the
    // point buttons locked.
    void SetSelectedPoints(__int64 llPoints);

private:
    // 0x7C5650: the package of the parent (a mall tile's goods or the inventory's prepared package), the
    // quantity edit (limit 5 or the stack size), the stock left, the price rows, the name, the icon;
    // centred.
    void InitializePurchaseDetails();
    // 0x7C3F70: one row per price of the package; the dialog and its frame grow per row, the buy / cancel
    // buttons move to the bottom.
    void LayoutPriceRows();

public:
    CIFWnd*                 m_pConfirmPoint;        // +0x7B0 control 400 of ShowConfirmPoint
    CIFEdit*                m_pQuantityEdit;        // +0x7B4 control 42
    WORD                    m_wQuantity;            // +0x7B8 (ctor 1)
    WORD                    m_wPad7BA;              // +0x7BA
    DWORD                   m_dw7BC;                // +0x7BC (ctor 0, not read)
    DWORD                   m_dw7C0;                // +0x7C0 (ctor 0, not read)
    DWORD                   m_dwPad7C4;             // +0x7C4
    __int64                 m_allPrice[PRICE_KIND_COUNT];   // +0x7C8 per row kind 0..10 (kind 4: the
                                                    //        silk points spent)
    __int64                 m_llSelectedPoints;     // +0x820 SetSelectedPoints
    BYTE                    m_bFromInventory;       // +0x828 (ctor 0; set when opened by the inventory):
                                                    //        the stock of the inventory's shop group is shown
    BYTE                    m_byPad829;             // +0x829
    WORD                    m_wShopGroup;           // +0x82A (inventory): the store's shop group
    CSOPackageItem*         m_pPackageItem;         // +0x82C
    RowMap                  m_mapRows;              // +0x830
    DWORD                   m_dw83C;                // +0x83C (not accessed)

private:
    CItemMallConfirmBuy(const CItemMallConfirmBuy&);            // not defined
    CItemMallConfirmBuy& operator=(const CItemMallConfirmBuy&); // not defined
};

C_ASSERT(sizeof(CItemMallConfirmBuy) == 0x840);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_pConfirmPoint)    == 0x7B0);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_pQuantityEdit)    == 0x7B4);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_wQuantity)        == 0x7B8);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_allPrice)         == 0x7C8);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_llSelectedPoints) == 0x820);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_bFromInventory)   == 0x828);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_wShopGroup)       == 0x82A);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_pPackageItem)     == 0x82C);
C_ASSERT(offsetof(CItemMallConfirmBuy, m_mapRows)          == 0x830);

// 0x00EEC348: the CItemMallConfirmBuy runtime-class record (defined in CItemMallConfirmBuy.cpp).
extern SGWndRuntimeClass g_CItemMallConfirmBuyRuntimeClass;
