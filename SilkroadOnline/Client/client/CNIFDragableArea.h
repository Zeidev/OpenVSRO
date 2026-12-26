#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

struct SGWndRuntimeClass;

// CNIFDragableArea (RTTI .?AVCNIFDragableArea@@, sriflib NIFDraggableArea.cpp): the NIF twin of
// CIFDragableArea - an invisible band (the caption of CNIFMainFrame and of the NIF message boxes) that
// moves its parent window while the left button is held over it. sizeof 0x358 (the factory
// CreateObject 0x482660 allocates 856 bytes). Runtime-class record 0x115E0B0 (registered at 0xD64A60,
// deleter 0x4826F0), base CNIFWnd.
//
// Primary vtable 0xE1871C (CNIFWnd's 50 slots); overrides:
//   0 0x482640 GetClassMetadataAddress   1 0x482650 GetClassMetadataValue   2 0x482740 ~CNIFDragableArea
//  10 0x482790 OnCreate   12 0x4827A0 UpdateChildrenAndOrder   17 0x482860 DispatchInputTree
//  29 0x482840 StubReturnZero29 (the button released)   30 0x4827D0 StubReturnZero30 (the button pressed)
// The dragging state is CNIFWnd's +0x1F4 flag byte (SetFlag1F4).
class CNIFDragableArea : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x482640): the CNIFDragableArea runtime-class record (0x115E0B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x482650): the record's +0x0C dword (0x115E0BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: the destructor (scalar deleting 0x482740 frees through MemCacheFree).
    virtual ~CNIFDragableArea();
    // slot 10 (0x482790): brought to the front of its siblings. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x4827A0): a drag ends when the parent is hidden (nothing else is updated).
    virtual void UpdateChildrenAndOrder();
    // slot 17 (0x482860): WM_MOUSEMOVE while dragging moves the parent under the cursor; WM_LBUTTONDOWN /
    // WM_LBUTTONUP go to slots 30 / 29. AL=0.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 29 (0x482840): the button released: to the front, the capture released, no drag. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 30 (0x4827D0): the button pressed: the parent and the band raised, the mouse captured, the
    // grab point kept. 1.
    virtual int StubReturnZero30(int nFlags, int x, int y);

public:
    // (inlined into the factory 0x482660)
    CNIFDragableArea();

    // 0x482660: factory create entry of the runtime-class record: MemCacheAlloc(0x358) + ctor; NULL
    // when the allocation fails.
    static CNIFDragableArea* CreateObject();
    // 0x4826F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFDragableArea* pObject);

public:
    int     m_nGrabX;           // +0x348 the cursor's offset from the parent's position (slot 30)
    int     m_nGrabY;           // +0x34C
    DWORD   m_adwUnused350[2];  // +0x350 (not accessed)

private:
    CNIFDragableArea(const CNIFDragableArea&);            // not defined
    CNIFDragableArea& operator=(const CNIFDragableArea&); // not defined
};

C_ASSERT(sizeof(CNIFDragableArea) == 0x358);
C_ASSERT(offsetof(CNIFDragableArea, m_nGrabX) == 0x348);
C_ASSERT(offsetof(CNIFDragableArea, m_nGrabY) == 0x34C);

// 0x0115E0B0: the CNIFDragableArea runtime-class record (defined in CNIFDragableArea.cpp).
extern SGWndRuntimeClass g_CNIFDragableAreaRuntimeClass;
