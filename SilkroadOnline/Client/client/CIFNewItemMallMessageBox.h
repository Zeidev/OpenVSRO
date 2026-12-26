#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "CIFMainFrame.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFSlotView;
class CIFVScrollColumnView;
class CIFNewItemMallShopItemSlot;
class CMallItemData;
class CSOPackageItem;
class CRefPackageItemData;

// CIFNewItemMallMessageBox (RTTI .?AVCIFNewItemMallMessageBox@@, IFNewItemMall.cpp): the dialog box of
// the new item mall (layout resinfo\ifnewitemmallmessagebox.txt, frame interface\frame\mall_ms_wnd_).
// One window, five uses, each a layout section: "Zzim" (add a tile's item to the basket / take it out),
// "ItemInfo" (a package's items, contents and price; preview / buy / basket from there), "AllBuy" (the
// lump-buy of the selected items), "AllBuyZzim" (buy every basket item, one request after the other
// from UpdateChildrenAndOrder) and "ConfirmPoint" (the silk points to spend, typed in a
// CItemMallUsePoint box). sizeof 0xA08 (the factory CreateObject 0x7D9F40 allocates 2568 bytes).
// Runtime-class record 0xEEC628 (registered at 0xD72CB0, deleter 0x7D9A60), base CIFMainFrame.
//
// Primary vtable 0xDCC454 (CIFMainFrame's 50 slots); overrides:
//   0 0x7D9B90 GetClassMetadataAddress   1 0x7D9F30 GetClassMetadataValue   2 0x7D9FB0 ~CIFNewItemMallMessageBox
//   3 0x7D9AB0 GetSharedDispatchMetadata 10 0x7DA170 OnCreate              12 0x7DBC90 UpdateChildrenAndOrder
//  43 0x7D9DC0 CloseWindow
// Secondary (CTextBoard, 0xDCC40C).
// Message map 0xDCC3EC (entries 0xEC05E0, filled at 0xD72CC0): 1609 OnBasketConfirm 0x7D9C10, 1608
// OnBasketCancel 0x7D9C90, 1704 OnInfoAddToBasket 0x7D9CA0, 1703 OnInfoPreview 0x7D9CD0, 1702
// OnInfoBuy 0x7D9D00, 1818 OnPurchaseAll 0x7D9D70, 1817 OnPurchaseAllCancel 0x7D9DB0, 1900
// OnBasketUsePoints 0x7DA850, 2016 OnBasketPurchaseCancel 0x7D9D30, 2017 OnBasketPurchase 0x7DB450,
// 1804 OnUsePoints 0x7DA3B0, notify 0x806B from 1800 OnListSliderScrolled 0x7D9D40, keys OnKey 0x7D9E20.
class CIFNewItemMallMessageBox : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_CONFIRM_POINT     = 400,    // "ConfirmPoint"
        CONTROL_PRICE             = 1601,   // "Zzim"
        CONTROL_NAME              = 1603,
        CONTROL_ICON              = 1604,
        CONTROL_MESSAGE           = 1607,
        CONTROL_BASKET_CANCEL     = 1608,
        CONTROL_BASKET_OK         = 1609,
        CONTROL_REMOVE_NOTE       = 2500,   // created by ShowBasketItem (take out)
        CONTROL_INFO_BUY          = 1702,   // "ItemInfo"
        CONTROL_INFO_PREVIEW      = 1703,
        CONTROL_INFO_ADD          = 1704,
        CONTROL_INFO_VIEW         = 2600,   // created by ShowItemInformation
        CONTROL_INFO_ITEM_SLOTS   = 2601,
        CONTROL_INFO_COLUMN       = 2602,
        CONTROL_INFO_PAGE         = 2603,
        CONTROL_INFO_PANEL        = 2604,
        CONTROL_INFO_FIRST_LINE   = 2605,   // the item names, then the price, then the item slots
        CONTROL_INFO_DESCRIPTION  = 2705,
        CONTROL_LIST_SLIDER       = 1800,   // "AllBuy"
        CONTROL_LIST              = 1801,
        CONTROL_USE_POINTS        = 1804,
        CONTROL_POINT_PRICE       = 1808,
        CONTROL_EMPTY_SLOTS       = 1809,
        CONTROL_TOTAL             = 1810,
        CONTROL_PURCHASE_ALL_CANCEL = 1817,
        CONTROL_PURCHASE_ALL      = 1818,
        CONTROL_SLIDER_THUMB      = 1820,   // "AllBuyItemListSlider"
        CONTROL_SLIDER_INC        = 1821,
        CONTROL_SLIDER_DEC        = 1822,
        CONTROL_BASKET_USE_POINTS = 1900,   // "AllBuyZzim"
        CONTROL_BASKET_POINT_PRICE = 2010,
        CONTROL_BASKET_COUNT      = 2011,
        CONTROL_BASKET_EMPTY_SLOTS = 2012,
        CONTROL_BASKET_TOTAL      = 2013,
        CONTROL_BASKET_CANCEL_ALL = 2016,
        CONTROL_BASKET_PURCHASE   = 2017,
    };

    // The notification parameter of the slider message (0x806B): +0x0C the position.
    struct SControlNotify
    {
        DWORD reserved_00[3];     // +0x00
        int   nValue;             // +0x0C
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7D9B90): the CIFNewItemMallMessageBox runtime-class record (0xEEC628).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D9F30): the record's +0x0C dword (0xEEC634, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D9BA0 (scalar deleting 0x7D9FB0 frees through MemCacheFree).
    virtual ~CIFNewItemMallMessageBox();
    // slot 3 (0x7D9AB0): the message map 0xDCC3EC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7DA170): CIFMainFrame::OnCreate, the "Create" layout, the mall frame; the new item
    // mall's active dialog. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7DBC90): buying the basket: when the mall's last request was answered, its item
    // leaves the basket and the next one is requested (the last one ends the purchase).
    virtual void UpdateChildrenAndOrder();
    // slot 43 (0x7D9DC0): not while basket items are pending (AL=0); else the mall is not modal any
    // more and the box goes. AL=1.
    virtual char CloseWindow();

