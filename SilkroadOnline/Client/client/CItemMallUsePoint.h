#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

class CIFWnd;

// CItemMallUsePoint (RTTI .?AVCItemMallUsePoint@@, layout resinfo\ifitemmallusepoint.txt): the small
// dialog in which the player types how many silk points to spend on an item mall purchase. A
// CIFFrame with a drag area over its title (control 100, the whole width less 21), a read-only
// field showing the silk points the player owns (control 40) and the edit for the amount to spend
// (control 41, limited to the silk points). Its confirm button hands the typed amount to the parent
// window (the item mall confirm slot, the message box, the new item mall message box or the new item
// mall confirm slot). sizeof 0x7B4 (the factory CreateObject 0x7C6350 allocates 1972 bytes).
// Runtime-class record 0xEEC368 (registered at 0xD72370 under CIFFrame's 0xEECB14), class id 0xEEC374.
//
// Primary vtable 0xDC9744 (50 slots = CIFFrame's); overrides:
//   0 0x7C6300 GetClassMetadataAddress   1 0x7C6340 GetClassMetadataValue   2 0x7C6310 ~CItemMallUsePoint
//   3 0x7C62D0 GetSharedDispatchMetadata (the message map 0xDC96F0)         10 0x7C6560 OnCreate
// Secondary (CTextBoard, 0xDC96FC): only slot 0 (dtor thunk).
class CItemMallUsePoint : public CIFFrame
{
public:
    // Control ids of the layout.
    enum
    {
        CONTROL_OWNED_POINTS = 40,    // the silk points the player owns (shown, not typed into)
        CONTROL_USE_POINTS   = 41,    // the amount to spend (typed number)
        CONTROL_DRAG_AREA    = 100,   // created by OnCreate over the title
    };

    // slot 0 (0x7C6300): the CItemMallUsePoint runtime-class record (0xEEC368).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7C6340): the record's +0x0C dword (0xEEC374, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7C6310 (scalar deleting 0x7C63C0 frees through MemCacheFree).
    virtual ~CItemMallUsePoint();
    // slot 3 (0x7C62D0): the CItemMallUsePoint message map (0xDC96F0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7C6560): CIFFrame::OnCreate, build the layout, add the drag area, show the owned silk
    // points, limit the typed amount to them, focus the edit, bring the window to the front and centre
    // it. 1.
    virtual char OnCreate(int nParam);

public:
    // 0x7C62E0: CIFFrame base and both vptrs.
    CItemMallUsePoint();

    // 0x7C6350: factory create entry of the runtime-class record: MemCacheAlloc(0x7B4) + ctor; NULL
    // when the allocation fails.
    static CItemMallUsePoint* CreateObject();
    // 0x7C62B0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CItemMallUsePoint* pObject);

    // --- message-map handlers ---
    // 0x7C63E0 (the confirm button): read the typed amount and hand it to the parent window by its
    // class: the item mall confirm slot, the message box (as its maximum quantity), the new item mall
    // message box (points to use) or the new item mall confirm slot. Another parent: nothing.
    void OnConfirm();

public:
    CIFWnd* m_pDragArea;      // +0x7B0 control 100 (set by OnCreate)
};

C_ASSERT(sizeof(CItemMallUsePoint) == 0x7B4);
C_ASSERT(offsetof(CItemMallUsePoint, m_pDragArea) == 0x7B0);

// 0x00EEC368: the CItemMallUsePoint runtime-class record (defined in CItemMallUsePoint.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CItemMallUsePointRuntimeClass;
