#pragma once

#include "CIFButton.h"

struct SGWndRuntimeClass;

// CIFCloseButton (RTTI .?AVCIFCloseButton@@, IFCloseButton.cpp): the "x" button in the top-right corner
// of a CIFMainFrame (control 2): a CIFButton with the common close pictures. No members of its own:
// sizeof 0x3D4 (the factory CreateObject 0x6570B0 allocates 980 bytes). Runtime-class record 0xEE9868
// (registered at 0xD6B2F0, deleter 0x657020), base CIFButton.
//
// Primary vtable 0xD9EC0C (CIFButton's slots); overrides:
//   0 0x657060 GetClassMetadataAddress   1 0x6570A0 GetClassMetadataValue
//   2 0x657120 ~CIFCloseButton           10 0x657140 OnCreate
class CIFCloseButton : public CIFButton
{
public:
    // --- CIFButton slot overrides ---
    // slot 0 (0x657060): the CIFCloseButton runtime-class record (0xEE9868).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6570A0): the record's +0x0C dword (0xEE9874, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x657070 (scalar deleting 0x657120 frees through MemCacheFree; the
    // CTextBoard thunk 0x657090 adjusts to it).
    virtual ~CIFCloseButton();
    // slot 10 (0x657140): the normal and the pressed close pictures, then CIFButton's.
    virtual char OnCreate(int nParam);

public:
    // 0x657040
    CIFCloseButton();

    // 0x6570B0: factory create entry of the runtime-class record: MemCacheAlloc(0x3D4) + ctor; NULL
    // when the allocation fails.
    static CIFCloseButton* CreateObject();
    // 0x657020: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCloseButton* pObject);

private:
    CIFCloseButton(const CIFCloseButton&);            // not defined
    CIFCloseButton& operator=(const CIFCloseButton&); // not defined
};

C_ASSERT(sizeof(CIFCloseButton) == 0x3D4);

// 0x00EE9868: the CIFCloseButton runtime-class record (defined in CIFCloseButton.cpp).
extern SGWndRuntimeClass g_CIFCloseButtonRuntimeClass;
