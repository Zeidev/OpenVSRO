#pragma once

#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFQuestSlot (RTTI .?AVCIFQuestSlot@@, IFQuestSlot.cpp): a 340 x 27 row of the older (CIF) quest
// window CIFQuest (layout resinfo\ifquestslot.txt section "Create"). Used as is for the empty rows
// that fill the list up to 12 rows; the base of the quest row CIFQuestSlotMain and the objective
// row CIFQuestSlotSub. No own members: sizeof 0x36C (the factory CreateObject 0x6E53D0 allocates 876
// bytes). Runtime-class record 0xEEAEF8 (registered at 0xD6D7A0, deleter 0x6E5120), base CIFWnd.
//
// Primary vtable 0xDAA2CC (CIFWnd's 49 slots); overrides:
//   0 0x6E52F0 GetClassMetadataAddress   1 0x6E53C0 GetClassMetadataValue   2 0x6E5460 ~CIFQuestSlot
//  10 0x6E59C0 OnCreate
// Secondary (CTextBoard): only the destructor thunk.
class CIFQuestSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6E52F0): the CIFQuestSlot runtime-class record (0xEEAEF8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E53C0): the record's +0x0C dword (0xEEAF04, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E5300 (scalar deleting 0x6E5460 frees through MemCacheFree).
    virtual ~CIFQuestSlot();
    // slot 10 (0x6E59C0): the controls of resinfo\ifquestslot.txt. 1. (CIFWnd::OnCreate is not
    // called.)
    virtual char OnCreate(int nParam);

public:
    // 0x6E52D0
    CIFQuestSlot();

    // 0x6E53D0: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFQuestSlot* CreateObject();
    // 0x6E5120: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestSlot* pObject);

private:
    CIFQuestSlot(const CIFQuestSlot&);            // not defined
    CIFQuestSlot& operator=(const CIFQuestSlot&); // not defined
};

C_ASSERT(sizeof(CIFQuestSlot) == 0x36C);

// 0x00EEAEF8: the CIFQuestSlot runtime-class record (defined in CIFQuestSlot.cpp).
extern SGWndRuntimeClass g_CIFQuestSlotRuntimeClass;
