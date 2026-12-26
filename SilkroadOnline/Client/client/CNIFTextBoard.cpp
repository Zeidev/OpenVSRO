#include "CNIFTextBoard.h"
#include "CTextureCache.h"   // the media texture cache (Acquire / Release / ReleaseCachedTextureNow)
#include <wchar.h>        // wcslen
#include <string.h>       // strlen
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)
#include "CNGFontCharManager.h"              // g_NGFontCharManager.m_fonts: the default font

// CNIFTextBoard is the NIF twin of CTextBoard; the texture-cache adapters, the cached render-state
// setter and the stage-state cache globals are the SAME shared symbols CTextBoard.cpp already externs
// (re-declared here, not redefined). The embedded font is the real ported CNGFontTexture, so its
// ctor/dtor and the glyph helpers are the real member calls. The three pooled strings are the real
// LString / LWString, so their ctor/dtor/assign/clear are the inlined pool ops.

// COM-style Release through the texture resource's vtable slot +0x08 (stdcall, pointer on the stack).
static void ReleaseTextureResource(void* pTexture)
{
    struct STexVtbl { void* reserved0; void* reserved1; void (__stdcall* Release)(void* self); };
    (*reinterpret_cast<STexVtbl**>(pTexture))->Release(pTexture);
}

// Empty UTF-16 literal the constructor seeds the text with (stands in for word_E17460 = L"").
static const wchar_t s_emptyWide[] = L"";

// 0x470400 — construct an empty NIF text board.
CNIFTextBoard::CNIFTextBoard()
{
    // vftable store and the embedded CNGFontTexture ctor are implicit member construction.

    // The three pooled strings are default-constructed empty by their implicit member constructors.

    m_currentAlpha = 0xFF;
    m_fadeDuration = 0.0f;
    m_fadeElapsed = 0.0f;
    // The fade endpoints and the span before them start at 0 (the original leaves them).
    memset(m_unknownA4, 0, sizeof(m_unknownA4));
    m_fadeStartAlpha = 0;
    m_fadeEndAlpha = 0;
    m_textureFactorColor = 0;

    // The default font is element [0] of the font manager's list (g_NGFontCharManager.m_fonts at
    // 0x115E1F0; checked access, as in the original).
    SNGFont* pFont = g_NGFontCharManager.m_fonts[0];
    m_fontContextHandle = (DWORD_PTR)pFont;
    m_font.SetFont(pFont);

    m_dw94 = 0xFFFFFFFF;
    m_dwBackColor = 0;
    SetText(s_emptyWide);

    m_layoutValue1 = 1;
    OnLayoutChanged();           // virtual slot 3
    m_layoutValue2 = 1;
    OnLayoutChanged();

    m_currentPrimaryTexture = 0;
    m_flags = 0;
    m_savedPrimaryTexture = 0;
    m_auxCachedTexture = 0;
    m_bTextureReady = 0;
}

// 0x470570 — real destructor (slot 0 scalar deleting thunk 0x470550 is compiler-emitted). Releases the
// primary texture unless flag bit 0 suppresses it, releases the auxiliary texture, then destroys the
// embedded CNGFontTexture. The three pooled strings are freed by their implicit member destructors.
CNIFTextBoard::~CNIFTextBoard()
{
    // vftable restore is implicit.
    if (!(m_flags & 1))
        SetPrimaryTextureName(LString(), 0, 0);
    SetAuxTextureByName(LString());

    // m_primaryTextureName, m_auxTextureName, m_text and m_font are destroyed by implicit member dtors.
}

// slot 1: 0x470780 — drive the fade while a duration is set; on completion clear both timers and fire
// the completion hook (slot 7). x87 ordered comparisons preserved.
void CNIFTextBoard::UpdateFade(float deltaSeconds)
{
    if (m_fadeDuration != 0.0f)
    {
        m_fadeElapsed += deltaSeconds;
        if (m_fadeElapsed > 0.0f)
            UpdateAlpha();
        else
            m_currentAlpha = m_fadeStartAlpha;

        if (m_fadeDuration <= m_fadeElapsed)
        {
            m_fadeElapsed = 0.0f;
            m_fadeDuration = 0.0f;
            OnFadeComplete();                    // virtual slot 7
        }
    }
}

// 0x470A00 — resolve current alpha from the fade endpoints at the stored elapsed time. The interpolation
// rounds toward zero, matching the original's x87 truncation.
void CNIFTextBoard::UpdateAlpha()
{
    if (m_fadeDuration > m_fadeElapsed)
    {
        float ratio = m_fadeElapsed / m_fadeDuration;
        m_currentAlpha = (unsigned char)(int)(ratio * (double)m_fadeEndAlpha
                                              + (1.0 - ratio) * (double)m_fadeStartAlpha);
    }
    else
    {
        m_currentAlpha = m_fadeEndAlpha;
    }
}

// slot 2: 0x470800 — program tint/color-stage states, draw the primary texture, draw the text, then
// reset the alpha stage. Preserves the original asymmetric state restoration.
void CNIFTextBoard::Render()
{
    ApplyTextRenderState(m_textureFactorColor);

    if (m_bTextureReady)
    {
        if (m_textureFactorColor)
        {
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, 4);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, 2);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, 3);
        }
        DrawPrimaryTexture();       // virtual slot 11
        if (m_textureFactorColor)
        {
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, 2);
            g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, 2);
        }
    }

    if (m_font.HasText())
        DrawText();                 // virtual slot 4

    RestoreTextRenderState();       // tail: reset the alpha texture-stage states
}

// 0x470AD0 — program the alpha texture-stage states (cached), then set the tint/factor color with the
// current alpha packed into the high byte.
int CNIFTextBoard::ApplyTextRenderState(int rgbControl)
{
    unsigned char alpha = GetAlpha();   // virtual slot 8

    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, 4);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, 3);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, 2);

    int color = (rgbControl & 0x00FFFFFF) | ((int)alpha << 24);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, color);
    return 0;   // the original returns what SetRenderState leaves in eax (no defined value)
}

// 0x470B80 — reset the alpha texture-stage states (SELECTARG1 / TEXTURE), the render tail restore.
void CNIFTextBoard::RestoreTextRenderState()
{
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, 2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, 2);
}

// 0x470920 — assign the wide text (or clear it) and push it into the embedded CNGFontTexture.
int CNIFTextBoard::SetText(const wchar_t* text)
{
    if (text)
    {
        m_text.assign(text, wcslen(text));
        m_font.SetText(m_text.c_str());
        return 0;   // the original returns what the layout leaves in eax (no defined value)
    }
    m_text.clear();
    m_font.ClearGlyphs();
    return 0;
}

// slot 5: 0x46C1C0 — store the first layout value, then notify slot 3 (its residue is the return).
int CNIFTextBoard::SetLayoutValue1(int value)
{
    m_layoutValue1 = value;
    typedef int (__thiscall* NotifyFn)(void*);
    void** vtbl = *reinterpret_cast<void***>(this);
    return reinterpret_cast<NotifyFn>(vtbl[3])(this);
}

// slot 6: 0x46C1E0 — store the second layout value, then notify slot 3.
int CNIFTextBoard::SetLayoutValue2(int value)
{
    m_layoutValue2 = value;
    typedef int (__thiscall* NotifyFn)(void*);
    void** vtbl = *reinterpret_cast<void***>(this);
    return reinterpret_cast<NotifyFn>(vtbl[3])(this);
}

// slot 13: 0x470CE0 — set the primary texture from a by-value name; writes both +0xDC and +0xB8.
void CNIFTextBoard::SetPrimaryTextureName(LString nameByValue, int option1, int option2)
{
    (void)option1; (void)option2;   // forwarded by the C-string adapter, unread here
    if (!m_primaryTextureName.empty())
    {
        if (m_currentPrimaryTexture)
            ReleaseCachedTextureByName(m_primaryTextureName);
    }
    else if (m_currentPrimaryTexture)
    {
        ReleaseTextureResource(m_currentPrimaryTexture);
    }

    if (!nameByValue.empty())
    {
        void* acquired = AcquireCachedTextureByName(nameByValue);
        m_currentPrimaryTexture = acquired;
        m_savedPrimaryTexture = acquired;
        m_primaryTextureName = nameByValue;
        m_bTextureReady = 1;
    }
    else
    {
        m_primaryTextureName.clear();
        m_currentPrimaryTexture = 0;
        m_bTextureReady = 0;
    }

    // The by-value name is freed by its implicit parameter destructor.
}

// slot 14: 0x470EA0 — as slot 13, but uses the alternate old-name release and does NOT write +0xB8.
void CNIFTextBoard::ReplacePrimaryTextureName(LString nameByValue, int option1, int option2)
{
    (void)option1; (void)option2;
    if (!m_primaryTextureName.empty())
    {
        if (m_currentPrimaryTexture)
            ReleaseCachedTextureNow(m_primaryTextureName);
    }
    else if (m_currentPrimaryTexture)
    {
        ReleaseTextureResource(m_currentPrimaryTexture);
    }

    if (!nameByValue.empty())
    {
        m_currentPrimaryTexture = AcquireCachedTextureByName(nameByValue);
        m_primaryTextureName = nameByValue;
        m_bTextureReady = 1;
    }
    else
    {
        m_primaryTextureName.clear();
        m_currentPrimaryTexture = 0;
        m_bTextureReady = 0;
    }

    // The by-value name is freed by its implicit parameter destructor.
}

// slot 15: 0x470F90 — release the old primary, store a raw texture pointer, enable drawing.
void CNIFTextBoard::SetPrimaryTexturePointer(void* texture)
{
    if (!m_primaryTextureName.empty())
    {
        if (m_currentPrimaryTexture)
            ReleaseCachedTextureByName(m_primaryTextureName);
    }
    else if (m_currentPrimaryTexture)
    {
        ReleaseTextureResource(m_currentPrimaryTexture);
    }
    m_primaryTextureName.clear();
    m_currentPrimaryTexture = texture;   // including null (original keeps the draw byte set)
    m_bTextureReady = 1;
}

// slot 16: 0x470FF0 — drop the primary texture reference and its name, without releasing it.
void CNIFTextBoard::ForgetPrimaryTexture()
{
    m_primaryTextureName.clear();
    m_currentPrimaryTexture = 0;
    m_bTextureReady = 0;
}

// slot 12: 0x470BD0 — build a pooled narrow name from a C string and forward it by value to slot 13.
void CNIFTextBoard::SetPrimaryTexturePath(const char* path, int option1, int option2)
{
    LString localName;
    localName.assign(path, strlen(path));
    SetPrimaryTextureName(localName, option1, option2);
}

// 0x470DE0 — release/reacquire the auxiliary cached texture by a by-value name. The empty branch does
// NOT erase the stored auxiliary name (preserved original asymmetry).
void CNIFTextBoard::SetAuxTextureByName(LString nameByValue)
{
    if (m_auxCachedTexture)
        ReleaseCachedTextureByName(m_auxTextureName);

    if (!nameByValue.empty())
    {
        m_auxCachedTexture = AcquireCachedTextureByName(nameByValue);
        m_auxTextureName = nameByValue;
    }
    else
    {
        m_auxCachedTexture = 0;
    }

    // The by-value name is freed by its implicit parameter destructor.
}

// slot 8: 0x4703E0 — return the current-alpha byte at +0xAD.
unsigned char CNIFTextBoard::GetAlpha()
{
    return m_currentAlpha;
}

// slot 9: 0x471080 — store the current-alpha byte at +0xAD and return it.
unsigned char CNIFTextBoard::SetAlpha(unsigned char alpha)
{
    m_currentAlpha = alpha;
    return alpha;
}

// slot 3: 0x46C1B0 — empty hook (shared nullsub_599); preserves EAX.
void CNIFTextBoard::OnLayoutChanged()
{
}

// slot 4: 0x4703C0 — empty hook.
void CNIFTextBoard::DrawText()
{
}

// slot 7: 0x4703D0 — empty hook.
void CNIFTextBoard::OnFadeComplete()
{
}

// slot 10: 0x46C200 — empty hook.
void CNIFTextBoard::OnTextBoardEvent()
{
}

// slot 11: 0x4703F0 — empty hook.
void CNIFTextBoard::DrawPrimaryTexture()
{
}
