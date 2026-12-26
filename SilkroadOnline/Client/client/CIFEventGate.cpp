#include "CIFEventGate.h"
#include "CIFTextBox.h"
#include "ScriptText.h"                         // ParseDateTime (0x4FAC00)
#include "CGInterface.h"                        // g_pCGInterface (CenterWndOnScreen)
#include "CGFXMainFrame.h"                      // g_pMainFrame (fonts)
#include "CGame.h"                              // g_Game (media pack, media path, server time)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // WideToMulti
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9A08 (registered at 0xD6B8A0): "CIFEventGate", sizeof 0x430, base CIFWnd.
SGWndRuntimeClass g_CIFEventGateRuntimeClass("CIFEventGate",
                                             CIFEventGate::CreateObject,
                                             CIFEventGate::DestroyObject,
                                             &g_CIFWndRuntimeClass,
                                             sizeof(CIFEventGate), 0);

// 0xDA00AC: the CIFEventGate message map (static data of the original).
BEGIN_MSGMAP(CIFEventGate, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFEventGate::OnKeyChar)   // 0x65D070
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFEventGate::OnOkClicked)                      // 0x65D060
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifeventgate.txt";
    const char* const s_szEventFiles[]  =
    {
        "event\\event_interface.txt",          // EVENT_NORMAL
        "event\\pcroom_event_interface.txt",   // EVENT_PCROOM
        "event\\winter_event_interface.txt",   // EVENT_WINTER
    };
    const int   EVENT_FILE_COUNT     = sizeof(s_szEventFiles) / sizeof(s_szEventFiles[0]);
    const int   KEY_ENTER            = 13;
    const int   KEY_ESCAPE           = 27;
    const int   TEXT_ROW_SPACING     = 5;      // text box row height = font height + 5
    const wchar_t CH_QUOTE           = L'"';
    const wchar_t CH_COMMA           = L',';
    const wchar_t CH_ESCAPE          = L'\\';
}

// 0x65D230
CIFEventGate::CIFEventGate()   // : CIFWnd() (0x654520)
{
    m_by36C = 0;
    m_bHasButtonRect = FALSE;
    // The strings start empty; the other settings are left as they are until a file sets them.
}

// 0x65D2E0 (scalar deleting 0x65D450)
CIFEventGate::~CIFEventGate()
{
    // The four strings and ~CIFWnd (0x653720) - implicit.
}

// 0x65D3E0
CIFEventGate* CIFEventGate::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEventGate));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEventGate();
}

// 0x65D010
void CIFEventGate::DestroyObject(CIFEventGate* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEventGate();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65D2B0)
void* CIFEventGate::GetClassMetadataAddress()
{
    return &g_CIFEventGateRuntimeClass;
}

// slot 1 (0x65D2D0): the dword at record+0x0C (0xEE9A14).
INT_PTR CIFEventGate::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEventGateRuntimeClass.pParent;
}

// slot 3 (0x65D030)
void* CIFEventGate::GetSharedDispatchMetadata()
{
    return &g_CIFEventGateMessageMap;
}

// slot 10 (0x65D970)
char CIFEventGate::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pText = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    return 1;
}

// slot 43 (0x65D040)
char CIFEventGate::CloseWindow()
{
    CIFWnd::CloseWindow();
    CGWnd::ScheduleWindowDelete(this);
    return 1;
}

// 0x65D070
int CIFEventGate::OnKeyChar(int nChar, int /*nParam2*/, int /*nParam3*/)
{
    if ( nChar != KEY_ENTER && nChar != KEY_ESCAPE )
        return 0;
    OnOkClicked();
    return 1;
}

// 0x65D060
void CIFEventGate::OnOkClicked()
{
    CloseWindow();
}

// 0x65E710
BOOL CIFEventGate::LoadEventInterface(BYTE nKind)
{
    LString strPath(g_Game.m_settings.strMediaPath, 0, LString::npos);
    if ( nKind >= EVENT_FILE_COUNT )
        return FALSE;
    strPath.append(s_szEventFiles[nKind]);
    if ( !OpenInterfaceFile(strPath.c_str()) )
    {
        CloseWindow();
        return FALSE;
    }
    RefreshTexts();
    return TRUE;
}

// 0x65E4C0
BOOL CIFEventGate::OpenInterfaceFile(const char* pszPath)
{
    IFileManager* pFM = g_Game.m_pMediaFM;   // (the inlined accessor 0x4F9C70)
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;
    const DWORD dwSize = pFM->GetFileSize(hFile, NULL);
    wchar_t* pszText = new wchar_t[(dwSize >> 1) + 1];
    pszText[dwSize >> 1] = 0;
    DWORD dwRead;
    pFM->Read(hFile, pszText, dwSize, &dwRead);
    pFM->Close(hFile);

    // The text after the byte-order mark; the separators { } , and blank.
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText + 1, (int)(dwSize >> 1) - 1);
    STRING_SEPARATORS_W separators;
    separators.Add(L'{', 0);
    separators.Add(L'}', 0);
    separators.Add(L',', 0);
    separators.Add(L' ', 0);
    const BOOL bResult = ReadInterfaceDefinition(&reader, &separators);
    delete[] pszText;
    return bResult;
}

// 0x65D9E0
BOOL CIFEventGate::ReadInterfaceDefinition(CStringLineReaderW* pReader, STRING_SEPARATORS_W* pSeparators)
{
    LWString strKey;
    while ( CStringProcessW* pLine = pReader->NextNonEmptyLine() )
    {
        pLine->ReadToken(&strKey, pSeparators, true, false);
        if ( strKey == L"Open" )
        {
            pLine->SkipTo(CH_QUOTE, true);
            const int bOpen = pLine->ReadInt(NULL, true);
            pLine->SkipTo(CH_QUOTE, true);
            if ( !bOpen )
                return FALSE;
        }
        else if ( strKey == L"BeginTime" )
        {
            __time32_t tBegin = 0;
            if ( ParseDateTime(pLine, &tBegin) == 1 && g_Game.HasServerTimeBase()
                 && g_Game.GetCurrentServerTimeT() < tBegin )
                return FALSE;
        }
        else if ( strKey == L"EndTime" )
        {
            __time32_t tEnd = 0;
            if ( ParseDateTime(pLine, &tEnd) == 1 && g_Game.HasServerTimeBase()
                 && g_Game.GetCurrentServerTimeT() > tEnd )
                return FALSE;
        }
        else if ( strKey == L"TitleFont" )
            m_nTitleFont = ReadQuotedInteger(pLine);
        else if ( strKey == L"TitleColor" )
            m_dwTitleColor = ReadQuotedColor(pLine);
        else if ( strKey == L"TitleSize" )
        {
            const POINT pt = ReadQuotedIntegerPair(pLine);
            m_sizeTitle.cx = pt.x;
            m_sizeTitle.cy = pt.y;
        }
        else if ( strKey == L"TitlePosition" )
            m_ptTitle = ReadQuotedIntegerPair(pLine);
        else if ( strKey == L"TitleString" )
            m_strTitle = ReadQuotedEscapedText(pLine);
        else if ( strKey == L"TitleStringCode" )
            m_strTitle = g_TextStringManager.GetText(ReadQuotedEscapedText(pLine))->c_str();
        else if ( strKey == L"TextFont" )
            m_nTextFont = ReadQuotedInteger(pLine);
        else if ( strKey == L"TextColor" )
            m_dwTextColor = ReadQuotedColor(pLine);
        else if ( strKey == L"TextSize" )
        {
            const POINT pt = ReadQuotedIntegerPair(pLine);
            m_sizeText.cx = pt.x;
            m_sizeText.cy = pt.y;
        }
        else if ( strKey == L"TextPosition" )
            m_ptText = ReadQuotedIntegerPair(pLine);
        else if ( strKey == L"TextMargin" )
            m_nTextMargin = ReadQuotedInteger(pLine);
        else if ( strKey == L"TextString" )
            m_strText = ReadQuotedEscapedText(pLine);
        else if ( strKey == L"TextStringCode" )
            m_strText = g_TextStringManager.GetText(ReadQuotedEscapedText(pLine))->c_str();
        else if ( strKey == L"PicBG" )
            WideToMulti(ReadQuotedEscapedText(pLine).c_str(), &m_strBackground);
        else if ( strKey == L"PicButton" )
            WideToMulti(ReadQuotedEscapedText(pLine).c_str(), &m_strButtonTexture);
        else if ( strKey == L"ButtonPosition" )
        {
            m_rcButton = ReadQuotedIntegerQuad(pLine);
            m_bHasButtonRect = TRUE;
        }
    }
    return TRUE;
}

// 0x65D470
void CIFEventGate::RefreshTexts()
{
    CIFWnd* pBackground = m_resource.FindValueByKey(CONTROL_BACKGROUND, true);
    pBackground->SetPrimaryTextureName(m_strBackground, 0, 0);
    CIFWnd* pOk = m_resource.FindValueByKey(CONTROL_OK, true);
    pOk->SetPrimaryTextureName(m_strButtonTexture, 0, 0);
    if ( m_bHasButtonRect )
    {
        m_resource.FindValueByKey(CONTROL_OK, true)->MoveTo(m_rcButton.left, m_rcButton.top);
        m_resource.FindValueByKey(CONTROL_OK, true)->SetExtentAlias(m_rcButton.right, m_rcButton.bottom);
    }

    // The title: its font, wrap width (the label's width), colour and bold style; the label sized
    // to the text's height.
    RECT rc;
    m_pTitle->GetRect(&rc);
    CGFontTexture& title = m_pTitle->FontTexture();
    title.SetFontHandle(g_pMainFrame->GetFontHandle(m_nTitleFont));
    title.SetMaxWidth(rc.right);
    title.SetAllColorSlots(m_dwTitleColor);
    title.ClearMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
    title.AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
    m_pTitle->MoveToAlias(m_ptTitle.x, m_ptTitle.y);
    m_pTitle->SetText(m_strTitle.c_str());
    m_pTitle->SetExtentAlias(rc.right, title.GetTextHeight() + 1);

    // The text: its font, wrap width and colour (the box's style without the shadow).
    m_pText->GetRect(&rc);
    CGFontTexture& text = m_pText->FontTexture();
    text.SetFontHandle(g_pMainFrame->GetFontHandle(m_nTextFont));
    m_pText->SetTrimWrappedLines(1);
    text.SetMaxWidth(rc.right);
    const DWORD dwStyle = text.m_nStyle;
    m_pText->MoveToAlias(m_ptText.x, m_ptText.y);
    m_pText->SetRowHeight(text.GetFontHeight() + TEXT_ROW_SPACING);
    m_pText->SetTextColored(m_strText, 0, m_dwTextColor, dwStyle & ~CGFontTexture::STYLE_SHADOW);
    m_pText->SetExtentAlias(rc.right, text.GetTextHeight() + 1);

    g_pCGInterface->CenterWndOnScreen(this, 0);
}

// 0x65D090
int CIFEventGate::ReadQuotedInteger(CStringProcessW* pLine)
{
    pLine->SkipTo(CH_QUOTE, true);
    const int nValue = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_QUOTE, true);
    return nValue;
}

// 0x65D0C0
DWORD CIFEventGate::ReadQuotedColor(CStringProcessW* pLine)
{
    pLine->SkipTo(CH_QUOTE, true);
    const int nAlpha = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    const BYTE byRed = (BYTE)pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    const BYTE byGreen = (BYTE)pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    const BYTE byBlue = (BYTE)pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_QUOTE, true);
    return ((DWORD)nAlpha << 24) | ((DWORD)byRed << 16) | ((DWORD)byGreen << 8) | byBlue;
}

// 0x65D160
POINT CIFEventGate::ReadQuotedIntegerPair(CStringProcessW* pLine)
{
    POINT pt;
    pLine->SkipTo(CH_QUOTE, true);
    pt.x = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    pt.y = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_QUOTE, true);
    return pt;
}

// 0x65D1B0
RECT CIFEventGate::ReadQuotedIntegerQuad(CStringProcessW* pLine)
{
    RECT rc;
    pLine->SkipTo(CH_QUOTE, true);
    rc.left = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    rc.top = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    rc.right = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_COMMA, true);
    rc.bottom = pLine->ReadInt(NULL, true);
    pLine->SkipTo(CH_QUOTE, true);
    return rc;
}

// 0x65D770
LWString CIFEventGate::ReadQuotedEscapedText(CStringProcessW* pLine)
{
    // The characters up to the closing quote.
    pLine->SkipTo(CH_QUOTE, true);
    STRING_SEPARATORS_W quote;
    quote.Add(CH_QUOTE, 0);
    LWString strRaw;
    pLine->ReadToken(&strRaw, &quote, true, false);

    LWString strText;
    bool bEscaped = false;
    for ( const wchar_t* pch = strRaw.c_str(); *pch; ++pch )
    {
        if ( bEscaped )
        {
            switch ( *pch )
            {
            case L'"':                strText.append(1, L'"');  break;
            case L'N': case L'n':     strText.append(1, L'\n'); break;
            case L'R': case L'r':     strText.append(1, L'\r'); break;
            case L'T': case L't':     strText.append(1, L'\t'); break;
            case L'\\':               strText.append(1, L'\\'); break;
            default:                  break;   // dropped
            }
            bEscaped = false;
        }
        else if ( *pch == CH_ESCAPE )
            bEscaped = true;
        else
            strText.append(1, *pch);
    }
    return strText;
}
