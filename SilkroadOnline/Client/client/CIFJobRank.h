#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFJobRankSlot;
class CIFSpinButtonCtrl;

// CIFJobRank (RTTI .?AVCIFJobRank@@): the active ranking of a job (interface section "JobActiveRank",
// window 64, resinfo\ifjobrank.txt): ten rows (CIFJobRankSlot, controls 20 .. 29) paged by the page
// spin (control 40). The rows come from CGInterface's text row list of the job (GetTextRowListA,
// filled by the answer 0xB0E4). sizeof 0x7EC (the factory CreateObject 0x74CBF0 allocates 2028 bytes).
// Runtime-class record 0xEEBA54 (registered at 0xD703C0, deleter 0x74CAA0), base CIFMainFrame.
//
// Primary vtable 0xDB53EC (CIFMainFrame's 50 slots); overrides:
//   0 0x74CB40 GetClassMetadataAddress   1 0x74CBE0 GetClassMetadataValue
//   2 0x74CC60 ~CIFJobRank               3 0x74CAC0 GetSharedDispatchMetadata
//  10 0x74CDB0 OnCreate                 43 0x74CB70 CloseWindow
// Secondary (CTextBoard, 0xDB53A4): only the dtor thunk (0x74CBD0).
// Message map 0xDB5394 (handlers stored by the dynamic initializer 0xD703C0..): OnPageChanged
// (0x74D2D0) for the page spin.
class CIFJobRank : public CIFMainFrame
{
public:
    enum
    {
        JOB_TRADER          = 1,
        JOB_THIEF           = 2,
        JOB_HUNTER          = 3,

        CONTROL_ROW_FIRST   = 20,       // the rows 20 .. 29
        CONTROL_PAGE        = 40,       // CIFSpinButtonCtrl
        ROW_COUNT           = 10,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x74CB40): the CIFJobRank runtime-class record (0xEEBA54).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74CBE0): the record's +0x0C dword (0xEEBA60, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74CB50 (scalar deleting 0x74CC60 frees through MemCacheFree).
    virtual ~CIFJobRank();
    // slot 3 (0x74CAC0): the message map 0xDB5394.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x74CDB0): CIFMainFrame::OnCreate, the layout, the page spin and the ten rows. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x74CB70): the interface drops the window (no base close). 0.
    virtual char CloseWindow();

public:
    // 0x74CAD0
    CIFJobRank();

    // 0x74CBF0: factory create entry of the runtime-class record: MemCacheAlloc(0x7EC) + ctor; NULL
    // when the allocation fails.
    static CIFJobRank* CreateObject();
    // 0x74CAA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFJobRank* pObject);

    // 0x74CF90: the rows show the entries of the spin's page: rank, name, level, the percentage of the
    // job experience of the level and the job class of the level (Chinese / European); the rows past
    // the list's end are cleared.
    void RefreshPage();
    // 0x74D2D0 (message map, the page spin): RefreshPage once the window is created.
    void OnPageChanged();
    // 0x74D2E0 (CGInterface::ToggleJobActiveRankWnd): the title of the job byJobType (another value
    // does nothing), the page count follows the job's list (ten per page, at least one), the first
    // page is shown.
    void SetJobType(BYTE byJobType);

public:
    BYTE                m_byJobType;            // +0x7BC JOB_*
    BYTE                abyPad7BD[3];
    CIFJobRankSlot*     m_apRows[ROW_COUNT];    // +0x7C0 controls 20 .. 29
    CIFSpinButtonCtrl*  m_pPageSpin;            // +0x7E8 control 40

private:
    CIFJobRank(const CIFJobRank&);            // not defined
    CIFJobRank& operator=(const CIFJobRank&); // not defined
};

C_ASSERT(sizeof(CIFJobRank) == 0x7EC);
C_ASSERT(offsetof(CIFJobRank, m_byJobType) == 0x7BC);
C_ASSERT(offsetof(CIFJobRank, m_apRows)    == 0x7C0);
C_ASSERT(offsetof(CIFJobRank, m_pPageSpin) == 0x7E8);

// 0x00EEBA54: the CIFJobRank runtime-class record (defined in CIFJobRank.cpp).
extern SGWndRuntimeClass g_CIFJobRankRuntimeClass;
