#pragma once

#include <stddef.h>           // offsetof
#include "CNIFFrame.h"

struct SGWndRuntimeClass;
class CNIFStatic;
class CNIFCheckBox;

// CNIFOpenMarketRegistrationConfirmationMsgBox (RTTI .?AVCNIFOpenMarketRegistrationConfirmationMsgBox@@,
// sriflib): the final confirmation of the open market's registration page (NIF 196,
// res_ui\open_market_1_3.2dt): the registration fee (control 26), a warning (28) and an "I agree"
// check box (30); OK (or Enter) sends the waiting items of the page (request 0x7508) when the box is
// checked, else it reports "UIIT_STT_OPEN_MARKET_CHECKBOX_ERROR". A drag area (control 20, the top 30
// pixels) moves the box. sizeof 0x7B8 (the factory CreateObject 0x5DDB60 allocates 1976 bytes).
// Runtime-class record 0xEE8E70 (registered at 0xD68E40, deleter 0x5DC980), base CNIFFrame.
//
// Primary vtable 0xD94E64 (CNIFFrame's layout); overrides:
//   0 0x5DCDC0 GetClassMetadataAddress   1 0x5DDB50 GetClassMetadataValue
//   2 0x5DDC60 ~CNIFOpenMarketRegistrationConfirmationMsgBox   3 0x5DCD70 GetSharedDispatchMetadata
//   43 0x5DCEA0 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD94BD0 (entries stored by the dynamic initializer 0xD68E70): OnBindControls
// (0x5DCDF0), OnKeyDown (0x5E4160), OnConfirmClicked (0x5E3DB0), OnCancelClicked (0x5DCEB0).
class CNIFOpenMarketRegistrationConfirmationMsgBox : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5DCDC0): the CNIFOpenMarketRegistrationConfirmationMsgBox runtime-class record (0xEE8E70).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5DDB50): the record's +0x0C dword (0xEE8E7C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5DCDD0 (scalar deleting 0x5DDC60 frees through MemCacheFree).
    virtual ~CNIFOpenMarketRegistrationConfirmationMsgBox();
    // slot 3 (0x5DCD70): the message map 0xD94BD0.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x5DCEA0): hide. 1.
    virtual char CloseWindow();

public:
    // 0x5DCD80
    CNIFOpenMarketRegistrationConfirmationMsgBox();

    // 0x5DDB60: factory create entry of the runtime-class record: MemCacheAlloc(0x7B8) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketRegistrationConfirmationMsgBox* CreateObject();
    // 0x5DC980: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketRegistrationConfirmationMsgBox* pObject);

    // --- message-map handlers ---
    // 0x5DCDF0: bind the controls 25 .. 30 and create the drag area. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5E4160: Enter confirms; 1 when handled, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5E3DB0: OK: with the box checked the registration page sends its waiting items, else the
    // error message; the box is removed either way.
    void OnConfirmClicked();
    // 0x5DCEB0 (inlined into the map entry): Cancel: close (slot 43).
    void OnCancelClicked();

    // 0x5DDFF0 (CNIFOpenMarketRegistrationWnd::OnRegisterClicked): the fee text, the warning, the box
    // checked.
    void ShowEnterMessage(__int64 n64Fee);

private:
    enum
    {
        CONTROL_DRAG_AREA   = 20,
        DRAG_AREA_HEIGHT    = 30,
        NIF_CONFIRM_BOX     = 196,
    };

    CNIFOpenMarketRegistrationConfirmationMsgBox(const CNIFOpenMarketRegistrationConfirmationMsgBox&);            // not defined
    CNIFOpenMarketRegistrationConfirmationMsgBox& operator=(const CNIFOpenMarketRegistrationConfirmationMsgBox&); // not defined

public:
    CNIFWnd*        m_pDragArea;        // +0x78C control 20 (a CNIFDragableArea)
    CNIFWnd*        m_pControl25;       // +0x790 control 25 (no other access)
    CNIFStatic*     m_pFeeText;         // +0x794 control 26
    CNIFWnd*        m_pControl27;       // +0x798 control 27 (no other access)
    CNIFStatic*     m_pWarningText;     // +0x79C control 28
    CNIFWnd*        m_pControl29;       // +0x7A0 control 29 (no other access)
    CNIFCheckBox*   m_pAgreeCheckBox;   // +0x7A4 control 30
    DWORD           m_adwReserved7A8[4];// +0x7A8 (ctor 0; no other access)
};

C_ASSERT(offsetof(CNIFOpenMarketRegistrationConfirmationMsgBox, m_pDragArea)      == 0x78C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationConfirmationMsgBox, m_pFeeText)       == 0x794);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationConfirmationMsgBox, m_pWarningText)   == 0x79C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationConfirmationMsgBox, m_pAgreeCheckBox) == 0x7A4);
C_ASSERT(sizeof(CNIFOpenMarketRegistrationConfirmationMsgBox) == 0x7B8);

// 0x00EE8E70: the CNIFOpenMarketRegistrationConfirmationMsgBox runtime-class record (defined in
// CNIFOpenMarketRegistrationConfirmationMsgBox.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketRegistrationConfirmationMsgBoxRuntimeClass;
