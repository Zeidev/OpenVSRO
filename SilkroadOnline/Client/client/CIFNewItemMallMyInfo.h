#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFButton;

// CIFNewItemMallMyInfo (RTTI .?AVCIFNewItemMallMyInfo@@, IFNewItemMall.cpp): the account panel of the
// new item mall (layout resinfo\ifnewitemmallmyinfo.txt): the character name (control 210) and level
// (209), the silk (208), the gift silk (207) and the silk points (206; hidden with language 4), the buy
// silk / coupon links (212 / 211; disabled without a link text). Kept in step with CGInterface's silk
// values and the player's level by UpdateChildrenAndOrder. sizeof 0x398 (the factory CreateObject
// 0x7DD460 allocates 920 bytes). Runtime-class record 0xEEC648 (registered at 0xD72E80, deleter
// 0x7DD2F0), base CIFWnd.
//
// Primary vtable 0xDCC774 (CIFWnd's 49 slots); overrides:
//   0 0x7DD370 GetClassMetadataAddress   1 0x7DD450 GetClassMetadataValue   2 0x7DD4D0 ~CIFNewItemMallMyInfo
//   3 0x7DD310 GetSharedDispatchMetadata 10 0x7DD710 OnCreate              12 0x7DD6A0 UpdateChildrenAndOrder
// Secondary (CTextBoard).
// Message map 0xDCC720.
class CIFNewItemMallMyInfo : public CIFWnd
{
public:
    enum
    {
        CONTROL_POINT_ICON      = 200,
        CONTROL_POINT_CAPTION_1 = 203,
        CONTROL_POINT_CAPTION_2 = 204,
        CONTROL_POINTS          = 206,
        CONTROL_GIFT_SILK       = 207,
        CONTROL_SILK            = 208,
        CONTROL_LEVEL           = 209,
        CONTROL_NAME            = 210,
        CONTROL_COUPON_LINK     = 211,
        CONTROL_BUY_SILK_LINK   = 212,
        CONTROL_HIDDEN_213      = 213,
        CHILD_FOCUS             = 11,       // OnCreate: GetChildById(11) (result not used)
        LANGUAGE_NO_POINTS      = 4,        // SClientSettings::dwLanguage without silk points
        MIN_LINK_TEXT_LENGTH    = 5,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7DD370): the CIFNewItemMallMyInfo runtime-class record (0xEEC648).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7DD450): the record's +0x0C dword (0xEEC654, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7DD380 (scalar deleting 0x7DD4D0 frees through MemCacheFree).
    virtual ~CIFNewItemMallMyInfo();
    // slot 3 (0x7DD310): the message map 0xDCC720.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x7DD680: the buy-silk link (212): OpenBuySilkPage.
    void OnBuySilkLinkClicked();
    // 0x7DD690: the coupon link (211): OpenCouponExchangePage.
    void OnCouponLinkClicked();
    // slot 10 (0x7DD710): the layout, the controls, the name, the silk and the level. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7DD6A0): a changed silk value or level is shown again (no CIFWnd update).
    virtual void UpdateChildrenAndOrder();

public:
    // 0x7DD320
    CIFNewItemMallMyInfo();

    // 0x7DD460: factory create entry of the runtime-class record: MemCacheAlloc(0x398) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallMyInfo* CreateObject();
    // 0x7DD2F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallMyInfo* pObject);

    // 0x7DD3A0: take and show the silk, the gift silk and the silk points.
    void RefreshSilk();
    // 0x7DD630: take and show the player's level.
    void RefreshLevel();

public:
    DWORD       m_dwGiftSilk;       // +0x36C CGInterface +0x4B0
    DWORD       m_dwSilk;           // +0x370 CGInterface +0x4AC
    DWORD       m_dwSilkPoints;     // +0x374 CGInterface +0x4B4
    BYTE        m_byLevel;          // +0x378 the shown level
    BYTE        m_abyPad379[3];     // +0x379
    CIFStatic*  m_pName;            // +0x37C control 210
    CIFStatic*  m_pLevel;           // +0x380 control 209
    CIFStatic*  m_pSilk;            // +0x384 control 208
    CIFStatic*  m_pGiftSilk;        // +0x388 control 207
    CIFStatic*  m_pSilkPoints;      // +0x38C control 206
    CIFButton*  m_pBuySilkLink;     // +0x390 control 212
    CIFButton*  m_pCouponLink;      // +0x394 control 211

private:
    CIFNewItemMallMyInfo(const CIFNewItemMallMyInfo&);            // not defined
    CIFNewItemMallMyInfo& operator=(const CIFNewItemMallMyInfo&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallMyInfo) == 0x398);
C_ASSERT(offsetof(CIFNewItemMallMyInfo, m_dwGiftSilk)  == 0x36C);
C_ASSERT(offsetof(CIFNewItemMallMyInfo, m_byLevel)     == 0x378);
C_ASSERT(offsetof(CIFNewItemMallMyInfo, m_pName)       == 0x37C);
C_ASSERT(offsetof(CIFNewItemMallMyInfo, m_pSilkPoints) == 0x38C);
C_ASSERT(offsetof(CIFNewItemMallMyInfo, m_pCouponLink) == 0x394);

// 0x00EEC648: the CIFNewItemMallMyInfo runtime-class record (defined in CIFNewItemMallMyInfo.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallMyInfoRuntimeClass;
