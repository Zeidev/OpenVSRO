#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

// CIFStatic (RTTI .?AVCIFStatic@@): a static text label. A CIFWnd that does not consume the mouse,
// draws its text itself (the embedded CGFontTexture of the text board) aligned inside its client
// area by the text board's layout values, and can lay a flat colour over itself. sizeof 0x380 (the
// factory CreateObject 0x64D8B0 allocates 896 bytes, and the registration at 0xD6AFC0 records 0x380).
// Runtime-class record 0xEE9720 (registered under CIFWnd's 0xEE9808).
//
// Primary vtable 0xD9E0FC (52 slots = CIFWnd's 49 + 3 new); overrides of CIFWnd:
//   0 0x64D680 GetClassMetadataAddress   1 0x64D8A0 GetClassMetadataValue   2 0x64D920 ~CIFStatic
//  10 0x64D6B0 OnCreate                 13 0x64D940 DispatchEnabledPhases  19 0x64D850 OnWndMessage
//  42 0x64D9B0 OnContentChanged         45 0x64D810 SetText
//  new: 49 0x64D780 SetTextFormatted  50 0x64D6C0 SetTextFormattedAlias  51 0x64D750 SetTextAlias
// Secondary (CTextBoard, 0xD9E0B4): only slot 0 0x64D890 (dtor thunk).
class CIFStatic : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x64D680): the CIFStatic runtime-class record (0xEE9720).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64D8A0): the record's +0x0C dword (0xEE972C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64D690 (scalar deleting 0x64D920 frees through MemCacheFree).
    virtual ~CIFStatic();
    // slot 10 (0x64D6B0): creation hook, accept (AL=1).
    virtual char OnCreate(int nParam);
    // slot 13 (0x64D940): CIFWnd's draw, then the text at its aligned position (with the text-board
    // alpha), then the overlay colour quad.
    virtual int DispatchEnabledPhases();
    // slot 19 (0x64D850): inside a list control (CIFListCtrl parent) the parent handles the message;
    // otherwise CIFWnd's handling.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 42 (0x64D9B0): place the laid-out text in the client area by the text board's layout
    // values (horizontal 0 left / 1 centre / 2 right, vertical 0 top / 1 centre / 2 bottom).
    virtual void OnContentChanged();
    // slot 45 (0x64D810): set the text (NULL -> 0), then re-align it (slot 42); 1 on success.
    virtual char SetText(const wchar_t* pszText);

    // --- new virtual slots 49-51 ---
    // slot 49 (0x64D780): set the text from a printf-style format (4096 wide characters at most),
    // then re-align it; 0 for a NULL format.
    virtual char SetTextFormatted(const wchar_t* pszFormat, ...);
    // slot 50 (0x64D6C0): same body as slot 49.
    virtual char SetTextFormattedAlias(const wchar_t* pszFormat, ...);
    // slot 51 (0x64D750): same body as slot 45.
    virtual char SetTextAlias(const wchar_t* pszText);

public:
    // 0x64D5F0
    CIFStatic();

    // 0x64D8B0: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFStatic* CreateObject();
    // 0x64D5D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStatic* pObject);

    // 0x64D840: the colour of the flat quad drawn over the label (0 = none).
    DWORD SetOverlayColor(DWORD dwColor) { m_dwOverlayColor = dwColor; return dwColor; }
    // 0x64DB50: the decimal text of nValue (with thousands separators every three digits when
    // bThousandsSeparators), set through virtual SetText.
    char  SetNumberText(__int64 nValue, bool bThousandsSeparators);

public:
    DWORD m_dwOverlayColor;   // +0x36C flat colour drawn over the label after the text (0 = none)
    float m_fTextLeft;        // +0x370 aligned text rect (screen pixels; OnContentChanged): the text
    float m_fTextTop;         // +0x374 is drawn at (left, top)
    float m_fTextRight;       // +0x378
    float m_fTextBottom;      // +0x37C

private:
    CIFStatic(const CIFStatic&);            // not defined
    CIFStatic& operator=(const CIFStatic&); // not defined
};

C_ASSERT(sizeof(CIFStatic) == 0x380);

// 0x00EE9720: the CIFStatic runtime-class record (defined in CIFStatic.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFStaticRuntimeClass;
C_ASSERT(offsetof(CIFStatic, m_dwOverlayColor) == 0x36C);
C_ASSERT(offsetof(CIFStatic, m_fTextLeft)      == 0x370);
C_ASSERT(offsetof(CIFStatic, m_fTextTop)       == 0x374);
C_ASSERT(offsetof(CIFStatic, m_fTextRight)     == 0x378);
C_ASSERT(offsetof(CIFStatic, m_fTextBottom)    == 0x37C);
