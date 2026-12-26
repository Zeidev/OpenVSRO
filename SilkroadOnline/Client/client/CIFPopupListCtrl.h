#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFPopup.h"
#include "BSLib/PoolStl.h"    // LString

class CIFListCtrl;
class CIFVerticalScroll;
struct SGWndRuntimeClass;

// CIFPopupListCtrl (RTTI .?AVCIFPopupListCtrl@@): the drop-down list of CIFComboBox, the CIF twin of
// CNIFPopupListCtrl. A CIFPopup holding a CIFListCtrl (control 4) and a CIFVerticalScroll (control 5,
// shown only when the rows do not fit). A release on a row (or a double click, or Enter) sends the
// selected row to the opener (0x2806D, the combo box's OnDropDownSelect) and closes the popup; Escape or
// a release outside closes it. sizeof 0x804 (the factory CreateObject 0x64CAC0 allocates 2052 bytes).
// Runtime-class record 0xEE96A0 (registered at 0xD6AEA0, deleter 0x64C580), base CIFPopup.
//
// Primary vtable 0xD9DC54 (49 slots, CIFPopup's layout); overrides:
//   0 0x64CA00 GetClassMetadataAddress   1 0x64CA20 GetClassMetadataValue   2 0x64CB30 ~CIFPopupListCtrl
//   3 0x64C5A0 GetSharedDispatchMetadata 10 0x64C5B0 OnCreate               11 0x64C6B0 OnDestroy
//  17 0x64C910 DispatchInputTree        22 0x64C820 SetExtent              36 0x64C700 OnMouseWheel
// Secondary (CTextBoard, 0xD9DC0C): only slot 0 0x64CA10 (dtor thunk).
//
// Message map 0xD9DBFC {base 0xD9DAD4 (CIFPopup's), entries 0xEB66F8, handlers stored by the dynamic
// initializer 0xD6AEB0}: control 4 MSGSIG 0x26: OnListActivated (0x64C990); control 4 code 2 command
// 0x806D: OnListSelected (0x64C9A0); control 5 code 2 command 1 (bar position): CIFPopup's
// OnListScrollMessage (0x64C6E0); then the end entry.
class CIFPopupListCtrl : public CIFPopup
{
public:
    // --- CIFPopup slot overrides ---
    // slot 0 (0x64CA00): the CIFPopupListCtrl runtime-class record (0xEE96A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64CA20): the record's +0x0C dword (0xEE96AC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64CA30 (scalar deleting 0x64CB30 frees through MemCacheFree).
    virtual ~CIFPopupListCtrl();
    // slot 3 (0x64C5A0): the message map 0xD9DBFC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x64C5B0): take the capture, create the list (control 4: 20 visible rows of the default
    // font's height + 4, hover tracking, coloured selection and hover) and the hidden vertical bar
    // (control 5). AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x64C6B0): AL=1.
    virtual char OnDestroy();
    // slot 17 (0x64C910): Enter commits the selection, Escape closes; a left release outside the popup
    // closes it; a message over the popup goes through the whole window tree (CIFPopup's routing).
    // Always handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 22 (0x64C820): resize; without the bar the popup is 20 pixels narrower. The list gets the
    // inner size (less the bar), then the bar is laid out.
    virtual int SetExtent(int cx, int cy);
    // slot 36 (0x64C700): the wheel scrolls the bar by its line step. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x64C9B0: CIFPopup() (0x64C400), the two empty strings.
    CIFPopupListCtrl();

    // 0x64CAC0: factory create entry of the runtime-class record: MemCacheAlloc(0x804) + ctor; NULL
    // when the allocation fails.
    static CIFPopupListCtrl* CreateObject();
    // 0x64C580: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPopupListCtrl* pObject);

    // --- message-map handlers (pInfo / pArgument: the two pointers of the row message) ---
    // 0x64C990: a double click on a row: CommitSelection.
    void OnListActivated(const int* pInfo, const void* pArgument);
    // 0x64C9A0: a release on a row: CommitSelection.
    void OnListSelected(const int* pInfo, const void* pArgument);

protected:
    // 0x64C890: send the list's selected row to the opener (0x2806D, when it still exists), then
    // close the popup.
    void CommitSelection();
    // 0x64C740: hide the bar when every row fits, else show it at the right edge (16 pixels wide, 16
    // below the top, 48 shorter than the popup) with the range of the hidden rows.
    void UpdateScrollBar();

public:   // CIFConsole
    // 0x64C6C0 (inlined into its callers)
    CIFListCtrl*       GetList();
protected:
    // 0x64C6D0
    CIFVerticalScroll* GetScrollBar();

public:
    LString m_str7CC;   // +0x7CC (empty; not read by the class's code)
    LString m_str7E8;   // +0x7E8 (empty; not read by the class's code)

private:
    CIFPopupListCtrl(const CIFPopupListCtrl&);            // not defined
    CIFPopupListCtrl& operator=(const CIFPopupListCtrl&); // not defined
};

C_ASSERT(sizeof(CIFPopupListCtrl) == 0x804);
C_ASSERT(offsetof(CIFPopupListCtrl, m_str7CC) == 0x7CC);
C_ASSERT(offsetof(CIFPopupListCtrl, m_str7E8) == 0x7E8);

// 0x00EE96A0: the CIFPopupListCtrl runtime-class record (defined in CIFPopupListCtrl.cpp).
extern SGWndRuntimeClass g_CIFPopupListCtrlRuntimeClass;
