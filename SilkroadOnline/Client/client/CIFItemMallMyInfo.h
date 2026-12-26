#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFSelectableArea;
class CIFStatic;
class CIFButton;

// CIFItemMallMyInfo (RTTI .?AVCIFItemMallMyInfo@@): the "my info" panel of the old item mall (layout
// resinfo\ifitemmallmyinfo.txt): the player's portrait (control 4, the player mini info's face
// render over the face frame), name (10), level (11), silk (12), gift silk (14) and silk points (18),
// and the links to buy silk (7) and to exchange coupons (9), opened in Internet Explorer. The values
// are refreshed when the account's balances or the level change. sizeof 0x39C (registration call
// 0xD72180, factory 0x7C22A0, deleter 0x7C2110). Runtime-class record 0xEEC328, base CIFWnd.
//
// Primary vtable 0xDC938C (CIFWnd's 49 slots); overrides:
//   0 0x7C21A0 GetClassMetadataAddress   1 0x7C2290 GetClassMetadataValue   2 0x7C2960 ~CIFItemMallMyInfo
//   3 0x7C2130 GetSharedDispatchMetadata 10 0x7C2640 OnCreate   12 0x7C24C0 UpdateChildrenAndOrder
// Secondary (CTextBoard) 0xDC9344: only the dtor thunk. Message map 0xDC9334: ResetChildOnEvent
// 0x7C21B0, MarkPortraitDirty 0x7C21D0, OpenSilkBuyPage 0x7C2310, OpenCouponExchangePage 0x7C23B0.
class CIFItemMallMyInfo : public CIFWnd
{
public:
    enum
    {
        CONTROL_PORTRAIT        = 4,
        CONTROL_5               = 5,     // hidden by OnCreate
        CONTROL_BUY_SILK        = 7,     // CIFButton
        CONTROL_COUPON_EXCHANGE = 9,     // CIFButton
        CONTROL_NAME            = 10,
        CONTROL_LEVEL           = 11,
        CONTROL_SILK            = 12,
        CONTROL_GIFT_SILK       = 14,
        CONTROL_GIFT_SILK_LABEL = 15,
        CONTROL_16              = 16,
        CONTROL_17              = 17,
        CONTROL_SILK_POINT      = 18,
        CONTROL_19              = 19,
        CONTROL_21              = 21,
        CONTROL_22              = 22,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7C21A0): the CIFItemMallMyInfo runtime-class record (0xEEC328).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C2290): the record's +0x0C dword (0xEEC334, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C2580 (scalar deleting 0x7C2960 frees through MemCacheFree); the face
    // frame is released.
    virtual ~CIFItemMallMyInfo();
    // slot 3 (0x7C2130): the CIFItemMallMyInfo message map (0xDC9334).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7C2640): the controls, the portrait, the name, balances and level; language 4 has no
    // gift silk (its line hidden, the lines below moved up). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7C24C0): a dirty portrait takes the face render once it exists; changed balances or
    // level are shown again.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x7C2140
    CIFItemMallMyInfo();

    // 0x7C22A0: factory create entry of the runtime-class record: MemCacheAlloc(0x39C) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallMyInfo* CreateObject();
    // 0x7C2110: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallMyInfo* pObject);

    // 0x7C21E0: the account's silk, gift silk and silk points, kept and shown.
    void RefreshCurrencyBalances();
    // 0x7C2450: the player's level, kept and shown.
    void RefreshPlayerLevel();

    // --- message-map handlers ---
    // 0x7C24A0: the buy-silk button (7): OpenSilkBuyPage.
    void OnBuySilkClicked();
    // 0x7C24B0: the coupon-exchange button (9): OpenCouponExchangePage.
    void OnCouponExchangeClicked();
    // 0x7C21B0: the portrait forgets its picture. 1.
    int  ResetChildOnEvent(int wParam, int lParam);
    // 0x7C21D0: the portrait is taken again on the next update. 1.
    int  MarkPortraitDirty(int wParam, int lParam);
    // 0x7C2310: the silk shop page (UIIT_STT_SILKMALL_BUY_SILK_LINK) in Internet Explorer.
    void OpenSilkBuyPage();
    // 0x7C23B0: the coupon exchange page (UIIT_STT_SILKMALL_COUPON_EXCHANGE_LINK) in Internet Explorer.
    void OpenCouponExchangePage();

public:
    DWORD               m_dwGiftSilk;       // +0x36C
    DWORD               m_dwSilk;           // +0x370
    DWORD               m_dwSilkPoint;      // +0x374
    BYTE                m_byLevel;          // +0x378
    BYTE                m_bPortraitDirty;   // +0x379 (ctor 0)
    BYTE                m_pad37A[2];        // +0x37A
    CIFSelectableArea*  m_pPortrait;        // +0x37C control 4
    CIFStatic*          m_pName;            // +0x380 control 10
    CIFStatic*          m_pLevel;           // +0x384 control 11
    CIFStatic*          m_pSilk;            // +0x388 control 12
    CIFStatic*          m_pGiftSilk;        // +0x38C control 14
    CIFStatic*          m_pSilkPoint;       // +0x390 control 18
    CIFButton*          m_pBuySilk;         // +0x394 control 7
    CIFButton*          m_pCouponExchange;  // +0x398 control 9

private:
    CIFItemMallMyInfo(const CIFItemMallMyInfo&);            // not defined
    CIFItemMallMyInfo& operator=(const CIFItemMallMyInfo&); // not defined
};

C_ASSERT(sizeof(CIFItemMallMyInfo) == 0x39C);
C_ASSERT(offsetof(CIFItemMallMyInfo, m_dwGiftSilk) == 0x36C);
C_ASSERT(offsetof(CIFItemMallMyInfo, m_byLevel) == 0x378);
C_ASSERT(offsetof(CIFItemMallMyInfo, m_bPortraitDirty) == 0x379);
C_ASSERT(offsetof(CIFItemMallMyInfo, m_pPortrait) == 0x37C);
C_ASSERT(offsetof(CIFItemMallMyInfo, m_pSilkPoint) == 0x390);
C_ASSERT(offsetof(CIFItemMallMyInfo, m_pCouponExchange) == 0x398);

// 0x00EEC328: the CIFItemMallMyInfo runtime-class record (defined in CIFItemMallMyInfo.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFItemMallMyInfoRuntimeClass;
