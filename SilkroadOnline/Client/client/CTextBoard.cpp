#include "CTextBoard.h"
#include "CTextureCache.h"   // the media texture cache (Acquire / Release / ReleaseCachedTextureNow)
#include "CGFXMainFrame.h"   // g_pMainFrame: the default font
#include <wchar.h>        // wcslen
#include <string.h>       // strlen
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)
#include "IFDrawHelpers.h"               // RestoreTextureAlphaModes (0x6554C0)

// CTextBoard is now complete: the leaf hooks/flags/alpha (above) plus the constructor, destructor, the
// x87 fade chain, Render, the layout-value setters and every texture setter below. Foreign callees
// (the embedded CGFontTexture, the texture-cache manager, the render device) are modelled as exact
// typed externs; unresolved in the FAST client_lib, resolved by their owners. The pooled narrow/wide
// names are the real LString / LWString, so their ctor/dtor/assign/clear are the inlined pool ops.

// COM-style Release through the texture resource's vtable slot +0x08 (stdcall, pointer on the stack).
static void ReleaseTextureResource(void* pTexture)
{
    struct STexVtbl { void* reserved0; void* reserved1; void (__stdcall* Release)(void* self); };
    (*reinterpret_cast<STexVtbl**>(pTexture))->Release(pTexture);
}

// Empty UTF-16 literal the constructor seeds the text with (stands in for word_E17460 = L"").
static const wchar_t s_emptyWide[] = L"";

// 0x655B50 — construct an empty text board.
CTextBoard::CTextBoard()
{
    // vftable store is implicit. The embedded CGFontTexture and the three pooled strings are
    // default-constructed empty by their implicit member constructors.

    m_fadeElapsed = 0.0f;
    m_currentAlpha = 0xFF;
    m_fadeDuration = 0.0f;
    m_textureFactorColor = 0;

    INT_PTR fontHandle = g_pMainFrame->GetFontHandle(0);
    m_fontContextHandle = fontHandle;
    m_fontTexture.SetFontHandle(fontHandle);

    m_dw90 = 0xFFFFFFFF;
    m_dw94 = 0;
    SetText(s_emptyWide);

    m_layoutValue1 = 1;
    OnLayoutChanged();           // virtual slot 3
    m_layoutValue2 = 1;
    OnLayoutChanged();

    m_currentPrimaryTexture = 0;
    m_flags = 0;
    m_auxCachedTexture = 0;
    m_savedPrimaryTexture = 0;
    m_primaryDrawEnabled = 0;
}

// 0x655900 — real destructor (slot 0 scalar deleting thunk 0x655C80 is compiler-emitted). Releases the
// primary texture unless flag bit 0 suppresses it, releases the auxiliary texture, then destroys the
// embedded CGFontTexture. The three pooled strings are freed by their implicit member destructors (the
// original's inlined per-string pool teardown) — NOT by hand, which would double-free.
CTextBoard::~CTextBoard()
{
    // vftable restore is implicit.
    if (!HasAnyFlags(1))
        SetPrimaryTextureName(LString(), 0, 0);
    SetAuxiliaryTextureName(LString());
    // The embedded CGFontTexture is destroyed by its own destructor.
}

// slot 5: 0x4F4CE0 — store the first layout value, then notify slot 3 (its residue is the return).
int CTextBoard::SetLayoutValue1(int value)
{
    m_layoutValue1 = value;
    typedef int (__thiscall* NotifyFn)(void*);
    void** vtbl = *reinterpret_cast<void***>(this);
    return reinterpret_cast<NotifyFn>(vtbl[3])(this);
}

// slot 6: 0x4F4D00 — store the second layout value, then notify slot 3.
int CTextBoard::SetLayoutValue2(int value)
{
    m_layoutValue2 = value;
    typedef int (__thiscall* NotifyFn)(void*);
    void** vtbl = *reinterpret_cast<void***>(this);
    return reinterpret_cast<NotifyFn>(vtbl[3])(this);
}

