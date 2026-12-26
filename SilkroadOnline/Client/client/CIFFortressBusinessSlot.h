#pragma once

#include <windows.h>
#include "CIFSlot.h"

struct SGWndRuntimeClass;

// CIFFortressBusinessSlot (RTTI .?AVCIFFortressBusinessSlot@@): one row of the fortress business
// window; its children come from the layout resinfo\iffortressbusinessslot.txt (section "Create") and it
// has a message map of its own. No own members: sizeof 0x36C (the factory CreateObject 0x755650
// allocates 876 bytes). Runtime-class record 0xEEBB40 (registered at 0xD706D0, deleter 0x7555B0), base
// CIFSlot.
//
// Primary vtable 0xDB632C (CIFSlot's 49 slots); overrides:
//   0 0x755600 GetClassMetadataAddress   1 0x755640 GetClassMetadataValue   2 0x7556C0 ~CIFFortressBusinessSlot
//   3 0x7555D0 GetSharedDispatchMetadata 10 0x7557F0 OnCreate
// Secondary (CTextBoard, 0xDB62E4): only slot 0 0x755630 (dtor thunk).
class CIFFortressBusinessSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x755600): the CIFFortressBusinessSlot runtime-class record (0xEEBB40).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x755640): the record's +0x0C dword (0xEEBB4C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x755610 (scalar deleting 0x7556C0 frees through MemCacheFree).
    virtual ~CIFFortressBusinessSlot();
    // slot 3 (0x7555D0): the message map 0xDB62D8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7557F0): the layout's children. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7555E0
    CIFFortressBusinessSlot();

    // 0x755650: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFFortressBusinessSlot* CreateObject();
    // 0x7555B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressBusinessSlot* pObject);

private:
    CIFFortressBusinessSlot(const CIFFortressBusinessSlot&);            // not defined
    CIFFortressBusinessSlot& operator=(const CIFFortressBusinessSlot&); // not defined
};

C_ASSERT(sizeof(CIFFortressBusinessSlot) == 0x36C);

// 0x00EEBB40: the CIFFortressBusinessSlot runtime-class record (defined in CIFFortressBusinessSlot.cpp).
extern SGWndRuntimeClass g_CIFFortressBusinessSlotRuntimeClass;
