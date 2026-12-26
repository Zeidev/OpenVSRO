#pragma once

#include <windows.h>
#include "CNIFWnd.h"

struct SGWndRuntimeClass;

// CNIFSlot (RTTI .?AVCNIFSlot@@, sriflib): the base of the NIF list / grid slots (collection, quest,
// option, open-market, stall slots ...). A CNIFWnd without members of its own that reports a left
// click (command 0) or a left double click (command 1) with its control id up the window chain.
// sizeof 0x348 (the factory CreateObject 0x47F6E0 allocates 840 bytes; registration at 0xD64950).
// Runtime-class record 0x115E030 (registered under CNIFWnd's 0x115DEA0).
//
// Primary vtable 0xE18194; overrides:
//   0 0x47F6C0 GetClassMetadataAddress   1 0x47F6D0 GetClassMetadataValue   2 0x47F790 ~CNIFSlot
//  29 0x47F7E0 StubReturnZero29 (WM_LBUTTONUP)   31 0x47F800 StubReturnZero31 (WM_LBUTTONDBLCLK)
// Secondary (CNIFTextBoard, 0xE18264): only slot 0 0x47F820 (dtor thunk).
class CNIFSlot : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x47F6C0): the CNIFSlot runtime-class record (0x115E030).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x47F6D0): the record's +0x0C dword (0x115E03C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x47F7C0 (scalar deleting 0x47F790 frees through MemCacheFree).
    virtual ~CNIFSlot();
    // slot 29 (0x47F7E0): left button released over the slot: report command 0. Handled (1).
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 31 (0x47F800): left double click: report command 1. Handled (1).
    virtual int StubReturnZero31(int nFlags, int x, int y);

public:
    // 0x47F770 (the derived slots' constructors call it; the factory inlines it)
    CNIFSlot();

    // 0x47F6E0: factory create entry of the runtime-class record: MemCacheAlloc(0x348) + ctor; NULL
    // when the allocation fails.
    static CNIFSlot* CreateObject();
    // 0x47F750: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSlot* pObject);

    enum
    {
        CMD_CLICK        = 0,   // BubbleMessage command of a click
        CMD_DOUBLE_CLICK = 1,   // ... of a double click
    };

private:
    CNIFSlot(const CNIFSlot&);            // not defined
    CNIFSlot& operator=(const CNIFSlot&); // not defined
};

C_ASSERT(sizeof(CNIFSlot) == 0x348);

// 0x0115E030: the CNIFSlot runtime-class record (defined in CNIFSlot.cpp).
extern SGWndRuntimeClass g_CNIFSlotRuntimeClass;
