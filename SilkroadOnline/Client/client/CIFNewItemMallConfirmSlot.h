#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFNewItemMallConfirmSlot (RTTI .?AVCIFNewItemMallConfirmSlot@@, IFNewItemMall.cpp): one row of the
// new item mall's buy dialog (CNewItemMallConfirmBuy; layout resinfo\ifnewitemmallconfirmslot.txt): a
// caption (control 4), a unit (5) and a value (3, an edit box, 128 characters) for the price, the silk,
// the gift silk, the guild points, the silk points (with the points button 10 and the "ConfirmPoint"
// box 400), the honor points or the inventory space. sizeof 0x380 (the factory CreateObject 0x7D9390
// allocates 896 bytes). Runtime-class record 0xEEC608 (registered at 0xD72C30, deleter 0x7D92A0), base
// CIFWnd.
//
// Primary vtable 0xDCC25C (CIFWnd's 49 slots); overrides:
//   0 0x7D9300 GetClassMetadataAddress   1 0x7D9380 GetClassMetadataValue   2 0x7D9400 ~CIFNewItemMallConfirmSlot
//   3 0x7D92C0 GetSharedDispatchMetadata 10 0x7D9880 OnCreate
// Secondary (CTextBoard).
// Message map 0xDCC208: the points button OnPointButton 0x7D9A50.
class CIFNewItemMallConfirmSlot : public CIFWnd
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
        ROW_INVENTORY_SPACE   = 700,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7D9300): the CIFNewItemMallConfirmSlot runtime-class record (0xEEC608).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D9380): the record's +0x0C dword (0xEEC614, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D9310 (scalar deleting 0x7D9400 frees through MemCacheFree).
    virtual ~CIFNewItemMallConfirmSlot();
    // slot 3 (0x7D92C0): the message map 0xDCC208.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7D9880): the "Create" and "PointButton" layouts, everything hidden. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D92D0
    CIFNewItemMallConfirmSlot();

    // 0x7D9390: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallConfirmSlot* CreateObject();
    // 0x7D92A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallConfirmSlot* pObject);

    // 0x7D9420: the row nKind (ROW_*) with llValue: caption, unit and value shown (the silk points row
    // also the points button, its caption 15 pixels further left). Other kinds: nothing.
    void SetRow(UINT nKind, __int64 llValue);
    // 0x7D9330: the value llValue (number text) shown.
    void SetValue(__int64 llValue);
    // 0x7D9980: bShow: the "ConfirmPoint" box created (top level); else removed.
    void ShowConfirmPoint(BYTE bShow);
    // 0x7D9A20 (from CItemMallUsePoint::OnConfirm 0x7C63E0): the buy dialog spends nPoints silk points;
    // the box goes.
    void ConfirmPoints(int nPoints);

    // --- message-map handlers ---
    // 0x7D9A50 (the points button): the points box.
    void OnPointButton();

public:
    CIFWnd*     m_pConfirmPoint;    // +0x36C control 400
    CIFWnd*     m_pPointButton;     // +0x370 control 10
    DWORD       m_adwUnused374[3];  // +0x374 (not accessed)

private:
    CIFNewItemMallConfirmSlot(const CIFNewItemMallConfirmSlot&);            // not defined
    CIFNewItemMallConfirmSlot& operator=(const CIFNewItemMallConfirmSlot&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallConfirmSlot) == 0x380);
C_ASSERT(offsetof(CIFNewItemMallConfirmSlot, m_pConfirmPoint) == 0x36C);
C_ASSERT(offsetof(CIFNewItemMallConfirmSlot, m_pPointButton)  == 0x370);

// 0x00EEC608: the CIFNewItemMallConfirmSlot runtime-class record (defined in CIFNewItemMallConfirmSlot.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallConfirmSlotRuntimeClass;
