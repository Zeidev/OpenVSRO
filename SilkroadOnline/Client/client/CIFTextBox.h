#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LString / LWString
#include "CIFListCtrl.h"
#include "SIFTextBoxLine.h"

// CIFTextBox (RTTI .?AVCIFTextBox@@): a CIFListCtrl that shows texts word-wrapped to its width, one
// list row per wrapped line. It keeps every text it was given (m_lines, at most CIFListCtrl's item
// limit) so that the rows can be rebuilt when the box changes. sizeof 0x3E0 (the factory CreateObject
// 0x64F500 allocates 992 bytes; registration at 0xD6B020 records 0x3E0). Runtime-class record
// 0xEE9760 (registered under CIFListCtrl's 0xEE9580). The log box of the outer screens
// (CPSOuterInterface control 500) and the unity-server text of the title screen (CPSTitle control 72).
//
// Primary vtable 0xD9E37C (52 slots: CIFListCtrl's 50 + 2 new); overrides:
//   0 0x64F160 GetClassMetadataAddress   1 0x64F180 GetClassMetadataValue   2 0x64F300 ~CIFTextBox
//   3 0x64E2E0 GetSharedDispatchMetadata 10 0x64F190 OnCreate               21 0x64E320 SetExtentAlias
//  22 0x64E2F0 SetExtent                45 0x64FA30 SetText
//  13 0x64E350 / 17 0x64E370: jump thunks to CIFListCtrl's 0x639AB0 / 0x63AD10 (not overridden here)
//  new: 50 0x64E360 VirtualHook50 (empty)   51 0x64FB10 SetTextFormatted
// Secondary (CTextBoard, 0xD9E334): only slot 0 0x64F170 (dtor thunk). CLinkedScroll (0xD9E31C):
// CIFListCtrl's.
//
// Message map 0xD9E310 {base CIFWnd's 0xD9E6CC, entries 0xEB68D8; handler filled by the dynamic
// initializer 0xD6B050}: message 5 (WM_SIZE) -> RefreshStoredText.
class CIFTextBox : public CIFListCtrl
{
public:
    // --- CIFWnd / CIFListCtrl slot overrides ---
    // slot 0 (0x64F160): the CIFTextBox runtime-class record (0xEE9760).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64F180): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64F110 (scalar deleting 0x64F300 frees through MemCacheFree).
    virtual ~CIFTextBox();
    // slot 3 (0x64E2E0): the message map 0xD9E310.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x64F190): Clear. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x64E320): CIFWnd's, then UpdateScrollBar.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0x64E2F0): the virtual SetExtentAlias, then UpdateScrollBar.
    virtual int SetExtent(int cx, int cy);
    // slot 45 (0x64FA30): replace the texts by pszText in the window's default text colour. NULL: 0;
    // an empty text leaves the box as it is. 1.
    virtual char SetText(const wchar_t* pszText);

    // --- new virtual slots ---
    // slot 50 (0x64E360, `ret 10h`): empty hook, four arguments.
    virtual void VirtualHook50(int nParam1, int nParam2, int nParam3, int nParam4);
    // slot 51 (0x64FB10): SetText of the formatted text (a 1024-character buffer). NULL format: 0.
    virtual char SetTextFormatted(const wchar_t* pszFormat, ...);

public:
    // 0x64F260
    CIFTextBox();

    // 0x64F500: factory create entry of the runtime-class record: MemCacheAlloc(0x3E0) + ctor; NULL
    // when the allocation fails.
    static CIFTextBox* CreateObject();
    // 0x64E2C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTextBox* pObject);

    // --- texts ---
    // 0x64F8A0: keep strText (with its row values and colours) and add its wrapped rows. Over the item
    // limit the oldest text goes (its rows stay until the next rebuild). The result of AppendWrappedLine.
    char AddTextW(const LWString& strText, DWORD_PTR dwData, DWORD dwColor, DWORD dwHoverColor,
                  DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue);
    // 0x64F660: AddTextW of the narrow text strText (converted with MultiToWide).
    char AddTextA(const LString& strText, DWORD dwData, DWORD dwColor, DWORD dwHoverColor,
                  DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue);
    // 0x64F9D0 (index name SetStyledText): Clear, then AddTextW. 1.
    char SetTextStyled(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwHoverColor,
                       DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue);
    // 0x64FA10 (index name AddTextDefaultColors): SetTextStyled with dwColor in the colour slots 0..2.
    char SetTextColored(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwMaskValue);
    // 0x64EE40: delete every row and every kept text. 1.
    char Clear();
    // 0x64F570 (message 5): rebuild the rows from the kept texts.
    int  RefreshStoredText(int nParam1, int nParam2, int nParam3);

    // --- options (inlined setters of the original) ---
    // 0x64E380: indent the wrapped continuation lines (a 20-pixel run of spaces).
    void SetIndentWrappedLines(unsigned char b) { m_bIndentWrappedLines = b; }
    // 0x64E390
    unsigned char SetTextBoxSelectionOption(unsigned char b) { m_bySelectionOption = b; return b; }
    // 0x64E3A0
    unsigned char SetTextBoxInputOption(unsigned char b) { m_byInputOption = b; return b; }
    // 0x64E3B0
    unsigned char SetTextFlag(unsigned char b) { m_byTextFlag = b; return b; }
    // 0x64E3C0: drop the leading spaces of the wrapped continuation lines.
    void SetTrimWrappedLines(unsigned char b) { m_bTrimWrappedLines = b; }

private:
    // 0x64E930: lay out the text of *pLine in rows of the window width (or unbounded when
    // m_bWrapToWidth is 0) and insert them at the end of the list. Line breaks: '\n', the two
    // characters "\\n"; '\r' is dropped, and so is a '\\' followed by anything else (a "\\\n" pair as a
    // whole). The first row of the text starts a row group (byId 0xFF). 1.
    char AppendWrappedLine(const SIFTextBoxLine* pLine);
    // AddTextW / AddTextA tail: keep the line, drop the oldest over the item limit, add its rows.
    char StoreAndAppendLine(const SIFTextBoxLine& line);

public:
    // +0x36C .. +0x3CB CIFListCtrl
    unsigned char m_bIndentWrappedLines;   // +0x3CC (0)
    unsigned char m_bySelectionOption;     // +0x3CD (0; not read by the box)
    unsigned char m_byInputOption;         // +0x3CE (1; not read by the box)
    unsigned char m_byTextFlag;            // +0x3CF (0; not read by the box)
    unsigned char m_bTrimWrappedLines;     // +0x3D0 (0)
    unsigned char m_bWrapToWidth;          // +0x3D1 (1) wrap at the window width
    unsigned char m_pad3D2[2];             // +0x3D2
    LList<SIFTextBoxLine>::Type m_lines;   // +0x3D4 the kept texts

private:
    CIFTextBox(const CIFTextBox&);            // not defined
    CIFTextBox& operator=(const CIFTextBox&); // not defined
};

C_ASSERT(sizeof(CIFTextBox) == 0x3E0);
C_ASSERT(offsetof(CIFTextBox, m_bIndentWrappedLines) == 0x3CC);
C_ASSERT(offsetof(CIFTextBox, m_bySelectionOption)   == 0x3CD);
C_ASSERT(offsetof(CIFTextBox, m_byInputOption)       == 0x3CE);
C_ASSERT(offsetof(CIFTextBox, m_byTextFlag)          == 0x3CF);
C_ASSERT(offsetof(CIFTextBox, m_bTrimWrappedLines)   == 0x3D0);
C_ASSERT(offsetof(CIFTextBox, m_bWrapToWidth)        == 0x3D1);
C_ASSERT(offsetof(CIFTextBox, m_lines)               == 0x3D4);

// 0x00EE9760: the CIFTextBox runtime-class record (defined in CIFTextBox.cpp).
extern SGWndRuntimeClass g_CIFTextBoxRuntimeClass;
