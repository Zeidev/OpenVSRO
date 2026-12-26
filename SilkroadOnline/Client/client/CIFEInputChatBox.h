#pragma once

#include <windows.h>
#include "CIFEdit.h"

struct SGWndRuntimeClass;

// CIFEInputChatBox (RTTI .?AVCIFEInputChatBox@@): the chat input line - a CIFEdit that adds edit
// style 2 to its own and takes at most 100 characters. No own members: sizeof 0xB480 (the factory
// CreateObject 0x65CF80 allocates 46208 bytes). Runtime-class record 0xEE99E8 (registered at 0xD6B890,
// deleter 0x65CEC0), base CIFEdit.
//
// Primary vtable (CIFEdit's slots); overrides:
//   0 0x65CF00 GetClassMetadataAddress   1 0x65CF70 GetClassMetadataValue   2 0x65CFF0 ~CIFEInputChatBox
//  10 0x65CF30 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x65CF60).
class CIFEInputChatBox : public CIFEdit
{
public:
    // --- CIFEdit slot overrides ---
    // slot 0 (0x65CF00): the CIFEInputChatBox runtime-class record (0xEE99E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65CF70): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65CF10 (scalar deleting 0x65CFF0 frees through MemCacheFree).
    virtual ~CIFEInputChatBox();
    // slot 10 (0x65CF30): CIFEdit's create, then edit style 2 added and at most 100 characters. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x65CEE0
    CIFEInputChatBox();

    // 0x65CF80: factory create entry of the runtime-class record: MemCacheAlloc(0xB480) + ctor; NULL
    // when the allocation fails.
    static CIFEInputChatBox* CreateObject();
    // 0x65CEC0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEInputChatBox* pObject);

private:
    CIFEInputChatBox(const CIFEInputChatBox&);            // not defined
    CIFEInputChatBox& operator=(const CIFEInputChatBox&); // not defined
};

C_ASSERT(sizeof(CIFEInputChatBox) == 0xB480);

// 0xEE99E8: the CIFEInputChatBox runtime-class record (defined in CIFEInputChatBox.cpp).
extern SGWndRuntimeClass g_CIFEInputChatBoxRuntimeClass;
