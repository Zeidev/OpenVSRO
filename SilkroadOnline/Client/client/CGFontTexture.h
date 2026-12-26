#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LList / LString / LWString

struct SNGFont;
struct SNGFontVertex;
struct SGFontChar;

// CGFontTexture (RTTI .?AVCGFontTexture@@, vftable 0x00DDF164, 1 slot = scalar deleting destructor
// 0x8B46B0; sizeof 0x68 -- CGame::InitializeGame allocates 0x68 bytes, the labels and text boards embed it).
// A laid-out line of text of the older font path: the glyphs of the text (acquired from the
// CGFontCharManager at 0x00EEDD28) in a list, the wrap width / line spacing, the text extent, a colour and
// a style word per window state (normal / hover / selected / disabled) and the current colour / style.
// The style selects the face of the font (bold / italic) and the shadow of the glyph draw; changing it
// lays the text out again. DrawTextAt draws the glyphs (on an optional background box), RenderBackground
// draws a name label centred on a screen position.
class CGFontTexture
{
public:
    // The style word bits (m_nStyle, m_adwMaskSlot).
    enum
    {
        STYLE_SHADOW = 0x01,   // the glyphs are drawn with a shadow (SGFontChar::Draw)
        STYLE_BOLD   = 0x02,   // the bold face of the font
        STYLE_ITALIC = 0x40    // the italic face of the font
    };
    // The slots of SetColorSlot / SetMaskSlot / AddMaskSlot / ClearMaskSlot / HasMaskInSlot.
    enum
    {
        SLOT_NORMAL   = 0,     // also the current one (SetColorSlot)
        SLOT_HOVER    = 1,
        SLOT_SELECTED = 2,
        SLOT_DISABLED = 3,
        SLOT_CURRENT  = 4,     // the current colour / style only
        SLOT_ALL      = 5      // every state slot and the current one
    };
    // The extent of a text (MeasureText / UpdateTextExtent).
    struct SExtent16 { short cx; short cy; };

    // 0x8B4F30: an empty glyph list, ResetStyle(0).
    CGFontTexture();
    // 0x8B4FA0: as the default constructor, with the font nFontHandle.
    explicit CGFontTexture(INT_PTR nFontHandle);
    // 0x8B3CD0 (vtable slot 0 = scalar deleting destructor 0x8B46B0): the glyphs back to the glyph cache.
    virtual ~CGFontTexture();

    // 0x8B46D0: the defaults (scale 1, one line, no wrap, line spacing 5, every colour -1, no background,
    // empty extent), the font nFontHandle; with a font every style word 0 (and the text laid out again),
    // without one the style words cleared directly. Underline off.
    void ResetStyle(INT_PTR nFontHandle);

    // 0x8B2B50 (inlined accessor): the font of the following layouts (a CGFXMainFrame font handle is its
    // SNGFont). 1.
    char SetFontHandle(INT_PTR nFontHandle) { m_pFont = reinterpret_cast<SNGFont*>(nFontHandle); return 1; }
    SNGFont* GetFont() const { return m_pFont; }
    // 0x8B2CB0: the line height of the font (SNGFont::pointSize).
    int  GetFontHeight() const;
    // 0x8B3040: the face height of the current style (the font's text metrics).
    int  GetFontVariant();
    // 0x8B2B90 (inlined accessor): the colour of the box drawn behind the text (0 = none).
    void SetBackColor(DWORD dwColor) { m_dwBackColor = dwColor; }
    // 0x8B2C60 (inlined accessor): the wrap width of the following layouts (-1 = no wrap).
    void SetMaxWidth(int nWidth) { m_nMaxWidth = nWidth; }
    // 0x8B2C80 (inlined accessor): the pixels between two laid-out lines.
    void SetLineSpacing(int nSpacing) { m_nLineSpacing = nSpacing; }
    // 0x8B2DD0 (inlined accessor): nonzero underlines the drawn glyphs.
    void SetUnderline(DWORD dwUnderline) { m_dwUnderline = dwUnderline; }
    // 0x8B2C70 (inlined accessor): the number of laid-out lines.
    int  GetLineCount() const { return m_nLineCount; }
    // 0x8B2F20 (inlined accessor): the laid-out text size in pixels.
    short GetTextWidth() const  { return m_nTextWidth; }
    short GetTextHeight() const { return m_nTextHeight; }

