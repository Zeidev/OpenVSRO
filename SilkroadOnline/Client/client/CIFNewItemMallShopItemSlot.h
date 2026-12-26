#pragma once

#include <stddef.h>           // offsetof
#include <time.h>             // struct tm, __time32_t
#include "CIFWnd.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFListCtrl;
class CIFSlotWithHelpForPackage;
class CMallItemData;
class CSOPackageItem;

// CIFNewItemMallShopItemSlot (RTTI .?AVCIFNewItemMallShopItemSlot@@, IFNewItemMall*.cpp): one item tile
// of the new item mall's shop panel (resinfo\ifnewitemmallshopitemslot.txt, sections "Create" and
// "NewShopSlotIconForPackage"): the package icon (900), the wrapped name (801), the price (805) and
// the old price (803) with the sale line (802), the stock / sale countdown text (807) and the badges
// (new, limited, sale, popular, recommended, countdown). The hover moves the tile popup
// (CIFNewItemSlotPopupWnd) over the tile; the dialogs (buy, package information, basket) open from it.
// sizeof 0x5E0 (the factory CreateObject 0x7DE040 allocates 1504 bytes). Runtime-class record 0xEEC668
// (registered at 0xD72F10, deleter 0x7DD960), base CIFWnd.
//
// Primary vtable 0xDCC8D4 (CIFWnd's 49 slots); overrides:
//   0 0x7DDB10 GetClassMetadataAddress   1 0x7DE030 GetClassMetadataValue   2 0x7DE0B0 ~CIFNewItemMallShopItemSlot
//   3 0x7DD9D0 GetSharedDispatchMetadata 10 0x7DE3B0 OnCreate            12 0x7DE3A0 UpdateChildrenAndOrder
//  19 0x7DEB80 OnWndMessage             30 0x7DE170 StubReturnZero30 (the double click)
// Secondary (CTextBoard, 0xDCC88C).
// Message map 0xDCC870.
class CIFNewItemMallShopItemSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME        = 801,
        CONTROL_SALE_LINE   = 802,
        CONTROL_OLD_PRICE   = 803,
        CONTROL_PRICE       = 805,
        CONTROL_STATUS      = 807,
        CONTROL_ICON        = 900,
        CONTROL_BADGE_BASE  = 1100,
        CONTROL_CONFIRM_BUY = 1000,
        BADGE_SLOT_COUNT    = 5,
        // The badge bits of SRefPackageItemData::wSaleTag.
        TAG_NEW             = 0x01,
        TAG_LIMITED         = 0x02,
        TAG_SALE            = 0x04,
        TAG_POPULAR         = 0x08,
        TAG_RECOMMENDED     = 0x10,
        TAG_COUNTDOWN       = 0x20,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7DDB10): the CIFNewItemMallShopItemSlot runtime-class record (0xEEC668).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7DE030): the record's +0x0C dword (0xEEC674, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7DDB20 (scalar deleting 0x7DE0B0 frees through MemCacheFree).
    virtual ~CIFNewItemMallShopItemSlot();
    // slot 3 (0x7DD9D0): the message map 0xDCC870.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x7DDFD0: the name control (801), command 0x806D: an empty handler.
    void OnNameMessage(const int* pInfo, const void* pArgument);
    // slot 10 (0x7DE3B0): the layout, the controls, the icon slot set up (item mall window kind 167).
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7DE3A0): a running sale countdown is refreshed.
    virtual void UpdateChildrenAndOrder();
    // slot 19 (0x7DEB80): the hover (0x4009) over the tile brings the item mall's tile popup to it.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 30 (0x7DE170): a double click on a package tile opens its item information. 1 when opened.
    virtual int StubReturnZero30(int nArg1, int nArg2, int nArg3);

