#pragma once

#include "CNIFAlchemySubWnd.h"

struct SGWndRuntimeClass;

// CNIFAlchemySubWndType2 (RTTI .?AVCNIFAlchemySubWndType2@@, sriflib): the dismantling / manufacturing page of the alchemy pane: nine slots (hosts 70, 66, 67, 68, 65, 62, 63, 64, 69 for slot indices 0 .. 8); the slot 0 is hidden. sizeof 0x360 like its
// base (the factory CreateObject 0x59EAB0 allocates 864 bytes). Runtime-class record 0x00EE8528
// (registered at 0xD67190, deleter 0x591330), base CNIFAlchemySubWnd.
//
// Primary vtable 0xD90E1C (CNIFWnd's layout); overrides:
//   0 0x59E9C0 GetClassMetadataAddress   1 0x59E9E0 GetClassMetadataValue
//   2 0x59EA10 ~CNIFAlchemySubWndType2  3 0x5916C0 GetSharedDispatchMetadata
// Message map 0xD8ECFC (entry stored by the dynamic initializer 0xD671A0): OnBindControls (0x59CDA0).
class CNIFAlchemySubWndType2 : public CNIFAlchemySubWnd
{
public:
    // --- slot overrides ---
    // slot 0 (0x59E9C0): the CNIFAlchemySubWndType2 runtime-class record (0x00EE8528).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x59E9E0): the record's +0x0C dword (0xEE8534, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x59E9F0 (scalar deleting 0x59EA10 frees through MemCacheFree).
    virtual ~CNIFAlchemySubWndType2();
    // slot 3 (0x5916C0): the message map 0xD8ECFC.
    virtual void* GetSharedDispatchMetadata();

public:
    // (inlined into the factory: CNIFAlchemySubWnd() + this vtable)
    CNIFAlchemySubWndType2();

    // 0x59EAB0: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFAlchemySubWndType2* CreateObject();
    // 0x591330: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFAlchemySubWndType2* pObject);

    // --- message-map handler ---
    // 0x59CDA0: the base controls; the nine slot hosts; every slot an empty, enabled alchemy slot (kind 168); the slot 0 hidden. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);

private:
    enum
    {
        SLOT_COUNT        = 9,
        SLOT_KIND_ALCHEMY = 168,
    };
    // The control ids of the slot hosts, by slot index.
    static const int s_anSlotHostIds[SLOT_COUNT];

private:
    CNIFAlchemySubWndType2(const CNIFAlchemySubWndType2&);            // not defined
    CNIFAlchemySubWndType2& operator=(const CNIFAlchemySubWndType2&); // not defined
};

C_ASSERT(sizeof(CNIFAlchemySubWndType2) == 0x360);

// 0x00EE8528: the CNIFAlchemySubWndType2 runtime-class record (defined in CNIFAlchemySubWndType2.cpp).
extern SGWndRuntimeClass g_CNIFAlchemySubWndType2RuntimeClass;
