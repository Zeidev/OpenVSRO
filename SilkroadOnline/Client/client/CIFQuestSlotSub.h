#pragma once

#include <stddef.h>           // offsetof
#include "CIFQuestSlot.h"

struct SGWndRuntimeClass;
struct __SQuestContents;

// CIFQuestSlotSub (RTTI .?AVCIFQuestSlotSub@@, IFQuestSlotSub.cpp): an objective row of the older (CIF)
// quest window (layout resinfo\ifquestslotsub.txt section "Create"): the objective text (formatted
// with the objective's counters) and its state ("in progress" / "done"). Created by its quest row
// (CIFQuestSlotMain::CreateObjectiveSlot) with control ids 200 and up. sizeof 0x380 (the factory
// CreateObject 0x6E81C0 allocates 896 bytes). Runtime-class record 0xEEAF38 (registered at 0xD6D860,
// deleter 0x6E80F0), base CIFQuestSlot.
//
// Primary vtable 0xDAA72C (CIFWnd's 49 slots); overrides:
//   0 0x6E8150 GetClassMetadataAddress   1 0x6E81B0 GetClassMetadataValue   2 0x6E8230 ~CIFQuestSlotSub
//  10 0x6E85D0 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x6E81A0).
class CIFQuestSlotSub : public CIFQuestSlot
{
public:
    enum
    {
        CONTROL_TEXT   = 11,
        CONTROL_STATUS = 12,
    };
    // __SQuestContents::m_flag04
    enum
    {
        OBJECTIVE_DONE        = 0,
        OBJECTIVE_IN_PROGRESS = 1,
        OBJECTIVE_COMPLETED   = 2,   // shown as done (reset to 0 by UpdateStatus)
    };
    // SetObjective modes.
    enum
    {
        SET_INITIAL = 0,   // the texts only
        SET_UPDATE  = 1,   // a changed text of an objective in progress is shown as a notice
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6E8150): the CIFQuestSlotSub runtime-class record (0xEEAF38).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E81B0): the record's +0x0C dword (0xEEAF44, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E8160 (scalar deleting 0x6E8230 frees through MemCacheFree).
    virtual ~CIFQuestSlotSub();
    // slot 10 (0x6E85D0): the controls of resinfo\ifquestslotsub.txt; the text and status labels. 1.
    virtual char OnCreate(int nParam);

public:
    // 0x6E8110
    CIFQuestSlotSub();

    // 0x6E81C0: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFQuestSlotSub* CreateObject();
    // 0x6E80F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestSlotSub* pObject);

    // 0x6E8440: show the objective pContents (NULL: the current one) by nMode (SET_*).
    void SetObjective(__SQuestContents* pContents, int nMode);

private:
    // 0x6E8250 (ecx = this, the unused edi): the objective text: the text key's format with the
    // objective's counters, or the plain text.
    void UpdateText(const __SQuestContents* pContents);
    // 0x6E8360: the state text and the colour of both labels ("done" also for a completed objective,
    // whose state goes back to 0).
    void UpdateStatus();

public:
    __SQuestContents*   m_pContents;   // +0x36C the objective shown
    DWORD               m_dw370;       // +0x370 (ctor 0, never read)
    DWORD               m_dw374;       // +0x374 (ctor 0, never read)
    CIFWnd*             m_pText;       // +0x378 control 11
    CIFWnd*             m_pStatus;     // +0x37C control 12

private:
    CIFQuestSlotSub(const CIFQuestSlotSub&);            // not defined
    CIFQuestSlotSub& operator=(const CIFQuestSlotSub&); // not defined
};

C_ASSERT(sizeof(CIFQuestSlotSub) == 0x380);
C_ASSERT(offsetof(CIFQuestSlotSub, m_pContents) == 0x36C);
C_ASSERT(offsetof(CIFQuestSlotSub, m_pText)     == 0x378);
C_ASSERT(offsetof(CIFQuestSlotSub, m_pStatus)   == 0x37C);

// 0x00EEAF38: the CIFQuestSlotSub runtime-class record (defined in CIFQuestSlotSub.cpp).
extern SGWndRuntimeClass g_CIFQuestSlotSubRuntimeClass;
