#include "CNIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list
#include <stdio.h>                              // vswprintf_s

// --- runtime-class record ---
// 0x0115E090 (registered at 0xD64A30): "CNIFStatic", sizeof 0x368, base CNIFWnd.
SGWndRuntimeClass g_CNIFStaticRuntimeClass("CNIFStatic", CNIFStatic::CreateObject, CNIFStatic::DestroyObject,
                                           &g_CNIFWndRuntimeClass, sizeof(CNIFStatic), 0);

// 0x0111A000: text width above which an expanded (hovered) label is right-aligned. The data holds -1
// and its only writer (0x4977D0, which also sets 0x111A004) is dead, so every expanded text is
// right-aligned. (The unreferenced 0x482610 compares a label's text width against it too.)
int g_nNIFStaticExpandAlignWidth = -1;          // 0x0111A000

namespace
{
    // Command ids of the interface (CGWnd message numbering).
    const UINT MSG_HOVER_ENTER = 0x4009;   // CGWnd::SetHoverWindow -> new hover window
    const UINT MSG_HOVER_LEAVE = 0x400A;   // CGWnd::SetHoverWindow -> previous hover window

    const DWORD  TEXT_COLOR_DEFAULT  = 0xFFFFFFFF;  // normal / current font colour
    const size_t FORMAT_BUFFER_CHARS = 0x1000;      // SetTextFormatted's stack buffer (wide characters)

    const int ALIGN_LEFT  = 0;                      // text-board layout value 1 (horizontal)
    const int ALIGN_RIGHT = 2;
}

// 0x481F20
CNIFStatic::CNIFStatic()   // : CNIFWnd() (0x46C3D0)
{
    m_dwOverlayColor = 0;
    m_bConsumeMouse = 0;
    m_dw94 = 0xFFFFFFFF;
    m_font.SetColorSlot(CNGFontTexture::SLOT_NORMAL, TEXT_COLOR_DEFAULT);
    m_nSavedHAlign = m_layoutValue1;
    m_nClipMode = 0;
    m_bExpanded = 0;
    // m_fTextLeft .. m_fTextBottom stay uninitialised until the first OnContentChanged.
}

// 0x481FF0 (scalar deleting 0x481FC0, CNIFTextBoard thunk 0x482630)
CNIFStatic::~CNIFStatic()
{
    // ~CNIFWnd (0x46C690) - implicit.
}

// 0x481E90
CNIFStatic* CNIFStatic::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFStatic));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFStatic();
}

// 0x481F00
void CNIFStatic::DestroyObject(CNIFStatic* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFStatic();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x481E70)
void* CNIFStatic::GetClassMetadataAddress()
{
    return &g_CNIFStaticRuntimeClass;
}

// slot 1 (0x481E80): the dword at record+0x0C (0x115E09C).
INT_PTR CNIFStatic::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFStaticRuntimeClass.pParent;
}

// slot 10 (0x482010)
char CNIFStatic::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x482020)
int CNIFStatic::DispatchEnabledPhases()
{
    CNIFWnd::DispatchEnabledPhases();
    if ( m_font.HasText() )
    {
        unsigned char byAlpha = GetAlpha();   // CNIFTextBoard slot 8
        m_font.DrawTextAt((int)m_fTextLeft, (int)m_fTextTop, byAlpha);
        RestoreTextRenderState();
    }
    if ( m_dwOverlayColor )
        RenderOverlay(m_dwOverlayColor);
    return 0;
}

// secondary slot 4 (0x482400)
void CNIFStatic::DrawText()
{
    if ( m_font.HasText() )
    {
        unsigned char byAlpha = GetAlpha();   // virtual slot 8
        m_font.DrawTextAt((int)m_fTextLeft, (int)m_fTextTop, byAlpha);
    }
}

// slot 19 (0x4824D0)
void CNIFStatic::OnWndMessage(const MSG* pMsg)
{
    CNIFWnd::OnWndMessage(pMsg);
    if ( !m_nClipMode )
        return;

    if ( pMsg->message == MSG_HOVER_ENTER )
    {
        // Re-clip the shown text; when it had to be cut, show it whole in front of the other windows.
        if ( SetTextAndClip(m_text.c_str(), m_nClipMode) )
            return;
        m_nSavedHAlign = m_layoutValue1;
        m_bExpanded = 1;
        RequestTailReorder();
        CNIFWnd::SetText(m_text.c_str());
        if ( (m_dwStyle & STYLE_TOOLTIP) || m_font.m_nTextWidth > g_nNIFStaticExpandAlignWidth )
            SetLayoutValue1(ALIGN_RIGHT);
        else
            SetLayoutValue1(ALIGN_LEFT);
        m_font.m_dwBackColor = HOVER_BACKGROUND_COLOR;
        m_font.m_bWideBackBox = 1;
    }
    else if ( pMsg->message == MSG_HOVER_LEAVE )
    {
        m_bExpanded = 0;
        SetLayoutValue1(m_nSavedHAlign);
        SetTextAndClip(m_text.c_str(), m_nClipMode);
        m_font.m_dwBackColor = 0;
        m_font.m_bWideBackBox = 0;
    }
}

// slot 21 (0x482490)
int CNIFStatic::SetExtentAlias(int cx, int cy)
{
    // CNIFWnd's body inlined: CGWndBase resize, RebuildGeometry (virtual), LayoutBorderWindows.
    int nResult = CNIFWnd::SetExtentAlias(cx, cy);
    OnContentChanged();
    return nResult;
}

// slot 38 (0x482460)
void CNIFStatic::MoveTo(int x, int y)
{
    SetPosition(x, y);   // through the CGWndBase::OffsetWindowPosition forwarder 0xB90D90
    RebuildGeometry();
    OnContentChanged();
}

// slot 39 (0x482440)
void CNIFStatic::MoveToAlias(int x, int y)
{
    MoveTo(x, y);
}

// slot 42 (0x4820B0)
void CNIFStatic::OnContentChanged()
{
    if ( !m_font.HasText() )
        return;

    RECT rc;
    GetContentRectangle(&rc);   // {x, y, cx, cy} inside the margins (inlined in the original)
    float fLeft   = (float)rc.left;
    float fTop    = (float)rc.top;
    float fRight  = (float)(rc.left + rc.right);
    float fBottom = (float)(rc.top + rc.bottom);
    m_fTextLeft   = fLeft;
    m_fTextTop    = fTop;
    m_fTextRight  = fRight;
    m_fTextBottom = fBottom;

    float fWidth = (float)m_font.m_nTextWidth;
    switch ( m_layoutValue1 )   // horizontal
    {
    case 0:   // left
        m_fTextRight = fLeft + fWidth;
        break;
    case 1:   // centre
        m_fTextLeft = (float)(fLeft + (fRight - fLeft - fWidth) * 0.5);
        m_fTextRight = fWidth + m_fTextLeft;
        break;
    case 2:   // right
        m_fTextLeft = fRight - fWidth;
        break;
    }

    double dHeight = (double)m_font.m_nTextHeight;
    switch ( m_layoutValue2 )   // vertical
    {
    case 0:   // top
        m_fTextBottom = (float)(fTop + dHeight);
        break;
    case 1:   // centre
        m_fTextTop = (float)(0.5 * (fTop + fBottom - dHeight));
        m_fTextBottom = (float)(dHeight + m_fTextTop);
        break;
    case 2:   // bottom
        m_fTextTop = (float)(fBottom - dHeight);
        break;
    }
}

// slot 47 (0x482280)
char CNIFStatic::SetText(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    SetTextAndClip(pszText, m_nClipMode);
    OnContentChanged();
    return 1;
}

// slot 50 (0x4822C0)
char CNIFStatic::SetTextFormatted(const wchar_t* pszFormat, ...)
{
    if ( !pszFormat )
        return 0;
    wchar_t szBuffer[FORMAT_BUFFER_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, FORMAT_BUFFER_CHARS, pszFormat, args);
    va_end(args);
    SetTextAndClip(szBuffer, m_nClipMode);
    OnContentChanged();
    return 1;
}

// 0x482360
int CNIFStatic::SetTextAndClip(const wchar_t* pszText, int nClipMode)
{
    CNIFWnd::SetText(pszText);
    if ( nClipMode != CLIP_ELLIPSIS || m_bExpanded )
        return 1;

    SIZE size;
    GetSize(&size);
    m_nSavedHAlign = m_layoutValue1;
    if ( !size.cx || m_font.m_nTextWidth <= size.cx )
        return 1;

    // Re-lay the text out cut to the label width with an ellipsis (the last argument is the clip mode).
    const wchar_t* pszCut = m_font.SetTruncatedText(pszText, size.cx, 1, m_nClipMode);
    if ( !pszCut || !*pszCut )
        return 1;
    OnContentChanged();
    return 0;
}
