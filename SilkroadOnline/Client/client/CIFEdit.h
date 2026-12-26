#pragma once

#include <windows.h>          // HWND, HIMC, WNDPROC, MSG, POINT
#include <imm.h>              // HIMC
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString
#include "gfx/gfxmainframe/ETime.h"   // CETime (the caret blink clock)
#include "CIFStatic.h"

class CIFVerticalScroll;

// CIFEdit (RTTI .?AVCIFEdit@@): a text input box. The keyboard and IME input go to a hidden Win32 EDIT
// window (m_hEdit, created at -100,-100 under the game window and subclassed by EditWndProc); the box
// keeps its own text buffer (m_szText, the caret at m_nCursor), mirrors it into the window text
// (SyncTextFromBuffer: length / byte limits, password mask, numeric range) and draws it with a
// blinking caret and the IME composition underlines. A multi-line box (EDIT_STYLE_MULTILINE) owns a
// CIFVerticalScroll. sizeof 0xB480 (the factory CreateObject 0x635E30 allocates 46208 bytes;
// registration at 0xD6A710 records 0xB480). Runtime-class record 0xEE9540 (registered under CIFStatic's
// 0xEE9720). CIFEInputChatBox derives from it.
//
// Primary vtable 0xD9AE3C (53 slots: CIFStatic's 52 + 1 new); overrides:
//   0 0x635C90 GetClassMetadataAddress   1 0x635CB0 GetClassMetadataValue   2 0x635E10 ~CIFEdit
//   3 0x634BA0 GetSharedDispatchMetadata 10 0x637A60 OnCreate              11 0x634BB0 OnDestroy
//  12 0x635530 UpdateChildrenAndOrder   13 0x637B70 DispatchEnabledPhases  17 0x637290 DispatchInputTree
//  19 0x634BF0 OnWndMessage             45 0x635EA0 SetText                46 0x634DA0 GetText
//  49 0x634D30 SetTextFormatted         new: 52 0x635B70 SetNumberTextGrouped
// Secondary (CTextBoard, 0xD9ADF4): 0 0x635CA0 (dtor thunk), 4 0x6356C0 DrawText (the text at the
// aligned text rect).
//
// Message map 0xD9ADE4 {base CIFWnd's 0xD9E6CC, entries 0xEB5D00; handlers filled by the dynamic
// initializer 0xD6A740}: 0x4006 (moved) -> OnMove, 0x4008 (focus) -> OnFocusChanged, command 2 from
// control 1 (the scroll bar) -> OnScrollBarCommand (empty).
class CIFEdit : public CIFStatic
{
public:
    // --- CIFWnd / CIFStatic slot overrides ---
    // slot 0 (0x635C90): the CIFEdit runtime-class record (0xEE9540).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x635CB0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x635C10 (scalar deleting 0x635E10 frees through MemCacheFree).
    virtual ~CIFEdit();
    // slot 3 (0x634BA0): the message map 0xD9ADE4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x637A60): create and subclass the hidden EDIT window, read its IME conversion state
    // (language 4: IME off), the caret blinks at 5 Hz. CIFStatic's.
    virtual char OnCreate(int nParam);
    // slot 11 (0x634BB0, index name DestroyEditWindow): give the EDIT window its IME context back and
    // destroy it. 1.
    virtual char OnDestroy();
    // slot 12 (0x635530): keep the caret line in view, blink the caret, then CIFWnd's.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x637B70): the text (scrolled to keep the caret in view), the caret and the IME
    // composition underlines, clipped to the window.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x637290, index name OnInputMessage): focus on clicks, the editing keys and characters.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x634BF0): a style change (0x400B) to a password window makes the EDIT window
    // ES_PASSWORD; then CIFStatic's.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 45 (0x635EA0): the text into the buffer and the window (numeric boxes: grouped number and its
    // colour), caret at the end; a change notifies the parent (2). NULL: 0. 1.
    virtual char SetText(const wchar_t* pszText);
    // slot 46 (0x634DA0, index name GetTextBuffer): the edit buffer.
    virtual const wchar_t* GetText();
    // slot 49 (0x634D30): SetText of the formatted text (a 4096-character buffer).
    virtual char SetTextFormatted(const wchar_t* pszFormat, ...);

    // --- new virtual slot 52 ---
    // slot 52 (0x635B70): SetText of nValue with thousands separators. 1.
    virtual char SetNumberTextGrouped(__int64 nValue, int nUnused);

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 4 (0x6356C0, index name RenderText): the laid-out text at (m_fTextLeft, m_fTextTop).
    virtual void DrawText();

public:
    // 0x635CC0
    CIFEdit();

    // 0x635E30: factory create entry of the runtime-class record: MemCacheAlloc(0xB480) + ctor; NULL
    // when the allocation fails.
    static CIFEdit* CreateObject();
    // 0x634B70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEdit* pObject);

    // --- message-map handlers ---
    // 0x634C80 (0x4006): RebuildGeometry. 1.
    int  OnMove(int wParam, int lParam);
    // 0x634CB0 (0x4008): wParam nonzero: focus the EDIT window (not for a STYLE 0x10 window). 1.
    int  OnFocusChanged(int wParam, int lParam);
    // 0x634D10 (command 2 from control 1): empty.
    void OnScrollBarCommand(int wParam, int lParam);

    // --- edit styles (m_dwEditStyle) ---
    // 0x635070: set the style: a multi-line box gets its scroll bar, a numeric box has no IME (its
    // context is taken off the EDIT window, and given back otherwise unless the language is 4).
    HIMC SetEditStyle(DWORD_PTR dwStyle);
    // 0x635150
    HIMC AddEditStyle(DWORD dwStyle) { return SetEditStyle(dwStyle | m_dwEditStyle); }
    // 0x635170
    bool HasEditStyle(DWORD dwStyle) const { return (dwStyle & m_dwEditStyle) != 0; }
    // 0x635190 (index name ClearInputFlags): clear the style bits dwStyle.
    DWORD RemoveEditStyle(DWORD dwStyle);
    // 0x635060 (inlined accessor)
    DWORD GetEditStyle() const { return m_dwEditStyle; }

    // --- limits ---
    // 0x634F80: the multibyte (IME code page) limit m_nMaxBytes (0: 1, over 4096: 4096).
    UINT SetMaxLength(UINT nLength);
    // 0x634EE0: the smallest number (at least -999999999999999999).
    void SetNumericLowerBound(__int64 nMin);
    // 0x634F20: the largest number (at most 999999999999999999).
    void SetMaxNumber(__int64 nMax);
    // 0x634F60 / 0x634F70 (inlined accessors)
    __int64 GetMinNumber() const { return m_nMinNumber; }
    __int64 GetMaxNumber() const { return m_nMaxNumber; }
    // 0x634FF0 / 0x635000 (inlined setters): clamp to the bounds when the text leaves them.
    void SetClampToMin(unsigned char b) { m_bClampMin = b; }
    void SetClampToMax(unsigned char b) { m_bClampMax = b; }
    // 0x635020 (index name GetInputFlag)
    unsigned char GetClampToMax() const { return m_bClampMax; }

    // --- state ---
    // 0x634EA0: the EDIT window has the Win32 focus and this box the game focus.
    bool IsFocused();
    // 0x634C50 (index name GetTextLength): the caret's character index (one more while an IME
    // composition is open, with bWithComposition).
    int  GetCaretIndex(int bWithComposition) const;
    // 0x635030: show the box as a placeholder (its text in the placeholder colour, cleared on the first
    // edit) or not.
    void SetHighlighted(unsigned char bHighlighted);
    // 0x6351B0: the wrap width of the text (16 pixels less with the scroll bar).
    void SetWidth(int nWidth);
    // 0x636920: the text as a number (thousands separators removed in a grouped box); 0 when empty.
    __int64 GetNumericValue();

    // 0x637A30: the window procedure of the EDIT windows (the box is their GWL_USERDATA).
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

private:
    // 0x636CD0: the EDIT window's messages (keys, IME, clipboard paste).
    LRESULT EditWndProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam);
    // 0x636330: the buffer into the window text (password mask, length / byte limit, numeric range and
    // grouping, the scroll range); then the caret into view and the parent notified (2).
    void SyncTextFromBuffer();
    // The scroll range of a multi-line box from the laid-out lines (part of SetText and
    // SyncTextFromBuffer).
    void UpdateScrollRange();
    // 0x634DF0 (index name EnsureCaretVisible): scroll a multi-line box to the caret's line.
    void EnsureCaretVisible();
    // 0x635580: the screen position of character nIndex: the aligned text rect plus the extent of the
    // first nIndex glyphs (multi-line: minus the scrolled lines).
    POINT* GetCharacterPosition(POINT* pOut, int nIndex);
    // 0x635460 (index name GetUtf16CharacterWidth): the length (1 or 2) of the character at nIndex,
    // counted from the start of the buffer (surrogate pairs).
    int  GetCharacterWidth(int nIndex) const;
    // 0x6354E0
    void ClearTextBuffer();
    // 0x635720: drop the placeholder text on the first edit.
    void ClearPlaceholder();
    // 0x6352A0: the composition string into the buffer at the cursor; *pnInserted its characters. 1.
    int  InsertCompositionText(int* pnInserted);
    // 0x635750: hide / show the caret around a copy of the text up to the caret; the context handle.
    void RefreshImeText();
    // 0x6354B0
    void ReleaseImeContext();
    // 0x6357E0 (WM_IME_STARTCOMPOSITION): keep the buffer as it is (a full buffer is cleared first).
    void BeginImeComposition();
    // 0x635820 (WM_IME_COMPOSITION): the result / composition string into the buffer. 0 when the
    // composition is not drawn by the box (no IME_PROP_AT_CARET), else 1.
    int  OnImeComposition(WPARAM wParam, LPARAM lParam);
    // 0x635A70 (WM_INPUTLANGCHANGE)
    void OnInputLanguageChanged(HKL hKeyboardLayout);
    // 0x635A90: the IME candidate window under the composition.
    void PositionImeCandidateWindow();
    // 0x635200 (inlined): stop drawing the composition target.
    void HideCompositionTarget() { m_bShowCompositionTarget = 0; }

public:
    HWND          m_hEdit;                       // +0x380 the hidden EDIT window
    WNDPROC       m_pfnEditWndProc;              // +0x384 its own window procedure
    CETime        m_caretTimer;                  // +0x388 the caret blink (5 Hz)
    unsigned char m_bCaretVisible;               // +0x3EC
    unsigned char m_pad3ED[3];                   // +0x3ED
    HIMC          m_hSavedImc;                   // +0x3F0 the EDIT window's context while the IME is off
    DWORD         m_dwImeConversion;             // +0x3F4 ImmGetConversionStatus at creation
    DWORD         m_dwImeSentence;               // +0x3F8
    int           m_nMaxBytes;                   // +0x3FC multibyte limit (-1: m_nMaxLength counts)
    int           m_nMaxLength;                  // +0x400 character limit (512)
    DWORD         m_dwEditStyle;                 // +0x404 EDIT_STYLE_*
    __int64       m_nMinNumber;                  // +0x408 (0)
    __int64       m_nMaxNumber;                  // +0x410 (-1)
    unsigned char m_bClampMin;                   // +0x418
    unsigned char m_bClampMax;                   // +0x419
    unsigned char m_bPlaceholder;                // +0x41A the text is a placeholder (SetHighlighted)
    unsigned char m_pad41B;                      // +0x41B
    int           m_nLastCaretIndex;             // +0x41C GetCaretIndex(1) of the last update
    LString       m_strMultiByte;                // +0x420 the text in the IME code page (byte limit)
    CIFVerticalScroll* m_pScrollBar;             // +0x43C the vertical scroll bar of a multi-line box
    int           m_nLength;                     // +0x440 characters in m_szText
    int           m_nCursor;                     // +0x444 the insertion point
    int           m_nCaret;                      // +0x448 the drawn caret (cursor + composition)
    int           m_nCompositionBytes;           // +0x44C GCS_COMPSTR / GCS_RESULTSTR size (bytes)
    int           m_nCompositionCursor;          // +0x450 GCS_CURSORPOS
    int           m_nCompositionAttrs;           // +0x454 GCS_COMPATTR size (one per character)
    int           m_nTargetStart;                // +0x458 the converted target clause in the buffer
    int           m_nTargetEnd;                  // +0x45C
    unsigned char m_b460;                        // +0x460 (1; not read)
    unsigned char m_pad461[3];                   // +0x461
    int           m_bShowCompositionTarget;      // +0x464
    int           m_bComposing;                  // +0x468 between WM_IME_START / ENDCOMPOSITION
    BYTE          m_abCompositionAttr[0x1004];   // +0x46C GCS_COMPATTR (0x1001 read)
    DWORD         m_adwCompositionClause[0x1001];// +0x1470 GCS_COMPCLAUSE
    wchar_t       m_szText[TEXT_BUFFER_CHARS];   // +0x5474 the edit buffer
    wchar_t       m_szComposition[TEXT_BUFFER_CHARS]; // +0x7476 GCS_COMPSTR / GCS_RESULTSTR
    wchar_t       m_szSaved[TEXT_BUFFER_CHARS];  // +0x9478 the buffer before the composition
    wchar_t       m_wPadB47A;                    // +0xB47A
    BOOL          m_bIsNT;                       // +0xB47C GetVersion() < 0x80000000

    // 0x00EE9538: the style of the last SetEditStyle / RemoveEditStyle (written, not read here).
    static DWORD  s_dwLastEditStyle;
    // 0x00EE953C: SyncTextFromBuffer is running (SetText then sends no change notification).
    static int    s_bSyncingText;

private:
    CIFEdit(const CIFEdit&);            // not defined
    CIFEdit& operator=(const CIFEdit&); // not defined
};

C_ASSERT(sizeof(CIFEdit) == 0xB480);
C_ASSERT(offsetof(CIFEdit, m_hEdit)                 == 0x380);
C_ASSERT(offsetof(CIFEdit, m_caretTimer)            == 0x388);
C_ASSERT(offsetof(CIFEdit, m_bCaretVisible)         == 0x3EC);
C_ASSERT(offsetof(CIFEdit, m_hSavedImc)             == 0x3F0);
C_ASSERT(offsetof(CIFEdit, m_nMaxBytes)             == 0x3FC);
C_ASSERT(offsetof(CIFEdit, m_nMaxLength)            == 0x400);
C_ASSERT(offsetof(CIFEdit, m_dwEditStyle)           == 0x404);
C_ASSERT(offsetof(CIFEdit, m_nMinNumber)            == 0x408);
C_ASSERT(offsetof(CIFEdit, m_nMaxNumber)            == 0x410);
C_ASSERT(offsetof(CIFEdit, m_bClampMin)             == 0x418);
C_ASSERT(offsetof(CIFEdit, m_bPlaceholder)          == 0x41A);
C_ASSERT(offsetof(CIFEdit, m_nLastCaretIndex)       == 0x41C);
C_ASSERT(offsetof(CIFEdit, m_strMultiByte)          == 0x420);
C_ASSERT(offsetof(CIFEdit, m_pScrollBar)            == 0x43C);
C_ASSERT(offsetof(CIFEdit, m_nLength)               == 0x440);
C_ASSERT(offsetof(CIFEdit, m_nCaret)                == 0x448);
C_ASSERT(offsetof(CIFEdit, m_nTargetStart)          == 0x458);
C_ASSERT(offsetof(CIFEdit, m_bShowCompositionTarget)== 0x464);
C_ASSERT(offsetof(CIFEdit, m_bComposing)            == 0x468);
C_ASSERT(offsetof(CIFEdit, m_abCompositionAttr)     == 0x46C);
C_ASSERT(offsetof(CIFEdit, m_adwCompositionClause)  == 0x1470);
C_ASSERT(offsetof(CIFEdit, m_szText)                == 0x5474);
C_ASSERT(offsetof(CIFEdit, m_szComposition)         == 0x7476);
C_ASSERT(offsetof(CIFEdit, m_szSaved)               == 0x9478);
C_ASSERT(offsetof(CIFEdit, m_bIsNT)                 == 0xB47C);

// 0x00EE9540: the CIFEdit runtime-class record (defined in CIFEdit.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFEditRuntimeClass;

// The IME state of the active keyboard layout (UpdateImeLayoutInfo; also CControler::WindowProc).
extern DWORD g_dwImeProperty;      // 0x0110F9C0 ImmGetProperty(IGP_PROPERTY)
extern UINT  g_nImeCodePage;       // 0x0110F9C4 the code page of WM_CHAR bytes
extern int   g_nImeLanguage;       // 0x0110F9C8 0 other, 1 simplified Chinese, 2 traditional Chinese, 3 Japanese

// 0x635390 (index name UpdateImeLayoutInfo): the IME language, code page and properties of the
// keyboard layout hKeyboardLayout (NULL: the thread's). Returns the properties.
DWORD UpdateImeLayoutInfo(HKL hKeyboardLayout);