public:
    // 0x7D9AC0
    CIFNewItemMallMessageBox();

    // 0x7D9F40: factory create entry of the runtime-class record: MemCacheAlloc(0xA08) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallMessageBox* CreateObject();
    // 0x7D9A60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallMessageBox* pObject);

    // --- the uses ---
    // 0x7DA4B0: "Zzim": pItem's name, silk price and icon; bAdd: the add to basket question, else the
    // take out question (its own title, button text and note).
    void ShowBasketItem(CMallItemData* pItem, BYTE bAdd);
    // 0x7DCB10: "ItemInfo": a column view with the package's item slots on the left and, on the right,
    // a panel with the item names, the silk price and the description.
    void ShowItemInformation(CMallItemData* pItem);
    // 0x7DB490: "AllBuy": the selected items in the list (name, price, unit), the total, the free
    // inventory slots and the point price.
    void ShowPurchaseAllSummary(LList<CMallItemData*>::Type* pList);
    // 0x7DA950: "AllBuyZzim": the basket's item count, total, free inventory slots and point price.
    void ShowBasketPurchaseSummary();
    // 0x7DA210: bShow: the "ConfirmPoint" controls (the points box, control 400); else removed.
    void ShowConfirmPoint(BYTE bShow);
    // 0x7DA2A0 (from CItemMallUsePoint::OnConfirm 0x7C63E0): with silk points as a payment of the
    // shown package, spend llPoints (at most the total): the remaining price and the points shown,
    // the points box goes.
    void SetPointsToUse(__int64 llPoints);

    // --- the basket purchase ---
    // 0x7DABC0: check the silk and the free inventory slots, then request the first basket item (the
    // typed points pay as much of it as they cover). On a send failure the purchase ends.
    void PurchaseBasketItems();
    // 0x7DB160: request the first basket item (the points left pay as much of it as they cover).
    void PurchaseNextBasketItem();
    // 0x7D9FE0: the basket purchase ends: the basket emptied, the shop panel rebuilt, the box closed.
    void EndBasketPurchase();

    // --- message-map handlers ---
    // 0x7D9C10 (button 1609): add the item to the basket or take it out (the shop panel rebuilt);
    // the box closes.
    void OnBasketConfirm();
    // 0x7D9C90 / 0x7D9DB0 / 0x7D9D30 (buttons 1608 / 1817 / 2016): the box closes.
    void OnBasketCancel();
    void OnPurchaseAllCancel();
    void OnBasketPurchaseCancel();
    // 0x7D9CA0 / 0x7D9CD0 / 0x7D9D00 (buttons 1704 / 1703 / 1702): the information box goes and its
    // tile shows the add to basket dialog / the preview / the buy dialog.
    void OnInfoAddToBasket();
    void OnInfoPreview();
    void OnInfoBuy();
    // 0x7D9D70 (button 1818): the new item mall buys the listed items; the box closes.
    void OnPurchaseAll();
    // 0x7DB450 (button 2017): without a pending purchase the basket is bought.
    void OnBasketPurchase();
    // 0x7DA3B0 / 0x7DA850 (buttons 1804 / 1900): the points box.
    void OnUsePoints();
    void OnBasketUsePoints();
    // 0x7D9D40 (notify 0x806B from 1800): the list shows from the slider's row.
    void OnListSliderScrolled(const SControlNotify* pNotify, int nUnused);
    // 0x7D9E20 (the keys): Escape closes the box. 1 when handled.
    int  OnKey(int nKey, int nParam2, int nParam3);

public:
    BYTE                    m_bAddToBasket;         // +0x7BC ShowBasketItem's bAdd
    BYTE                    m_bBasketPurchase;      // +0x7BD the basket purchase was started
    BYTE                    m_abyPad7BE[2];         // +0x7BE
    __int64                 m_llTotalPrice;         // +0x7C0 silk of the listed items
    int                     m_nRowCount;            // +0x7C8 rows of the "AllBuy" list
    DWORD                   m_dw7CC;                // +0x7CC (not accessed)
    CSOItem                 m_item;                 // +0x7D0 (constructed / destroyed only)
    CMallItemData*          m_pItem;                // +0x9A0
    CSOPackageItem*         m_pPackageItem;         // +0x9A4 m_pItem's package item
    CIFWnd*                 m_pConfirmPoint;        // +0x9A8 control 400
    CRefPackageItemData*    m_pCurrentPackage;      // +0x9AC the package of the last listed item
    CIFNewItemMallShopItemSlot* m_pSourceSlot;      // +0x9B0 the tile of the information box (set by it)
    CIFVScrollColumnView*   m_pInfoView;            // +0x9B4 control 2600
    CIFSlotView*            m_pItemSlotView;        // +0x9B8 control 2601
    CIFSlotView*            m_pInfoPage;            // +0x9BC control 2603
    CIFSlotView*            m_pInfoColumn;          // +0x9C0 control 2602
    CIFStatic*              m_pNameText;            // +0x9C4 control 1603
    CIFStatic*              m_pPriceText;           // +0x9C8 control 1601
    DWORD                   m_dw9CC;                // +0x9CC (not accessed)
    CIFWnd*                 m_pIcon;                // +0x9D0 control 1604
    CIFWnd*                 m_pMessageText;         // +0x9D4 control 1607
    CIFWnd*                 m_pTotalText;           // +0x9D8 control 1810 / 2013
    CIFWnd*                 m_pPointPriceText;      // +0x9DC control 1808 / 2010
    DWORD                   m_dw9E0;                // +0x9E0 (ctor 0)
    DWORD                   m_dw9E4;                // +0x9E4 (ctor 0)
    __int64                 m_llPointPrice;         // +0x9E8 the basket's last item in points
    __int64                 m_llRemainingPoints;    // +0x9F0 points left for the next basket items
    __int64                 m_llPointsToUse;        // +0x9F8 SetPointsToUse (read by the new item mall)
    int                     m_nPendingCount;        // +0xA00 basket items still to buy
    DWORD                   m_dwA04;                // +0xA04 (not accessed)

private:
    CIFNewItemMallMessageBox(const CIFNewItemMallMessageBox&);            // not defined
    CIFNewItemMallMessageBox& operator=(const CIFNewItemMallMessageBox&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallMessageBox) == 0xA08);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_bAddToBasket)      == 0x7BC);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_bBasketPurchase)   == 0x7BD);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_llTotalPrice)      == 0x7C0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_nRowCount)         == 0x7C8);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_item)              == 0x7D0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pItem)             == 0x9A0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pConfirmPoint)     == 0x9A8);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pCurrentPackage)   == 0x9AC);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pSourceSlot)       == 0x9B0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pInfoView)         == 0x9B4);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pInfoColumn)       == 0x9C0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pNameText)         == 0x9C4);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pIcon)             == 0x9D0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_pTotalText)        == 0x9D8);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_llPointPrice)      == 0x9E8);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_llRemainingPoints) == 0x9F0);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_llPointsToUse)     == 0x9F8);
C_ASSERT(offsetof(CIFNewItemMallMessageBox, m_nPendingCount)     == 0xA00);

// 0x00EEC628: the CIFNewItemMallMessageBox runtime-class record (defined in CIFNewItemMallMessageBox.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallMessageBoxRuntimeClass;
