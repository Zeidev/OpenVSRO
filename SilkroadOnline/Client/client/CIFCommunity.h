#pragma once

#include <windows.h>
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;

// CIFCommunity (RTTI .?AVCIFCommunity@@): the community main frame - a CIFMainFrame with its own
// (empty) message map; nothing else of its own. sizeof 0x7BC (the factory CreateObject 0x707B20
// allocates 1980 bytes). Runtime-class record 0xEEB260 (registered at 0xD6E870, deleter 0x707A70),
// base CIFMainFrame.
//
// Primary vtable 0xDAF964 (CIFMainFrame's slots); overrides:
//   0 0x707AC0 GetClassMetadataAddress   1 0x707B10 GetClassMetadataValue   2 0x707B90 ~CIFCommunity
//   3 0x707A90 GetSharedDispatchMetadata 10 0x707AF0 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x707B00).
class CIFCommunity : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x707AC0): the CIFCommunity runtime-class record (0xEEB260).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x707B10): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x707AD0 (scalar deleting 0x707B90 frees through MemCacheFree).
    virtual ~CIFCommunity();
    // slot 3 (0x707A90): the message map 0xDAF910.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x707AF0): CIFMainFrame's create; AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x707AA0
    CIFCommunity();

    // 0x707B20: factory create entry of the runtime-class record: MemCacheAlloc(0x7BC) + ctor; NULL
    // when the allocation fails.
    static CIFCommunity* CreateObject();
    // 0x707A70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCommunity* pObject);

private:
    CIFCommunity(const CIFCommunity&);            // not defined
    CIFCommunity& operator=(const CIFCommunity&); // not defined
};

C_ASSERT(sizeof(CIFCommunity) == 0x7BC);

// 0xEEB260: the CIFCommunity runtime-class record (defined in CIFCommunity.cpp).
extern SGWndRuntimeClass g_CIFCommunityRuntimeClass;
