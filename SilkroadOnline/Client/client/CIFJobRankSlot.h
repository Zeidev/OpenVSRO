#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LWString
#include "CIFBarWnd.h"

struct SGWndRuntimeClass;

// CIFJobRankSlot (RTTI .?AVCIFJobRankSlot@@): one row of the job ranking (CIFJobRank): a CIFBarWnd
// row with the five text columns of the layout resinfo\ifjobrankslot.txt (section "Create", controls
// 10..14): the rank, the character name, a level, a percentage and a second name. No members of its own:
// sizeof 0x508 (the factory CreateObject 0x74D500 allocates 1288 bytes). Runtime-class record
// 0xEEBA74 (registered at 0xD70440, deleter 0x74D3D0), base CIFBarWnd.
//
// Primary vtable 0xDB5614 (CIFBarWnd's 49 slots); overrides:
//   0 0x74D410 GetClassMetadataAddress   1 0x74D4F0 GetClassMetadataValue
//   2 0x74D570 ~CIFJobRankSlot                                10 0x74D720 OnCreate
// Secondary (CTextBoard, 0xDB55CC): only slot 0 0x74D4E0 (dtor thunk).
class CIFJobRankSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x74D410): the CIFJobRankSlot runtime-class record (0xEEBA74).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74D4F0): the record's +0x0C dword (0xEEBA80, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74D420 (scalar deleting 0x74D570 frees through MemCacheFree).
    virtual ~CIFJobRankSlot();
    // slot 10 (0x74D720): CIFBarWnd's, then the layout's children. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x74D3F0
    CIFJobRankSlot();

    // 0x74D500: factory create entry of the runtime-class record: MemCacheAlloc(0x508) + ctor; NULL
    // when the allocation fails.
    static CIFJobRankSlot* CreateObject();
    // 0x74D3D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFJobRankSlot* pObject);

    // 0x74D440: all five columns empty.
    void ClearRow();
    // 0x74D590: the columns "<byRank>", "<strName>", "<byLevel>", "<byPercent>%" and "<strSecond>".
    void SetRow(BYTE byRank, LWString strName, BYTE byLevel, BYTE byPercent, LWString strSecond);

    enum { CONTROL_RANK = 10, CONTROL_NAME = 11, CONTROL_LEVEL = 12, CONTROL_PERCENT = 13,
           CONTROL_SECOND = 14 };

private:
    CIFJobRankSlot(const CIFJobRankSlot&);            // not defined
    CIFJobRankSlot& operator=(const CIFJobRankSlot&); // not defined
};

C_ASSERT(sizeof(CIFJobRankSlot) == 0x508);

// 0x00EEBA74: the CIFJobRankSlot runtime-class record (defined in CIFJobRankSlot.cpp).
extern SGWndRuntimeClass g_CIFJobRankSlotRuntimeClass;