    // 0x8B2B70: every colour slot and the current colour to dwColor.
    void SetAllColorSlots(DWORD dwColor);
    // 0x8B2BA0: the colour of slot nSlot (SLOT_NORMAL also sets the current one).
    void SetColorSlot(int nSlot, DWORD dwColor);
    // 0x8B4400 / 0x8B44B0 / 0x8B4560: set / add / remove style bits of slot nSlot; a change of the current
    // style lays the text out again.
    void SetMaskSlot(int nSlot, DWORD dwMask);
    void AddMaskSlot(int nSlot, DWORD dwMask);
    void ClearMaskSlot(int nSlot, DWORD dwMask);
    // 0x8B2E40: any of the bits dwMask set in slot nSlot (SLOT_ALL: in every state slot).
    bool HasMaskInSlot(int nSlot, DWORD dwMask) const;
    // 0x8B4750: the colour and style of state nState (0..3) become the current ones; another value is
    // taken as the style itself. The text is laid out again when the style changed.
    void SelectState(int nState);

    // 0x8B37A0: drop the laid-out glyphs (each back to the glyph cache); the extent 0.
    void ClearGlyphs();
    // 0x8B39E0: lay out pszText (nothing without a font).
    void SetText(const wchar_t* pszText);
    // 0x8B3B60: lay out *pText. 1.
    char SetText(const LWString* pText);
    // 0x8B3AA0: lay out the narrow text strText (converted to wide). 1.
    char SetTextAnsi(const LString& strText);
    // 0x8B3B90: a non-empty narrow text with the first main-frame font on the semi-transparent label box.
    void SetTextFromString(const LString& strText);
    // 0x8B3BD0: a non-empty wide text with the first main-frame font on the semi-transparent label box.
    void SetTextWithDefaultFont(const LWString* pText);
    // 0x8B3E50: lay the current text out again (after a style change).
    void RefreshText();
    // 0x8B3EF0: lay out pszText up to the wrap width: the first line only. Without bBreakAnywhere the line
    // ends after its last space. Returns where the next line starts, NULL when the whole text fitted.
    const wchar_t* LayoutText(const wchar_t* pszText, int bBreakAnywhere);
    // 0x8B40C0: lay out pszText up to the wrap width, broken before the last space that still fitted (the
    // space dropped). Returns the text after that space, NULL when the whole text fitted.
    const wchar_t* SetWrappedText(const wchar_t* pszText);
    // 0x8B47C0: lay out pszText cut to nWidth pixels with "..." appended when it did not fit. Returns
    // where the cut text went on (NULL when it fitted).
    const wchar_t* SetTruncatedText(const wchar_t* pszText, int nWidth, int nUnused);
    // 0x8B3C10: the laid-out text into *pOut.
    void GetText(LWString* pOut);
    // 0x8B4600: the laid-out text, converted to narrow, into *pOut.
    void GetTextAnsi(LString* pOut);

    // 0x8B2CC0: the extent of the glyph ch in the face of the style nStyle: the width in the high word,
    // the height in the low word (0 when the glyph cannot be made).
    DWORD MeasureGlyph(int nStyle, wchar_t ch);
    // 0x8B3820: the position {cx, cy} after the first nGlyphs laid-out glyphs (wrapped at m_nMaxWidth,
    // char 10 breaks a line).
    SExtent16* MeasureText(SExtent16* pOut, int nGlyphs);
    // 0x8B3910: recount the lines and the text extent of the laid-out glyphs; *pOut = the width of the
    // last line and the text height.
    SExtent16* UpdateTextExtent(SExtent16* pOut);

    // 0x8B48B0: draw the laid-out text with its top-left at (x, y): the background box first (when it has
    // a colour), then every glyph in the current colour with the alpha byAlpha (underlined on demand).
    void DrawTextAt(int x, int y, BYTE byAlpha);
    // 0x8B4260: draw the glyphs nFirst..nLast-1 highlighted at (x, y) (the IME conversion target).
    void Render(int x, int y, int nFirst, int nLast);
    // 0x8B2D30: the four vertices of the label box centred on the screen position *pScreen.
    void BuildBackgroundVertices(const D3DXVECTOR3* pScreen, SNGFontVertex* pOut);
    // 0x8B4D90: draw the text as a label centred on the screen position *pScreen (alpha-blended, at its
    // depth), when there is text.
    void RenderBackground(const D3DXVECTOR3* pScreen, BYTE byAlpha);

public:
    SNGFont*                    m_pFont;           // +0x04 the font (CGFXMainFrame::GetFontHandle)
    BYTE                        m_by08;            // +0x08 4 after ResetStyle (setter 0x8B2B60 is dead)
    BYTE                        m_ab09[3];         // +0x09
    DWORD                       m_dwBackColor;     // +0x0C colour of the box behind the text (0 = none)
    DWORD                       m_dwDefaultColor;  // +0x10 the current colour
    DWORD                       m_adwColorSlot[4]; // +0x14 colour per state (normal, hover, selected, disabled)
    DWORD                       m_dw24;            // +0x24 not used
    int                         m_nLineCount;      // +0x28 laid-out lines
    int                         m_nMaxWidth;       // +0x2C wrap width (unsigned compare: -1 = no wrap)
    int                         m_nLineSpacing;    // +0x30 pixels between laid-out lines
    BYTE                        m_ab34[8];         // +0x34 not used
    float                       m_fScale;          // +0x3C glyph scale of DrawTextAt
    LList<SGFontChar*>::Type    m_listGlyphs;      // +0x40 the laid-out glyphs (NULL for a missing one)
    short                       m_nTextWidth;      // +0x4C laid-out text width
    short                       m_nTextHeight;     // +0x4E laid-out text height
    DWORD                       m_adwMaskSlot[4];  // +0x50 style word per state
    DWORD                       m_nStyle;          // +0x60 the current style word (STYLE_*)
    DWORD                       m_dwUnderline;     // +0x64 nonzero: underline the glyphs

private:
    CGFontTexture(const CGFontTexture&);              // not defined
    CGFontTexture& operator=(const CGFontTexture&);   // not defined
};
C_ASSERT(sizeof(CGFontTexture) == 0x68);
C_ASSERT(offsetof(CGFontTexture, m_pFont)          == 0x04);
C_ASSERT(offsetof(CGFontTexture, m_dwBackColor)    == 0x0C);
C_ASSERT(offsetof(CGFontTexture, m_dwDefaultColor) == 0x10);
C_ASSERT(offsetof(CGFontTexture, m_adwColorSlot)   == 0x14);
C_ASSERT(offsetof(CGFontTexture, m_nLineCount)     == 0x28);
C_ASSERT(offsetof(CGFontTexture, m_nMaxWidth)      == 0x2C);
C_ASSERT(offsetof(CGFontTexture, m_nLineSpacing)   == 0x30);
C_ASSERT(offsetof(CGFontTexture, m_fScale)         == 0x3C);
C_ASSERT(offsetof(CGFontTexture, m_listGlyphs)     == 0x40);
C_ASSERT(offsetof(CGFontTexture, m_nTextWidth)     == 0x4C);
C_ASSERT(offsetof(CGFontTexture, m_adwMaskSlot)    == 0x50);
C_ASSERT(offsetof(CGFontTexture, m_nStyle)         == 0x60);
C_ASSERT(offsetof(CGFontTexture, m_dwUnderline)    == 0x64);
