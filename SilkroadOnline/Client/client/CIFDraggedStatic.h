#pragma once

#include <stddef.h>           // offsetof
#include "CIFStatic.h"

struct SGWndRuntimeClass;

// CIFDraggedStatic (RTTI .?AVCIFDraggedStatic@@, IFDraggedStatic.cpp): the drag picture (interface
// window 99) that follows the cursor while a slot is dragged. It carries the slot kind of the drag
// (the window id of the source window, m_nDragId) and the source slot window; it takes no input. sizeof
// 0x388 (the factory CreateObject 0x634AA0 allocates 904 bytes). Runtime-class record 0xEE9518
// (registered at 0xD6A700, deleter 0x634980), base CIFStatic.
//
// Primary vtable 0xD9ACFC (CIFStatic's 52 slots + 1 new); overrides:
//   0 0x6349D0 GetClassMetadataAddress   1 0x634A90 GetClassMetadataValue   2 0x634B10 ~CIFDraggedStatic
//  17 0x634A20 DispatchInputTree        23 0x634A50 SetVisible            new: 52 0x634A00 VirtualHook52
// Secondary (CTextBoard, 0xD9ACB4): only slot 0 0x634A80 (dtor thunk).
class CIFDraggedStatic : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x6349D0): the CIFDraggedStatic runtime-class record (0xEE9518).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x634A90): the record's +0x0C dword (0xEE9524, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6349E0 (scalar deleting 0x634B10 frees through MemCacheFree).
    virtual ~CIFDraggedStatic();
    // slot 17 (0x634A20): no input (AL=0).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x634A50): CIFWnd::SetVisible; shown, the picture goes to the front and takes the mouse
    // capture.
    virtual int SetVisible(unsigned char bVisible);
    // --- new slot ---
    // slot 52 (0x634A00): 0.
    virtual char VirtualHook52();

public:
    // 0x6349A0
    CIFDraggedStatic();

    // 0x634AA0: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFDraggedStatic* CreateObject();
    // 0x634980: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDraggedStatic* pObject);

    // 0x634A30 / 0x634A40: the slot kind of the drag.
    void SetDragId(int nDragId)     { m_nDragId = nDragId; }
    int  GetDragId() const          { return m_nDragId; }

public:
    int         m_nDragId;          // +0x380 the slot kind of the dragged slot (ctor -1)
    CGWnd*      m_pDragSource;      // +0x384 the dragged slot window (set by the source window)

private:
    CIFDraggedStatic(const CIFDraggedStatic&);            // not defined
    CIFDraggedStatic& operator=(const CIFDraggedStatic&); // not defined
};

C_ASSERT(sizeof(CIFDraggedStatic) == 0x388);
C_ASSERT(offsetof(CIFDraggedStatic, m_nDragId)     == 0x380);
C_ASSERT(offsetof(CIFDraggedStatic, m_pDragSource) == 0x384);

// 0x00EE9518: the CIFDraggedStatic runtime-class record (defined in CIFDraggedStatic.cpp).
extern SGWndRuntimeClass g_CIFDraggedStaticRuntimeClass;
