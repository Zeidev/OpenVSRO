#include "CGFontTexture.h"
#include "CGFontCharManager.h"     // g_GFontCharManager, SGFontChar, g_aGFontQuad_EEDDA8
#include "CNGFontCharManager.h"   // SNGFont, STexDescEG, SNGFontVertex
#include "CRStateMgr.h"           // g_RStateMgr (0x01112428): the render-state cache and the device
#include "ISNGDynVB.h"            // the dynamic vertex-buffer ring g_pFontDynVB_EECD74
#include "CGFXMainFrame.h"        // g_pMainFrame->GetFontHandle
#include "StringConvert.h"        // MultiToWide / WideToMulti


// 0x841F30: a screen-space line in a colour (it sets its own FVF).
extern void DrawScreenLine(int x1, int y1, int x2, int y2, DWORD dwColor, float fZ);

namespace
{
    const DWORD kFontFVF          = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104
    const DWORD kLabelBackColor   = 0x40000000;   // the semi-transparent box of SetText*WithDefaultFont
    const wchar_t kEllipsis[]     = L"...";       // 0x00E17A40

    // The face of the style word: bold before italic, else the regular one (the original inlines this
    // into every layout through HasMaskInSlot(SLOT_CURRENT, ...)).
    BYTE FaceOf(DWORD dwStyle)
    {
        if ( dwStyle & CGFontTexture::STYLE_BOLD )
            return SNGFont::STYLE_BOLD;
        return (dwStyle & CGFontTexture::STYLE_ITALIC) ? SNGFont::STYLE_ITALIC : SNGFont::STYLE_REGULAR;
    }

    SGFontChar* AcquireGlyph(SNGFont* pFont, wchar_t ch)
    {
        return g_GFontCharManager.AcquireGlyph(pFont, ch);
    }

    void ReleaseGlyph(SGFontChar* pGlyph)
    {
        g_GFontCharManager.ReleaseGlyph(pGlyph);
    }
}

// 0x8B4F30
CGFontTexture::CGFontTexture()
{
    ResetStyle(0);
}

// 0x8B4FA0
CGFontTexture::CGFontTexture(INT_PTR nFontHandle)
{
    ResetStyle(nFontHandle);
}

// 0x8B3CD0 (the glyph list is released by its own destructor)
CGFontTexture::~CGFontTexture()
{
    ClearGlyphs();
}

// 0x8B46D0
void CGFontTexture::ResetStyle(INT_PTR nFontHandle)
{
    m_fScale = 1.0f;
    m_nLineCount = 1;
    m_nMaxWidth = -1;
    m_nLineSpacing = 5;
    m_by08 = 4;
    m_dwDefaultColor = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_NORMAL] = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_HOVER] = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_SELECTED] = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_DISABLED] = 0xFFFFFFFF;
    m_dwBackColor = 0;
    m_nTextWidth = 0;
    m_nTextHeight = 0;
    SetFontHandle(nFontHandle);
    if ( nFontHandle )
    {
        SetMaskSlot(SLOT_ALL, 0);
    }
    else
    {
        m_nStyle = 0;
        m_adwMaskSlot[SLOT_NORMAL] = 0;
        m_adwMaskSlot[SLOT_HOVER] = 0;
        m_adwMaskSlot[SLOT_SELECTED] = 0;
        m_adwMaskSlot[SLOT_DISABLED] = 0;
    }
    m_dwUnderline = 0;
}

// 0x8B2CB0
int CGFontTexture::GetFontHeight() const
{
    return m_pFont->pointSize;
}

// 0x8B3040
int CGFontTexture::GetFontVariant()
{
    m_pFont->curStyle = FaceOf(m_nStyle);
    return m_pFont->tm[m_pFont->curStyle].tmHeight;
}

// 0x8B2B70
void CGFontTexture::SetAllColorSlots(DWORD dwColor)
{
    m_adwColorSlot[SLOT_NORMAL] = dwColor;
    m_adwColorSlot[SLOT_HOVER] = dwColor;
    m_adwColorSlot[SLOT_SELECTED] = dwColor;
    m_adwColorSlot[SLOT_DISABLED] = dwColor;
    m_dwDefaultColor = dwColor;
}

// 0x8B2BA0
void CGFontTexture::SetColorSlot(int nSlot, DWORD dwColor)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
        m_adwColorSlot[SLOT_NORMAL] = dwColor;
        m_dwDefaultColor = dwColor;
        break;
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwColorSlot[(BYTE)nSlot] = dwColor;
        break;
    case SLOT_CURRENT:
        m_dwDefaultColor = dwColor;
        break;
    case SLOT_ALL:
        SetColorSlot(SLOT_NORMAL, dwColor);
        SetColorSlot(SLOT_HOVER, dwColor);
        SetColorSlot(SLOT_SELECTED, dwColor);
        SetColorSlot(SLOT_DISABLED, dwColor);
        break;
    }
}

// 0x8B4400
void CGFontTexture::SetMaskSlot(int nSlot, DWORD dwMask)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwMaskSlot[(BYTE)nSlot] = dwMask;
        break;
    case SLOT_CURRENT:
        m_nStyle = dwMask;
        RefreshText();
        break;
    case SLOT_ALL:
        m_nStyle = dwMask;
        SetMaskSlot(SLOT_NORMAL, dwMask);
        SetMaskSlot(SLOT_HOVER, dwMask);
        SetMaskSlot(SLOT_SELECTED, dwMask);
        SetMaskSlot(SLOT_DISABLED, dwMask);
        RefreshText();
        break;
    }
}

// 0x8B44B0
void CGFontTexture::AddMaskSlot(int nSlot, DWORD dwMask)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwMaskSlot[(BYTE)nSlot] |= dwMask;
        break;
    case SLOT_CURRENT:
        m_nStyle |= dwMask;
        RefreshText();
        break;
    case SLOT_ALL:
        AddMaskSlot(SLOT_NORMAL, dwMask);
        AddMaskSlot(SLOT_HOVER, dwMask);
        AddMaskSlot(SLOT_SELECTED, dwMask);
        AddMaskSlot(SLOT_DISABLED, dwMask);
        m_nStyle |= dwMask;
        RefreshText();
        break;
    }
}

// 0x8B4560
void CGFontTexture::ClearMaskSlot(int nSlot, DWORD dwMask)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwMaskSlot[(BYTE)nSlot] &= ~dwMask;
        break;
    case SLOT_CURRENT:   // not in the original (the call did nothing)
        m_nStyle &= ~dwMask;
        RefreshText();
        break;
    case SLOT_ALL:
        ClearMaskSlot(SLOT_NORMAL, dwMask);
        ClearMaskSlot(SLOT_HOVER, dwMask);
        ClearMaskSlot(SLOT_SELECTED, dwMask);
        ClearMaskSlot(SLOT_DISABLED, dwMask);
        m_nStyle &= ~dwMask;
        RefreshText();
        break;
    }
}

// 0x8B2E40
bool CGFontTexture::HasMaskInSlot(int nSlot, DWORD dwMask) const
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        return (dwMask & m_adwMaskSlot[(BYTE)nSlot]) != 0;
    case SLOT_CURRENT:
        return (dwMask & m_nStyle) != 0;
    case SLOT_ALL:
        return HasMaskInSlot(SLOT_NORMAL, dwMask) && HasMaskInSlot(SLOT_HOVER, dwMask)
            && HasMaskInSlot(SLOT_SELECTED, dwMask) && HasMaskInSlot(SLOT_DISABLED, dwMask);
    default:
        return false;
    }
}

// 0x8B4750
void CGFontTexture::SelectState(int nState)
{
    DWORD dwStyle;
    switch ( (char)nState )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_dwDefaultColor = m_adwColorSlot[(char)nState];
        dwStyle = m_adwMaskSlot[(char)nState];
        break;
    default:
        dwStyle = nState;   // quirk: any other value is taken as the style word itself
        break;
    }
    if ( m_nStyle != dwStyle )
    {
        m_nStyle = dwStyle;
        RefreshText();
    }
}

// 0x8B37A0
void CGFontTexture::ClearGlyphs()
{
    m_nTextHeight = 0;
    m_nTextWidth = 0;
    for ( LList<SGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        if ( *it )
            ReleaseGlyph(*it);
    }
    m_listGlyphs.clear();
}

// 0x8B39E0
void CGFontTexture::SetText(const wchar_t* pszText)
{
    ClearGlyphs();
    SNGFont* pFont = m_pFont;
    if ( !pFont )
        return;
    pFont->curStyle = FaceOf(m_nStyle);
    for ( const wchar_t* p = pszText; *p; ++p )
        m_listGlyphs.push_back(AcquireGlyph(pFont, *p));

    SExtent16 extent;
    UpdateTextExtent(&extent);
}

// 0x8B3B60
char CGFontTexture::SetText(const LWString* pText)
{
    SetText(pText->c_str());
    return 1;
}

// 0x8B3AA0
char CGFontTexture::SetTextAnsi(const LString& strText)
{
    LWString strWide;
    MultiToWide(strText.c_str(), &strWide);
    SetText(strWide.c_str());
    return 1;
}

// 0x8B3B90
void CGFontTexture::SetTextFromString(const LString& strText)
{
    if ( strText.empty() )
        return;
    SetFontHandle(g_pMainFrame->GetFontHandle(0));
    SetBackColor(kLabelBackColor);
    SetTextAnsi(strText);
}

// 0x8B3BD0
void CGFontTexture::SetTextWithDefaultFont(const LWString* pText)
{
    if ( pText->empty() )
        return;
    SetFontHandle(g_pMainFrame->GetFontHandle(0));
    SetBackColor(kLabelBackColor);
    SetText(pText);
}

// 0x8B3E50
void CGFontTexture::RefreshText()
{
    LWString strText;
    GetText(&strText);
    SetText(strText.c_str());
}

// 0x8B3C10
void CGFontTexture::GetText(LWString* pOut)
{
    pOut->clear();
    // A character without a glyph (NULL) is skipped, as in the other walks (the original reads
    // through it).
    for ( LList<SGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        if ( *it )
            pOut->append(1, (*it)->wChar);
    }
}

// 0x8B4600
void CGFontTexture::GetTextAnsi(LString* pOut)
{
    LWString strText;
    GetText(&strText);
    WideToMulti(strText.c_str(), pOut);
}

// 0x8B3EF0
const wchar_t* CGFontTexture::LayoutText(const wchar_t* pszText, int bBreakAnywhere)
{
    ClearGlyphs();
    SNGFont* pFont = m_pFont;
    pFont->curStyle = FaceOf(m_nStyle);

    LList<SGFontChar*>::Type::iterator itLastSpace = m_listGlyphs.end();
    const wchar_t* pszAfterSpace = NULL;
    const wchar_t* pszNext = pszText;
    unsigned int nLineWidth = 0;
    for ( wchar_t ch = *pszText; ch; ch = *pszNext )
    {
        SGFontChar* pGlyph = AcquireGlyph(pFont, ch);
        if ( pGlyph )
        {
            const unsigned int nNewWidth = pGlyph->nWidth + pGlyph->nOriginX + nLineWidth;
            // The first glyph of the line always goes in.
            if ( (unsigned int)m_nMaxWidth < nNewWidth && nNewWidth != (unsigned int)pGlyph->nWidth )
            {
                ReleaseGlyph(pGlyph);
                if ( !bBreakAnywhere )
                {
                    // Back to the last space: the glyphs after it go to the next line.
                    if ( itLastSpace != m_listGlyphs.end() )
                    {
                        LList<SGFontChar*>::Type::iterator it = itLastSpace;
                        for ( ++it; it != m_listGlyphs.end(); )
                        {
                            ReleaseGlyph(*it);
                            it = m_listGlyphs.erase(it);
                        }
                    }
                    if ( pszAfterSpace )
                        pszNext = pszAfterSpace;
                }
                break;
            }
            nLineWidth = nNewWidth;
        }
        m_listGlyphs.push_back(pGlyph);
        ++pszNext;
        if ( !bBreakAnywhere && ch == L' ' )
        {
            itLastSpace = --m_listGlyphs.end();
            pszAfterSpace = pszNext;
        }
    }

    SExtent16 extent;
    UpdateTextExtent(&extent);
    return *pszNext ? pszNext : NULL;
}

// 0x8B40C0
const wchar_t* CGFontTexture::SetWrappedText(const wchar_t* pszText)
{
    ClearGlyphs();
    SNGFont* pFont = m_pFont;
    pFont->curStyle = FaceOf(m_nStyle);

    unsigned int nLineWidth = 0;
    int nCount = 0;        // glyphs laid out so far
    int nSpaceIndex = 0;   // the index of the last space (0: none yet)
    const wchar_t* p = pszText;
    for ( wchar_t ch = *p; ch; ch = *p )
    {
        ++p;
        SGFontChar* pGlyph = AcquireGlyph(pFont, ch);
        if ( pGlyph )
        {
            nLineWidth += pGlyph->nWidth + pGlyph->nOriginX;
            if ( ch == L' ' )
                nSpaceIndex = nCount;
            if ( (unsigned int)m_nMaxWidth < nLineWidth && nSpaceIndex )
            {
                // Drop the glyphs from the last space on; the next line starts after that space.
                while ( (int)m_listGlyphs.size() != nSpaceIndex )
                {
                    ReleaseGlyph(m_listGlyphs.back());
                    m_listGlyphs.pop_back();
                }
                ReleaseGlyph(pGlyph);
                const wchar_t* pszNext = &pszText[nSpaceIndex + 1];
                SExtent16 extent;
                UpdateTextExtent(&extent);
                return *pszNext ? pszNext : NULL;
            }
        }
        ++nCount;
        m_listGlyphs.push_back(pGlyph);
    }

    SExtent16 extent;
    UpdateTextExtent(&extent);
    return NULL;
}

