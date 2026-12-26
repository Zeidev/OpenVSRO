#pragma once

#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LWString

// CIFQuestInfoSlot (RTTI .?AVCIFQuestInfoSlot@@): one quest of the quest report window (layout
// resinfo\ifquestinfoslot.txt): the quest's name (control 2) and two texts (4, 8), all text keys. No
// fields of its own: sizeof 0x36C (registration call 0xD6FA10, factory 0x731C70, deleter 0x731BE0).
// Runtime-class record 0xEEB888, base CIFWnd.
//
// Primary vtable 0xDB3424 (CIFWnd's 49 slots); overrides:
//   0 0x731C20 GetClassMetadataAddress   1 0x731C60 GetClassMetadataValue   2 0x731CE0 ~CIFQuestInfoSlot
//   10 0x731DD0 OnCreate
// Secondary (CTextBoard) 0xDB33DC: only the dtor thunk.
class CIFQuestInfoSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME    = 2,
        CONTROL_TEXT_1  = 4,
        CONTROL_TEXT_2  = 8,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x731C20): the CIFQuestInfoSlot runtime-class record (0xEEB888).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x731C60): the record's +0x0C dword (0xEEB894, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x731C30 (scalar deleting 0x731CE0 frees through MemCacheFree).
    virtual ~CIFQuestInfoSlot();
    // slot 10 (0x731DD0): the layout. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x731C00
    CIFQuestInfoSlot();

    // 0x731C70: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFQuestInfoSlot* CreateObject();
    // 0x731BE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestInfoSlot* pObject);

    // 0x731D00: the texts of the keys strName / strText1 / strText2.
    void SetQuestText(const LWString& strName, const LWString& strText1, const LWString& strText2);

private:
    CIFQuestInfoSlot(const CIFQuestInfoSlot&);            // not defined
    CIFQuestInfoSlot& operator=(const CIFQuestInfoSlot&); // not defined
};

C_ASSERT(sizeof(CIFQuestInfoSlot) == 0x36C);

// 0x00EEB888: the CIFQuestInfoSlot runtime-class record (defined in CIFQuestInfoSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFQuestInfoSlotRuntimeClass;
