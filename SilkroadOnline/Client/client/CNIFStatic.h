#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

// CNIFStatic (RTTI .?AVCNIFStatic@@, sriflib): a static text label, the NIF twin of CIFStatic. A
// CNIFWnd that does not consume the mouse, draws its text itself (the text board's embedded
// CNGFontTexture) aligned inside its content rect by the text board's layout values, and can lay a
// flat colour over itself. With clip mode 1 a text wider than the label is cut with an ellipsis; while
// the mouse hovers such a label it shows the whole text on a black background, brought to the front.
// sizeof 0x368 (the factory CreateObject 0x481E90 allocates 872 bytes, and the registration at 0xD64A10
// records 0x368). Runtime-class record 0x115E090 (registered under CNIFWnd's 0x115DEA0). Base of
// CNIFButton, CNIFTabButton, CNIFEdit, CNIFComboBox, CNIFGauge (their ctors call 0x481F20).
//
// Primary vtable 0xE18574 (51 slots = CNIFWnd's 50 + the subtree's slot 50); overrides of CNIFWnd:
//   0 0x481E70 GetClassMetadataAddress   1 0x481E80 GetClassMetadataValue   2 0x481FC0 ~CNIFStatic
//  10 0x482010 OnCreate                 13 0x482020 DispatchEnabledPhases  19 0x4824D0 OnWndMessage
//  21 0x482490 SetExtentAlias           38 0x482460 MoveTo                 39 0x482440 MoveToAlias
//  42 0x4820B0 OnContentChanged         47 0x482280 SetText
//  new: 50 0x4822C0 SetTextFormatted
// Secondary (CNIFTextBoard, 0xE18644): 0 0x482630 dtor thunk, 4 0x482400 DrawText.
class CNIFStatic : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x481E70): the CNIFStatic runtime-class record (0x115E090).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x481E80): the record's +0x0C dword (0x115E09C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x481FF0 (scalar deleting 0x481FC0 frees through MemCacheFree).
    virtual ~CNIFStatic();
    // slot 10 (0x482010): creation hook, accept (AL=1).
    virtual char OnCreate(int nParam);
    // slot 13 (0x482020): CNIFWnd's draw, then the text at its aligned position (with the text-board
    // alpha), then the overlay colour quad.
    virtual int DispatchEnabledPhases();
    // slot 19 (0x4824D0): CNIFWnd's handling; then, for a clipping label, hover enter shows the whole
    // text of a clipped label (in front, black background) and hover leave clips it again.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 21 (0x482490): CNIFWnd's resize, then re-align the text (slot 42).
    virtual int SetExtentAlias(int cx, int cy);
    // slot 38 (0x482460): move (CGWndBase::SetPosition), RebuildGeometry, then re-align the text.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x482440): forward to slot 38.
    virtual void MoveToAlias(int x, int y);
    // slot 42 (0x4820B0): place the laid-out text in the content rect by the text board's layout
    // values (horizontal 0 left / 1 centre / 2 right, vertical 0 top / 1 centre / 2 bottom).
    virtual void OnContentChanged();
    // slot 47 (0x482280): set the text (NULL -> 0) with the label's clip mode, then re-align it; 1.
    virtual char SetText(const wchar_t* pszText);

    // --- new virtual slot 50 ---
    // 0x4822C0: set the text from a printf-style format (4096 wide characters at most), as SetText;
    // 0 for a NULL format. Variadic (__cdecl, this on the stack).
    virtual char SetTextFormatted(const wchar_t* pszFormat, ...);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 4 (0x482400): draw the laid-out text at the aligned position with GetAlpha().
    virtual void DrawText();

public:
    // 0x481F20
    CNIFStatic();

    // 0x481E90: factory create entry of the runtime-class record: MemCacheAlloc(0x368) + ctor; NULL
    // when the allocation fails.
    static CNIFStatic* CreateObject();
    // 0x481F00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFStatic* pObject);

    // 0x482360: set the window text; with nClipMode 1 (and the label not expanded by a hover) a text
    // wider than the label is re-laid out cut to the label width with an ellipsis and re-aligned.
    // Returns 0 when the text was cut, else 1. (Original register convention: this in ESI, the text
    // in EDI.)
    int SetTextAndClip(const wchar_t* pszText, int nClipMode);

    enum
    {
        CLIP_ELLIPSIS = 1,                       // m_nClipMode: cut a too-wide text with an ellipsis
        HOVER_BACKGROUND_COLOR = 0xFF000000,     // font background while a clipped text is expanded
    };

public:
    int   m_nClipMode;          // +0x348 1: SetText cuts a too-wide text (ctor 0)
    BOOL  m_bExpanded;          // +0x34C the hover shows the whole text (ctor 0)
    int   m_nSavedHAlign;       // +0x350 text-board layout value 1 to restore after the hover
    float m_fTextLeft;          // +0x354 aligned text rect (screen pixels; OnContentChanged): the text
    float m_fTextTop;           // +0x358 is drawn at (left, top)
    float m_fTextRight;         // +0x35C
    float m_fTextBottom;        // +0x360
    DWORD m_dwOverlayColor;     // +0x364 flat colour drawn over the label after the text (0 = none)

private:
    CNIFStatic(const CNIFStatic&);            // not defined
    CNIFStatic& operator=(const CNIFStatic&); // not defined
};

C_ASSERT(sizeof(CNIFStatic) == 0x368);

// 0x0115E090: the CNIFStatic runtime-class record (defined in CNIFStatic.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFStaticRuntimeClass;
C_ASSERT(offsetof(CNIFStatic, m_nClipMode)      == 0x348);
C_ASSERT(offsetof(CNIFStatic, m_bExpanded)      == 0x34C);
C_ASSERT(offsetof(CNIFStatic, m_nSavedHAlign)   == 0x350);
C_ASSERT(offsetof(CNIFStatic, m_fTextLeft)      == 0x354);
C_ASSERT(offsetof(CNIFStatic, m_fTextTop)       == 0x358);
C_ASSERT(offsetof(CNIFStatic, m_fTextRight)     == 0x35C);
C_ASSERT(offsetof(CNIFStatic, m_fTextBottom)    == 0x360);
C_ASSERT(offsetof(CNIFStatic, m_dwOverlayColor) == 0x364);
