#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFPopup.h"
#include "BSLib/PoolStl.h"    // LString

class CNIFListCtrl;
class CNIFVerticalScroll;
struct SGWndRuntimeClass;

// CNIFPopupListCtrl (RTTI .?AVCNIFPopupListCtrl@@, sriflib): the drop-down list of CNIFComboBox. A
// CNIFPopup holding a CNIFListCtrl (control 4) and a CNIFVerticalScroll (control 5, shown only when the
// rows do not fit). A release on a row (or a double click, or Enter) sends the selected row to the
// opener (0x2806E, the combo box's OnDropDownSelect) and closes the popup; Escape or a release outside
// closes it. sizeof 0x7E0 (the factory CreateObject 0x49B5D0 allocates 2016 bytes). Runtime-class
// record 0x115E2C0 (registered at 0xD64EA0), base CNIFPopup.
//
// Primary vtable 0xE196C4 (CNIFPopup's layout); overrides:
//   0 0x49B5B0 GetClassMetadataAddress   1 0x49B5C0 GetClassMetadataValue   2 0x49B720 ~CNIFPopupListCtrl
//   3 0x49B660 GetSharedDispatchMetadata 10 0x49B820 OnCreate               11 0x49B910 OnDestroy
//  17 0x49BAF0 DispatchInputTree        22 0x49B920 SetExtent              36 0x49BA90 OnMouseWheel
// Secondary (CNIFTextBoard): only slot 0 0x49BC90 (dtor thunk).
//
// Message map 0xE15EC8 {base 0xE15EC0 (CNIFPopup's), entries 0xEE6318, handlers stored by the dynamic
// initializer 0xD64EB0}: control 4 code 2 command 0x806F (row double click) OnListActivated; control 4
// code 2 command 0x806E (row release) OnListSelected; control 5 code 2 command 1 (bar position)
// OnScrollPosChanged; then the end entry.
class CNIFPopupListCtrl : public CNIFPopup
{
public:
    // --- CNIFPopup slot overrides ---
    // slot 0 (0x49B5B0): the CNIFPopupListCtrl runtime-class record (0x115E2C0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x49B5C0): the record's +0x0C dword (0x115E2CC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x49B750 (scalar deleting 0x49B720 frees through MemCacheFree).
    virtual ~CNIFPopupListCtrl();
    // slot 3 (0x49B660): the message map 0xE15EC8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x49B820): take the capture, create the list (control 4: 20 visible rows of the default
    // font's height + 4, hover tracking, coloured selection and hover) and the hidden vertical bar
    // (control 5). AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x49B910): AL=1.
    virtual char OnDestroy();
    // slot 17 (0x49BAF0): Enter commits the selection, Escape closes; a left release outside the popup
    // closes it; a message over the popup goes through the whole window tree (not re-entrantly). Always
    // handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 22 (0x49B920): resize; without the bar the popup is 20 pixels narrower. The list gets the
    // inner size (less the bar), then the bar is laid out.
    virtual int SetExtent(int cx, int cy);
    // slot 36 (0x49BA90): the wheel scrolls the bar by its line step. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // (inlined into 0x49B5D0, the 0x49B670 body): CNIFPopup(), the two empty strings.
    CNIFPopupListCtrl();

    // 0x49B5D0: factory create entry of the runtime-class record: MemCacheAlloc(0x7E0) + ctor; NULL
    // when the allocation fails.
    static CNIFPopupListCtrl* CreateObject();
    // 0x49B640: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFPopupListCtrl* pObject);

    // --- message-map handlers (pInfo / pArgument: the two pointers of the row / bar message) ---
    // 0x49B9D0: a double click on a row: CommitSelection.
    void OnListActivated(const int* pInfo, const void* pArgument);
    // 0x49B9E0: a release on a row: CommitSelection.
    void OnListSelected(const int* pInfo, const void* pArgument);
    // 0x49BA70: the bar moved to pInfo[3]: the list's first visible row follows.
    void OnScrollPosChanged(const int* pInfo, const void* pArgument);

protected:
    // 0x49B9F0 (this in ESI): send the list's selected row to the opener (0x2806E, when it still
    // exists), then close the popup.
    void CommitSelection();
    // 0x49BBA0 (this in EAX): hide the bar when every row fits, else show it at the right edge (16
    // pixels wide, 16 below the top, 48 shorter than the popup) with the range of the hidden rows.
    void LayoutScrollBar();

    CNIFListCtrl*       GetList();
    CNIFVerticalScroll* GetScrollBar();

public:
    LString m_str7A8;   // +0x7A8 (empty; not read by the class's code)
    LString m_str7C4;   // +0x7C4 (empty; not read by the class's code)

private:
    CNIFPopupListCtrl(const CNIFPopupListCtrl&);            // not defined
    CNIFPopupListCtrl& operator=(const CNIFPopupListCtrl&); // not defined
};

C_ASSERT(sizeof(CNIFPopupListCtrl) == 0x7E0);
C_ASSERT(offsetof(CNIFPopupListCtrl, m_str7A8) == 0x7A8);
C_ASSERT(offsetof(CNIFPopupListCtrl, m_str7C4) == 0x7C4);

// 0x0115E2C0: the CNIFPopupListCtrl runtime-class record (defined in CNIFPopupListCtrl.cpp).
extern SGWndRuntimeClass g_CNIFPopupListCtrlRuntimeClass;
