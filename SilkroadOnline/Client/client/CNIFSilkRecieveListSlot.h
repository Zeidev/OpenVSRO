#pragma once

#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

struct SGWndRuntimeClass;

// CNIFSilkRecieveListSlot (RTTI .?AVCNIFSilkRecieveListSlot@@, sriflib): a row of the silk lists
// (CNIFSilkBuyList / CNIFSilkRecieveList): three text columns (controls 25, 26, 27) its parent fills.
// No own members: sizeof 0x4E4 (factory CreateObject 0x7EA1D0 allocates 1252 bytes). Runtime-class
// record 0xEEC768 (registered at 0xD73440), base CNIFBarWnd.
//
// Primary vtable 0xDCD534 (CNIFBarWnd's layout); overrides:
//   0 0x7E9C50 GetClassMetadataAddress   1 0x7EA1C0 GetClassMetadataValue   2 0x7EA2F0 ~CNIFSilkRecieveListSlot
//   3 0x7E9C20 GetSharedDispatchMetadata
// Secondary (CNIFTextBoard, 0xDCD4EC): 0 0x7EA1B0 dtor thunk.
// Message map 0xDCD4CC (base CNIFWnd's 0xE15F38): one handler, OnBindControls (0x7ED4E0), stored by
// the dynamic initializer 0xD73450.
class CNIFSilkRecieveListSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x7E9C50): the CNIFSilkRecieveListSlot runtime-class record (0xEEC768).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7EA1C0): the record's +0x0C dword (0xEEC774, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7E9C60 (scalar deleting 0x7EA2F0 frees through MemCacheFree).
    virtual ~CNIFSilkRecieveListSlot();
    // slot 3 (0x7E9C20): the message map 0xDCD4CC.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x7E9C30
    CNIFSilkRecieveListSlot();

    // 0x7EA1D0: factory create entry of the runtime-class record: MemCacheAlloc(0x4E4) + ctor; NULL
    // when the allocation fails.
    static CNIFSilkRecieveListSlot* CreateObject();
    // 0x7E9B50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSilkRecieveListSlot* pObject);

    // 0x7ED4E0 (message-map handler): register the row with its parent list (CNIFSilkBuyList or
    // CNIFSilkRecieveList, by the parent's class). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x7E9C80: empty the three columns.
    void ClearColumns();
    // 0x7EA310: column 25 the line number ("%03d"), 26 the amount, 27 the packed date dwDate as
    // "yyyy/mm/dd hh:mm" (see SSilkHistoryRecord).
    void SetRow(WORD wNumber, DWORD dwAmount, DWORD dwDate);

private:
    enum { CONTROL_COLUMN_1 = 25, CONTROL_COLUMN_2 = 26, CONTROL_COLUMN_3 = 27 };

    CNIFSilkRecieveListSlot(const CNIFSilkRecieveListSlot&);            // not defined
    CNIFSilkRecieveListSlot& operator=(const CNIFSilkRecieveListSlot&); // not defined
};

C_ASSERT(sizeof(CNIFSilkRecieveListSlot) == 0x4E4);

// 0x00EEC768: the CNIFSilkRecieveListSlot runtime-class record (defined in CNIFSilkRecieveListSlot.cpp).
extern SGWndRuntimeClass g_CNIFSilkRecieveListSlotRuntimeClass;
