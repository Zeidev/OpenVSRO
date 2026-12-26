#pragma once

#include <windows.h>          // HWND, HIMC, WNDPROC, MSG, POINT, RECT
#include <imm.h>              // HIMC
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "gfx/gfxmainframe/ETime.h"   // CETime (the caret blink clock)
#include "CNIFStatic.h"

class CNIFVerticalScroll;

// CNIFEdit (RTTI .?AVCNIFEdit@@, sriflib): a text input box, the NIF twin of CIFEdit (CIFEdit.h). The
// keyboard and IME input go to a hidden Win32 EDIT window (m_hEdit, created at -100,-100 under the game
// window and subclassed by EditWndProc); the box keeps its own text buffer (m_szText, the caret at
// m_nCursor), mirrors it into the window text (SyncTextFromBuffer: length / byte limits, password mask,
// numeric range) and draws it with a blinking caret and the IME composition underlines. A multi-line box
// (EDIT_STYLE_MULTILINE) owns a CNIFVerticalScroll, which the mouse wheel also scrolls. sizeof 0xB468
// (the factory CreateObject 0x47AA60 allocates 46184 bytes; registration at 0xD648A0 records 0xB468):
// CIFEdit's own members, 0x18 bytes lower (CNIFStatic is 0x368, CIFStatic 0x380). Runtime-class record
// 0x115E010 (registered under CNIFStatic's 0x115E090).
//
// Differences from the CIF twin: the game language comes from the sriflib settings (CNInterfaceResource::m_byLanguage)
// and the composition branches test the sriflib IME language (CNInterfaceResource::m_byImeLanguage); no input-language
// tracking of its own (WM_INPUTLANGCHANGE goes to the EDIT window; the code page and the IME properties
// are CIFEdit's g_nImeCodePage / g_dwImeProperty); the number bounds are not clamped; a read-only box
// takes no focus by a click; the clamp to the largest number has no 18-digit test; the mouse wheel
// scrolls a multi-line box; Cut / Copy reach the EDIT window only for a box without the password style.
//
// Primary vtable 0xE18064 (52 slots: CNIFStatic's 51 + 1 new); overrides:
//   0 0x47AA40 GetClassMetadataAddress   1 0x47AA50 GetClassMetadataValue   2 0x47AC70 ~CNIFEdit
//   3 0x47AB10 GetSharedDispatchMetadata 10 0x47AE00 OnCreate              11 0x47AF00 OnDestroy
//  12 0x47AF40 UpdateChildrenAndOrder   13 0x47B5B0 DispatchEnabledPhases  17 0x47BE10 DispatchInputTree
//  19 0x47AFB0 OnWndMessage             36 0x47C6E0 OnMouseWheel           47 0x47C7C0 SetText
//  48 0x47CCC0 GetText                  50 0x47C750 SetTextFormatted
//  new: 51 0x47CC20 SetNumberTextGrouped
// Secondary (CNIFTextBoard, 0xE1813C): 0 0x47EF40 (dtor thunk), 4 0x47BDD0 DrawText.
//
// Message map 0xE15F10 {entries 0xEE5F18; handlers filled by the dynamic initializer 0xD648B0}:
// OnMove (0x47C640), OnFocusChanged (0x47C670), OnScrollBarCommand (0x47C6D0, empty) - the three
// entries of CIFEdit's map (0x4006 moved, 0x4008 focus, command 2 from control 1).
class CNIFEdit : public CNIFStatic
{
public:
    // --- CNIFWnd / CNIFStatic slot overrides ---
    // slot 0 (0x47AA40): the CNIFEdit runtime-class record (0x115E010).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x47AA50): the record's +0x0C dword (0x115E01C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x47AD10 (scalar deleting 0x47AC70 frees through MemCacheFree).
    virtual ~CNIFEdit();
    // slot 3 (0x47AB10): the message map 0xE15F10.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x47AE00): create and subclass the hidden EDIT window, read its IME conversion state
    // (sriflib language 4: IME off), the caret blinks at 5 Hz. 1 (CNIFStatic's hook is not called).
    virtual char OnCreate(int nParam);
    // slot 11 (0x47AF00): give the EDIT window its IME context back and destroy it. 1.
    virtual char OnDestroy();
    // slot 12 (0x47AF40): keep the caret line in view, blink the caret, then CNIFWnd's.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x47B5B0): the text (scrolled to keep the caret in view), the caret and the IME
    // composition underlines, clipped to the window.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x47BE10): focus on clicks, the editing keys and characters.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x47AFB0): a style change (0x400B) to a password window makes the EDIT window
    // ES_PASSWORD; then CNIFStatic's.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 36 (0x47C6E0): a multi-line box scrolls one line step per notch (nDelta > 0: up). 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 47 (0x47C7C0): the text into the buffer and the window (numeric boxes: grouped number and its
    // colour), caret at the end; a change notifies the parent (2). NULL: 0. 1.
    virtual char SetText(const wchar_t* pszText);
    // slot 48 (0x47CCC0): the edit buffer.
    virtual const wchar_t* GetText();
    // slot 50 (0x47C750): SetText of the formatted text (a 4096-character buffer). 1.
    virtual char SetTextFormatted(const wchar_t* pszFormat, ...);

