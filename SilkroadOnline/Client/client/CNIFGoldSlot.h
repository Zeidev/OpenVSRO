#pragma once

#include "BSLib/PoolStl.h"    // LWString
#include "CNIFWnd.h"

// CNIFGoldSlot (RTTI .?AVCNIFGoldSlot@@, sriflib): one row of the quest reward gold window
// (CNIFQuestReward_GoldWnd, its parent): a name (control 44) and a 64-bit amount (control 50). No own
// members: sizeof 0x348 (the factory CreateObject 0x602960 allocates 840 bytes). Runtime-class record
// 0xEE9238 (registered at 0xD699D0), base CNIFWnd.
//
// Primary vtable (CNIFWnd's layout); overrides:
//   0 0x602470 GetClassMetadataAddress   1 0x602950 GetClassMetadataValue   2 0x602A20 ~CNIFGoldSlot
//   3 0x602440 GetSharedDispatchMetadata
// Message map 0xD979A8, stored by its dynamic initializer: one handler, OnBindControls (0x605620).
class CNIFGoldSlot : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x602470): the CNIFGoldSlot runtime-class record (0xEE9238).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x602950): the record's +0x0C dword (0xEE9244, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x602480 (scalar deleting 0x602A20 frees through MemCacheFree).
    virtual ~CNIFGoldSlot();
    // slot 3 (0x602440): the message map 0xD979A8.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x602450
    CNIFGoldSlot();

    // 0x602960: factory create entry of the runtime-class record: MemCacheAlloc(0x348) + ctor; NULL
    // when the allocation fails.
    static CNIFGoldSlot* CreateObject();
    // 0x602410: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGoldSlot* pObject);

    // 0x6024A0: empty the name and the amount.
    void ClearReward();
    // 0x603340: show strName and the amount nGold.
    void SetReward(LWString strName, __int64 nGold);

    // --- message-map handler ---
    // 0x605620: register the row with the gold window (CNIFQuestReward_GoldWnd 0x605510). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

private:
    enum { CONTROL_NAME = 44, CONTROL_AMOUNT = 50 };

    CNIFGoldSlot(const CNIFGoldSlot&);            // not defined
    CNIFGoldSlot& operator=(const CNIFGoldSlot&); // not defined
};

C_ASSERT(sizeof(CNIFGoldSlot) == 0x348);

// 0x00EE9238: the CNIFGoldSlot runtime-class record (defined in CNIFGoldSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFGoldSlotRuntimeClass;
