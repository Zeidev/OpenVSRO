#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;

// CIFApprenticeShipJudge (RTTI .?AVCIFApprenticeShipJudge@@, IFApprenticeShipJudge.cpp): the appraisal
// window a graduating student fills in for his guardian (interface section "ApprenticeShipJudge",
// resinfo\ifapprenticeshipjudge.txt): five appraisal radio buttons (control 20, very satisfied ..
// very despaired), OK (30) sends the graduation with the appraisal, cancel (31) closes. sizeof 0x7D4
// (the factory CreateObject 0x8086B0 allocates 2004 bytes). Runtime-class record 0xEEC9A8 (deleter
// 0x808520, factory 0x8086B0), base CIFMainFrame.
//
// Primary vtable 0xDD0B84 (CIFMainFrame's 50 slots); overrides:
//   0 0x808580 GetClassMetadataAddress   1 0x8086A0 GetClassMetadataValue   2 0x808720 ~CIFApprenticeShipJudge
//   3 0x808540 GetSharedDispatchMetadata 10 0x808740 OnCreate              43 0x808600 CloseWindow
// Secondary (CTextBoard, 0xDD0B3C): the dtor thunk only.
// Message map 0xDD0B30 (parent 0xDD1ED0, entries 0xEC1C28, filled by 0xD73D80), message 1 (click) by
// control: 30 -> OnClickOk (0x8085C0), 31 -> OnClickCancel (0x8085F0), 20 -> OnAppraisalChanged (0x808620).
class CIFApprenticeShipJudge : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_APPRAISAL   = 20,         // CIFRadioButton
        CONTROL_OK          = 30,
        CONTROL_CANCEL      = 31,
        APPRAISAL_COUNT     = 5,          // 0 very despaired .. 4 very satisfied
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x808580): the CIFApprenticeShipJudge runtime-class record (0xEEC9A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x8086A0): the record's +0x0C dword (0xEEC9B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x808590 (scalar deleting 0x808720 frees through MemCacheFree).
    virtual ~CIFApprenticeShipJudge();
    // slot 3 (0x808540): the message map 0xDD0B30.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x808740): CIFMainFrame::OnCreate, the layout, the five appraisal buttons (the second,
    // "satisfied", selected). AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x808600): CIFWnd's close, then the interface drops the window. 0.
    virtual char CloseWindow();

public:
    // 0x808550
    CIFApprenticeShipJudge();

    // 0x8086B0: factory create entry of the runtime-class record: MemCacheAlloc(0x7D4) + ctor; NULL
    // when the allocation fails.
    static CIFApprenticeShipJudge* CreateObject();
    // 0x808520: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFApprenticeShipJudge* pObject);

    // --- message-map handlers ---
    // 0x8085C0 (control 30): the graduation request with the appraisal, then CloseWindow.
    char OnClickOk();
    // 0x8085F0 (control 31): CloseWindow.
    char OnClickCancel();
    // 0x808620 (control 20): the appraisal follows the selected radio button (button 0 = 4 .. 4 = 0).
    void OnAppraisalChanged();

public:
    BYTE    m_reserved7BC[0x14];    // +0x7BC (not used by the window's code)
    BYTE    m_byAppraisal;          // +0x7D0 0 very despaired .. 4 very satisfied (ctor 3)
    BYTE    m_pad7D1[3];            // +0x7D1

private:
    CIFApprenticeShipJudge(const CIFApprenticeShipJudge&);            // not defined
    CIFApprenticeShipJudge& operator=(const CIFApprenticeShipJudge&); // not defined
};

C_ASSERT(sizeof(CIFApprenticeShipJudge) == 0x7D4);
C_ASSERT(offsetof(CIFApprenticeShipJudge, m_byAppraisal) == 0x7D0);

// 0x00EEC9A8: the CIFApprenticeShipJudge runtime-class record (defined in CIFApprenticeShipJudge.cpp).
extern SGWndRuntimeClass g_CIFApprenticeShipJudgeRuntimeClass;
