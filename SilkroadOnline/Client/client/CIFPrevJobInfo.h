#pragma once

#include "CIFMainFrame.h"

// CIFPrevJobInfo (RTTI .?AVCIFPrevJobInfo@@): the window that shows the job levels a character had
// before the job reset (interface window 66, layout resinfo\ifprevjobinfo.txt): per job (trader,
// hunter, thief) the grade, the class name of the character's country, the progress gauge and the
// percent with the experience; the thief row only with the client option +0x12D. No fields of its own:
// sizeof 0x7BC (registration call 0xD70470, factory 0x74D850, deleter 0x74D780). Runtime-class record
// 0xEEBA94, base CIFMainFrame.
//
// Primary vtable 0xDB575C (CIFMainFrame's 50 slots); overrides:
//   0 0x74D7D0 GetClassMetadataAddress   1 0x74D840 GetClassMetadataValue   2 0x74D8C0 ~CIFPrevJobInfo
//   3 0x74D7A0 GetSharedDispatchMetadata 10 0x74DFB0 OnCreate   43 0x74D800 CloseWindow
// Secondary (CTextBoard) 0xDB5714: only the dtor thunk 0x74D830. Message map 0xDB5704 (handler stored
// by 0xD70480): OnConfirm 0x74D820.
class CIFPrevJobInfo : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x74D7D0): the CIFPrevJobInfo runtime-class record (0xEEBA94).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74D840): the record's +0x0C dword (0xEEBAA0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74D7E0 (scalar deleting 0x74D8C0 frees through MemCacheFree).
    virtual ~CIFPrevJobInfo();
    // slot 10 (0x74DFB0): CIFMainFrame's, then the layout. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x74D800): closing goes through the interface toggle. AL=1.
    virtual char CloseWindow();
    // slot 3 (0x74D7A0): the CIFPrevJobInfo message map (0xDB5704).
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x74D7B0
    CIFPrevJobInfo();

    // 0x74D850: factory create entry of the runtime-class record: MemCacheAlloc(0x7BC) + ctor; NULL
    // when the allocation fails.
    static CIFPrevJobInfo* CreateObject();
    // 0x74D780: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPrevJobInfo* pObject);

    // 0x74D8E0: the three job rows: trader (byTraderLevel / dwTraderExp), hunter and thief; a level of
    // 7 or more shows a full gauge.
    void SetJobProgress(BYTE byTraderLevel, DWORD dwTraderExp, BYTE byHunterLevel, DWORD dwHunterExp,
                        BYTE byThiefLevel, DWORD dwThiefExp);

    // --- message-map handler ---
    // 0x74D820: CloseWindow (slot 43).
    void OnConfirm();

private:
    CIFPrevJobInfo(const CIFPrevJobInfo&);            // not defined
    CIFPrevJobInfo& operator=(const CIFPrevJobInfo&); // not defined
};

C_ASSERT(sizeof(CIFPrevJobInfo) == 0x7BC);

// 0x00EEBA94: the CIFPrevJobInfo runtime-class record (defined in CIFPrevJobInfo.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFPrevJobInfoRuntimeClass;
