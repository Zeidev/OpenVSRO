#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFEdit;
class CIFNewItemMallConfirmSlot;
class CMallItemData;
class CSOPackageItem;

// CNewItemMallConfirmBuy (RTTI .?AVCNewItemMallConfirmBuy@@, NewItemMallConfirmBuy.cpp): the buy dialog
// of an item mall package (layout resinfo\ifnewitemmallconfirmbuy.txt): the package's name (control
// 40) and 64-pixel icon (11), the quantity edit (42) with its up / down buttons, one
// CIFNewItemMallConfirmSlot row (100 + n, 30 pixels apart) per price of the package (the payment
// devices of its mask: gold (with the NPC talk's discount), silk, gift silk, guild points, silk points,
// honor points) plus the free inventory slots (700), and the buy / cancel buttons. Opened by a new
// item mall tile (CIFNewItemMallShopItemSlot, parent CIFNewItemMall: a mall purchase, request 0x7034
// op 24) or by the inventory's package store (parent CIFInventory: an NPC shop purchase into the
// inventory). sizeof 0x828 (the factory CreateObject 0x7E9AA0 allocates 2088 bytes). Runtime-class
// record 0xEEC708 (registered at 0xD73130, deleter 0x7E6930), base CIFMainFrame.
//
// Primary vtable 0xDCD3DC (CIFMainFrame's 50 slots); overrides:
//   0 0x7E9910 GetClassMetadataAddress   1 0x7E9930 GetClassMetadataValue   2 0x7E9A80 ~CNewItemMallConfirmBuy
//   3 0x7E6950 GetSharedDispatchMetadata 10 0x7E72D0 OnCreate              43 0x7E69F0 CloseWindow
// Secondary (CTextBoard): only slot 0 0x7E9920 (dtor thunk).
// Message map 0xDCD328: OnBuy 0x7E8320, OnCancel 0x7E6960, OnPointButton 0x7E7500, OnQuantityUp
// 0x7E8AB0, OnQuantityDown 0x7E7010, OnQuantityChanged 0x7E8D10, keys OnKey 0x7E96B0.
class CNewItemMallConfirmBuy : public CIFMainFrame
{
public:
    typedef LMap<int, CIFNewItemMallConfirmSlot*>::Type RowMap;     // row kind -> row

    enum
    {
        CONTROL_FRAME           = 4,
        CONTROL_ICON            = 11,
        CONTROL_NAME            = 40,
        CONTROL_QUANTITY_EDIT   = 42,
        CONTROL_POINT_UP        = 50,
        CONTROL_POINT_DOWN      = 51,
        CONTROL_BUY             = 61,
        CONTROL_CANCEL          = 62,
        CONTROL_ROW_FIRST       = 100,
        CONTROL_CONFIRM_POINT   = 400,
        CONTROL_ROWS_BACK       = 1001,
        CONTROL_ROWS_FRAME      = 1002,

        PRICE_KIND_COUNT        = 6,
        MAX_QUANTITY            = 5,        // non-stackable items and packages
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7E9910): the CNewItemMallConfirmBuy runtime-class record (0xEEC708).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7E9930): the record's +0x0C dword (0xEEC714, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7E9840 (scalar deleting 0x7E9A80 frees through MemCacheFree).
    virtual ~CNewItemMallConfirmBuy();
    // slot 3 (0x7E6950): the message map 0xDCD328.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7E72D0): CIFMainFrame's, the layout, the frame picture; the mall's shown dialog. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7E69F0): the mall is not modal any more; the dialog goes. AL=1.
    virtual char CloseWindow();

public:
    // 0x7E9940
    CNewItemMallConfirmBuy();

    // 0x7E9AA0: factory create entry of the runtime-class record: MemCacheAlloc(0x828) + ctor; NULL
    // when the allocation fails.
    static CNewItemMallConfirmBuy* CreateObject();
    // 0x7E6930: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNewItemMallConfirmBuy* pObject);

    // --- message-map handlers ---
    // 0x7E8320: buy: the free inventory slots checked (text 6151), then the mall purchase (the silk,
    // text 6272; the purchase lock) or the NPC shop purchase (the gold, text 6159); the dialog closes.
    void OnBuy();
    // 0x7E6960: CloseWindow.
    void OnCancel();
    // 0x7E7500: the silk point popup.
    void OnPointButton();
    // 0x7E8AB0: the quantity up by one (at most 5, or the item's stack size).
    void OnQuantityUp();
    // 0x7E7010: the quantity down by one (not below 0).
    void OnQuantityDown();
    // 0x7E8D10: the quantity edit changed: the quantity (clamped) and the rows' values.
    void OnQuantityChanged();
    // 0x7E96B0: Enter buys, Escape cancels. 1 when handled.
    int OnKey(int nKey, int nParam2, int nParam3);

    // 0x7E7370: show (bShow) / remove the silk point popup (layout "ConfirmPoint", control 400).
    void ShowConfirmPoint(BYTE bShow);
    // 0x7E8900: (a package with silk points) spend llPoints silk points, at most the silk price; the
    // silk and point rows updated, the quantity and the point buttons locked.
    void SetSelectedPoints(__int64 llPoints);
    // 0x7E91C0: the item to buy: from a mall tile (parent CIFNewItemMall) pItem's package, from the
    // inventory (parent CIFInventory) its prepared package; the quantity edit (limit 5 or the stack
    // size), the name, the icon, the price rows; centred.
    void SetItem(CMallItemData* pItem);

private:
    // 0x7E7C30: one row per price of the package and the free inventory slots row; the dialog and its
    // frames grow by 30 pixels per row, the buy / cancel buttons move to the bottom.
    void LayoutPriceRows();

public:
    CMallItemData*          m_pItem;                // +0x7BC SetItem (mall)
    CIFWnd*                 m_pConfirmPoint;        // +0x7C0 control 400 of ShowConfirmPoint
    CIFEdit*                m_pQuantityEdit;        // +0x7C4 control 42
    WORD                    m_wQuantity;            // +0x7C8 (ctor 1)
    WORD                    m_wPad7CA;              // +0x7CA
    DWORD                   m_dw7CC;                // +0x7CC (ctor 0, not read)
    DWORD                   m_dw7D0;                // +0x7D0 (ctor 0, not read)
    DWORD                   m_dwPad7D4;             // +0x7D4
    __int64                 m_allPrice[PRICE_KIND_COUNT];   // +0x7D8 per row kind 0..5 (kind 4: the
                                                    //        silk points spent)
    __int64                 m_llSelectedPoints;     // +0x808 SetSelectedPoints
    int                     m_nFreeSlots;           // +0x810 the free inventory slots
    BYTE                    m_b814;                 // +0x814 (ctor 0, not read)
    BYTE                    m_byPad815;             // +0x815
    WORD                    m_wShopGroup;           // +0x816 SetItem (inventory): the store's shop group
    CSOPackageItem*         m_pPackageItem;         // +0x818
    RowMap                  m_mapRows;              // +0x81C

private:
    CNewItemMallConfirmBuy(const CNewItemMallConfirmBuy&);            // not defined
    CNewItemMallConfirmBuy& operator=(const CNewItemMallConfirmBuy&); // not defined
};

C_ASSERT(sizeof(CNewItemMallConfirmBuy) == 0x828);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_pItem)            == 0x7BC);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_pQuantityEdit)    == 0x7C4);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_wQuantity)        == 0x7C8);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_allPrice)         == 0x7D8);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_llSelectedPoints) == 0x808);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_nFreeSlots)       == 0x810);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_wShopGroup)       == 0x816);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_pPackageItem)     == 0x818);
C_ASSERT(offsetof(CNewItemMallConfirmBuy, m_mapRows)          == 0x81C);

// 0x00EEC708: the CNewItemMallConfirmBuy runtime-class record (defined in CNewItemMallConfirmBuy.cpp).
extern SGWndRuntimeClass g_CNewItemMallConfirmBuyRuntimeClass;
