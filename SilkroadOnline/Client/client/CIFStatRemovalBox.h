#pragma once

#include <windows.h>
#include "CIFPractice.h"

struct SGWndRuntimeClass;

// CIFStatRemovalBox (RTTI .?AVCIFStatRemovalBox@@): a CIFPractice frame registered under its own
// runtime class with nothing of its own - no members, no overrides beyond the class identity (the
// layout, title and controls are CIFPractice's). sizeof 0x7C0 (the factory CreateObject 0x7079E0
// allocates 1984 bytes). Runtime-class record 0xEEB23C (registered at 0xD6E840, deleter 0x707950),
// base CIFPractice.
//
// Primary vtable 0xDAF82C (CIFPractice's slots); overrides:
//   0 0x707990 GetClassMetadataAddress   1 0x7079D0 GetClassMetadataValue   2 0x707A50 ~CIFStatRemovalBox
// Secondary (CTextBoard, 0xDAF7E4): only the destructor thunk (0x7079C0).
class CIFStatRemovalBox : public CIFPractice
{
public:
    // --- CIFPractice slot overrides ---
    // slot 0 (0x707990): the CIFStatRemovalBox runtime-class record (0xEEB23C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7079D0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7079A0 (scalar deleting 0x707A50 frees through MemCacheFree).
    virtual ~CIFStatRemovalBox();

public:
    // 0x707970
    CIFStatRemovalBox();

    // 0x7079E0: factory create entry of the runtime-class record: MemCacheAlloc(0x7C0) + ctor; NULL
    // when the allocation fails.
    static CIFStatRemovalBox* CreateObject();
    // 0x707950: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStatRemovalBox* pObject);

private:
    CIFStatRemovalBox(const CIFStatRemovalBox&);            // not defined
    CIFStatRemovalBox& operator=(const CIFStatRemovalBox&); // not defined
};

C_ASSERT(sizeof(CIFStatRemovalBox) == 0x7C0);

// 0xEEB23C: the CIFStatRemovalBox runtime-class record (defined in CIFStatRemovalBox.cpp).
extern SGWndRuntimeClass g_CIFStatRemovalBoxRuntimeClass;