    // --- new virtual slot 51 ---
    // slot 51 (0x47CC20): SetText of nValue with thousands separators. 1.
    virtual char SetNumberTextGrouped(__int64 nValue, int nUnused);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 4 (0x47BDD0): the laid-out text at (m_fTextLeft, m_fTextTop).
    virtual void DrawText();

public:
    // 0x47AB20
    CNIFEdit();

    // 0x47AA60: factory create entry of the runtime-class record: MemCacheAlloc(0xB468) + ctor; NULL
    // when the allocation fails.
    static CNIFEdit* CreateObject();
    // 0x47AAD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFEdit* pObject);

    // --- message-map handlers ---
    // 0x47C640 (moved): RebuildGeometry. 1.
    int  OnMove(int wParam, int lParam);
    // 0x47C670 (focus): wParam nonzero: focus the EDIT window (not for a STYLE 0x10 window). 1.
    int  OnFocusChanged(int wParam, int lParam);
    // 0x47C6D0 (command 2 from control 1): empty.
    void OnScrollBarCommand(int wParam, int lParam);

    // --- edit styles (m_dwEditStyle) ---
    // 0x47D860: set the style: a multi-line box gets its scroll bar, a numeric box has no IME (its
    // context is taken off the EDIT window, and given back otherwise unless the language is 4).
    HIMC SetEditStyle(DWORD_PTR dwStyle);
    // 0x47D930
    HIMC AddEditStyle(DWORD dwStyle) { return SetEditStyle(dwStyle | m_dwEditStyle); }
    bool HasEditStyle(DWORD dwStyle) const { return (dwStyle & m_dwEditStyle) != 0; }
    // 0x47D970: clear the style bits dwStyle.
    DWORD RemoveEditStyle(DWORD dwStyle);
    DWORD GetEditStyle() const { return m_dwEditStyle; }

    // --- limits ---
    // 0x47D760: the character limit (0: 1, over 4096: 4096).
    UINT SetMaxLength(UINT nLength);
    // 0x47D430 / 0x47D450 (inlined setters; unlike CIFEdit's, not clamped to 18 digits)
    void SetMinNumber(__int64 nMin) { m_nMinNumber = nMin; }
    void SetMaxNumber(__int64 nMax) { m_nMaxNumber = nMax; }
    __int64 GetMinNumber() const { return m_nMinNumber; }
    __int64 GetMaxNumber() const { return m_nMaxNumber; }
    // 0x47D7D0 / 0x47D7E0 (inlined setters): clamp to the bounds when the text leaves them.
    void SetClampToMin(unsigned char b) { m_bClampMin = b; }
    void SetClampToMax(unsigned char b) { m_bClampMax = b; }

    // --- state ---
    // 0x47D3F0: the EDIT window has the Win32 focus and this box the game focus.
    bool IsFocused();
    // The caret's character index (one more while an IME composition is open, with bWithComposition;
    // inlined in the original).
    int  GetCaretIndex(int bWithComposition) const;
    // 0x47D810: show the box as a placeholder (its text on the placeholder background, cleared on the
    // first edit) or not.
    void SetHighlighted(unsigned char bHighlighted);
    // 0x47D990: the wrap width of the text (16 pixels less with the scroll bar).
    void SetWidth(int nWidth);

    // --- the scroll bar of a multi-line box ---
    // 0x47E740: show / hide it (slot 23).
    void ShowScrollBar(unsigned char bVisible);
    // 0x47E760: its range end; 0 without a bar.
    int  GetScrollMaximum() const;
    // 0x47E7A0: the caret index as the line to keep in view, then the bar to nPos.
    void SetScrollPositionAndCaret(int nPos);

    // 0x47D9D0: the window procedure of the EDIT windows (the box is their GWL_USERDATA).
    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam);

    enum
    {
        EDIT_STYLE_NUMERIC       = 0x0001,   // digits only, no IME
        EDIT_STYLE_NOTIFY_KEYS   = 0x0002,   // Tab / Esc / Enter go to the parent
        EDIT_STYLE_NO_ARROWS     = 0x0010,   // the arrow keys are ignored
        EDIT_STYLE_NO_INPUT      = 0x0020,   // no keys, no caret
        EDIT_STYLE_MULTILINE     = 0x0040,   // Enter breaks the line; a vertical scroll bar
        EDIT_STYLE_READ_ONLY     = 0x0080,
        EDIT_STYLE_NOTIFY_ALL    = 0x0100,   // every key message goes to the parent
        EDIT_STYLE_PASTE         = 0x0200,   // Ctrl+V pastes
        EDIT_STYLE_GROUPED       = 0x0400,   // a numeric box shows thousands separators
        EDIT_STYLE_SYSKEYS       = 0x1000,   // Alt+key works as the key
    };

    enum { TEXT_BUFFER_CHARS = 0x1001 };

    // 0x47CE50: the buffer into the window text (password mask, length / byte limit, numeric range and
    // grouping, the scroll range); then the caret into view and the parent notified (2).
    void SyncTextFromBuffer();

private:
    // 0x47E150: the EDIT window's messages (keys, IME, clipboard paste).
    LRESULT EditWndProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam);
    // The scroll range of a multi-line box from the laid-out lines (part of SetText and
    // SyncTextFromBuffer).
    void UpdateScrollRange();
    // 0x47CD10: scroll a multi-line box to the caret's line.
    void EnsureCaretVisible();
    // 0x47B040 (index name GetCaretScreenPosition): the screen position of character nIndex: the
    // aligned content rect plus the extent of the first nIndex glyphs (multi-line: minus the scrolled
    // lines).
    POINT* GetCharacterPosition(POINT* pOut, int nIndex);
    // 0x47DEB0 (index name GetCodePointLength): the length (1 or 2) of the character at nIndex, counted
    // from the start of the buffer (surrogate pairs).
    int  GetCharacterWidth(int nIndex) const;
    // 0x47DFD0
    void ClearTextBuffer();
    // 0x47CDB0 (index name ClearDefaultText): drop the placeholder text on the first edit.
    void ClearPlaceholder();
    // 0x47DDC0: the composition string into the buffer at the cursor; *pnInserted its characters. 1.
    int  InsertCompositionText(int* pnInserted);
    // 0x47DA00: hide / show the caret around a copy of the text up to the caret.
    void RefreshImeText();
    // 0x47DAC0 (WM_IME_STARTCOMPOSITION): keep the buffer as it is (a full buffer is cleared first).
    void BeginImeComposition();
    // 0x47DB20 (WM_IME_COMPOSITION): the result / composition string into the buffer. 0 when the
    // composition is not drawn by the box (no IME_PROP_AT_CARET), else 1.
    int  OnImeComposition(LPARAM lParam);
    // 0x47DEF0: the IME candidate window under the composition.
    void PositionImeCandidateWindow();

public:
    HWND                m_hEdit;                       // +0x368 the hidden EDIT window
    WNDPROC             m_pfnEditWndProc;              // +0x36C its own window procedure
    CETime              m_caretTimer;                  // +0x370 the caret blink (5 Hz)
    unsigned char       m_bCaretVisible;               // +0x3D4
    unsigned char       m_pad3D5[3];                   // +0x3D5
    HIMC                m_hSavedImc;                   // +0x3D8 the EDIT window's context while the IME is off
    DWORD               m_dwImeConversion;             // +0x3DC ImmGetConversionStatus at creation
    DWORD               m_dwImeSentence;               // +0x3E0
    int                 m_nMaxBytes;                   // +0x3E4 multibyte limit (-1: m_nMaxLength counts)
    int                 m_nMaxLength;                  // +0x3E8 character limit (512)
    DWORD               m_dwEditStyle;                 // +0x3EC EDIT_STYLE_*
    __int64             m_nMinNumber;                  // +0x3F0 (0)
    __int64             m_nMaxNumber;                  // +0x3F8 (-1)
    unsigned char       m_bClampMin;                   // +0x400
    unsigned char       m_bClampMax;                   // +0x401
    unsigned char       m_bPlaceholder;                // +0x402 the text is a placeholder (SetHighlighted)
    unsigned char       m_pad403;                      // +0x403
    int                 m_nLastCaretIndex;             // +0x404 GetCaretIndex(1) of the last update
    LString             m_strMultiByte;                // +0x408 the text in the IME code page (byte limit)
    CNIFVerticalScroll* m_pScrollBar;                  // +0x424 the scroll bar of a multi-line box
    int                 m_nLength;                     // +0x428 characters in m_szText
    int                 m_nCursor;                     // +0x42C the insertion point
    int                 m_nCaret;                      // +0x430 the drawn caret (cursor + composition)
    int                 m_nCompositionBytes;           // +0x434 GCS_COMPSTR / GCS_RESULTSTR size (bytes)
    int                 m_nCompositionCursor;          // +0x438 GCS_CURSORPOS
    int                 m_nCompositionAttrs;           // +0x43C GCS_COMPATTR size (one per character)
    int                 m_nTargetStart;                // +0x440 the converted target clause in the buffer
    int                 m_nTargetEnd;                  // +0x444
    unsigned char       m_b448;                        // +0x448 (1; not read)
    unsigned char       m_pad449[3];                   // +0x449
    int                 m_bShowCompositionTarget;      // +0x44C
    int                 m_bComposing;                  // +0x450 between WM_IME_START / ENDCOMPOSITION
    BYTE                m_abCompositionAttr[0x1004];   // +0x454 GCS_COMPATTR (0x1001 read)
    DWORD               m_adwCompositionClause[0x1001];// +0x1458 GCS_COMPCLAUSE
    wchar_t             m_szText[TEXT_BUFFER_CHARS];   // +0x545C the edit buffer
    wchar_t             m_szComposition[TEXT_BUFFER_CHARS]; // +0x745E GCS_COMPSTR / GCS_RESULTSTR
    wchar_t             m_szSaved[TEXT_BUFFER_CHARS];  // +0x9460 the buffer before the composition
    wchar_t             m_wPadB462;                    // +0xB462
    BOOL                m_bIsNT;                       // +0xB464 GetVersion() < 0x80000000

    // 0x01119FE8: the style of the last SetEditStyle / RemoveEditStyle (written, not read here).
    static DWORD  s_dwLastEditStyle;
    // 0x0111A034: SyncTextFromBuffer is running (SetText then sends no change notification).
    static int    s_bSyncingText;

private:
    CNIFEdit(const CNIFEdit&);            // not defined
    CNIFEdit& operator=(const CNIFEdit&); // not defined
};

C_ASSERT(sizeof(CNIFEdit) == 0xB468);
C_ASSERT(offsetof(CNIFEdit, m_hEdit)                 == 0x368);
C_ASSERT(offsetof(CNIFEdit, m_caretTimer)            == 0x370);
C_ASSERT(offsetof(CNIFEdit, m_bCaretVisible)         == 0x3D4);
C_ASSERT(offsetof(CNIFEdit, m_hSavedImc)             == 0x3D8);
C_ASSERT(offsetof(CNIFEdit, m_dwImeConversion)       == 0x3DC);
C_ASSERT(offsetof(CNIFEdit, m_nMaxBytes)             == 0x3E4);
C_ASSERT(offsetof(CNIFEdit, m_nMaxLength)            == 0x3E8);
C_ASSERT(offsetof(CNIFEdit, m_dwEditStyle)           == 0x3EC);
C_ASSERT(offsetof(CNIFEdit, m_nMinNumber)            == 0x3F0);
C_ASSERT(offsetof(CNIFEdit, m_nMaxNumber)            == 0x3F8);
C_ASSERT(offsetof(CNIFEdit, m_bClampMin)             == 0x400);
C_ASSERT(offsetof(CNIFEdit, m_bPlaceholder)          == 0x402);
C_ASSERT(offsetof(CNIFEdit, m_nLastCaretIndex)       == 0x404);
C_ASSERT(offsetof(CNIFEdit, m_strMultiByte)          == 0x408);
C_ASSERT(offsetof(CNIFEdit, m_pScrollBar)            == 0x424);
C_ASSERT(offsetof(CNIFEdit, m_nLength)               == 0x428);
C_ASSERT(offsetof(CNIFEdit, m_nCaret)                == 0x430);
C_ASSERT(offsetof(CNIFEdit, m_nCompositionBytes)     == 0x434);
C_ASSERT(offsetof(CNIFEdit, m_nTargetStart)          == 0x440);
C_ASSERT(offsetof(CNIFEdit, m_b448)                  == 0x448);
C_ASSERT(offsetof(CNIFEdit, m_bShowCompositionTarget)== 0x44C);
C_ASSERT(offsetof(CNIFEdit, m_bComposing)            == 0x450);
C_ASSERT(offsetof(CNIFEdit, m_abCompositionAttr)     == 0x454);
C_ASSERT(offsetof(CNIFEdit, m_adwCompositionClause)  == 0x1458);
C_ASSERT(offsetof(CNIFEdit, m_szText)                == 0x545C);
C_ASSERT(offsetof(CNIFEdit, m_szComposition)         == 0x745E);
C_ASSERT(offsetof(CNIFEdit, m_szSaved)               == 0x9460);
C_ASSERT(offsetof(CNIFEdit, m_bIsNT)                 == 0xB464);

// 0x0115E010: the CNIFEdit runtime-class record (defined in CNIFEdit.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFEditRuntimeClass;

// 0x46D920 (sriflib, free; CNIFEdit::DispatchEnabledPhases and 0x624380): the device viewport to the
// window rect *pRect {x, y, cx, cy}, its origin clamped to the screen (a negative origin shortens it).
void SetNIFClippedViewport(const RECT* pRect);
// 0x46D9A0 (sriflib, free; CNIFWorldMap::DispatchEnabledPhases): the device viewport back to the
// whole back buffer (after SetNIFClippedViewport).
void ResetViewport();
