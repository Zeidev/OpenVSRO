#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFWndResizer (RTTI .?AVCIFWndResizer@@): the resize grip of a resizable window: the left button
// captures the mouse; while it is held an outline of the new parent size follows the mouse; on release
// the parent takes that size. The size is kept between the grip's own size and optional bounds
// (SetResizeBounds; -1 = no maximum). sizeof 0x38C (the factory CreateObject 0x56A8D0 allocates 908
// bytes). Runtime-class record 0xEE7BC8 (registered at 0xD660A0, deleter 0x56A3F0), base CIFWnd.
//
// Primary vtable 0xD8AB9C (CIFWnd's 49 slots); overrides:
//   0 0x56A430 GetClassMetadataAddress   1 0x56A5F0 GetClassMetadataValue   2 0x56A670 ~CIFWndResizer
//  13 0x56A770 DispatchEnabledPhases    29 0x56A690 (left button released) 30 0x56A440 (left button pressed)
// Secondary (CTextBoard): only the destructor thunk (0x56A5E0).
class CIFWndResizer : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x56A430): the CIFWndResizer runtime-class record (0xEE7BC8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x56A5F0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x56A410 (scalar deleting 0x56A670 frees through MemCacheFree).
    virtual ~CIFWndResizer();
    // slot 13 (0x56A770): CIFWnd's draw; while the grip holds the mouse, the outline of the parent's new size.
    virtual int DispatchEnabledPhases();
    // slot 29 (0x56A690): (the left button released at (x, y)): the parent takes the new size; the mouse is released. Returns 1.
    virtual int StubReturnZero29(int arg1, int arg2, int arg3);
    // slot 30 (0x56A440): (the left button pressed at (x, y)): the grab point and the parent's edge offsets kept; the mouse captured. Returns 1.
    virtual int StubReturnZero30(int arg1, int arg2, int arg3);

public:
    // 0x56A600
    CIFWndResizer();

    // 0x56A8D0: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFWndResizer* CreateObject();
    // 0x56A3F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWndResizer* pObject);

    // 0x56A4B0 (ctor; CIFWnd 0x6524E0): the minimum (at least the grip's own size) and maximum size
    // (-1: none; at least the minimum) of the parent.
    void SetResizeBounds(int nMinWidth, int nMinHeight, int nMaxWidth, int nMaxHeight);

private:
    // 0x56A580: *pWidth / *pHeight kept inside the bounds.
    void ClampSize(int* pWidth, int* pHeight);

public:
    int m_nGrabX;           // +0x36C mouse position at the press
    int m_nGrabY;           // +0x370
    int m_nRightOffset;     // +0x374 the parent's right edge minus the grab x
    int m_nBottomOffset;    // +0x378 the parent's bottom edge minus the grab y
    int m_nMinWidth;        // +0x37C SetResizeBounds
    int m_nMinHeight;       // +0x380
    int m_nMaxWidth;        // +0x384 (-1: none)
    int m_nMaxHeight;       // +0x388 (-1: none)

private:
    CIFWndResizer(const CIFWndResizer&);            // not defined
    CIFWndResizer& operator=(const CIFWndResizer&); // not defined
};

C_ASSERT(sizeof(CIFWndResizer) == 0x38C);
C_ASSERT(offsetof(CIFWndResizer, m_nGrabX)       == 0x36C);
C_ASSERT(offsetof(CIFWndResizer, m_nRightOffset) == 0x374);
C_ASSERT(offsetof(CIFWndResizer, m_nMinWidth)    == 0x37C);
C_ASSERT(offsetof(CIFWndResizer, m_nMaxHeight)   == 0x388);

// 0xEE7BC8: the CIFWndResizer runtime-class record (defined in CIFWndResizer.cpp).
extern SGWndRuntimeClass g_CIFWndResizerRuntimeClass;