// 0x8B47C0
const wchar_t* CGFontTexture::SetTruncatedText(const wchar_t* pszText, int nWidth, int /*nUnused*/)
{
    LWString strText;
    const int nSavedWidth = m_nMaxWidth;
    SetMaxWidth(nWidth);
    const wchar_t* pszRest = LayoutText(pszText, 1);
    GetText(&strText);
    if ( pszRest )
        strText.append(kEllipsis, 3);
    SetMaxWidth(nSavedWidth);
    LayoutText(strText.c_str(), 1);
    return pszRest;
}

// 0x8B2CC0
DWORD CGFontTexture::MeasureGlyph(int nStyle, wchar_t ch)
{
    SNGFont* pFont = m_pFont;
    pFont->curStyle = FaceOf((BYTE)nStyle);
    SGFontChar* pGlyph = AcquireGlyph(pFont, ch);
    if ( !pGlyph )
        return 0;
    const DWORD dwExtent = ((DWORD)pGlyph->nWidth << 16) | (DWORD)pGlyph->tex.GetSlotHeight();
    ReleaseGlyph(pGlyph);
    return dwExtent;
}

// 0x8B3820
CGFontTexture::SExtent16* CGFontTexture::MeasureText(SExtent16* pOut, int nGlyphs)
{
    pOut->cx = 0;
    pOut->cy = 0;
    const int nLineHeight = GetFontHeight();
    unsigned int nLineWidth = 0;
    int nIndex = 0;
    for ( LList<SGFontChar*>::Type::iterator it = m_listGlyphs.begin();
          it != m_listGlyphs.end() && nIndex < nGlyphs; ++it, ++nIndex )
    {
        const SGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        nLineWidth += pGlyph->nWidth + pGlyph->nOriginX;
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            nLineWidth = pGlyph->nWidth;
            pOut->cy += (short)(nLineHeight + m_nLineSpacing);
            pOut->cx = 0;
        }
        if ( pGlyph->wChar == L'\n' )
        {
            nLineWidth = 0;
            pOut->cy += (short)(nLineHeight + m_nLineSpacing);
            pOut->cx = 0;
        }
        else
        {
            pOut->cx += pGlyph->nOriginX + pGlyph->nWidth;
        }
    }
    return pOut;
}

// 0x8B3910
CGFontTexture::SExtent16* CGFontTexture::UpdateTextExtent(SExtent16* pOut)
{
    m_nLineCount = 1;
    m_nTextWidth = 0;
    const short nLineHeight = (short)GetFontHeight();
    m_nTextHeight = m_listGlyphs.empty() ? 0 : (short)(nLineHeight + m_nLineSpacing);

    unsigned int nLineWidth = 0;
    for ( LList<SGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        const SGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        nLineWidth += pGlyph->nOriginX + pGlyph->nWidth;
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            ++m_nLineCount;
            nLineWidth = pGlyph->nWidth;
            m_nTextHeight += (short)(nLineHeight + m_nLineSpacing);
        }
        if ( pGlyph->wChar == L'\n' )
        {
            ++m_nLineCount;
            nLineWidth = 0;
            m_nTextHeight += (short)(nLineHeight + m_nLineSpacing);
        }
        if ( m_nTextWidth <= (int)nLineWidth )
            m_nTextWidth = (short)nLineWidth;
    }
    pOut->cx = (short)nLineWidth;
    pOut->cy = m_nTextHeight;
    return pOut;
}

// 0x8B48B0
void CGFontTexture::DrawTextAt(int x, int y, BYTE byAlpha)
{
    const float fLeft = (float)x - 0.5f;
    float fX = fLeft;
    float fY = (float)y - 0.5f;

    DWORD dwFog;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &dwFog);
    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);

    const DWORD dwColor = ((DWORD)byAlpha << 24) | (m_dwDefaultColor & 0x00FFFFFF);

    // The background box, one pixel around the text.
    if ( m_dwBackColor && m_nTextWidth > 0 )
    {
        g_RStateMgr.SetFVF(kFontFVF);
        const float fRight = fLeft + m_nTextWidth + 1.0f;
        const float fBottom = m_nTextHeight + fY + 1.0f;
        const float fBoxLeft = fLeft - 1.0f;
        const float fBoxTop = fY - 1.0f;
        g_aGFontQuad_EEDDA8[0].x = fBoxLeft;
        g_aGFontQuad_EEDDA8[0].y = fBoxTop;
        g_aGFontQuad_EEDDA8[1].x = fRight;
        g_aGFontQuad_EEDDA8[1].y = fBoxTop;
        g_aGFontQuad_EEDDA8[2].x = fRight;
        g_aGFontQuad_EEDDA8[2].y = fBottom;
        g_aGFontQuad_EEDDA8[3].x = fBoxLeft;
        g_aGFontQuad_EEDDA8[3].y = fBottom;
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwBackColor);
        int nBaseVertex;
        if ( g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, g_aGFontQuad_EEDDA8,
                                                       sizeof(g_aGFontQuad_EEDDA8), &nBaseVertex) )
        {
            IDirect3DVertexBuffer9* pBuffer = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
            g_RStateMgr.m_pDevice->SetStreamSource(0, pBuffer, 0, sizeof(SNGFontVertex));
            g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
        }
    }

    // The glyphs, wrapped as laid out.
    const int nLineHeight = GetFontHeight();
    unsigned int nLineWidth = 0;
    for ( LList<SGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        SGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        const float fWidth = (float)pGlyph->nWidth * m_fScale;
        const int nOrigin = pGlyph->nOriginX;
        nLineWidth += (unsigned int)(__int64)fWidth + nOrigin;
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            nLineWidth = (unsigned int)(__int64)fWidth;
            fX = fLeft;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        if ( pGlyph->wChar == L'\n' )
        {
            fX = fLeft;
            nLineWidth = 0;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        else
        {
            const float fGlyphX = (float)nOrigin + fX;
            pGlyph->Draw(fGlyphX, fY, dwColor, m_nStyle & STYLE_SHADOW, m_fScale);
            if ( m_dwUnderline )
            {
                const int nLineY = (int)(((float)(unsigned int)nLineHeight + fY + (float)(unsigned int)m_nLineSpacing)
                                         * m_fScale);
                DrawScreenLine((int)(fGlyphX * m_fScale), nLineY, (int)((fWidth + fGlyphX) * m_fScale), nLineY,
                               dwColor, g_aGFontQuad_EEDDA8[0].z);
                g_RStateMgr.SetFVF(kFontFVF);
            }
            fX = fWidth + fGlyphX;
        }
    }

    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
}

// 0x8B4260
void CGFontTexture::Render(int x, int y, int nFirst, int nLast)
{
    const float fLeft = (float)x - 0.5f;
    float fX = fLeft;
    float fY = (float)y - 0.5f;

    DWORD dwFog;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &dwFog);
    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);

    const int nLineHeight = GetFontHeight();
    int nIndex = 0;
    unsigned int nLineWidth = 0;
    for ( LList<SGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it, ++nIndex )
    {
        SGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        nLineWidth += pGlyph->nWidth + pGlyph->nOriginX;
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            fX = fLeft;
            nLineWidth = pGlyph->nWidth;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        if ( pGlyph->wChar == L'\n' )
        {
            fX = fLeft;
            nLineWidth = 0;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        else
        {
            if ( nFirst <= nIndex && nIndex < nLast )
                pGlyph->DrawHighlighted(fX, fY, pGlyph->nWidth);
            fX = (float)pGlyph->nWidth + fX;
        }
    }

    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
}

// 0x8B2D30
void CGFontTexture::BuildBackgroundVertices(const D3DXVECTOR3* pScreen, SNGFontVertex* pOut)
{
    for ( int i = 0; i < 4; ++i )
        pOut[i] = g_aGFontQuad_EEDDA8[i];
    const float fLeft = (float)(int)(pScreen->x - (float)(m_nTextWidth / 2)) - 1.5f;
    const float fTop = (float)(int)(pScreen->y - (float)(m_nTextHeight / 2)) - 1.5f;
    pOut[0].x = fLeft;
    pOut[0].y = fTop;
    pOut[3].x = fLeft;
    pOut[3].y = fTop + (float)m_nTextHeight;
}

// 0x8B4D90
void CGFontTexture::RenderBackground(const D3DXVECTOR3* pScreen, BYTE byAlpha)
{
    if ( m_listGlyphs.empty() )
        return;

    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    for ( int i = 0; i < 4; ++i )
        g_aGFontQuad_EEDDA8[i].z = pScreen->z;
    DrawTextAt((int)(pScreen->x - (float)(m_nTextWidth / 2)), (int)(pScreen->y - (float)(m_nTextHeight / 2)),
               byAlpha);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
}
