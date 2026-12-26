#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "CNIFStatic.h"

class CNIFButton;
class CNIFStretchWnd;
struct SNIFComboItem;
struct SGWndRuntimeClass;

// CNIFComboBox (RTTI .?AVCNIFComboBox@@, sriflib): a drop-down list box. A CNIFStatic with three
// children made in OnCreate: the arrow button (control 1, 20 pixels wide at the right edge), a framed
// black background (control 2, a CNIFStretchWnd) and the label showing the selected entry (control 3,
// a CNIFStatic 5 pixels in). A click on the arrow opens a CNIFPopupListCtrl (control 4) below the box
// listing the entries; choosing one there selects it and reports the selection (message 0x28070) up
// the window chain. The entries are SNIFComboItem (a laid-out text each). sizeof 0x390 (the factory
// CreateObject 0x4869E0 allocates 912 bytes). Runtime-class record 0x115E130 (registered at 0xD64CA0).
//
// Primary vtable 0xE18CB4 (51 slots, CNIFStatic's); overrides:
//   0 0x4869C0 GetClassMetadataAddress   1 0x4869D0 GetClassMetadataValue   2 0x486B20 ~CNIFComboBox
//   3 0x486A70 GetSharedDispatchMetadata 10 0x486D30 OnCreate   13 0x486F40 DispatchEnabledPhases
//  21 0x487A70 SetExtentAlias
// Secondary (CNIFTextBoard, 0xE18D84): 0 0x4884C0 dtor thunk, 5 0x4878A0 SetLayoutValue1.
class CNIFComboBox : public CNIFStatic
{
public:
    // --- CNIFStatic slot overrides ---
    // slot 0 (0x4869C0): the CNIFComboBox runtime-class record (0x115E130).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4869D0): the record's +0x0C dword (0x115E13C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x486B80 (scalar deleting 0x486B20 frees through MemCacheFree): the
    // entries are deleted.
    virtual ~CNIFComboBox();
    // slot 3 (0x486A70): the CNIFComboBox message map (0xE15EF8).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x486D30): create the arrow button, the background frame and the label. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x486F40): CNIFStatic's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 21 (0x487A70): CNIFStatic's resize, then the arrow button to the right edge and the
    // background and the label to the new size.
    virtual int SetExtentAlias(int cx, int cy);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 5 (0x4878A0): the horizontal alignment, also for the label (re-aligned).
    virtual int SetLayoutValue1(int value);

public:
    // 0x486A80
    CNIFComboBox();

    // 0x4869E0: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CNIFComboBox* CreateObject();
    // 0x486A50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFComboBox* pObject);

    // --- message-map handlers (entries of the 0xE15EF8 map) ---
    // 0x486F50 (control 1, command 0): open the drop-down list under the box with every entry, as
    // tall as m_nVisibleRows rows.
    void  OpenDropDown();
    // 0x487260 (control 4, code 2 command 0x806E: a row of the drop-down list was chosen; pInfo[3] is
    // the row): select that entry (reported).
    void  OnDropDownSelect(const int* pInfo, const void* pArgument);

    // 0x487280: the rows of the drop-down list (at least 1).
    int   SetMaxVisibleItems(int nRows);
    // 0x4872B0: select entry nIndex (out of range: none, the label emptied) and report it (message
    // 0x28070, as a new message chain) up the window chain unless already reporting. Returns it.
    int   SetCurrentSelection(int nIndex);
    // 0x4878F0: as SetCurrentSelection without the report.
    int   SetSelection(int nIndex);
    int   GetSelection() const { return m_nSelection; }
    // 0x487480: insert an entry with the text pszText before entry nIndex (past the end: append).
    // Returns its index.
    int   InsertItem(int nIndex, const wchar_t* pszText);
    // 0x487680: append an entry. Returns its index.
    int   AppendItem(const wchar_t* pszText);
    // 0x4876A0: delete entry nIndex. Returns nIndex (the entry count when there is none).
    int   RemoveItem(int nIndex);
    // 0x4877B0: delete every entry.
    void  ClearItems();
    int   GetItemCount() const { return (int)m_listItems.size(); }
    // 0x4878E0 (inlined accessor): the colour of the drop-down list's background.
    void  SetDropDownColor(DWORD dwColor) { m_dwDropDownColor = dwColor; }

    enum
    {
        CONTROL_ARROW    = 1,
        CONTROL_BACK     = 2,
        CONTROL_LABEL    = 3,
        CONTROL_DROPDOWN = 4,
    };
    enum { MSG_SELECTION_CHANGED = 0x28070 };   // SetCurrentSelection: BubbleMessage code

public:
    int                         m_nVisibleRows;    // +0x368 rows of the drop-down list (5)
    int                         m_nSelection;      // +0x36C selected entry (-1: none)
    LList<SNIFComboItem*>::Type m_listItems;       // +0x370 the entries
    BYTE                        m_bReporting;      // +0x37C SetCurrentSelection is reporting
    BYTE                        m_ab37D[3];        // +0x37D
    DWORD                       m_dwDropDownColor; // +0x380 the drop-down list's background (0x80000000)
    CNIFButton*                 m_pArrowButton;    // +0x384 control 1
    CNIFStretchWnd*             m_pBackFrame;      // +0x388 control 2
    CNIFStatic*                 m_pLabel;          // +0x38C control 3, the selected entry's text
};
C_ASSERT(sizeof(CNIFComboBox) == 0x390);
C_ASSERT(offsetof(CNIFComboBox, m_nVisibleRows)    == 0x368);
C_ASSERT(offsetof(CNIFComboBox, m_listItems)       == 0x370);
C_ASSERT(offsetof(CNIFComboBox, m_bReporting)      == 0x37C);
C_ASSERT(offsetof(CNIFComboBox, m_dwDropDownColor) == 0x380);
C_ASSERT(offsetof(CNIFComboBox, m_pLabel)          == 0x38C);

extern SGWndRuntimeClass g_CNIFComboBoxRuntimeClass;   // 0x0115E130
