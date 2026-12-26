#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"
#include "BSLib/PoolStl.h"    // LList

class CIFQuestInfoSlot;
class CIFScrollManager;

// CIFQuestInfo (RTTI .?AVCIFQuestInfo@@): the quest report window (layout resinfo\ifquestinfo.txt,
// interface window "QuestInfo"): one CIFQuestInfoSlot per quest of the interface's quest report list in
// a scroll list (control 1), the window sized for one, two or three rows with separator lines between
// them. sizeof 0x7D4 (registration call 0xD6F9B0, factory 0x7307F0, deleter 0x72FEC0). Runtime-class
// record 0xEEB848, base CIFMainFrame.
//
// Primary vtable 0xDB311C (CIFMainFrame's 50 slots); overrides:
//   0 0x7305E0 GetClassMetadataAddress   1 0x730600 GetClassMetadataValue   2 0x7306B0 ~CIFQuestInfo
//   10 0x730C70 OnCreate   12 0x72FF00 UpdateChildrenAndOrder (a jump to CIFWnd's)
// Secondary (CTextBoard) 0xDB30D4: only the dtor thunk 0x7305F0.
class CIFQuestInfo : public CIFMainFrame
{
public:
    typedef LList<CIFQuestInfoSlot*>::Type SlotList;

    enum
    {
        CONTROL_LIST         = 1,        // CIFScrollManager
        CONTROL_SEPARATOR_1  = 98,       // created by ResizeQuestEntries
        CONTROL_SEPARATOR_2  = 99,
        CONTROL_SLOT_BASE    = 100,      // slot i: 100 + i
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7305E0): the CIFQuestInfo runtime-class record (0xEEB848).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x730600): the record's +0x0C dword (0xEEB854, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x730590 (scalar deleting 0x7306B0 frees through MemCacheFree).
    virtual ~CIFQuestInfo();
    // slot 10 (0x730C70): CIFMainFrame's, the layout, the title, the list. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x72FF00): CIFWnd's.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x730770
    CIFQuestInfo();

    // 0x7307F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7D4) + ctor; NULL
    // when the allocation fails.
    static CIFQuestInfo* CreateObject();
    // 0x72FEC0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestInfo* pObject);

    // 0x730D10: the window and the list sized for nRows rows (1, 2, else 3) with their separators.
    void ResizeQuestEntries(int nRows);
    // 0x731380: a quest row of the three text keys at the end of the list.
    void AppendQuestEntry(const LWString& strName, const LWString& strText1, const LWString& strText2);
    // 0x731440: every row removed from the list and deleted.
    void ClearQuestEntries();
    // 0x7318D0: the rows again from the interface's quest report list.
    void RebuildQuestEntries();

public:
    BYTE                m_byPlayerLevel;    // +0x7BC the level the rows were built at (ctor 0)
    BYTE                m_pad7BD[3];        // +0x7BD
    SlotList            m_slots;            // +0x7C0 the rows
    int                 m_nSlotCount;       // +0x7CC (ctor 0)
    CIFScrollManager*   m_pList;            // +0x7D0 control 1 (ctor NULL)

private:
    CIFQuestInfo(const CIFQuestInfo&);            // not defined
    CIFQuestInfo& operator=(const CIFQuestInfo&); // not defined
};

C_ASSERT(sizeof(CIFQuestInfo) == 0x7D4);
C_ASSERT(offsetof(CIFQuestInfo, m_byPlayerLevel) == 0x7BC);
C_ASSERT(offsetof(CIFQuestInfo, m_slots) == 0x7C0);
C_ASSERT(offsetof(CIFQuestInfo, m_nSlotCount) == 0x7CC);
C_ASSERT(offsetof(CIFQuestInfo, m_pList) == 0x7D0);

// 0x00EEB848: the CIFQuestInfo runtime-class record (defined in CIFQuestInfo.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFQuestInfoRuntimeClass;
