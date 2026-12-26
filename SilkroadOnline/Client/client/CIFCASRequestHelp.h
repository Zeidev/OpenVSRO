#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFCASRequestHelp (RTTI .?AVCIFCASRequestHelp@@): the "help request" page of the customer-service
// window (CIFCASRequestService control 10, layout resinfo\ifcasrequesthelp.txt): the report category
// (combo box 30), the character name (edit 31, 12 characters), the e-mail address (edit 32, 30) and
// the request text (edit 33, 512). Enter or the submit button checks the input and opens the confirm
// box (type 300); Tab walks the three edits. sizeof 0x810 (the factory CreateObject 0x7F05F0 allocates
// 2064 bytes). Runtime-class record 0xEEC7E8 (registered at 0xD737B0, deleter 0x7F0390), base CIFFrame.
//
// Primary vtable 0xDCDF6C (CIFFrame's layout); overrides:
//   0 0x7F04F0 GetClassMetadataAddress   1 0x7F0510 GetClassMetadataValue   2 0x7F0660 ~CIFCASRequestHelp
//   3 0x7F03B0 GetSharedDispatchMetadata 10 0x7F0860 OnCreate              21 0x7F0470 SetExtentAlias
//  43 0x7F03C0 CloseWindow
// Message map 0xDCDF18 (entries built by the dynamic initializer at 0xD737C0): 0x7F0E00 OnKeyDown,
// 0x7F0A60 ValidateAndSubmitRequest, 0x7F0450 OnCancel.
class CIFCASRequestHelp : public CIFFrame
{
public:
    enum
    {
        CONTROL_CATEGORY    = 30,       // CIFComboBox
        CONTROL_CHAR_NAME   = 31,       // CIFEdit
        CONTROL_EMAIL       = 32,       // CIFEdit
        CONTROL_CONTENTS    = 33,       // CIFEdit
    };
    // m_nCategory: the combo entries (UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_*).
    enum
    {
        CATEGORY_NOT_MOVE           = 0,
        CATEGORY_BAD_MANNERED       = 1,
        CATEGORY_ADVERTISING        = 2,
        CATEGORY_ACCOUNT_RELATED    = 3,
        CATEGORY_BUG                = 4,
        CATEGORY_ILLEGAL_SOFTWARE   = 5,
        CATEGORY_ETC                = 6,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7F04F0): the CIFCASRequestHelp runtime-class record (0xEEC7E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F0510): the record's +0x0C dword (0xEEC7F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F0520 (scalar deleting 0x7F0660 frees through MemCacheFree).
    virtual ~CIFCASRequestHelp();
    // slot 3 (0x7F03B0): the message map 0xDCDF18.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7F0860): CIFFrame::OnCreate, the layout, the category list, the edit limits and the
    // focus on the name. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x7F0470): CIFTileWnd's resize, then the title line follows.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 43 (0x7F03C0): nothing is closed (the original only calls an empty stub, 0x799010). 1.
    virtual char CloseWindow();

public:
    // 0x7F0490
    CIFCASRequestHelp();

    // 0x7F05F0: factory create entry of the runtime-class record: MemCacheAlloc(0x810) + ctor; NULL
    // when the allocation fails.
    static CIFCASRequestHelp* CreateObject();
    // 0x7F0390: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCASRequestHelp* pObject);

    // 0x7F03D0: the title over the frame's head and the drag area under it.
    void LayoutTitleControls();
    // 0x7F0680: the confirm box of the request (three text lines, type 300).
    void ShowRequestConfirmation();

    // --- message-map handlers ---
    // 0x7F0460: command 0x8077 (a message box answered): consumed (1).
    int OnMessageBoxResult(int wParam, int lParam);
    // 0x7F0E00: Tab moves the focus name -> e-mail -> text -> name; Enter submits. 1 when handled.
    int  OnKeyDown(int nKey, int nParam2, int nParam3);
    // 0x7F0A60: read the input, report the first error as a system message, else confirm.
    void ValidateAndSubmitRequest();
    // 0x7F0450: CloseWindow.
    char OnCancel();

public:
    int                 m_nCategory;        // +0x7B0 CATEGORY_* (the combo selection)
    LWString            m_strCharName;      // +0x7B4 edit 31
    LWString            m_strEmail;         // +0x7D0 edit 32
    LWString            m_strContents;      // +0x7EC edit 33
    CIFStatic*          m_pTitle;           // +0x808 never created (NULL; the original leaves it unset)
    CIFWnd*             m_pDragArea;        // +0x80C never created (NULL; the original leaves it unset)

private:
    CIFCASRequestHelp(const CIFCASRequestHelp&);            // not defined
    CIFCASRequestHelp& operator=(const CIFCASRequestHelp&); // not defined
};

C_ASSERT(sizeof(CIFCASRequestHelp) == 0x810);
C_ASSERT(offsetof(CIFCASRequestHelp, m_nCategory)   == 0x7B0);
C_ASSERT(offsetof(CIFCASRequestHelp, m_strCharName) == 0x7B4);
C_ASSERT(offsetof(CIFCASRequestHelp, m_strEmail)    == 0x7D0);
C_ASSERT(offsetof(CIFCASRequestHelp, m_strContents) == 0x7EC);
C_ASSERT(offsetof(CIFCASRequestHelp, m_pTitle)      == 0x808);
C_ASSERT(offsetof(CIFCASRequestHelp, m_pDragArea)   == 0x80C);

// 0x00EEC7E8: the CIFCASRequestHelp runtime-class record (defined in CIFCASRequestHelp.cpp).
extern SGWndRuntimeClass g_CIFCASRequestHelpRuntimeClass;
