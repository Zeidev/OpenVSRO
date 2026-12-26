#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"
#include "BSLib/PoolStl.h"    // LVector, LWString

class CIFCheckBox;

// CIFCheckConfirmWnd (RTTI .?AVCIFCheckConfirmWnd@@): the multiple-choice confirmation window
// (interface window 101, layout resinfo\ifcheckconfirmwnd.txt): a line per option (labels 711 / 712
// and the check boxes 720 / 721 of the layout, more created below them 30 pixels apart, the window
// and its frame pieces 701 .. 703 growing, 704 / 705 moving down) of which one is ticked; the choice
// goes to window 301 as command 0x8073. sizeof 0x7CC (registration call 0xD705C0, factory 0x754700,
// deleter 0x753510). Runtime-class record 0xEEBAD4, base CIFMainFrame.
//
// Primary vtable 0xDB5D1C (CIFMainFrame's 50 slots); overrides:
//   0 0x753C20 GetClassMetadataAddress   1 0x753C40 GetClassMetadataValue   2 0x753CF0 ~CIFCheckConfirmWnd
//   3 0x753530 GetSharedDispatchMetadata 4 0x753720 ReturnMinusOneForArgument (the check box ids)
//   10 0x753F10 OnCreate   43 0x754770 CloseWindow
// Secondary (CTextBoard) 0xDB5CD4: only the dtor thunk. Message map 0xDB5CC8 (handlers stored by
// 0xD705D0): OnOptionClicked 0x754270, SubmitSelection 0x7543A0, OnConfirm 0x753540.
class CIFCheckConfirmWnd : public CIFMainFrame
{
public:
    typedef LVector<CIFCheckBox*>::Type CheckBoxVector;

    enum
    {
        CONTROL_FRAME_701   = 701,      // grown with the extra options
        CONTROL_FRAME_702   = 702,
        CONTROL_FRAME_703   = 703,
        CONTROL_BUTTON_704  = 704,      // moved down with the extra options
        CONTROL_BUTTON_705  = 705,
        CONTROL_LABEL_FIRST = 711,      // the first two option labels
        CONTROL_LABEL_2     = 712,
        CONTROL_CHECK_FIRST = 720,      // check box of option i: 720 + i
        CONTROL_CHECK_2     = 721,

        OPTION_SPACING      = 30,
        COMMAND_CHOICE      = 0x8073,   // to window 301: wParam the ticked option
        WND_CHOICE_TARGET   = 301,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x753C20): the CIFCheckConfirmWnd runtime-class record (0xEEBAD4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x753C40): the record's +0x0C dword (0xEEBAE0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x753BC0 (scalar deleting 0x753CF0 frees through MemCacheFree).
    virtual ~CIFCheckConfirmWnd();
    // slot 3 (0x753530): the CIFCheckConfirmWnd message map (0xDB5CC8).
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x753720): every check box id (720 + i) maps to 720; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x753F10): CIFMainFrame's, then the layout. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x754770): CIFWnd's close, the check boxes forgotten, the interface told. AL=1.
    virtual char CloseWindow();

public:
    // 0x7545D0
    CIFCheckConfirmWnd();

    // 0x754700: factory create entry of the runtime-class record: MemCacheAlloc(0x7CC) + ctor; NULL
    // when the allocation fails.
    static CIFCheckConfirmWnd* CreateObject();
    // 0x753510: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCheckConfirmWnd* pObject);

    // 0x753C50: the window text.
    void SetCaption(LWString strCaption);
    // 0x754840: the option lines of *pOptions (at least two to show anything); the first is ticked.
    void SetOptions(const LVector<LWString>::Type* pOptions);
    // 0x754320: only the first option ticked.
    void SelectFirstOption();

    // --- message-map handlers ---
    // 0x754270: the clicked check box ticked, every other one unticked.
    void OnOptionClicked();
    // 0x7543A0: the ticked option (0 when none) to window 301 as command 0x8073.
    void SubmitSelection();
    // 0x753540: CloseWindow (slot 43).
    void OnConfirm();

public:
    CheckBoxVector  m_vecChecks;     // +0x7BC one check box per option

private:
    CIFCheckConfirmWnd(const CIFCheckConfirmWnd&);            // not defined
    CIFCheckConfirmWnd& operator=(const CIFCheckConfirmWnd&); // not defined
};

C_ASSERT(sizeof(CIFCheckConfirmWnd) == 0x7CC);
C_ASSERT(offsetof(CIFCheckConfirmWnd, m_vecChecks) == 0x7BC);

// 0x00EEBAD4: the CIFCheckConfirmWnd runtime-class record (defined in CIFCheckConfirmWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFCheckConfirmWndRuntimeClass;
