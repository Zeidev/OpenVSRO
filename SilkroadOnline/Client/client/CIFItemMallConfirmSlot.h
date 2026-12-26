#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFItemMallConfirmSlot (RTTI .?AVCIFItemMallConfirmSlot@@, IFItemMall.cpp): one row of the old item
// mall's buy dialog (CItemMallConfirmBuy; layout resinfo\ifitemmallconfirmslot.txt): a caption (control
// 4), a unit (5) and a value (3, an edit box) for the price, the silk, the gift silk, the guild points,
// the silk points (with the points button 10 and the "ConfirmPoint" box 400, see CItemMallUsePoint),
// the honor points, the four tokens or the arena honor medals. The older twin of
// CIFNewItemMallConfirmSlot. sizeof 0x378 (the factory CreateObject 0x7C19F0 allocates 888 bytes).
// Runtime-class record 0xEEC308 (registered at 0xD72100, deleter 0x7C18F0), base CIFWnd.
//
// Primary vtable 0xDC9174 (CIFWnd's 49 slots); overrides:
//   0 0x7C1950 GetClassMetadataAddress   1 0x7C19E0 GetClassMetadataValue   2 0x7C1A60 ~CIFItemMallConfirmSlot
//   3 0x7C1910 GetSharedDispatchMetadata 10 0x7C1F30 OnCreate
// Message map 0xDC9120: the points button OnPointButton 0x7C2100.
class CIFItemMallConfirmSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_VALUE         = 3,
        CONTROL_CAPTION       = 4,
        CONTROL_UNIT          = 5,
        CONTROL_POINT_BUTTON  = 10,
        CONTROL_CONFIRM_POINT = 400,
        ROW_PRICE             = 0,      // SetRow's kinds
        ROW_SILK              = 1,
        ROW_GIFT_SILK         = 2,
        ROW_GUILD_POINT       = 3,
        ROW_SILK_POINT        = 4,
        ROW_HONOR_POINT       = 5,
        ROW_TOKEN_1           = 6,      // 6..9: SN_ITEM_ETC_SD_TOKEN_01..04
        ROW_TOKEN_4           = 9,
        ROW_ARENA_HONOR_MEDAL = 10,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7C1950): the CIFItemMallConfirmSlot runtime-class record (0xEEC308).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C19E0): the record's +0x0C dword (0xEEC314, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C1960 (scalar deleting 0x7C1A60 frees through MemCacheFree).
    virtual ~CIFItemMallConfirmSlot();
    // slot 3 (0x7C1910): the message map 0xDC9120.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7C1F30): the "Create" and "PointButton" layouts, everything hidden. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7C1920
    CIFItemMallConfirmSlot();

    // 0x7C19F0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallConfirmSlot* CreateObject();
    // 0x7C18F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallConfirmSlot* pObject);

    // 0x7C1980: the value llValue ("%I64d") shown.
    void SetValue(__int64 llValue);
    // 0x7C1A80 (index SetCurrencyPrice): the row nKind (ROW_*) with llValue: caption, unit and value
    // shown (the silk points row also the points button). Other kinds: nothing.
    void SetRow(UINT nKind, __int64 llValue);
    // 0x7C2030: bShow: the "ConfirmPoint" box created (top level); else removed.
    void ShowConfirmPoint(BYTE bShow);
    // 0x7C20D0 (from CItemMallUsePoint::OnConfirm 0x7C63E0): the buy dialog spends nPoints silk points;
    // the box goes.
    void OnPointAmountSelected(int nPoints);

    // --- message-map handlers ---
    // 0x7C2100 (the points button): the points box.
    void OnPointButton();

public:
    CIFWnd*     m_pConfirmPoint;    // +0x36C control 400
    CIFWnd*     m_pPointButton;     // +0x370 control 10
    DWORD       m_dwUnused374;      // +0x374 (not accessed)

private:
    CIFItemMallConfirmSlot(const CIFItemMallConfirmSlot&);            // not defined
    CIFItemMallConfirmSlot& operator=(const CIFItemMallConfirmSlot&); // not defined
};

C_ASSERT(sizeof(CIFItemMallConfirmSlot) == 0x378);
C_ASSERT(offsetof(CIFItemMallConfirmSlot, m_pConfirmPoint) == 0x36C);
C_ASSERT(offsetof(CIFItemMallConfirmSlot, m_pPointButton)  == 0x370);

// 0x00EEC308: the CIFItemMallConfirmSlot runtime-class record (defined in CIFItemMallConfirmSlot.cpp).
extern SGWndRuntimeClass g_CIFItemMallConfirmSlotRuntimeClass;
