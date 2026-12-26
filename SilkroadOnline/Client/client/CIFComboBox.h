#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "CIFStatic.h"

struct SIFComboItem;
struct SGWndRuntimeClass;

// CIFComboBox (RTTI .?AVCIFComboBox@@): a drop-down list box, the CIF twin of CNIFComboBox. A CIFStatic
// with three children made in OnCreate: the arrow button (control 1, a CIFButton 20 pixels wide at the
// right edge), a framed black background (control 2, a CIFStretchWnd) and the label showing the selected
// entry (control 3, a CIFStatic 5 pixels in). Unlike the NIF twin it keeps no pointers to them; every
// method looks them up by control id. A click on the arrow opens a CIFPopupListCtrl under the box (a
// top-level child of the current process) listing the entries; choosing one there selects it and reports
// the selection (message 0x2806F) up the window chain. The entries are SIFComboItem (a laid-out text
// each). sizeof 0x39C (the factory CreateObject 0x632780 allocates 924 bytes). Runtime-class record
// 0xEE94D8 (registered at 0xD6A640, deleter 0x632140).
//
// Primary vtable 0xD9AA9C (52 slots, CIFStatic's layout); overrides:
//   0 0x632750 GetClassMetadataAddress   1 0x632770 GetClassMetadataValue   2 0x633570 ~CIFComboBox
//   3 0x632160 GetSharedDispatchMetadata 10 0x6327F0 OnCreate               13 0x632180 DispatchEnabledPhases
//  15 0x632190 OnPhaseLast
// Secondary (CTextBoard, 0xD9AA54): 0 0x632760 dtor thunk, 5 0x6321E0 SetLayoutValue1.
//
// Message map 0xD9AA44 {base 0xD9E6CC (CIFWnd's), entries 0xEB5BD8, handlers stored by the dynamic
// initializer 0xD6A650}: control 1 (the arrow) MSGSIG 0xC: OpenDropDown; control 4 (the drop-down list)
// code 2 command 0x806D MSGSIG 0x26: OnDropDownSelect; then the end entry.
class CIFComboBox : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x632750): the CIFComboBox runtime-class record (0xEE94D8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x632770): the record's +0x0C dword (0xEE94E4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x632EF0 (scalar deleting 0x633570 frees through MemCacheFree): the
    // entries are deleted.
    virtual ~CIFComboBox();
    // slot 3 (0x632160): the CIFComboBox message map (0xD9AA44).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6327F0): create the arrow button, the background frame and the label. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x632180): CIFStatic's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 15 (0x632190): nothing (a bare `retn`).
    virtual int OnPhaseLast();

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 5 (0x6321E0): the horizontal alignment, also for the label (re-aligned).
    virtual int SetLayoutValue1(int value);

public:
    // 0x6326B0
    CIFComboBox();

    // 0x632780: factory create entry of the runtime-class record: MemCacheAlloc(0x39C) + ctor; NULL
    // when the allocation fails.
    static CIFComboBox* CreateObject();
    // 0x632140: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFComboBox* pObject);

    // --- message-map handlers (entries of the 0xD9AA44 map) ---
    // 0x633590 (control 1): open the drop-down list under the box with every entry, as tall as
    // m_nVisibleRows rows.
    void  OpenDropDown();
    // 0x633840 (control 4, code 2 command 0x806D: a row of the drop-down list was chosen; pInfo[3] is
    // the row): select that entry (reported).
    void  OnDropDownSelect(const int* pInfo, const void* pArgument);

    // 0x6321A0: the rows of the drop-down list (at least 1).
    int   SetMaxVisibleItems(int nRows);
    // 0x633020: select entry nIndex (out of range: none, the label emptied) and report it (message
    // 0x2806F, as a new message chain) up the window chain unless already reporting. Returns it.
    int   SetCurrentSelection(int nIndex);
    // 0x6333A0: as SetCurrentSelection without the report.
    int   SetSelection(int nIndex);
    int   GetSelection() const { return m_nSelection; }
    // 0x6331D0: insert an entry with the text pszText before entry nIndex (past the end: append).
    // Returns its index.
    int   InsertItem(int nIndex, const wchar_t* pszText);
    // 0x633380: append an entry. Returns its index.
    int   AppendItem(const wchar_t* pszText);
    // 0x633860: delete entry nIndex. Returns nIndex (the entry count when there is none).
    int   RemoveItem(int nIndex);
    int   GetItemCount() const { return (int)m_listItems.size(); }
    // 0x632230: the colour of the drop-down list's background. Returns it.
    DWORD SetDropDownColor(DWORD dwColor) { m_dwDropDownColor = dwColor; return dwColor; }

    enum
    {
        CONTROL_ARROW    = 1,
        CONTROL_BACK     = 2,
        CONTROL_LABEL    = 3,
        CONTROL_DROPDOWN = 4,
    };
    enum { MSG_SELECTION_CHANGED = 0x2806F };   // SetCurrentSelection: BubbleMessage code

public:
    int                        m_nVisibleRows;    // +0x380 rows of the drop-down list (5)
    int                        m_nSelection;      // +0x384 selected entry (-1: none)
    LList<SIFComboItem*>::Type m_listItems;       // +0x388 the entries
    BYTE                       m_bReporting;      // +0x394 SetCurrentSelection is reporting
    BYTE                       m_ab395[3];        // +0x395
    DWORD                      m_dwDropDownColor; // +0x398 the drop-down list's background (0x80000000)

private:
    CIFComboBox(const CIFComboBox&);            // not defined
    CIFComboBox& operator=(const CIFComboBox&); // not defined
};
C_ASSERT(sizeof(CIFComboBox) == 0x39C);
C_ASSERT(offsetof(CIFComboBox, m_nVisibleRows)    == 0x380);
C_ASSERT(offsetof(CIFComboBox, m_nSelection)      == 0x384);
C_ASSERT(offsetof(CIFComboBox, m_listItems)       == 0x388);
C_ASSERT(offsetof(CIFComboBox, m_bReporting)      == 0x394);
C_ASSERT(offsetof(CIFComboBox, m_dwDropDownColor) == 0x398);

// 0x00EE94D8: the CIFComboBox runtime-class record (defined in CIFComboBox.cpp).
extern SGWndRuntimeClass g_CIFComboBoxRuntimeClass;
