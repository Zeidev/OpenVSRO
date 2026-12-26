#include "CIFMallNotifyWnd.h"
#include "CGInterface.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGame.h"                              // g_Game (the media file manager, the media path), GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <wchar.h>                              // wcscmp
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC4E8 (registered at 0xD72780): "CIFMallNotifyWnd", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFMallNotifyWndRuntimeClass("CIFMallNotifyWnd",
                                                 CIFMallNotifyWnd::CreateObject,
                                                 CIFMallNotifyWnd::DestroyObject,
                                                 &g_CIFWndRuntimeClass,
                                                 sizeof(CIFMallNotifyWnd), 0);

// 0xDCB088: the CIFMallNotifyWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFMallNotifyWnd, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CIFMallNotifyWnd::OnOpenItemMallClicked)   // 0x7D16C0
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFMallNotifyWnd::OnCloseClicked)          // 0x7D16D0
END_MSGMAP()

namespace
{
    const char* const s_szLayout       = "resinfo\\ifmallnotifywnd.txt";
    const char* const s_szNoticeFile   = "event\\mall_notify.txt";

    enum
    {
        CONTROL_DRAG_BAND_RECT = 1,      // the rectangle of the drag band
        CONTROL_TEXT           = 3,      // the notice text
        CONTROL_DRAG_BAND      = 10,     // the drag band created over control 1's rectangle
        WINDOW_WIDTH           = 232,
        WINDOW_HEIGHT          = 188,
        MARGIN_RIGHT           = 235,    // the window sits this far from the right screen edge ...
        MARGIN_BOTTOM          = 280     // ... and this far from the bottom
    };
}

// 0x7D1710
CIFMallNotifyWnd::CIFMallNotifyWnd()   // : CIFWnd() (0x654520)
{
    m_pText = NULL;
}

// 0x7D1780 (scalar deleting 0x7D1850): m_wstrNotice is freed, then ~CIFWnd (0x653720).
CIFMallNotifyWnd::~CIFMallNotifyWnd()
{
}

// 0x7D17E0
CIFMallNotifyWnd* CIFMallNotifyWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMallNotifyWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMallNotifyWnd();
}

// 0x7D1670
void CIFMallNotifyWnd::DestroyObject(CIFMallNotifyWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMallNotifyWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D1750)
void* CIFMallNotifyWnd::GetClassMetadataAddress()
{
    return &g_CIFMallNotifyWndRuntimeClass;
}

// slot 1 (0x7D1770): the dword at record+0x0C (0xEEC4F4).
INT_PTR CIFMallNotifyWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMallNotifyWndRuntimeClass.pParent;
}

// slot 3 (0x7D1690)
void* CIFMallNotifyWnd::GetSharedDispatchMetadata()
{
    return &g_CIFMallNotifyWndMessageMap;
}

// slot 43 (0x7D16A0)
char CIFMallNotifyWnd::CloseWindow()
{
    CIFWnd::CloseWindow();
    CGWnd::ScheduleWindowDelete(this);
    return 1;
}

// slot 10 (0x7D20B0): CIFWnd's OnCreate is not called.
char CIFMallNotifyWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetExtentAlias(WINDOW_WIDTH, WINDOW_HEIGHT);

    RECT rcControl;
    m_pText = m_resource.FindValueByKey(CONTROL_TEXT, true);
    m_pText->GetRect(&rcControl);
    m_resource.FindValueByKey(CONTROL_DRAG_BAND_RECT, true)->GetRect(&rcControl);

    CIFDragableArea* pDragBand = static_cast<CIFDragableArea*>(
        CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcControl, CONTROL_DRAG_BAND, 0));
    pDragBand->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    pDragBand->SetExtentAlias(rcControl.right, rcControl.bottom);
    pDragBand->SetLayoutValue1(1);
    pDragBand->SetLayoutValue2(0);

    const LString strPath = g_Game.m_settings.strMediaPath + s_szNoticeFile;
    if ( !LoadNotificationText(strPath.c_str(), m_pText) )
    {
        CloseWindow();
        return 0;
    }
    MoveTo(GetCurrentDisplayConfig()->nScreenWidth - MARGIN_RIGHT,
           GetCurrentDisplayConfig()->nScreenHeight - MARGIN_BOTTOM);
    return 1;
}

