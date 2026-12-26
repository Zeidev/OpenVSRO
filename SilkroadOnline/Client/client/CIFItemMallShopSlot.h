#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFButton;
class CIFSlotWithHelpForPackage;
class CIFStatic;
class CMallItemData;
class CSOPackageItem;

// CIFItemMallShopSlot (RTTI .?AVCIFItemMallShopSlot@@, IFItemMallShop.cpp): one goods tile of a page of
// the old item mall's shop windows (CIFItemMallShop and its pages: layout resinfo\ifitemmallshopslot.txt):
// the package icon (control 1, a CIFSlotWithHelpForPackage from "ShopSlotIconForPackage"), its name
// (11), its silk price (10) and five action buttons (controls 3..7: preview, buy, -, wish list, -)
// whose states (0 hidden, 1 shown disabled, 2 shown enabled) the shop page sets. The buy button opens
// the buy dialog CItemMallConfirmBuy (layout "ConfirmBuy", control 400) on this tile. sizeof 0x578
// (the factory CreateObject 0x7CE790 allocates 1400 bytes). Runtime-class record 0xEEC488 (registered
// at 0xD725D0, deleter 0x7CFD50), base CIFWnd.
//
// Primary vtable 0xDCAB8C (CIFWnd's 49 slots); overrides:
//   0 0x7CE4D0 GetClassMetadataAddress   1 0x7CE780 GetClassMetadataValue   2 0x7CE800 ~CIFItemMallShopSlot
//   3 0x7CE420 GetSharedDispatchMetadata 4 0x7CE430 ReturnMinusOneForArgument (the action button ids)
//  10 0x7CEEA0 OnCreate                23 0x7CE550 SetVisible
// Secondary (CTextBoard): only slot 0 0x7CE770 (dtor thunk).
// Message map 0xDCAB38: OnActionButtonClicked 0x7CF960, OnMessageBoxResult 0x7CF040.
class CIFItemMallShopSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_ICON          = 1,
        CONTROL_ACTION_FIRST  = 3,      // controls 3..7
        CONTROL_PRICE         = 10,
        CONTROL_NAME          = 11,
        CONTROL_CONFIRM_BUY   = 400,

        ACTION_COUNT          = 5,
        ACTION_PREVIEW        = 0,
        ACTION_BUY            = 1,
        ACTION_WISH_LIST      = 3,      // add / remove (the wish list page, kind 7)

        ACTION_HIDDEN         = 0,      // m_abyActionState
        ACTION_DISABLED       = 1,
        ACTION_ENABLED        = 2,

        KIND_WISH_LIST        = 7,      // m_byKind of the wish list page's tiles
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7CE4D0): the CIFItemMallShopSlot runtime-class record (0xEEC488).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7CE780): the record's +0x0C dword (0xEEC494, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7CE4E0 (scalar deleting 0x7CE800 frees through MemCacheFree).
    virtual ~CIFItemMallShopSlot();
    // slot 3 (0x7CE420): the message map 0xDCAB38.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7CE430): the action button ids 3..7 map to 3; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7CEEA0): the "Create" and "ShopSlotIconForPackage" layouts, the controls, the icon slot
    // set up (store kind 53, mode 1), every action button enabled. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x7CE550): the content controls shown / hidden (the action buttons by their states). The
    // tile itself is not shown or hidden (CIFWnd's SetVisible is not called).
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x7CE460
    CIFItemMallShopSlot();

    // 0x7CE790: factory create entry of the runtime-class record: MemCacheAlloc(0x578) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallShopSlot* CreateObject();
    // 0x7CFD50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallShopSlot* pObject);

    // 0x7CE700 (the pages' default): for byKind <= 7 the states {disabled, enabled, disabled, enabled,
    // disabled}. Returns 1 then.
    char SetDefaultActionStates(BYTE byKind);
    // 0x7CE730: the five action button states (ACTION_HIDDEN / _DISABLED / _ENABLED).
    void SetActionStates(BYTE byState0, BYTE byState1, BYTE byState2, BYTE byState3, BYTE byState4);
    // 0x7CE820: the five action button captions.
    void SetActionLabels(const LWString& strLabel0, const LWString& strLabel1, const LWString& strLabel2,
                         const LWString& strLabel3, const LWString& strLabel4);
    // 0x7CF2C0: the goods pItem of a page of kind byKind: the icon (64-pixel, the badge of the shop's
    // tab), the name with its count, the silk price.
    void SetItem(BYTE byKind, CMallItemData* pItem);
    // 0x7CF210: bShow: the buy dialog (layout "ConfirmBuy", control 400) created unless it is there;
    // else removed.
    void ShowConfirmBuy(BYTE bShow);

    // --- message-map handlers ---
    // 0x7CF960: the clicked action button runs its action.
    void OnActionButtonClicked();
    // 0x7CF040: the answer of the mall's confirmation box (store layout): yes on a buy question (12)
    // buys, on a wish-list question adds (13) / removes (14) the goods. 1.
    int OnMessageBoxResult(int nParam, int nAnswer);

