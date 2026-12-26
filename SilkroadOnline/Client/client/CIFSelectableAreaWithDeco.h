#pragma once

#include "CIFSelectableArea.h"

// CIFSelectableAreaWithDeco (RTTI .?AVCIFSelectableAreaWithDeco@@): a CIFSelectableArea created by
// layout files under its own class name; no own fields. sizeof 0x3F0 (the factory CreateObject 0x64D3E0
// allocates 1008 bytes). Runtime-class record 0xEE96E0 (registered at 0xD6AF80, deleter 0x64D310),
// base CIFSelectableArea.
//
// Primary vtable 0xD9DEAC (52 slots); overrides:
//   0 0x64D350 GetClassMetadataAddress   1 0x64D3D0 GetClassMetadataValue
//   2 0x64D450 ~CIFSelectableAreaWithDeco   19 0x64D380 OnWndMessage
// Secondary (CTextBoard, 0xD9DE64): only slot 0 0x64D3C0 (dtor thunk).
class CIFSelectableAreaWithDeco : public CIFSelectableArea
{
public:
    // slot 0 (0x64D350): the CIFSelectableAreaWithDeco runtime-class record (0xEE96E0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64D3D0): the record's +0x0C dword (0xEE96EC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64D360 (scalar deleting 0x64D450 frees through MemCacheFree).
    virtual ~CIFSelectableAreaWithDeco();
    // slot 19 (0x64D380): the same hover picture swap as CIFSelectableArea's, then CIFSelectableArea's
    // (which repeats it).
    virtual void OnWndMessage(const MSG* pMsg);

public:
    // 0x64D330
    CIFSelectableAreaWithDeco();

    // 0x64D3E0: factory create entry of the runtime-class record: MemCacheAlloc(0x3F0) + ctor; NULL
    // when the allocation fails.
    static CIFSelectableAreaWithDeco* CreateObject();
    // 0x64D310: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSelectableAreaWithDeco* pObject);

private:
    CIFSelectableAreaWithDeco(const CIFSelectableAreaWithDeco&);            // not defined
    CIFSelectableAreaWithDeco& operator=(const CIFSelectableAreaWithDeco&); // not defined
};

C_ASSERT(sizeof(CIFSelectableAreaWithDeco) == 0x3F0);

// 0x00EE96E0: the CIFSelectableAreaWithDeco runtime-class record (defined in CIFSelectableAreaWithDeco.cpp).
extern SGWndRuntimeClass g_CIFSelectableAreaWithDecoRuntimeClass;