// 0x7D16E0
int CIFMallNotifyWnd::ReadQuotedInteger(CStringProcessW* pLine)
{
    pLine->SkipTo(L'"', true);
    const int nValue = pLine->ReadInt(NULL, true);
    pLine->SkipTo(L'"', true);
    return nValue;
}

// 0x7D1870
bool CIFMallNotifyWnd::DecodeTextEscapes(const LWString& strSource)
{
    const wchar_t* pChar = strSource.c_str();
    for ( wchar_t ch = *pChar; ch != 0; ++pChar )
    {
        if ( ch == L'\\' )
        {
            do
                ++pChar;
            while ( *pChar == L'\\' );
            switch ( *pChar )
            {
            case L'N':
            case L'n':
                m_wstrNotice.append(1, L'\n');
                break;
            case L'T':
            case L't':
                m_wstrNotice.append(1, L'\t');
                break;
            default:
                break;
            }
        }
        else
        {
            m_wstrNotice.append(1, ch);
        }
        // A text ending in a backslash leaves pChar on the terminator: the text ends there (the
        // original reads and steps past it).
        if ( !*pChar )
            break;
        ch = pChar[1];
    }
    return !m_wstrNotice.empty();
}

// 0x7D1920
bool CIFMallNotifyWnd::LoadNotificationText(const char* pszPath, CIFWnd* pText)
{
    IFileManager* pFM = g_Game.m_pMediaFM;
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    if ( hFile == INVALID_HANDLE_VALUE )
        return false;
    const DWORD dwSize = pFM->GetFileSize(hFile, NULL);                 // slot 35
    const DWORD nChars = dwSize >> 1;                                   // UTF-16LE
    // operator new maps to the CRT malloc in this build, so the matching release below is free().
    wchar_t* pBuf = (wchar_t*)::operator new(2 * (nChars + 1));
    pBuf[nChars] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pBuf, dwSize, &dwRead);                            // slot 18
    pFM->Close(hFile);                                                  // slot 17

    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pBuf + 1, (int)nChars - 1);                           // skip the UTF-16 BOM
    STRING_SEPARATORS_W keySeparators;
    keySeparators.AddSeparator(L'{').AddSeparator(L'}').AddSeparator(L',').AddSeparator(L' ');
    LWString strKey;
    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strKey, &keySeparators, true, false);
        const wchar_t* pszKey = strKey.c_str();
        if ( !wcscmp(pszKey, L"Open") )
        {
            // `Open "n"`: 0 means no notice today.
            pLine->SkipTo(L'"', true);
            const int nOpen = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            if ( !nOpen )
            {
                free(pBuf);
                return false;
            }
        }
        if ( !wcscmp(pszKey, L"TextFont") )
        {
            pText->FontTexture().SetFontHandle(g_pMainFrame->GetFontHandle(ReadQuotedInteger(pLine)));
        }
        else if ( !wcscmp(pszKey, L"TextColor") )
        {
            // `TextColor "c1, c2, c3, c4"`: four components, packed high to low into the colour
            pLine->SkipTo(L'"', true);
            const int nHighest = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            const BYTE byComponent2 = (BYTE)pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            const BYTE byComponent3 = (BYTE)pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            const BYTE byLowest = (BYTE)pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            pText->FontTexture().SetAllColorSlots((((((nHighest << 8) | byComponent2) << 8) | byComponent3) << 8) | byLowest);
        }
        else if ( !wcscmp(pszKey, L"TextPosition") )
        {
            // `TextPosition "x, y"`
            pLine->SkipTo(L'"', true);
            const int nX = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            const int nY = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            pText->MoveToAlias(nX, nY);
        }
        else if ( !wcscmp(pszKey, L"TextMargin") )
        {
            pText->FontTexture().SetLineSpacing(ReadQuotedInteger(pLine));
        }
        else if ( !wcscmp(pszKey, L"TextString") )
        {
            STRING_SEPARATORS_W quote;
            quote.AddSeparator(L'"');
            LWString strText;
            pLine->SkipTo(L'"', true);
            pLine->ReadToken(&strText, &quote, true, false);
            if ( DecodeTextEscapes(strText) )
                pText->SetText(m_wstrNotice.c_str());
        }
    }
    free(pBuf);
    return true;
}

// 0x7D16C0
void CIFMallNotifyWnd::OnOpenItemMallClicked()
{
    g_pCGInterface->ToggleNewItemMallWnd(1);
}

// 0x7D16D0
void CIFMallNotifyWnd::OnCloseClicked()
{
    CloseWindow();
}