private:
    // 0x7CF8E0: the action nAction (0 preview, 1 buy, 3 wish list) unless a purchase is pending.
    void OnActionButton(BYTE nAction);
    // 0x7CF7E0: a single wearable item of the goods tried on in the preview (text
    // UIIT_MSG_STRGERR_EQUIPITEM when it cannot be worn).
    void OnPreviewButton();
    // 0x7CF2B0: ShowConfirmBuy(1).
    void OnBuyButton();
    // 0x7CE8E0: the mall's confirmation box asks to add the goods to the wish list (type 13).
    void AskAddToWishList(int nUnused);
    // 0x7CED10: the mall's confirmation box asks to remove the goods from the wish list (type 14).
    void AskRemoveFromWishList();

public:
    BYTE                        m_byKind;           // +0x36C SetItem (OnCreate: 0xFF): the page kind
    BYTE                        m_abyPad36D[3];     // +0x36D
    CMallItemData*              m_pItem;            // +0x370 SetItem
    DWORD                       m_dwPad374;         // +0x374 (alignment of the item)
    CSOItem                     m_PreviewItem;      // +0x378 (ctor 0x8BEF90 / dtor 0x8BEDD0; not used here)
    CSOPackageItem*             m_pPackageItem;     // +0x548 SetItem: the goods
    DWORD                       m_dw54C;            // +0x54C (not accessed)
    CIFSlotWithHelpForPackage*  m_pIcon;            // +0x550 control 1
    CIFWnd*                     m_pName;            // +0x554 control 11
    CIFStatic*                  m_pPrice;           // +0x558 control 10
    CIFButton*                  m_apActionButtons[ACTION_COUNT];    // +0x55C controls 3..7
    BYTE                        m_abyActionState[ACTION_COUNT];     // +0x570 ACTION_*
    BYTE                        m_abyPad575[3];     // +0x575

private:
    CIFItemMallShopSlot(const CIFItemMallShopSlot&);            // not defined
    CIFItemMallShopSlot& operator=(const CIFItemMallShopSlot&); // not defined
};

C_ASSERT(sizeof(CIFItemMallShopSlot) == 0x578);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_byKind)          == 0x36C);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_pItem)           == 0x370);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_PreviewItem)     == 0x378);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_pPackageItem)    == 0x548);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_pIcon)           == 0x550);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_pName)           == 0x554);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_pPrice)          == 0x558);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_apActionButtons) == 0x55C);
C_ASSERT(offsetof(CIFItemMallShopSlot, m_abyActionState)  == 0x570);

// 0x00EEC488: the CIFItemMallShopSlot runtime-class record (defined in CIFItemMallShopSlot.cpp).
extern SGWndRuntimeClass g_CIFItemMallShopSlotRuntimeClass;
