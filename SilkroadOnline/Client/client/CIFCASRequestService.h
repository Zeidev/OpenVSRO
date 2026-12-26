#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFSelectableArea;
class CIFCASRequestHelp;
class CIFCASRequestResult;

// CIFCASRequestService (RTTI .?AVCIFCASRequestService@@): the customer-service window ("customer
// center", layout resinfo\ifcasrequestservice.txt) with two tabs: the help request page (control 10,
// CIFCASRequestHelp) and the request list page (control 11, CIFCASRequestResult). sizeof 0x7D0 (the
// factory CreateObject 0x7F5FA0 allocates 2000 bytes). Runtime-class record 0xEEC828 (registered at
// 0xD73980, deleter 0x7F5DA0), base CIFMainFrame.
//
// Primary vtable 0xDCE804 (CIFMainFrame's layout); overrides:
//   0 0x7F5E00 GetClassMetadataAddress   1 0x7F5F90 GetClassMetadataValue   2 0x7F6010 ~CIFCASRequestService
//   3 0x7F5DC0 GetSharedDispatchMetadata 10 0x7F6030 OnCreate              43 0x7F5F70 CloseWindow
// Message map 0xDCE7B0 (entries built by the dynamic initializer at 0xD73990): 0x7F5F10 OnTabClicked
// (two entries). GetHelpPage 0x7F5EF0 / GetResultPage 0x7F5F00 are dead in the original.
class CIFCASRequestService : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_HELP_PAGE   = 10,       // CIFCASRequestHelp
        CONTROL_RESULT_PAGE = 11,       // CIFCASRequestResult
        CONTROL_FIRST_TAB   = 100,      // the tabs (created by OnCreate)
        TAB_COUNT           = 2,
    };
    // m_bySelectedTab.
    enum
    {
        TAB_HELP            = 0,
        TAB_RESULT          = 1,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7F5E00): the CIFCASRequestService runtime-class record (0xEEC828).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F5F90): the record's +0x0C dword (0xEEC834, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F5E10 (scalar deleting 0x7F6010 frees through MemCacheFree).
    virtual ~CIFCASRequestService();
    // slot 3 (0x7F5DC0): the message map 0xDCE7B0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7F6030): CIFMainFrame::OnCreate, the layout, the title, the two tabs and the help page.
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7F5F70): nothing is closed (the original only calls an empty stub, 0x799010). 1.
    virtual char CloseWindow();

public:
    // 0x7F5DD0
    CIFCASRequestService();

    // 0x7F5FA0: factory create entry of the runtime-class record: MemCacheAlloc(0x7D0) + ctor; NULL
    // when the allocation fails.
    static CIFCASRequestService* CreateObject();
    // 0x7F5DA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCASRequestService* pObject);

    // 0x7F5E30: show the page of byTab (TAB_*) and select its tab; nothing when the tab is missing.
    void SelectTab(BYTE byTab);

    // --- message-map handlers ---
    // 0x7F5F10: SelectTab of the clicked tab.
    void OnTabClicked();

public:
    BYTE                    m_bySelectedTab;        // +0x7BC TAB_* (1 after construction)
    BYTE                    m_pad7BD[3];            // +0x7BD
    CIFSelectableArea*      m_apTabs[TAB_COUNT];    // +0x7C0
    CIFCASRequestHelp*      m_pHelpPage;            // +0x7C8 control 10
    CIFCASRequestResult*    m_pResultPage;          // +0x7CC control 11

private:
    CIFCASRequestService(const CIFCASRequestService&);            // not defined
    CIFCASRequestService& operator=(const CIFCASRequestService&); // not defined
};

C_ASSERT(sizeof(CIFCASRequestService) == 0x7D0);
C_ASSERT(offsetof(CIFCASRequestService, m_bySelectedTab) == 0x7BC);
C_ASSERT(offsetof(CIFCASRequestService, m_apTabs)        == 0x7C0);
C_ASSERT(offsetof(CIFCASRequestService, m_pHelpPage)     == 0x7C8);
C_ASSERT(offsetof(CIFCASRequestService, m_pResultPage)   == 0x7CC);

// 0x00EEC828: the CIFCASRequestService runtime-class record (defined in CIFCASRequestService.cpp).
extern SGWndRuntimeClass g_CIFCASRequestServiceRuntimeClass;