// 0x6552F0 — resolve current alpha from the fade endpoints at the stored elapsed time. The x87 ordered/
// unordered comparisons are preserved: a NaN input follows the original's "positive"/"interpolate"
// paths (hence the negated <= tests), and the interpolation rounds toward zero.
void CTextBoard::SetFadeElapsed(float elapsed)
{
    m_fadeElapsed = elapsed;
    if (!(elapsed <= 0.0f))
    {
        if (!(m_fadeDuration <= elapsed))
        {
            float ratio = elapsed / m_fadeDuration;
            m_currentAlpha = (unsigned char)(int)(ratio * (double)m_fadeEndAlpha
                                                  + (1.0 - ratio) * (double)m_fadeStartAlpha);
        }
        else
        {
            m_currentAlpha = m_fadeEndAlpha;
        }
    }
    else
    {
        m_currentAlpha = m_fadeStartAlpha;
    }
}

// 0x6553A0 — advance elapsed by a single-precision delta, then recompute.
void CTextBoard::AdvanceFadeElapsed(float delta)
{
    float elapsed = m_fadeElapsed + delta;
    SetFadeElapsed(elapsed);
}

// slot 1: 0x655470 — drive the fade while a duration is set; on completion clear both timers and fire
// the completion hook (slot 7). x87 ordered comparisons preserved.
void CTextBoard::UpdateFade(float deltaSeconds)
{
    if (m_fadeDuration != 0.0f)
    {
        AdvanceFadeElapsed(deltaSeconds);
        if (m_fadeDuration <= m_fadeElapsed)
        {
            m_fadeElapsed = 0.0f;
            m_fadeDuration = 0.0f;
            OnFadeComplete();        // virtual slot 7
        }
    }
}

// slot 15: 0x655510 — release the old primary, store a raw texture pointer, enable drawing.
void CTextBoard::SetPrimaryTexturePointer(void* texture)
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
    m_primaryDrawEnabled = 1;
}

// slot 16: 0x655570 — drop the primary texture reference and its name, without releasing it.
void CTextBoard::ForgetPrimaryTexture()
{
    m_primaryTextureName.clear();
    m_currentPrimaryTexture = 0;
    m_primaryDrawEnabled = 0;
}

// slot 13: 0x655680 — set the primary texture from a by-value name; writes both +0xD8 and +0xB4.
void CTextBoard::SetPrimaryTextureName(LString nameByValue, int option1, int option2)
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
        m_primaryDrawEnabled = 1;
    }
    else
    {
        m_primaryTextureName.clear();
        m_currentPrimaryTexture = 0;
        m_primaryDrawEnabled = 0;
    }

    // The by-value name is freed by its implicit parameter destructor.
}

// slot 14: 0x655820 — as slot 13, but uses the alternate old-name release and does NOT write +0xB4.
void CTextBoard::ReplacePrimaryTextureName(LString nameByValue, int option1, int option2)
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
        m_primaryDrawEnabled = 1;
    }
    else
    {
        m_primaryTextureName.clear();
        m_currentPrimaryTexture = 0;
        m_primaryDrawEnabled = 0;
    }

    // The by-value name is freed by its implicit parameter destructor.
}

// slot 12: 0x655590 — build a pooled narrow name from a C string (null is dereferenced, original bug)
// and forward it by value to slot 13 with the two options.
void CTextBoard::SetPrimaryTexturePath(const char* path, int option1, int option2)
{
    // Build a pooled narrow string from the C path (original dereferences a null path via strlen), then
    // forward it by value through the virtual slot (derived overrides remain possible). The callee copies
    // the argument; this local and that copy are freed by their implicit destructors.
    LString localName;
    localName.assign(path, strlen(path));
    SetPrimaryTextureName(localName, option1, option2);
}

// 0x655770 — release/reacquire the auxiliary cached texture by a by-value name. The empty branch does
// NOT erase the stored auxiliary name (preserved original asymmetry).
void CTextBoard::SetAuxiliaryTextureName(LString nameByValue)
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

// 0x655B00 — assign the wide text (or clear it) and push it into the embedded CGFontTexture.
int CTextBoard::SetText(const wchar_t* text)
{
    if (text)
    {
        m_textString.assign(text, wcslen(text));
        return m_fontTexture.SetText(&m_textString);
    }
    m_textString.clear();
    m_fontTexture.ClearGlyphs();
    return 0;   // the original returns what ClearGlyphs leaves in eax (no defined value)
}

// 0x655CA0 — program the alpha texture-stage states (cached), then set the tint/factor color with the
// current alpha packed into the high byte.
int CTextBoard::ApplyTextureFactor(int rgbControl)
{
    unsigned char alpha = GetAlpha();   // virtual slot 8

    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, 4);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, 3);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, 2);

    int color = (rgbControl & 0x00FFFFFF) | ((int)alpha << 24);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, color);
    return 0;   // the original returns what SetRenderState leaves in eax (no defined value)
}

// 0x655270 — swap the font handle and push the new one into the embedded CGFontTexture.
INT_PTR CTextBoard::SetFontHandle(INT_PTR fontHandle)
{
    INT_PTR previous = m_fontContextHandle;
    m_fontContextHandle = fontHandle;
    m_fontTexture.SetFontHandle(fontHandle);
    return previous;
}

// 0x655290 — store the font option and mirror it into the embedded CGFontTexture.
int CTextBoard::SetFontOption(int value)
{
    m_dw94 = value;
    m_fontTexture.SetBackColor(value);
    return value;
}

// 0x6552B0 — set the fade endpoints and timing; the current alpha restarts at the start alpha.
unsigned char CTextBoard::SetFade(unsigned char startAlpha, unsigned char endAlpha, float duration, float elapsed)
{
    m_fadeDuration = duration;
    m_fadeStartAlpha = startAlpha;
    m_fadeElapsed = elapsed;
    m_fadeEndAlpha = endAlpha;
    m_currentAlpha = startAlpha;
    return startAlpha;
}

// slot 2: 0x655D50 — program tint/color-stage states, draw the primary texture, draw the text, then
// reset the alpha stage. Preserves the original asymmetric state restoration (a known state leak).
void CTextBoard::Render()
{
    ApplyTextureFactor(m_textureFactorColor);

    if (m_primaryDrawEnabled)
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

    if (!m_fontTexture.m_listGlyphs.empty())   // the CGFontTexture has laid-out text
        DrawText();                 // virtual slot 4

    RestoreTextureAlphaModes();   // tail: restore the texture-coordinate stage globals
}

// slot 3: 0x4F4CC0 — raw body is a single `ret`; an empty hook that preserves EAX.
void CTextBoard::OnLayoutChanged()
{
}

// slot 4: 0x4F4CD0 — empty hook.
void CTextBoard::DrawText()
{
}

// slot 7: 0x655AD0 — empty hook.
void CTextBoard::OnFadeComplete()
{
}

// slot 10: 0x4F4D20 — empty hook.
void CTextBoard::OnTextBoardEvent()
{
}

// slot 11: 0x655AF0 — empty hook.
void CTextBoard::DrawPrimaryTexture()
{
}

// slot 8: 0x655AE0 — return the current-alpha byte at +0xA9.
unsigned char CTextBoard::GetAlpha()
{
    return m_currentAlpha;
}

// slot 9: 0x655460 — store the current-alpha byte at +0xA9 and return it.
unsigned char CTextBoard::SetAlpha(unsigned char alpha)
{
    m_currentAlpha = alpha;
    return alpha;
}

// 0x6553D0 — OR the mask into the flags and return the updated DWORD.
int CTextBoard::AddFlags(int mask)
{
    m_flags |= mask;
    return m_flags;
}

// 0x655410 — zero the flags and return 0.
int CTextBoard::ClearFlags()
{
    m_flags = 0;
    return 0;
}

// 0x655420 — return whether any requested flag bit is set (the original defines AL only).
bool CTextBoard::HasAnyFlags(int mask)
{
    return (mask & m_flags) != 0;
}

// 0x655430 (index SetFontEffect5) - the shadow style on every state slot of the text (on / off).
void CTextBoard::SetShadow(unsigned char bShadow)
{
    if (bShadow)
        m_fontTexture.AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
    else
        m_fontTexture.ClearMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
}