public:
    // 0x7DD9E0
    CIFNewItemMallShopItemSlot();

    // 0x7DE040: factory create entry of the runtime-class record: MemCacheAlloc(0x5E0) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallShopItemSlot* CreateObject();
    // 0x7DD960: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallShopItemSlot* pObject);

    // --- the item ---
    // 0x7DF6C0: show pSlotData (bBasketMode: the tile of the basket list): the flags, the display, the
    // tile picture.
    void SetItem(int nUnused, CMallItemData* pSlotData, BYTE bBasketMode);
    // 0x7DF430: m_bIsPackage (two or more items) and m_bCanPreview (an avatar item, or an avatar
    // attachment of a COS kind 3 / 4).
    void UpdateItemFlags();
    // 0x7DF690: the name, the icon, the price, the quantity and the badges.
    void RefreshItemDisplay();
    // 0x7DE530: the package name wrapped into the name list (128 x 12).
    void RefreshItemName();
    // 0x7DEA00: the package icon ("icon64" + the icon path without its "icon" prefix).
    void RefreshItemIcon();
    // 0x7DE0D0: the silk price.
    void RefreshPrice();
    // 0x7DF1F0: (without sale information) the item count of the package and its unit.
    void RefreshItemQuantity();
    // 0x7DEC60: the badges of the package's sale tag (12 x 12, from x 9 every 13 pixels).
    void CreateItemBadges();
    // 0x7DE250: the remaining sale time, or the sold-out text (and the shop panel rebuilt when the
    // package has a pending purchase).
    void RefreshSaleCountdown();
    // 0x7DDE60: the server time lies inside the package's stock period (the times kept).
    bool IsSalePeriodActive();
    // 0x7DDF70: the days / hours / minutes until the end of the stock period.
    void CalculateRemainingSaleTime();

    // --- the popup and the dialogs ---
    // 0x7DE110: the cursor is on this tile (with an item mall window).
    bool IsMouseInside();
    // 0x7DE900: pPopup shows the buttons this tile allows and the basket text; the tile is focused.
    void ConfigurePopup(CIFWnd* pPopup);
    // 0x7DDB90: (not while modal) the buy dialog (CNewItemMallConfirmBuy 1200) of the item.
    void ShowBuyDialog();
    // 0x7DDC40: (a package; not while modal) its item information (CIFNewItemMallMessageBox 1201).
    void ShowPackageInformation();
    // 0x7DDD00 / 0x7DDDB0: (not while modal) the add to / remove from basket dialog (1202 / 1203).
    void ShowAddToBasketDialog();
    void ShowRemoveFromBasketDialog();
    // 0x7DE840: bShow: the "ConfirmBuy" controls (1000) created once on top; else removed (not modal).
    void ShowBuyConfirmation(char bShow);
    // 0x7DF560: (not while modal, not a package) the item mall's preview wears the item (an equipment
    // the player cannot wear: the system message instead).
    void PreviewItem();

public:
    DWORD                       m_dwPad36C;             // +0x36C (the CSOItem is 8-aligned)
    CSOItem                     m_displayItem;          // +0x370 (constructed / destroyed only)
    CMallItemData*              m_pSlotData;            // +0x540 SetItem
    CSOPackageItem*             m_pPackageItem;         // +0x544 m_pSlotData's package
    CIFSlotWithHelpForPackage*  m_pIconSlot;            // +0x548 control 900
    DWORD                       m_dw54C;                // +0x54C (not accessed)
    BYTE                        m_bHasSaleInfo;         // +0x550 the status text shows the stock / countdown
    BYTE                        m_bCanPreview;          // +0x551
    BYTE                        m_bBasketMode;          // +0x552 a basket tile (the popup removes)
    BYTE                        m_bSoldOut;             // +0x553
    BYTE                        m_bCountdownActive;     // +0x554 UpdateChildrenAndOrder refreshes the countdown
    BYTE                        m_bIsPackage;           // +0x555 two or more items
    BYTE                        m_bReserved;            // +0x556 (ctor 0)
    BYTE                        m_byPad557;             // +0x557
    CIFListCtrl*                m_pNameList;            // +0x558 control 801
    CIFStatic*                  m_pPriceText;           // +0x55C control 805
    CIFStatic*                  m_pOldPriceText;        // +0x560 control 803
    CIFStatic*                  m_pStatusText;          // +0x564 control 807
    CIFWnd*                     m_pSaleLine;            // +0x568 control 802
    CIFStatic*                  m_apBadges[BADGE_SLOT_COUNT];   // +0x56C controls 1100..
    struct tm                   m_tmSaleBegin;          // +0x580 the stock period (IsSalePeriodActive)
    struct tm                   m_tmSaleEnd;            // +0x5A4
    __time32_t                  m_tSaleBegin;           // +0x5C8
    __time32_t                  m_tSaleEnd;             // +0x5CC
    __time32_t                  m_tNow;                 // +0x5D0
    int                         m_nRemainDays;          // +0x5D4
    int                         m_nRemainHours;         // +0x5D8
    int                         m_nRemainMinutes;       // +0x5DC

private:
    CIFNewItemMallShopItemSlot(const CIFNewItemMallShopItemSlot&);            // not defined
    CIFNewItemMallShopItemSlot& operator=(const CIFNewItemMallShopItemSlot&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallShopItemSlot) == 0x5E0);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_displayItem)    == 0x370);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_pSlotData)      == 0x540);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_pIconSlot)      == 0x548);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_bHasSaleInfo)   == 0x550);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_bBasketMode)    == 0x552);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_bIsPackage)     == 0x555);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_pNameList)      == 0x558);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_pStatusText)    == 0x564);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_apBadges)       == 0x56C);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_tmSaleBegin)    == 0x580);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_tmSaleEnd)      == 0x5A4);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_tSaleBegin)     == 0x5C8);
C_ASSERT(offsetof(CIFNewItemMallShopItemSlot, m_nRemainMinutes) == 0x5DC);

// 0x00EEC668: the CIFNewItemMallShopItemSlot runtime-class record (defined in
// CIFNewItemMallShopItemSlot.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallShopItemSlotRuntimeClass;
