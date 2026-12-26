#pragma once

#include "CNIFAlchemySubWnd.h"

struct SGWndRuntimeClass;

// CNIFAlchemySubWndType1 (RTTI .?AVCNIFAlchemySubWndType1@@, sriflib): the disjointing page of the alchemy pane: the item (slot 0, host 17) and the four by-products (slots 1 .. 4, hosts 26 .. 29). sizeof 0x360 like its
// base (the factory CreateObject 0x59EA40 allocates 864 bytes). Runtime-class record 0x00EE8508
// (registered at 0xD67110, deleter 0x591310), base CNIFAlchemySubWnd.
//
// Primary vtable 0xD90D04 (CNIFWnd's layout); overrides:
//   0 0x59E920 GetClassMetadataAddress   1 0x59E940 GetClassMetadataValue
//   2 0x59E970 ~CNIFAlchemySubWndType1  3 0x5916B0 GetSharedDispatchMetadata
// Message map 0xD8ECF4 (entry stored by the dynamic initializer 0xD67120): OnBindControls (0x59CC80).
class CNIFAlchemySubWndType1 : public CNIFAlchemySubWnd
{
public:
    // --- slot overrides ---
    // slot 0 (0x59E920): the CNIFAlchemySubWndType1 runtime-class record (0x00EE8508).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x59E940): the record's +0x0C dword (0xEE8514, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x59E950 (scalar deleting 0x59E970 frees through MemCacheFree).
    virtual ~CNIFAlchemySubWndType1();
    // slot 3 (0x5916B0): the message map 0xD8ECF4.
    virtual void* GetSharedDispatchMetadata();

public:
    // (inlined into the factory: CNIFAlchemySubWnd() + this vtable)
    CNIFAlchemySubWndType1();

    // 0x59EA40: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFAlchemySubWndType1* CreateObject();
    // 0x591310: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFAlchemySubWndType1* pObject);

    // --- message-map handler ---
    // 0x59CC80: the base controls; the five slot hosts; every slot an empty, enabled alchemy slot (kind 168). 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);

private:
    enum
    {
        SLOT_COUNT        = 5,
        SLOT_KIND_ALCHEMY = 168,
    };
    // The control ids of the slot hosts, by slot index.
    static const int s_anSlotHostIds[SLOT_COUNT];

public:
    // 0x59CF60 (no caller in the binary): the disjointing help text, every slot emptied with the
    // by-product tooltip; the disjointing manager (the pane's manager 0) loads its rondo item again
    // when it has one; the gauge empties.
    void ResetDisjointingSlots();

private:
    CNIFAlchemySubWndType1(const CNIFAlchemySubWndType1&);            // not defined
    CNIFAlchemySubWndType1& operator=(const CNIFAlchemySubWndType1&); // not defined
};

C_ASSERT(sizeof(CNIFAlchemySubWndType1) == 0x360);

// 0x00EE8508: the CNIFAlchemySubWndType1 runtime-class record (defined in CNIFAlchemySubWndType1.cpp).
extern SGWndRuntimeClass g_CNIFAlchemySubWndType1RuntimeClass;
