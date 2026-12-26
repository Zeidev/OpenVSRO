#include "CIFTextBox.h"
#include "CGFontTexture.h"                      // the window's text layout, the rows' laid-out texts
#include "CGame.h"                              // g_Game.m_settings (the layout option)
#include "StringConvert.h"                      // MultiToWide
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // vswprintf_s
#include <stdarg.h>                             // va_list
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EE9760 (registered at 0xD6B020): "CIFTextBox", sizeof 0x3E0, base CIFListCtrl.
SGWndRuntimeClass g_CIFTextBoxRuntimeClass("CIFTextBox", CIFTextBox::CreateObject, CIFTextBox::DestroyObject,
                                           &g_CIFListCtrlRuntimeClass, sizeof(CIFTextBox), 0);

// 0xD9E310: the CIFTextBox message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB68D8}: message 5 ->
// RefreshStoredText (0x64F570), filled by the dynamic initializer 0xD6B050 and walked by the unported
// dispatcher.
BEGIN_MSGMAP(CIFTextBox, CIFWnd)
    MSGMAP_ENTRY(0x5, 0x0, 0, 0, MSGSIG_V_WPARAM_POINT, CIFTextBox::RefreshStoredText)   // 0x64F570
END_MSGMAP()

namespace
{
    const size_t FORMAT_BUFFER_CHARS   = 0x400;       // SetTextFormatted's stack buffer (wide characters)
    const int    kUnboundedWidth       = 0x7FFFFFFF;  // the wrap width without m_bWrapToWidth
    const int    kIndentPixels         = 20;          // the indent of a wrapped continuation line
    const DWORD  kDisabledTextColor    = 0xFFB4B4B4;  // the rows' colour slot 3
    const DWORD  kSetTextMaskValue     = 1;           // SetText's state slot 5 value

    enum
    {
        COLOR_SLOT_NORMAL   = 0,
        COLOR_SLOT_HOVER    = 1,
        COLOR_SLOT_SELECTED = 2,
        COLOR_SLOT_DISABLED = 3,
        MASK_SLOT_STATE     = 5,
    };
}

// 0x64F260
CIFTextBox::CIFTextBox()   // : CIFListCtrl() (0x639680); m_lines empty
{
    m_byInputOption = 1;
    m_bWrapToWidth = 1;
    m_bTrimWrappedLines = 0;
    m_bIndentWrappedLines = 0;
    m_bySelectionOption = 0;
    m_byTextFlag = 0;
}

// 0x64F110 (scalar deleting 0x64F300, CTextBoard thunk 0x64F170)
CIFTextBox::~CIFTextBox()
{
    // m_lines, then ~CIFListCtrl (0x63AC60) - implicit.
}

// 0x64F500
CIFTextBox* CIFTextBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTextBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTextBox();
}

// 0x64E2C0
void CIFTextBox::DestroyObject(CIFTextBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTextBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64F160)
void* CIFTextBox::GetClassMetadataAddress()
{
    return &g_CIFTextBoxRuntimeClass;
}

// slot 1 (0x64F180): the dword at record+0x0C (0xEE976C).
INT_PTR CIFTextBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTextBoxRuntimeClass.pParent;
}

// slot 3 (0x64E2E0)
void* CIFTextBox::GetSharedDispatchMetadata()
{
    return &g_CIFTextBoxMessageMap;
}

// slot 10 (0x64F190)
char CIFTextBox::OnCreate(int /*nParam*/)
{
    Clear();
    return 1;
}

// slot 21 (0x64E320)
int CIFTextBox::SetExtentAlias(int cx, int cy)
{
    CIFWnd::SetExtentAlias(cx, cy);
    UpdateScrollBar(0);
    // The original returns what UpdateScrollBar left in EAX; slot 21 stays int for the CGWndBase
    // family, whose other overrides pass the base's result on.
    return 0;
}

// slot 22 (0x64E2F0)
int CIFTextBox::SetExtent(int cx, int cy)
{
    SetExtentAlias(cx, cy);
    UpdateScrollBar(0);
    return 0;
}

// slot 45 (0x64FA30)
char CIFTextBox::SetText(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    LWString strText(pszText);
    if ( !strText.empty() )
        SetTextColored(strText, 0, FontTexture().m_dwDefaultColor, kSetTextMaskValue);
    return 1;
}

// slot 50 (0x64E360)
void CIFTextBox::VirtualHook50(int /*nParam1*/, int /*nParam2*/, int /*nParam3*/, int /*nParam4*/)
{
}

// slot 51 (0x64FB10)
char CIFTextBox::SetTextFormatted(const wchar_t* pszFormat, ...)
{
    if ( !pszFormat )
        return 0;
    wchar_t szBuffer[FORMAT_BUFFER_CHARS];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, FORMAT_BUFFER_CHARS, pszFormat, args);
    va_end(args);
    CIFTextBox::SetText(szBuffer);
    return 1;
}

// 0x64EE40
char CIFTextBox::Clear()
{
    DeleteAllItems();
    m_lines.clear();
    return 1;
}

// 0x64F570
int CIFTextBox::RefreshStoredText(int /*nParam1*/, int /*nParam2*/, int /*nParam3*/)
{
    DeleteAllItems();
    for ( LList<SIFTextBoxLine>::Type::iterator it = m_lines.begin(); it != m_lines.end(); ++it )
        AppendWrappedLine(&*it);
    return 0;
}

// The common tail of AddTextW (0x64F8A0) and AddTextA (0x64F660).
char CIFTextBox::StoreAndAppendLine(const SIFTextBoxLine& line)
{
    m_lines.push_back(line);
    if ( m_lines.size() > (size_t)m_nMaxItems )
        m_lines.erase(m_lines.begin());
    return AppendWrappedLine(&line);
}

// 0x64F8A0
char CIFTextBox::AddTextW(const LWString& strText, DWORD_PTR dwData, DWORD dwColor, DWORD dwHoverColor,
                          DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue)
{
    SIFTextBoxLine line;
    line.strText.assign(strText, 0, LWString::npos);
    line.dwData = dwData;
    line.dwColor = dwColor;
    line.dwMaskValue = dwMaskValue;
    line.dwHoverColor = dwHoverColor;
    line.dwSelectedColor = dwSelectedColor;
    line.dw30 = dw30;
    return StoreAndAppendLine(line);
}

// 0x64F660
char CIFTextBox::AddTextA(const LString& strText, DWORD dwData, DWORD dwColor, DWORD dwHoverColor,
                          DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue)
{
    SIFTextBoxLine line;
    MultiToWide(strText.c_str(), &line.strText);
    line.dwData = dwData;
    line.dwColor = dwColor;
    line.dwMaskValue = dwMaskValue;
    line.dwHoverColor = dwHoverColor;
    line.dwSelectedColor = dwSelectedColor;
    line.dw30 = dw30;
    return StoreAndAppendLine(line);
}

// 0x64F9D0
char CIFTextBox::SetTextStyled(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwHoverColor,
                               DWORD dwSelectedColor, DWORD dw30, DWORD dwMaskValue)
{
    Clear();
    AddTextW(strText, dwData, dwColor, dwHoverColor, dwSelectedColor, dw30, dwMaskValue);
    return 1;
}

// 0x64FA10
char CIFTextBox::SetTextColored(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwMaskValue)
{
    return SetTextStyled(strText, dwData, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// 0x64E930
char CIFTextBox::AppendWrappedLine(const SIFTextBoxLine* pLine)
{
    CGFontTexture& font = FontTexture();
    font.ClearGlyphs();
    font.SetMaskSlot(MASK_SLOT_STATE, pLine->dwMaskValue);

    const int nWidth = m_bWrapToWidth ? m_nExtentX : kUnboundedWidth;
    font.SetMaxWidth(nWidth);
    // The indent: as many spaces as make up 20 pixels (at least one).
    const int nSpaceWidth = (int)(font.MeasureGlyph(font.m_nStyle, L' ') >> 16);
    int nIndentSpaces = kIndentPixels / nSpaceWidth;
    if ( nIndentSpaces < 1 )
        nIndentSpaces = 1;

    const wchar_t* pszSource = pLine->strText.c_str();
    LWString strSourceLine;
    while ( pszSource )
    {
        // One source line: up to a line break or the end of the text.
        strSourceLine.clear();
        for ( ;; )
        {
            wchar_t ch = *pszSource++;
            if ( ch == L'\0' )
            {
                pszSource = NULL;
                break;
            }
            if ( ch == L'\n' )
                break;
            if ( ch == L'\r' )
                continue;
            if ( ch == L'\\' )
            {
                if ( *pszSource == L'n' )
                {
                    ++pszSource;
                    break;
                }
                if ( *pszSource == L'\n' )
                    ++pszSource;
                continue;
            }
            strSourceLine.append(1, ch);
        }

        // Its rows: the first starts a row group; the next ones are its wrapped continuation.
        bool bFirstRow = true;
        const wchar_t* pszRow = strSourceLine.c_str();
        for ( ;; )
        {
            LWString strRow;
            if ( m_bTrimWrappedLines && !bFirstRow )
            {
                while ( *pszRow == L' ' )
                    ++pszRow;
            }

            const wchar_t* pszRest;
            if ( m_bIndentWrappedLines && !bFirstRow )
            {
                font.SetMaxWidth(nWidth - nSpaceWidth * nIndentSpaces);
                pszRest = font.LayoutText(pszRow, g_Game.m_settings.by12C);
                font.GetText(&strRow);
                for ( int i = 0; i < nIndentSpaces; ++i )
                    strRow.insert(strRow.begin(), L' ');
            }
            else
            {
                font.SetMaxWidth(nWidth);
                pszRest = font.LayoutText(pszRow, g_Game.m_settings.by12C);
                font.GetText(&strRow);
            }

            SIFListItem item;
            item.CreateText(m_fontContextHandle, pLine->dwColor, strRow, pLine->dwMaskValue);
            item.dwData = pLine->dwData;
            item.byId = bFirstRow ? SIFListItem::ID_GROUP_START : 0;
            item.pFont->SetColorSlot(COLOR_SLOT_NORMAL, pLine->dwColor);
            item.pFont->SetColorSlot(COLOR_SLOT_HOVER, pLine->dwHoverColor);
            item.pFont->SetColorSlot(COLOR_SLOT_SELECTED, pLine->dwSelectedColor);
            item.pFont->SetColorSlot(COLOR_SLOT_DISABLED, kDisabledTextColor);
            InsertItem(-1, &item);

            bFirstRow = false;
            if ( !pszRest )
                break;
            pszRow = pszRest;
        }
    }
    return 1;
}
