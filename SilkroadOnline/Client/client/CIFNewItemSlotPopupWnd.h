#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFButton;
class CIFNewItemMallShopItemSlot;

// CIFNewItemSlotPopupWnd (RTTI .?AVCIFNewItemSlotPopupWnd@@): the button popup of the new item mall's
// item tiles (CIFNewItemMall control 100, layout resinfo\ifnewitemslotpopupwnd.txt): preview (10),
// buy (11), package information (12) and the basket button (13, add / remove); the hovered tile
// (CIFNewItemMallShopItemSlot) moves it over itself. It hides when the cursor leaves it and its tile.
// sizeof 0x7C8 (the factory CreateObject 0x7E6650 allocates 1992 bytes). Runtime-class record 0xEEC6E8
// (registered at 0xD73080, deleter 0x7E6530), base CIFFrame.
//
// Primary vtable 0xDCD224 (CIFFrame's 50 slots); overrides:
//   0 0x7E65B0 GetClassMetadataAddress   1 0x7E6640 GetClassMetadataValue   2 0x7E66C0 ~CIFNewItemSlotPopupWnd
//   3 0x7E6550 GetSharedDispatchMetadata 10 0x7E66E0 OnCreate             12 0x7E6790 UpdateChildrenAndOrder
// Secondary (CTextBoard, 0xDCD1DC).
// Message map 0xDCD1CC: OnBasketClicked 0x7E6610 (button 13).
class CIFNewItemSlotPopupWnd : public CIFFrame
{
public:
    enum
    {
        CONTROL_PREVIEW = 10,
        CONTROL_BUY     = 11,
        CONTROL_INFO    = 12,
        CONTROL_BASKET  = 13,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7E65B0): the CIFNewItemSlotPopupWnd runtime-class record (0xEEC6E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7E6640): the record's +0x0C dword (0xEEC6F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7E65C0 (scalar deleting 0x7E66C0 frees through MemCacheFree).
    virtual ~CIFNewItemSlotPopupWnd();
    // slot 3 (0x7E6550): the message map 0xDCD1CC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7E66E0): CIFFrame::OnCreate, the layout, the buttons (preview and information
    // disabled). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7E6790): with the cursor off this popup and its tile: hidden, the buttons disabled,
    // the basket text back to "add", the tile picture unfocused.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x7E6560
    CIFNewItemSlotPopupWnd();

    // 0x7E6650: factory create entry of the runtime-class record: MemCacheAlloc(0x7C8) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemSlotPopupWnd* CreateObject();
    // 0x7E6530: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemSlotPopupWnd* pObject);

    // 0x7E68A0: the tile the popup belongs to (NULL: none); the previous tile's picture unfocused.
    void SetSourceSlot(CIFNewItemMallShopItemSlot* pSlot);

    // --- message-map handlers ---
    // 0x7E65E0: the preview button (10): the source slot previews its item.
    void OnPreviewClicked();
    // 0x7E65F0: the buy button (11): the source slot opens its buy dialog.
    void OnBuyClicked();
    // 0x7E6600: the info button (12): the source slot shows its package information.
    void OnInfoClicked();
    // 0x7E6610 (button 13): the tile's remove from / add to basket dialog.
    void OnBasketClicked();

public:
    CIFNewItemMallShopItemSlot* m_pSourceSlot;      // +0x7B0
    CIFNewItemMallShopItemSlot* m_pPrevSourceSlot;  // +0x7B4 the tile whose picture was focused
    CIFButton*                  m_pPreviewButton;   // +0x7B8 control 10
    CIFButton*                  m_pBuyButton;       // +0x7BC control 11
    CIFButton*                  m_pInfoButton;      // +0x7C0 control 12
    CIFButton*                  m_pBasketButton;    // +0x7C4 control 13

private:
    CIFNewItemSlotPopupWnd(const CIFNewItemSlotPopupWnd&);            // not defined
    CIFNewItemSlotPopupWnd& operator=(const CIFNewItemSlotPopupWnd&); // not defined
};

C_ASSERT(sizeof(CIFNewItemSlotPopupWnd) == 0x7C8);
C_ASSERT(offsetof(CIFNewItemSlotPopupWnd, m_pSourceSlot)   == 0x7B0);
C_ASSERT(offsetof(CIFNewItemSlotPopupWnd, m_pPreviewButton) == 0x7B8);
C_ASSERT(offsetof(CIFNewItemSlotPopupWnd, m_pBasketButton) == 0x7C4);

// 0x00EEC6E8: the CIFNewItemSlotPopupWnd runtime-class record (defined in CIFNewItemSlotPopupWnd.cpp).
extern SGWndRuntimeClass g_CIFNewItemSlotPopupWndRuntimeClass;
