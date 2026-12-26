#include "CIFPML.h"
#include "CIFVerticalScroll.h"
#include "CPMLLayer.h"
#include "CPMLParser.h"
#include "CGFontTexture.h"
#include "CNGFontCharManager.h"                 // SNGFont
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdarg.h>                             // va_list
#include <stdio.h>                              // vswprintf_s
#include <new>                                  // placement new

// --- runtime-class record and pool ---
// 0x00EE9634 (registered at 0xD6ADF0): "CIFPML", sizeof 0x384, base CIFWnd.
SGWndRuntimeClass g_CIFPMLRuntimeClass("CIFPML", CIFPML::CreateObject, CIFPML::DestroyObject,
                                       &g_CIFWndRuntimeClass, sizeof(CIFPML), 0);

// 0x00EE95E0 (static ctor 0xD6ADB0): the document pool, "PML007", 100 documents per block.
CMemPool<0x504D4C3030370000ui64, __PML_DATA_OUTPUT, 100, 1> g_pmlDocumentPool;

namespace
{
    const int  kTextBufferSize   = 0x1000;
    const int  kWheelUnit        = 20;
    const int  kScrollTrackInset = 48;      // the bar's buttons
    const DWORD kParagraphSpacing = 5;
    const wchar_t kQuote         = L'"';
}

// 0x649A40
CIFPML::CIFPML()   // : CIFWnd() (0x654520), CLinkedScroll() (0x65A5E0)
    : m_bUnescapeQuoted(0)
    , m_pDocument(NULL)
    , m_pLayer(NULL)
    , m_bScrollable(0)
{
}

// 0x64C300 (scalar deleting 0x64C3B0)
CIFPML::~CIFPML()
{
    if ( m_pDocument )
    {
        g_pmlDocumentPool.Delete(m_pDocument);
        m_pDocument = NULL;
    }
    ReleaseLayer();
    // ~CLinkedScroll (0x65A5F0), ~CIFWnd (0x653720) - implicit.
}

// 0x64A1A0
CIFPML* CIFPML::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPML));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPML();
}

// 0x649A20
void CIFPML::DestroyObject(CIFPML* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPML();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x649AD0)
void* CIFPML::GetClassMetadataAddress()
{
    return &g_CIFPMLRuntimeClass;
}

// slot 1 (0x64A190): the dword at record+0x0C (0xEE9640).
INT_PTR CIFPML::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPMLRuntimeClass.pParent;
}

// slot 10 (0x64C270)
char CIFPML::OnCreate(int /*nParam*/)
{
    m_pDocument = g_pmlDocumentPool.New();
    SetQuotedMarkupUnescaping(1);
    return 1;
}

// slot 13 (0x649AE0)
int CIFPML::DispatchEnabledPhases()
{
    const int nResult = CIFWnd::DispatchEnabledPhases();
    RECT rcClient;
    GetClientAreaRect(&rcClient);
    --rcClient.left;
    --rcClient.top;
    SetClippedViewport(&rcClient);
    if ( m_pLayer )
    {
        int nScrollY = 0;
        if ( m_bScrollable && m_pScrollBar )
            nScrollY = m_pScrollBar->m_nPos;
        m_pLayer->Draw(nScrollY);
    }
    RestoreFullViewport();
    return nResult;
}

// slot 36 (0x649CB0)
int CIFPML::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    if ( !m_pScrollBar )
        return 0;
    CIFVerticalScroll* pBar = static_cast<CIFVerticalScroll*>(m_pScrollBar);
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        pBar->ScrollBackward((short)((nWheel / kWheelUnit) * pBar->GetLineStep()));
    else if ( nWheel < 0 )
        pBar->ScrollBy((short)((-nWheel / kWheelUnit) * pBar->GetLineStep()));
    return 1;
}

// slot 49 (0x649B50)
char CIFPML::SetFormattedText(const wchar_t* pszFormat, ...)
{
    if ( !pszFormat || !m_pDocument )
        return 0;
    wchar_t szBuffer[kTextBufferSize];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, kTextBufferSize, pszFormat, args);
    va_end(args);
    return SetText(szBuffer);
}

// 0x649BE0
void CIFPML::FitToText()
{
    if ( !m_pLayer )
        return;
    SIZE size = { 0, 0 };
    m_pLayer->GetSize(&size);
    SetExtentAlias(size.cx + 2, size.cy);
}

// 0x649C30
void CIFPML::UpdateScrollRange()
{
    if ( !m_pScrollBar )
        return;
    CIFVerticalScroll* pBar = static_cast<CIFVerticalScroll*>(m_pScrollBar);
    RECT rcWindow;
    GetRect(&rcWindow);                                 // {x, y, cx, cy}
    int nRange = 0;
    if ( m_pLayer )
    {
        SIZE size;
        m_pLayer->GetSize(&size);
        nRange = size.cy - rcWindow.bottom;
        if ( nRange < 0 )
            nRange = 0;
    }
    pBar->Initialize((short)(rcWindow.bottom - kScrollTrackInset), 0, nRange, 1);
}

// slot 0 of CLinkedScroll (0x649D50)
int CIFPML::SetScrollBar(CIFScrollBar* pScrollBar)
{
    int nResult = CLinkedScroll::SetScrollBar(pScrollBar);
    m_bScrollable = (m_pScrollBar != NULL) ? 1 : 0;
    if ( m_bScrollable )
        UpdateScrollRange();
    return nResult;
}

// slot 1 of CLinkedScroll (0x649D90)
void CIFPML::OnScrollPos(int /*nPos*/)
{
}

// slot 2 of CLinkedScroll (0x649DA0)
int CIFPML::GetContentExtent()
{
    if ( !m_pLayer )
        return 0;
    SIZE size;
    m_pLayer->GetSize(&size);
    return size.cy;
}

// slot 3 of CLinkedScroll (0x649DD0)
int CIFPML::GetVisibleExtent()
{
    RECT rcWindow;
    GetRect(&rcWindow);
    return rcWindow.bottom;
}

// 0x64A790
void CIFPML::ReleaseLayer()
{
    if ( m_pLayer )
    {
        g_pmlLayerPool.Delete(m_pLayer);
        m_pLayer = NULL;
    }
}

// 0x64AA30
void CIFPML::UnescapeQuotedString(LWString* pstrText)
{
    if ( pstrText->find(L"\n", 0, 1) == LWString::npos )
        return;
    if ( (*pstrText)[0] != kQuote )
        return;
    *pstrText = pstrText->substr(1, pstrText->size() - 2);
    // A doubled quote loses its second half (the character after it is not tested again).
    // The index loop stops at the end (the original's checked iterator throws out_of_range when the
    // text ends in "").
    for ( LWString::size_type i = 0; i < pstrText->size(); ++i )
    {
        if ( (*pstrText)[i] != kQuote )
            continue;
        ++i;
        if ( i < pstrText->size() && (*pstrText)[i] == kQuote )
            pstrText->erase(i, 1);
    }
}

// 0x64B2C0
void CIFPML::RebuildLayout()
{
    if ( !m_pDocument )
        return;
    ReleaseLayer();

    // The base text style: the text board's font height, back colour, colour and style.
    const CGFontTexture& font = FontTexture();
    CPMLLayer::SFontStyle text;
    text.word0 = (DWORD)font.m_pFont->height;
    text.word1 = font.m_dwBackColor;
    text.word2 = font.m_dwDefaultColor;
    text.word3 = font.m_nStyle;

    // The paragraph: spacing 5, the alignment of the text board's first layout value (0 left, 1
    // centre, 2 right -> 1, 2, 3).
    CPMLLayer::SSpacingStyle paragraph;
    paragraph.word0 = kParagraphSpacing;
    switch ( m_layoutValue1 )
    {
    case 0: paragraph.alignWord = 1; break;
    case 1: paragraph.alignWord = 2; break;
    case 2: paragraph.alignWord = 3; break;
    default: break;
    }

    RECT rcClient;
    GetClientAreaRect(&rcClient);
    RECT rcLayout = { 0, 0, rcClient.right, rcClient.bottom };
    m_pLayer = g_pmlLayerPool.New();
    LList<__PML_TAG_BASIC*>::Type::iterator itTag = m_pDocument->m_listTags.begin();
    m_pLayer->Layout(this, &rcLayout, &text, &paragraph, m_pDocument, &itTag, 0);

    // The vertical alignment of the text board's second layout value: 1 centre, 2 bottom.
    if ( m_layoutValue2 == 1 )
    {
        m_pLayer->GetRectangle(&rcLayout);
        if ( rcLayout.bottom < rcClient.bottom )
            rcLayout.top += (rcClient.bottom - rcLayout.bottom) >> 1;
    }
    else if ( m_layoutValue2 == 2 )
    {
        m_pLayer->GetRectangle(&rcLayout);
        if ( rcLayout.bottom < rcClient.bottom )
            rcLayout.top += rcClient.bottom - rcLayout.bottom;
    }
    else
    {
        return;
    }
    m_pLayer->SetOrigin(rcLayout.left, rcLayout.top);
}

// slot 45 (0x64B720)
char CIFPML::SetText(const wchar_t* pszText)
{
    if ( !m_pDocument )
        return 0;
    if ( !pszText )
    {
        ReleaseLayer();
        return 1;
    }
    LWString strText(pszText);
    CPMLParser parser;
    if ( m_bUnescapeQuoted )
        UnescapeQuotedString(&strText);
    m_wstrText = strText;
    m_pDocument->ClearTags();
    if ( !parser.ParseDocument(&strText, m_pDocument) )
        return 0;
    RebuildLayout();
    m_pDocument->ClearTags();
    if ( m_bScrollable )
        UpdateScrollRange();
    return 1;
}
