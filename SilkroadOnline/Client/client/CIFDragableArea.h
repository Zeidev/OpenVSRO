#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFDragableArea (RTTI .?AVCIFDragableArea@@, IFDragableArea.cpp): an invisible band (the caption of
// CIFMainFrame and of the message boxes) that moves its parent window while the left button is held
// over it. sizeof 0x37C (the factory CreateObject 0x6A1B00 allocates 892 bytes). Runtime-class record
// 0xEEA6BC (registered at 0xD6C330, deleter 0x6A1B90), base CIFWnd.
//
// Primary vtable 0xDA64F4 (CIFWnd's 49 slots); overrides:
//   0 0x6A1910 GetClassMetadataAddress   1 0x6A1AF0 GetClassMetadataValue   2 0x6A1B70 ~CIFDragableArea
//  10 0x6A1940 OnCreate   12 0x6A1950 UpdateChildrenAndOrder   17 0x6A1A30 DispatchInputTree
//  29 0x6A1A00 StubReturnZero29 (the button released)   30 0x6A1980 StubReturnZero30 (the button pressed)
// The dragging state is CIFWnd's byte property (SetByteProperty).
class CIFDragableArea : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6A1910): the CIFDragableArea runtime-class record (0xEEA6BC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6A1AF0): the record's +0x0C dword (0xEEA6C8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6A1920 (scalar deleting 0x6A1B70 frees through MemCacheFree).
    virtual ~CIFDragableArea();
    // slot 10 (0x6A1940): brought to the front of its siblings. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6A1950): a drag ends when the parent is hidden (nothing else is updated).
    virtual void UpdateChildrenAndOrder();
    // slot 17 (0x6A1A30): WM_MOUSEMOVE while dragging moves the parent under the cursor; WM_LBUTTONDOWN /
    // WM_LBUTTONUP go to slots 30 / 29. AL=0.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 29 (0x6A1A00): the button released: to the front, the capture released, no drag. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 30 (0x6A1980): the button pressed: the parent and the band raised, the mouse captured, the
    // grab point kept, the interface's overlay windows raised. 1.
    virtual int StubReturnZero30(int nFlags, int x, int y);

public:
    // 0x6A18A0
    CIFDragableArea();

    // 0x6A1B00: factory create entry of the runtime-class record: MemCacheAlloc(0x37C) + ctor; NULL
    // when the allocation fails.
    static CIFDragableArea* CreateObject();
    // 0x6A1B90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDragableArea* pObject);

public:
    int     m_nGrabX;           // +0x36C the cursor's offset from the parent's position (slot 30)
    int     m_nGrabY;           // +0x370
    DWORD   m_adwUnused374[2];  // +0x374 (not accessed)

private:
    CIFDragableArea(const CIFDragableArea&);            // not defined
    CIFDragableArea& operator=(const CIFDragableArea&); // not defined
};

C_ASSERT(sizeof(CIFDragableArea) == 0x37C);
C_ASSERT(offsetof(CIFDragableArea, m_nGrabX) == 0x36C);
C_ASSERT(offsetof(CIFDragableArea, m_nGrabY) == 0x370);

// 0x00EEA6BC: the CIFDragableArea runtime-class record (defined in CIFDragableArea.cpp).
extern SGWndRuntimeClass g_CIFDragableAreaRuntimeClass;
