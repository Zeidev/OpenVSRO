#pragma once

#include <windows.h>
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFSlot (RTTI .?AVCIFSlot@@): the base of the IF list / grid slots (trade-info, letter, party-match,
// fortress, mentor, grant-magic-attribute, stall-network slots ...). A CIFWnd without members of its
// own that reports a left click (command 0) or a left double click (command 1) with its control id
// up the window chain. The twin of sriflib's CNIFSlot. sizeof 0x36C (the factory CreateObject
// 0x64D540 allocates 876 bytes; registration at 0xD6AFB0). Runtime-class record 0xEE9700.
//
// Primary vtable 0xD9DFE4; overrides:
//   0 0x64D4B0 GetClassMetadataAddress   1 0x64D530 GetClassMetadataValue   2 0x64D5B0 ~CIFSlot
//  29 0x64D4E0 StubReturnZero29 (WM_LBUTTONUP)   31 0x64D500 StubReturnZero31 (WM_LBUTTONDBLCLK)
// Secondary (CTextBoard, 0xD9DF9C): only slot 0 0x64D520 (dtor thunk).
class CIFSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x64D4B0): the CIFSlot runtime-class record (0xEE9700).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64D530): the record's +0x0C dword (0xEE970C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64D4C0 (scalar deleting 0x64D5B0 frees through MemCacheFree).
    virtual ~CIFSlot();
    // slot 29 (0x64D4E0): left button released over the slot: report command 0. Handled (1).
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 31 (0x64D500): left double click: report command 1. Handled (1).
    virtual int StubReturnZero31(int nFlags, int x, int y);

public:
    // 0x64D490 (the derived slots' constructors call it)
    CIFSlot();

    // 0x64D540: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFSlot* CreateObject();
    // 0x64D470: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSlot* pObject);

    enum
    {
        CMD_CLICK        = 0,   // BubbleMessage command of a click
        CMD_DOUBLE_CLICK = 1,   // ... of a double click
    };

private:
    CIFSlot(const CIFSlot&);            // not defined
    CIFSlot& operator=(const CIFSlot&); // not defined
};

C_ASSERT(sizeof(CIFSlot) == 0x36C);

// 0x00EE9700: the CIFSlot runtime-class record (defined in CIFSlot.cpp).
extern SGWndRuntimeClass g_CIFSlotRuntimeClass;
