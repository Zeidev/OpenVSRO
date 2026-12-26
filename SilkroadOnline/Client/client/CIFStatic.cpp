#include "CIFStatic.h"
#include "TextUtil.h"                    // InsertThousandsSeparators (0x8C1350)
#include "CGFontTexture.h"                      // the text board's colour slots
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list
#include <stdio.h>                              // vswprintf_s
#include <stdlib.h>                             // _i64tow
#include "IFDrawHelpers.h"               // RestoreTextureAlphaModes (0x6554C0)

class CObj;

// --- runtime-class records ---
// 0x00EE9720 (registered at 0xD6AFE0): "CIFStatic", sizeof 0x380, base CIFWnd.
SGWndRuntimeClass g_CIFStaticRuntimeClass("CIFStatic", CIFStatic::CreateObject, CIFStatic::DestroyObject,
                                          &g_CIFWndRuntimeClass, sizeof(CIFStatic), 0);
extern SGWndRuntimeClass g_CIFListCtrlRuntimeClass;   // 0x00EE9580  CIFListCtrl


namespace
{
    const DWORD TEXT_COLOR_DEFAULT = 0xFFFFFFFF;    // every colour slot white ...
    const DWORD TEXT_COLOR_SLOT3   = 0xFFB4B4B4;    // ... then slot 3 light grey
    const size_t FORMAT_BUFFER_CHARS = 0x1000;      // SetTextFormatted's stack buffer (wide characters)
}

// 0x64D5F0
CIFStatic::CIFStatic()   // : CIFWnd() (0x654520)
{
    m_dwOverlayColor = 0;
    m_bConsumeMouse = 0;
    FontTexture().SetAllColorSlots(TEXT_COLOR_DEFAULT);
    FontTexture().SetColorSlot(3, TEXT_COLOR_SLOT3);
    // m_fTextLeft .. m_fTextBottom stay uninitialised until the first OnContentChanged.
}

// 0x64D690 (scalar deleting 0x64D920, CTextBoard thunk 0x64D890)
CIFStatic::~CIFStatic()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x64D8B0
CIFStatic* CIFStatic::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStatic));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStatic();
}

// 0x64D5D0
void CIFStatic::DestroyObject(CIFStatic* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStatic();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64D680)
void* CIFStatic::GetClassMetadataAddress()
{
    return &g_CIFStaticRuntimeClass;
}

// slot 1 (0x64D8A0): the dword at record+0x0C (0xEE972C).
INT_PTR CIFStatic::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStaticRuntimeClass.pParent;
}

// slot 10 (0x64D6B0)
char CIFStatic::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x64D940)
int CIFStatic::DispatchEnabledPhases()
{
    CIFWnd::DispatchEnabledPhases();
    if ( !m_fontTexture.m_listGlyphs.empty() )
    {
        unsigned char byAlpha = GetAlpha();   // CTextBoard slot 8
        m_fontTexture.DrawTextAt((int)m_fTextLeft, (int)m_fTextTop, byAlpha);
        RestoreTextureAlphaModes();
    }
    if ( !m_dwOverlayColor )
        return 0;
    return DrawFlatBuffered(m_dwOverlayColor);
}

// slot 19 (0x64D850)
void CIFStatic::OnWndMessage(const MSG* pMsg)
{
    if ( GetParent()->IsKindOf(&g_CIFListCtrlRuntimeClass) )
    {
        GetParent()->OnWndMessage(pMsg);
        return;
    }
    CIFWnd::OnWndMessage(pMsg);
}

// slot 42 (0x64D9B0)
void CIFStatic::OnContentChanged()
{
    const CGFontTexture& font = m_fontTexture;
    if ( font.m_listGlyphs.empty() )
        return;

    RECT rc;
    GetClientAreaRect(&rc);   // {x, y, cx, cy}
    float fLeft   = (float)rc.left;
    float fTop    = (float)rc.top;
    float fRight  = (float)(rc.left + rc.right);
    float fBottom = (float)(rc.top + rc.bottom);
    m_fTextLeft   = fLeft;
    m_fTextTop    = fTop;
    m_fTextRight  = fRight;
    m_fTextBottom = fBottom;

    float fWidth = (float)font.m_nTextWidth;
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

    double dHeight = (double)font.m_nTextHeight;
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

// slot 45 (0x64D810)
char CIFStatic::SetText(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    CIFWnd::SetText(pszText);
    OnContentChanged();
    return 1;
}

// slot 49 (0x64D780)
char CIFStatic::SetTextFormatted(const wchar_t* pszFormat, ...)
{
    if ( !pszFormat )
        return 0;
    wchar_t szBuffer[FORMAT_BUFFER_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, FORMAT_BUFFER_CHARS, pszFormat, args);
    va_end(args);
    CIFWnd::SetText(szBuffer);
    OnContentChanged();
    return 1;
}

// slot 50 (0x64D6C0)
char CIFStatic::SetTextFormattedAlias(const wchar_t* pszFormat, ...)
{
    if ( !pszFormat )
        return 0;
    wchar_t szBuffer[FORMAT_BUFFER_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, FORMAT_BUFFER_CHARS, pszFormat, args);
    va_end(args);
    CIFWnd::SetText(szBuffer);
    OnContentChanged();
    return 1;
}

// slot 51 (0x64D750)
char CIFStatic::SetTextAlias(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    CIFWnd::SetText(pszText);
    OnContentChanged();
    return 1;
}

// 0x64DB50
char CIFStatic::SetNumberText(__int64 nValue, bool bThousandsSeparators)
{
    wchar_t szDigits[64];
    LWString strText(_i64tow(nValue, szDigits, 10));
    if ( bThousandsSeparators )
        InsertThousandsSeparators(&strText, 3);
    return SetText(strText.c_str());   // virtual slot 45
}
