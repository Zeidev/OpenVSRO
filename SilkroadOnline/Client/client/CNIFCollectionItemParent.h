#pragma once

#include "CNIFWnd.h"

// CNIFCollectionItemParent (RTTI .?AVCNIFCollectionItemParent@@, sriflib): the container of the collection book's item grid rows
// (CNIFCollectionItemSlot children) inside CNIFCollectionWnd (its parent). It only turns the mouse wheel into a
// step of the window's scroll bar (m_pItemScroll, +0x824). No own members: sizeof 0x348 (the
// factory CreateObject 0x589EC0 allocates 840 bytes). Runtime-class record 0xEE8250 (registered at 0xD66C70), base
// CNIFWnd.
//
// Primary vtable 0xD8E22C (CNIFWnd's layout); overrides:
//   0 0x5895F0 GetClassMetadataAddress   1 0x589EB0 GetClassMetadataValue   2 0x58A060 ~CNIFCollectionItemParent
//   3 0x5895C0 GetSharedDispatchMetadata 36 0x58D430 OnMouseWheel
// Message map 0xD8DE90 (no handlers of its own).
class CNIFCollectionItemParent : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5895F0): the CNIFCollectionItemParent runtime-class record (0xEE8250).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x589EB0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x589600 (scalar deleting 0x58A060 frees through MemCacheFree).
    virtual ~CNIFCollectionItemParent();
    // slot 3 (0x5895C0): the message map 0xD8DE90.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x589620: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // slot 36 (0x58D430): the wheel moves the collection window's scroll bar one step (up: back, down:
    // forward), then the window refreshes the rows (OnItemScrollChanged (0x58D410)); handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5895D0
    CNIFCollectionItemParent();

    // 0x589EC0: factory create entry of the runtime-class record: MemCacheAlloc(0x348) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionItemParent* CreateObject();
    // 0x589220: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionItemParent* pObject);

private:
    CNIFCollectionItemParent(const CNIFCollectionItemParent&);            // not defined
    CNIFCollectionItemParent& operator=(const CNIFCollectionItemParent&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionItemParent) == 0x348);

// 0xEE8250: the CNIFCollectionItemParent runtime-class record (defined in CNIFCollectionItemParent.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFCollectionItemParentRuntimeClass;
