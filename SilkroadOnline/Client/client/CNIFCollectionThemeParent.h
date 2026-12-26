#pragma once

#include "CNIFWnd.h"

// CNIFCollectionThemeParent (RTTI .?AVCNIFCollectionThemeParent@@, sriflib): the container of the collection book's theme list rows
// (CNIFCollectionThemeSlot children) inside CNIFCollectionWnd (its parent). It only turns the mouse wheel into a
// step of the window's scroll bar (m_pThemeScroll, +0x820). No own members: sizeof 0x348 (the
// factory CreateObject 0x589E40 allocates 840 bytes). Runtime-class record 0xEE8230 (registered at 0xD66BF0), base
// CNIFWnd.
//
// Primary vtable 0xD8E114 (CNIFWnd's layout); overrides:
//   0 0x589580 GetClassMetadataAddress   1 0x589E30 GetClassMetadataValue   2 0x58A040 ~CNIFCollectionThemeParent
//   3 0x589550 GetSharedDispatchMetadata 36 0x58DCF0 OnMouseWheel
// Message map 0xD8DE88 (no handlers of its own).
class CNIFCollectionThemeParent : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x589580): the CNIFCollectionThemeParent runtime-class record (0xEE8230).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x589E30): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x589590 (scalar deleting 0x58A040 frees through MemCacheFree).
    virtual ~CNIFCollectionThemeParent();
    // slot 3 (0x589550): the message map 0xD8DE88.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x5895B0: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // slot 36 (0x58DCF0): the wheel moves the collection window's scroll bar one step (up: back, down:
    // forward), then the window refreshes the rows (OnThemeScrollChanged (0x58DC00)); handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x589560
    CNIFCollectionThemeParent();

    // 0x589E40: factory create entry of the runtime-class record: MemCacheAlloc(0x348) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionThemeParent* CreateObject();
    // 0x589200: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionThemeParent* pObject);

private:
    CNIFCollectionThemeParent(const CNIFCollectionThemeParent&);            // not defined
    CNIFCollectionThemeParent& operator=(const CNIFCollectionThemeParent&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionThemeParent) == 0x348);

// 0xEE8230: the CNIFCollectionThemeParent runtime-class record (defined in CNIFCollectionThemeParent.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFCollectionThemeParentRuntimeClass;
