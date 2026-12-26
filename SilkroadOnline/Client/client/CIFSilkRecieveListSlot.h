#pragma once

#include <windows.h>
#include "CIFBarWnd.h"

struct SGWndRuntimeClass;

// CIFSilkRecieveListSlot (RTTI .?AVCIFSilkRecieveListSlot@@): one row of the item mall's silk-receive
// history (CIFSilkRecieveList): a CIFBarWnd row with the three centred text columns of the layout
// resinfo\ifsilkrecievelistslot.txt (section "Create", controls 10..12): the entry number, the silk
// amount and the packed date-time. No members of its own: sizeof 0x508 (the factory CreateObject
// 0x7D6A80 allocates 1288 bytes). Runtime-class record 0xEEC5C8 (registered at 0xD72AC0, deleter
// 0x7D6930), base CIFBarWnd.
//
// Primary vtable 0xDCBEB4 (CIFBarWnd's 49 slots); overrides:
//   0 0x7D6970 GetClassMetadataAddress   1 0x7D6A70 GetClassMetadataValue
//   2 0x7D6AF0 ~CIFSilkRecieveListSlot                                    10 0x7D6C70 OnCreate
// Secondary (CTextBoard, 0xDCBE6C): only slot 0 0x7D6A00 (dtor thunk).
class CIFSilkRecieveListSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x7D6970): the CIFSilkRecieveListSlot runtime-class record (0xEEC5C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D6A70): the record's +0x0C dword (0xEEC5D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D6980 (scalar deleting 0x7D6AF0 frees through MemCacheFree).
    virtual ~CIFSilkRecieveListSlot();
    // slot 10 (0x7D6C70): CIFBarWnd's, then the layout's children. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D6950
    CIFSilkRecieveListSlot();

    // 0x7D6A80: factory create entry of the runtime-class record: MemCacheAlloc(0x508) + ctor; NULL
    // when the allocation fails.
    static CIFSilkRecieveListSlot* CreateObject();
    // 0x7D6930: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSilkRecieveListSlot* pObject);

    // 0x7D69A0: all three columns empty.
    void ClearRow();
    // 0x7D6B10: the columns centred, then "<wNumber>" (3 digits), "<dwSilk>" and the packed time
    // dwPackedTime as "yyyy/mm/dd hh:mm" (bits 0..5 year - 2000, 6..9 month, 10..14 day, 15..19 hour,
    // 20..25 minute).
    void SetRow(WORD wNumber, DWORD dwSilk, DWORD dwPackedTime);

    enum { CONTROL_NUMBER = 10, CONTROL_SILK = 11, CONTROL_TIME = 12 };

private:
    CIFSilkRecieveListSlot(const CIFSilkRecieveListSlot&);            // not defined
    CIFSilkRecieveListSlot& operator=(const CIFSilkRecieveListSlot&); // not defined
};

C_ASSERT(sizeof(CIFSilkRecieveListSlot) == 0x508);

// 0x00EEC5C8: the CIFSilkRecieveListSlot runtime-class record (defined in CIFSilkRecieveListSlot.cpp).
extern SGWndRuntimeClass g_CIFSilkRecieveListSlotRuntimeClass;
