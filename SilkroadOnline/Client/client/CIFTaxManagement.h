#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"
#include "SUIEventInfo.h"

class CIFSliderCtrl;
class CIFMessageBox;
class CIFCheckBox;
class CIFButton;

// CIFTaxManagement (RTTI .?AVCIFTaxManagement@@): the fortress tax manager (interface window 300,
// resinfo\iftaxmanagement.txt): the fortress name, the taxed targets (seven check boxes, read only),
// the tax rate slider (-20..+20 %) with the change button, the collected tax with the levy button; both
// buttons only for the guild master. A change / levy opens a confirm box (CIFMessageBox, control 5000 /
// 5001) whose answer sends the request (0x705E). The fortress answer 0xB05E fills m_info. sizeof 0x8D0
// (the factory CreateObject 0x764D50 allocates 2256 bytes). Runtime-class record 0xEEBE40 (registered
// at 0xD70B40, deleter 0x763D30), base CIFMainFrame.
//
// Primary vtable 0xDB75FC (CIFMainFrame's 50 slots); overrides:
//   0 0x7644A0 GetClassMetadataAddress   1 0x7644C0 GetClassMetadataValue   2 0x764540 ~CIFTaxManagement
//   3 0x763D50 GetSharedDispatchMetadata (message map 0xDB746C)   10 0x763F00 OnCreate
//   43 0x763DA0 CloseWindow
// Secondary (CTextBoard): only the dtor thunk 0x7644B0.
class CIFTaxManagement : public CIFMainFrame
{
public:
    enum
    {
        TAX_TARGET_COUNT = 7,       // the taxed target check boxes (controls 30..36)
        DIALOG_TAX_CHANGE = 5000,   // the confirm boxes' control ids
        DIALOG_TAX_LEVY   = 5001,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7644A0): the CIFTaxManagement runtime-class record (0xEEBE40).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7644C0): the record's +0x0C dword (0xEEBE4C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x764470 (scalar deleting 0x764540 frees through MemCacheFree).
    virtual ~CIFTaxManagement();
    // slot 3 (0x763D50): the message map 0xDB746C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x763F00): CIFMainFrame::OnCreate, the layout sections, the slider, the buttons, the
    // labels and tooltips, the target check boxes. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x763DA0): CIFWnd::CloseWindow, then the interface toggle. AL=1.
    virtual char CloseWindow();

public:
    // 0x764AC0
    CIFTaxManagement();

    // 0x764D50: factory create entry of the runtime-class record: MemCacheAlloc(0x8D0) + ctor; NULL
    // when the allocation fails.
    static CIFTaxManagement* CreateObject();
    // 0x763D30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTaxManagement* pObject);

    // 0x763DC0: delete the open confirm box (5000 / 5001). AL=1.
    char CloseTaxDialog();
    // 0x764590: the fortress name and taxed targets, the slider at the tax rate, the collected tax; the
    // buttons for the guild master only.
    void RefreshTaxInfo();
    // 0x764870 (the 0xB05E answer, kind 1): the tax rate became wTaxRate; reported in the system window.
    void OnTaxRateChanged(WORD wTaxRate);
    // 0x764990 (the 0xB05E answer, kind 2): nAmount of the tax was collected.
    void OnTaxCollected(__int64 nAmount);
    // 0x764DC0: open the confirm box nDialog (DIALOG_TAX_CHANGE / DIALOG_TAX_LEVY) with the request.
    // AL=1 for the levy box.
    char ShowTaxDialog(int nDialog);
    // 0x764FA0 (the 0xB05E answer, kind 0): the fortress tax information.
    void OnTaxInfoReceived(const SUIEventInfo* pInfo);

    // --- message-map handlers ---
    // 0x763D60: the rate slider (80) moved: the rate label (52) shows the new rate (position - 20).
    void OnRateSliderChanged(const int* pInfo, int nArgument);
    // 0x763E40: the confirm box's answer: OK sends its request (a change to the same rate is refused).
    // 0.
    int  OnTaxDialogResult(CIFMessageBox* pBox, int nResult);
    // 0x764F50: the levy button: the levy box (request kind 2).
    char OnCollectTaxClicked();
    // 0x764F70: the change button: the new rate from the slider, the change box (request kind 1).
    char OnChangeTaxClicked();

public:
    CIFSliderCtrl*  m_pSlider;                          // +0x7BC control 80 (-20..+20 %)
    CIFMessageBox*  m_pDialog;                          // +0x7C0 the open confirm box (5000 / 5001)
    CIFCheckBox*    m_apTaxTargets[TAX_TARGET_COUNT];   // +0x7C4 controls 30..36 (read only)
    SUIEventInfo    m_info;                             // +0x7E0 the fortress tax answer / the request:
                                                        //   dwField00 the NPC, byType the request kind,
                                                        //   dwSenderId the fortress, wField0C the rate,
                                                        //   wField0E the new rate, nValue18 the tax
    CIFButton*      m_pChangeButton;                    // +0x8C8 control 70
    CIFButton*      m_pLevyButton;                      // +0x8CC control 71

private:
    CIFTaxManagement(const CIFTaxManagement&);            // not defined
    CIFTaxManagement& operator=(const CIFTaxManagement&); // not defined
};

C_ASSERT(sizeof(CIFTaxManagement) == 0x8D0);
C_ASSERT(offsetof(CIFTaxManagement, m_pSlider) == 0x7BC);
C_ASSERT(offsetof(CIFTaxManagement, m_pDialog) == 0x7C0);
C_ASSERT(offsetof(CIFTaxManagement, m_apTaxTargets) == 0x7C4);
C_ASSERT(offsetof(CIFTaxManagement, m_info) == 0x7E0);
C_ASSERT(offsetof(CIFTaxManagement, m_pChangeButton) == 0x8C8);
C_ASSERT(offsetof(CIFTaxManagement, m_pLevyButton) == 0x8CC);

// 0x00EEBE40: the CIFTaxManagement runtime-class record (defined in CIFTaxManagement.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFTaxManagementRuntimeClass;
