#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LWString
#include "CIFBarWnd.h"

struct SGWndRuntimeClass;

// CIFJobContributionRankSlot (RTTI .?AVCIFJobContributionRankSlot@@): one row of the job contribution
// ranking (CIFJobContributionRank): a CIFBarWnd row with the four text columns of the layout
// resinfo\ifjobcontributionrankslot.txt (section "Create", controls 10..13): the rank, the character
// name, a level and the contribution points (with thousands separators). No members of its own:
// sizeof 0x508 (the factory CreateObject 0x74C840 allocates 1288 bytes). Runtime-class record
// 0xEEBA34 (registered at 0xD70390, deleter 0x74C730), base CIFBarWnd.
//
// Primary vtable 0xDB528C (CIFBarWnd's 49 slots); overrides:
//   0 0x74C770 GetClassMetadataAddress   1 0x74C830 GetClassMetadataValue
//   2 0x74C8B0 ~CIFJobContributionRankSlot                                10 0x74CA40 OnCreate
// Secondary (CTextBoard, 0xDB5244): only slot 0 0x74C820 (dtor thunk).
class CIFJobContributionRankSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x74C770): the CIFJobContributionRankSlot runtime-class record (0xEEBA34).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74C830): the record's +0x0C dword (0xEEBA40, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74C780 (scalar deleting 0x74C8B0 frees through MemCacheFree).
    virtual ~CIFJobContributionRankSlot();
    // slot 10 (0x74CA40): CIFBarWnd's, then the layout's children. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x74C750
    CIFJobContributionRankSlot();

    // 0x74C840: factory create entry of the runtime-class record: MemCacheAlloc(0x508) + ctor; NULL
    // when the allocation fails.
    static CIFJobContributionRankSlot* CreateObject();
    // 0x74C730: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFJobContributionRankSlot* pObject);

    // 0x74C7A0: all four columns empty.
    void ClearRow();
    // 0x74C8D0: the columns "<byRank>", "<strName>", "<byLevel>" and dwPoints with thousands
    // separators.
    void SetRow(BYTE byRank, LWString strName, BYTE byLevel, DWORD dwPoints);

    enum { CONTROL_RANK = 10, CONTROL_NAME = 11, CONTROL_LEVEL = 12, CONTROL_POINTS = 13 };

private:
    CIFJobContributionRankSlot(const CIFJobContributionRankSlot&);            // not defined
    CIFJobContributionRankSlot& operator=(const CIFJobContributionRankSlot&); // not defined
};

C_ASSERT(sizeof(CIFJobContributionRankSlot) == 0x508);

// 0x00EEBA34: the CIFJobContributionRankSlot runtime-class record (defined in CIFJobContributionRankSlot.cpp).
extern SGWndRuntimeClass g_CIFJobContributionRankSlotRuntimeClass;
