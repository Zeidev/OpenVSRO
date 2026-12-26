#pragma once

#include "CIFListCtrl.h"

// CIFSimpleListCtrl (RTTI .?AVCIFSimpleListCtrl@@): a CIFListCtrl with its own runtime class and one
// extra (empty) virtual hook; CIFOListCtrl builds its columns from it (AddColumn). No fields of its own:
// sizeof 0x3CC (the factory CreateObject 0x80D050 allocates 972 bytes, runs the CIFListCtrl constructor
// and swaps the three vftables; registration at 0xD73FB0 records 0x3CC). Runtime-class record 0xEECA54
// (registered under CIFListCtrl's 0xEE9580).
//
// Primary vtable 0xDD143C (51 slots: CIFListCtrl's 50 + 1 new); overrides:
//   0 0x80CB50 GetClassMetadataAddress   1 0x80D040 GetClassMetadataValue   2 0x80D0D0 ~CIFSimpleListCtrl
//  new: 50 0x80CB60 VirtualHook50
// Secondary (CTextBoard, 0xDD13F4): only slot 0 0x80D030 (dtor thunk). CLinkedScroll (0xDD13DC):
// CIFListCtrl's.
class CIFSimpleListCtrl : public CIFListCtrl
{
public:
    // slot 0 (0x80CB50): the CIFSimpleListCtrl runtime-class record (0xEECA54).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x80D040): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: the scalar deleting destructor 0x80D0D0 runs ~CIFListCtrl (0x63AC60) directly.
    virtual ~CIFSimpleListCtrl();

    // --- new virtual slot 50 ---
    // slot 50 (0x80CB60, `ret 10h`): empty hook, four arguments.
    virtual void VirtualHook50(int nParam1, int nParam2, int nParam3, int nParam4);

public:
    // inlined into CreateObject: CIFListCtrl's constructor and the vftables.
    CIFSimpleListCtrl();

    // 0x80D050: factory create entry of the runtime-class record: MemCacheAlloc(0x3CC) + ctor; NULL
    // when the allocation fails.
    static CIFSimpleListCtrl* CreateObject();
    // 0x80CB00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSimpleListCtrl* pObject);

private:
    CIFSimpleListCtrl(const CIFSimpleListCtrl&);            // not defined
    CIFSimpleListCtrl& operator=(const CIFSimpleListCtrl&); // not defined
};

C_ASSERT(sizeof(CIFSimpleListCtrl) == 0x3CC);

// 0x00EECA54: the CIFSimpleListCtrl runtime-class record (defined in CIFSimpleListCtrl.cpp).
extern SGWndRuntimeClass g_CIFSimpleListCtrlRuntimeClass;
