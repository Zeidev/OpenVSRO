#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFScrollBar.h"

class CIFButton;
struct SGWndRuntimeClass;

// CIFHorizontalScroll (RTTI .?AVCIFHorizontalScroll@@): the horizontal scroll bar of the CIF
// interface. A CIFScrollBar whose layout (resinfo\ifhorizontalscroll.txt, section "Create") adds the
// left arrow (control 0), the right arrow (control 1) and the thumb (control 2), each given its
// normal and pressed picture (HScrollup / HScrolldown / HScrollthumb.ddj). sizeof 0x3B8 (the factory
// CreateObject 0x658BD0 allocates 952 bytes; registration at 0xD6B5E0). Runtime-class record 0xEE9908
// (base CIFScrollBar).
//
// Not ported (dead in the original): SetRangeAndLayout 0x658A10 (no callers).
//
// Primary vtable 0xD9F3B4 (CIFScrollBar's 49 slots); overrides:
//   0 0x6589E0 GetClassMetadataAddress   1 0x658BC0 GetClassMetadataValue   2 0x658C40 ~CIFHorizontalScroll
//  10 0x658C60 OnCreate
// Secondary (CTextBoard, 0xD9F36C): 0 0x658BB0 dtor thunk, 11 0x658E30 DrawPrimaryTexture.
class CIFHorizontalScroll : public CIFScrollBar
{
public:
    // --- CIFScrollBar slot overrides ---
    // slot 0 (0x6589E0): the CIFHorizontalScroll runtime-class record (0xEE9908).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x658BC0): the record's +0x0C dword (0xEE9914, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6589F0 (scalar deleting 0x658C40 frees through MemCacheFree).
    virtual ~CIFHorizontalScroll();
    // slot 10 (0x658C60): CIFScrollBar's reset, the layout's three parts with their pictures, the
    // parts bound to the bar. AL=1.
    virtual char OnCreate(int nParam);

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 11 (0x658E30): draw the track picture with the texture-factor alpha.
    virtual void DrawPrimaryTexture();

public:
    // 0x6589B0: horizontal.
    CIFHorizontalScroll();

    // 0x658BD0: factory create entry of the runtime-class record: MemCacheAlloc(0x3B8) + ctor; NULL
    // when the allocation fails.
    static CIFHorizontalScroll* CreateObject();
    // 0x658990: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFHorizontalScroll* pObject);

    enum
    {
        CONTROL_LEFT  = 0,
        CONTROL_RIGHT = 1,
        CONTROL_THUMB = 2,
    };

public:
    CIFButton* m_pLeftButton;    // +0x3AC control 0
    CIFButton* m_pRightButton;   // +0x3B0 control 1
    CIFButton* m_pThumbButton;   // +0x3B4 control 2

private:
    CIFHorizontalScroll(const CIFHorizontalScroll&);            // not defined
    CIFHorizontalScroll& operator=(const CIFHorizontalScroll&); // not defined
};

C_ASSERT(sizeof(CIFHorizontalScroll) == 0x3B8);
C_ASSERT(offsetof(CIFHorizontalScroll, m_pLeftButton)  == 0x3AC);
C_ASSERT(offsetof(CIFHorizontalScroll, m_pRightButton) == 0x3B0);
C_ASSERT(offsetof(CIFHorizontalScroll, m_pThumbButton) == 0x3B4);

// 0x00EE9908: the CIFHorizontalScroll runtime-class record (defined in CIFHorizontalScroll.cpp).
extern SGWndRuntimeClass g_CIFHorizontalScrollRuntimeClass;
