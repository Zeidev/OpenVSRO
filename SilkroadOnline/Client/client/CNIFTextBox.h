#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LWString
#include "CNIFListCtrl.h"
#include "SIFTextBoxLine.h"

// CNIFTextBox (RTTI .?AVCNIFTextBox@@): the sriflib twin of CIFTextBox: a CNIFListCtrl that keeps
// whole texts (SIFTextBoxLine records, the same 0x34-byte record as the IF box) and shows each as rows
// wrapped at the window width; a resize rebuilds the rows (message map). Bases as CNIFListCtrl (CNIFWnd
// at +0, CNIFTextBoard at +0x84, CNLinkedScroll at +0x348); own members +0x3A4..+0x3B7, sizeof 0x3B8
// (factory CreateObject 0x4802C0 allocates 952 bytes). Runtime-class record 0x115E070 (registered at
// 0xD649B0 under CNIFListCtrl's 0x115E0F0).
//
// Primary vtable 0xE18434 (53 slots: CNIFListCtrl's 51 + 2 new); overrides:
//   0 0x4802A0 GetClassMetadataAddress   1 0x4802B0 GetClassMetadataValue   2 0x480400 ~CNIFTextBox
//   3 0x480350 GetSharedDispatchMetadata 10 0x4804F0 OnCreate
//  13 0x480590 DispatchEnabledPhases (jump to CNIFListCtrl's)   17 0x4805B0 DispatchInputTree (jump)
//  21 0x480560 SetExtentAlias           22 0x480510 SetExtent              47 0x4806A0 SetText
//  new: 51 0x4805A0 VirtualHook51 (`ret 10h`)   52 0x480620 SetTextFormatted
// Secondary (CNIFTextBoard, 0xE1850C): only slot 0 0x481E30 (dtor thunk). CNLinkedScroll (0xE18554):
// CNIFListCtrl's.
// Message map 0xE15F08 {entries filled by the dynamic initializer 0xD649C0}: message 5 (WM_SIZE) ->
// RebuildLines.
class CNIFTextBox : public CNIFListCtrl
{
public:
    // --- CNIFListCtrl slot overrides ---
    // slot 0 (0x4802A0): the CNIFTextBox runtime-class record (0x115E070).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4802B0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x480460 (scalar deleting 0x480400 frees through MemCacheFree).
    virtual ~CNIFTextBox();
    // slot 3 (0x480350): the message map 0xE15F08.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x4804F0): Clear. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x480590): CNIFListCtrl's (a jump thunk of the original).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x4805B0): CNIFListCtrl's (a jump thunk of the original).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 21 (0x480560): CGWndBase resize, RebuildGeometry, re-place the border windows.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0x480510): the virtual SetExtentAlias, then sync the scroll bar (or trim).
    virtual int SetExtent(int cx, int cy);
    // slot 47 (0x4806A0): replace the texts by pszText in the window's text colour. NULL: 0; an empty
    // text leaves the box as it is. 1.
    virtual char SetText(const wchar_t* pszText);

    // --- new virtual slots ---
    // slot 51 (0x4805A0, `ret 10h`): empty hook, four arguments.
    virtual void VirtualHook51(int nParam1, int nParam2, int nParam3, int nParam4);
    // slot 52 (0x480620): SetText of the formatted text (a 1024-character buffer). NULL format: 0.
    virtual char SetTextFormatted(const wchar_t* pszFormat, ...);

public:
    // 0x480360
    CNIFTextBox();

    // 0x4802C0: factory create entry of the runtime-class record: MemCacheAlloc(0x3B8) + ctor; NULL
    // when the allocation fails.
    static CNIFTextBox* CreateObject();
    // 0x480330: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFTextBox* pObject);

    // --- texts ---
    // 0x4810C0: keep strText (with its row values and colours) and add its wrapped rows. Over the item
    // limit the oldest text goes (its rows stay until the next rebuild). The result of AppendWrappedLine.
    char AddTextW(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwHoverColor,
                  DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue);
    // 0x480F80: AddTextW of source's text, value, colour (in the three colour slots) and state value.
    char AddLine(const SIFTextBoxLine& source);
    // 0x4807A0 (this in EDI, dwColor in ESI): Clear, then AddTextW with dwColor in the colour slots 0..2.
    // 1.
    char SetTextColored(const LWString& strText, DWORD dwColor, DWORD dwMaskValue);
    // 0x481210: delete every row and every kept text. 1.
    char Clear();
    // 0x4805C0 (message 5): rebuild the rows from the kept texts.
    void RebuildLines(int nParam1, int nParam2, int nParam3);

private:
    // 0x480820 (fastcall: this in ECX, pLine in EDX): lay out the text of *pLine in rows of the window
    // width (or unbounded when m_bWrapToWidth is 0) and insert them at the end of the list. Line
    // breaks: '\n', the two characters "\\n"; '\r' is dropped, and so is a '\\' followed by anything
    // else (a "\\\n" pair as a whole). The first row of the text starts a row group (byId 0xFF). 1.
    char AppendWrappedLine(const SIFTextBoxLine* pLine);
    // AddTextW / AddLine tail: keep the line, drop the oldest over the item limit, add its rows.
    char StoreAndAppendLine(const SIFTextBoxLine& line);

public:
    unsigned char m_bIndentWrappedLines;   // +0x3A4 (0) indent the wrapped continuation lines (20 px)
    unsigned char m_bySelectionOption;     // +0x3A5 (0; not read by the box)
    unsigned char m_byInputOption;         // +0x3A6 (1; not read by the box)
    unsigned char m_byTextFlag;            // +0x3A7 (0; not read by the box)
    unsigned char m_bTrimWrappedLines;     // +0x3A8 (0) drop the leading spaces of continuation lines
    unsigned char m_bWrapToWidth;          // +0x3A9 (1) wrap at the window width
    unsigned char m_pad3AA[2];             // +0x3AA
    LList<SIFTextBoxLine>::Type m_lines;   // +0x3AC the kept texts (60-byte nodes)

private:
    CNIFTextBox(const CNIFTextBox&);            // not defined
    CNIFTextBox& operator=(const CNIFTextBox&); // not defined
};

C_ASSERT(sizeof(CNIFTextBox) == 0x3B8);
C_ASSERT(offsetof(CNIFTextBox, m_bIndentWrappedLines) == 0x3A4);
C_ASSERT(offsetof(CNIFTextBox, m_byInputOption)       == 0x3A6);
C_ASSERT(offsetof(CNIFTextBox, m_bTrimWrappedLines)   == 0x3A8);
C_ASSERT(offsetof(CNIFTextBox, m_bWrapToWidth)        == 0x3A9);
C_ASSERT(offsetof(CNIFTextBox, m_lines)               == 0x3AC);

// 0x0115E070: the CNIFTextBox runtime-class record (defined in CNIFTextBox.cpp).
extern SGWndRuntimeClass g_CNIFTextBoxRuntimeClass;
