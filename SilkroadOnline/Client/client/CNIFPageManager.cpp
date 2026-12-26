#include "CNIFPageManager.h"
#include "CNIFButton.h"
#include "CNIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9::GetLevelDesc
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E110 (registered at 0xD64AF0): "CNIFPageManager", sizeof 0x384, base CNIFWnd.
SGWndRuntimeClass g_CNIFPageManagerRuntimeClass("CNIFPageManager", CNIFPageManager::CreateObject,
                                                CNIFPageManager::DestroyObject, &g_CNIFWndRuntimeClass,
                                                sizeof(CNIFPageManager), 0);

// 0xE15F00: the CNIFPageManager message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFPageManager, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CNIFPageManager::OnPrevGroupClicked)       // 0x485940
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CNIFPageManager::OnNextGroupClicked)       // 0x485B60
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CNIFPageManager::OnPageButton0Clicked)   // 0x485DA0
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CNIFPageManager::OnPageButton1Clicked)   // 0x485DB0
    MSGMAP_ENTRY(0x1, 0x0, 52, 52, MSGSIG_V, CNIFPageManager::OnPageButton2Clicked)   // 0x485DC0
    MSGMAP_ENTRY(0x1, 0x0, 53, 53, MSGSIG_V, CNIFPageManager::OnPageButton3Clicked)   // 0x485DD0
    MSGMAP_ENTRY(0x1, 0x0, 54, 54, MSGSIG_V, CNIFPageManager::OnPageButton4Clicked)   // 0x485DE0
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CNIFPageManager::OnPageButton5Clicked)   // 0x485DF0
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CNIFPageManager::OnPageButton6Clicked)   // 0x485E00
    MSGMAP_ENTRY(0x1, 0x0, 57, 57, MSGSIG_V, CNIFPageManager::OnPageButton7Clicked)   // 0x485E10
    MSGMAP_ENTRY(0x1, 0x0, 58, 58, MSGSIG_V, CNIFPageManager::OnPageButton8Clicked)   // 0x485E20
    MSGMAP_ENTRY(0x1, 0x0, 59, 59, MSGSIG_V, CNIFPageManager::OnPageButton9Clicked)   // 0x485E30
END_MSGMAP()

namespace
{
    const char* const s_szPrevPicture = "interface\\mall\\mall_page_prev.ddj";
    const char* const s_szNextPicture = "interface\\mall\\mall_page_next.ddj";

    const DWORD DEFAULT_NORMAL_COLOR   = 0xFFFFFFFF;
    const DWORD DEFAULT_HIGHLIGHT      = 0xFFFF9951;
    const unsigned int DEFAULT_PAGES   = 10;
    const BYTE  DEFAULT_GROUP_SIZE     = 4;
    const int   DEFAULT_BUTTON_WIDTH   = 20;
    const int   BUTTON_HEIGHT          = 14;
    const int   MARK_WIDTH             = 4;
    const int   ARROW_GAP              = 13;

    // The message data of MSG_PAGE_SELECTED (the CGWnd bubble convention: pInfo[3] / pInfo[5]).
    struct SPageMessage
    {
        int*  pArgument;   // +0x00 (not set)
        int*  pInfo;       // +0x04 pInfo[3] = the page, pInfo[5] = the page count
    };
    C_ASSERT(sizeof(SPageMessage) == 8);

    // The window rect minus the content margins ({x, y, cx, cy} in left/top/right/bottom).
    RECT GetContentRect(const CNIFWnd* pWnd)
    {
        RECT rc;
        pWnd->GetRect(&rc);
        rc.left   += pWnd->m_rcMargins.left;
        rc.top    += pWnd->m_rcMargins.top;
        rc.right  -= pWnd->m_rcMargins.left + pWnd->m_rcMargins.right;
        rc.bottom -= pWnd->m_rcMargins.top + pWnd->m_rcMargins.bottom;
        return rc;
    }
}

// 0x485580
CNIFPageManager::CNIFPageManager()   // : CNIFWnd() (0x46C3D0)
    : m_nPageCount(0)
    , m_nFirstPage(0)
    , m_nCurrentPage(0)
    , m_byGroupSize(0)
    , m_byShownButtons(0)
    , m_byAlign(0)
    , m_dwNormalColor(DEFAULT_NORMAL_COLOR)
    , m_dwHoverColor(DEFAULT_HIGHLIGHT)
    , m_dwSelectedColor(DEFAULT_HIGHLIGHT)
    , m_pPrevButton(NULL)
    , m_pNextButton(NULL)
    , m_pFirstMark(NULL)
    , m_pLastMark(NULL)
    , m_ppPageButtons(NULL)
{
}

// (inlined into the scalar deleting destructor 0x485600)
CNIFPageManager::~CNIFPageManager()
{
    if ( m_ppPageButtons )
    {
        free(m_ppPageButtons);   // operator new maps to malloc in this CRT
        m_ppPageButtons = NULL;
    }
}

// 0x4854E0
CNIFPageManager* CNIFPageManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFPageManager));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFPageManager();
}

// 0x485550
void CNIFPageManager::DestroyObject(CNIFPageManager* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFPageManager();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4854C0)
void* CNIFPageManager::GetClassMetadataAddress()
{
    return &g_CNIFPageManagerRuntimeClass;
}

// slot 1 (0x4854D0): the dword at record+0x0C (0x115E11C).
INT_PTR CNIFPageManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFPageManagerRuntimeClass.pParent;
}

// slot 3 (0x485570)
void* CNIFPageManager::GetSharedDispatchMetadata()
{
    return &g_CNIFPageManagerMessageMap;
}

// slot 10 (0x485690)
char CNIFPageManager::OnCreate(int /*nParam*/)
{
    RECT rc = { 0, 0, 0, 0 };
    m_pPrevButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc, CONTROL_PREV, 0));
    m_pFirstMark  = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc, CONTROL_FIRST_MARK, 0));
    rc.left = 64;
    m_pNextButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc, CONTROL_NEXT, 0));
    m_pLastMark   = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc, CONTROL_LAST_MARK, 0));

    m_pPrevButton->SetPrimaryTextureName(LString(s_szPrevPicture), 0, 0);
    m_pNextButton->SetPrimaryTextureName(LString(s_szNextPicture), 0, 0);

    // Both arrows take the size of the previous-arrow picture (sic: the next arrow's is not read).
    D3DSURFACE_DESC desc;
    int cxPrev = 0, cyPrev = 0;
    if ( m_pPrevButton->m_currentPrimaryTexture )
    {
        static_cast<IDirect3DTexture9*>(m_pPrevButton->m_currentPrimaryTexture)->GetLevelDesc(0, &desc);
        cxPrev = desc.Width;
        cyPrev = desc.Height;
    }
    int cxNext = 0, cyNext = 0;
    if ( m_pPrevButton->m_currentPrimaryTexture )
    {
        static_cast<IDirect3DTexture9*>(m_pPrevButton->m_currentPrimaryTexture)->GetLevelDesc(0, &desc);
        cxNext = desc.Width;
        cyNext = desc.Height;
    }
    m_pPrevButton->SetExtentAlias(cxPrev, cyPrev);
    m_pNextButton->SetExtentAlias(cxNext, cyNext);

    m_pPrevButton->SetVisible(0);
    m_pNextButton->SetVisible(0);
    m_pFirstMark->SetVisible(0);
    m_pLastMark->SetVisible(0);
    return 1;
}

// slot 19 (0x4858C0)
void CNIFPageManager::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message == MSG_MOUSE_LEAVE )
        ClearPageHover();
    CNIFWnd::OnWndMessage(pMsg);
}

// slot 35 (0x485E40)
int CNIFPageManager::StubReturnZero35(int /*nFlags*/, int x, int y)
{
    ClearPageHover();
    for ( int nButton = 0; nButton < m_byShownButtons; ++nButton )
    {
        if ( m_nCurrentPage == m_nFirstPage + nButton )
            continue;
        CNIFButton* pButton = m_ppPageButtons[nButton];
        if ( pButton->ContainsPoint(x, y) )
            pButton->m_font.SelectState(CNGFontTexture::SLOT_HOVER);
    }
    return 1;
}

// 0x4858F0
void CNIFPageManager::ClearPageHover()
{
    for ( int nButton = 0; nButton < m_byShownButtons; ++nButton )
    {
        if ( m_nCurrentPage != m_nFirstPage + nButton )
            m_ppPageButtons[nButton]->m_font.SelectState(CNGFontTexture::SLOT_NORMAL);
    }
}

void CNIFPageManager::ApplyButtonLook(int nButton)
{
    CNGFontTexture& font = m_ppPageButtons[nButton]->m_font;
    if ( m_nCurrentPage == m_nFirstPage + nButton )
    {
        font.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwSelectedColor);
        font.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
    }
    else
    {
        font.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwNormalColor);
        font.ClearMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
    }
    font.SelectState(CNGFontTexture::SLOT_NORMAL);
}

void CNIFPageManager::UpdateArrows()
{
    m_pPrevButton->SetVisible(0);
    m_pNextButton->SetVisible(0);
    if ( m_nFirstPage )
        m_pPrevButton->SetVisible(1);
    if ( m_nFirstPage + m_byGroupSize < m_nPageCount )
        m_pNextButton->SetVisible(1);
}

void CNIFPageManager::ReportPage()
{
    int anInfo[6];   // only the page and the count are set
    anInfo[PAGE_INFO_PAGE]  = (int)m_nCurrentPage;
    anInfo[PAGE_INFO_COUNT] = (int)m_nPageCount;
    int nArgument;
    SPageMessage msg;
    msg.pArgument = &nArgument;
    msg.pInfo = anInfo;
    s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), MSG_PAGE_SELECTED, reinterpret_cast<const MSG*>(&msg), NULL);
}

// 0x485940
void CNIFPageManager::OnPrevGroupClicked()
{
    // Leaving a short last group: the whole group shows again.
    bool bRelayout = false;
    if ( m_nPageCount - m_nFirstPage < m_byGroupSize )
    {
        m_byShownButtons = m_byGroupSize;
        bRelayout = true;
    }
    m_nCurrentPage = m_nFirstPage - 1;
    m_nFirstPage  -= m_byGroupSize;
    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        CNIFButton* pButton = m_ppPageButtons[nButton];
        pButton->SetVisible(1);
        ApplyButtonLook(nButton);
        wchar_t szText[10];
        swprintf_s(szText, 10, L"%d", m_nFirstPage + nButton + 1);
        pButton->SetText(szText);
    }
    if ( bRelayout )
        LayoutButtons(m_byAlign);
    UpdateArrows();
    ReportPage();
}

// 0x485B60
void CNIFPageManager::OnNextGroupClicked()
{
    unsigned int nNextFirst = m_byGroupSize + m_nFirstPage;
    if ( nNextFirst > m_nPageCount )
        return;
    m_nFirstPage   = nNextFirst;
    m_nCurrentPage = nNextFirst;
    bool bRelayout = false;
    if ( m_byGroupSize + nNextFirst > m_nPageCount )
    {
        bRelayout = true;
        m_byShownButtons = (BYTE)(m_nPageCount - m_nFirstPage);
    }
    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        CNIFButton* pButton = m_ppPageButtons[nButton];
        if ( nButton >= m_byShownButtons )
        {
            pButton->SetVisible(0);
            continue;
        }
        pButton->SetVisible(1);
        ApplyButtonLook(nButton);
        wchar_t szText[10];
        swprintf_s(szText, 10, L"%d", m_nFirstPage + nButton + 1);
        pButton->SetText(szText);
    }
    if ( bRelayout )
        LayoutButtons(m_byAlign);
    UpdateArrows();
    ReportPage();
}

// 0x485EE0
void CNIFPageManager::InitializePageButtons()
{
    if ( m_ppPageButtons )
    {
        free(m_ppPageButtons);   // operator new maps to malloc in this CRT
        m_ppPageButtons = NULL;
    }
    m_nCurrentPage   = 0;
    m_nFirstPage     = 0;
    m_nPageCount     = DEFAULT_PAGES;
    m_byGroupSize    = DEFAULT_GROUP_SIZE;
    m_nButtonWidth   = DEFAULT_BUTTON_WIDTH;
    m_byShownButtons = DEFAULT_GROUP_SIZE;

    RECT rcContent = GetContentRect(this);
    int cxButtons = m_nButtonWidth * m_byShownButtons;
    if ( cxButtons > rcContent.right )
        SetExtentAlias(cxButtons, rcContent.bottom);

    m_ppPageButtons = static_cast<CNIFButton**>(::operator new(sizeof(CNIFButton*) * m_byGroupSize));
    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        RECT rc = { nButton * m_nButtonWidth, 0, m_nButtonWidth, BUTTON_HEIGHT };
        CNIFButton* pButton = static_cast<CNIFButton*>(
            CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc, CONTROL_PAGE_FIRST + nButton, 0));
        m_ppPageButtons[nButton] = pButton;
        SetRect(&pButton->m_rcMargins, 0, 0, 0, 0);
        pButton->m_dwBackColor = 0;
        pButton->m_font.m_dwBackColor = 0;
        pButton->SetLayoutValue1(1);
        pButton->SetLayoutValue2(1);
        pButton->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
        pButton->m_font.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwNormalColor);
        pButton->m_font.SetColorSlot(CNGFontTexture::SLOT_HOVER, m_dwHoverColor);
        if ( nButton >= m_byShownButtons )
        {
            pButton->SetVisible(0);
            continue;
        }
        pButton->SetVisible(1);
        if ( m_nCurrentPage == m_nFirstPage + nButton )
        {
            pButton->m_font.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwSelectedColor);
            pButton->m_font.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
        }
        else
        {
            pButton->m_font.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwNormalColor);
        }
        pButton->m_font.SelectState(CNGFontTexture::SLOT_NORMAL);
        wchar_t szText[10];
        swprintf_s(szText, 10, L"%d", m_nFirstPage + nButton + 1);
        pButton->SetText(szText);
    }

    m_pFirstMark->SetVisible(m_nPageCount ? 1 : 0);
    m_pLastMark->SetVisible(m_nPageCount ? 1 : 0);

    m_pFirstMark->SetExtentAlias(MARK_WIDTH, BUTTON_HEIGHT);
    m_pFirstMark->SetLayoutValue1(2);
    m_pFirstMark->SetLayoutValue2(1);
    m_pFirstMark->MoveTo(rcContent.left - MARK_WIDTH, rcContent.top);
    m_pFirstMark->SetText(L"[");
    m_pLastMark->SetExtentAlias(MARK_WIDTH, BUTTON_HEIGHT);
    m_pLastMark->SetLayoutValue1(0);
    m_pLastMark->SetLayoutValue2(1);
    m_pLastMark->MoveTo(cxButtons + rcContent.left, rcContent.top);
    m_pLastMark->SetText(L"]");

    RECT rcArrow;
    POINT ptMark;
    m_pPrevButton->GetRect(&rcArrow);
    m_pFirstMark->GetPosition(&ptMark);
    m_pPrevButton->MoveTo(ptMark.x - rcArrow.right - ARROW_GAP, rcContent.top);
    m_pNextButton->GetRect(&rcArrow);
    m_pLastMark->GetPosition(&ptMark);
    m_pNextButton->MoveTo(ptMark.x + 17, rcContent.top);

    m_pPrevButton->SetVisible(0);
    m_pNextButton->SetVisible(0);
    if ( m_byGroupSize < m_nPageCount )
        m_pNextButton->SetVisible(1);
}

// 0x4863A0
BYTE CNIFPageManager::LayoutButtons(BYTE byAlign)
{
    RECT rcContent = GetContentRect(this);
    unsigned int cxButtons = m_nButtonWidth * m_byShownButtons;
    int x = 0;
    if ( byAlign == ALIGN_LEFT )
        x = rcContent.left;
    else if ( byAlign == ALIGN_CENTER )
        x = rcContent.left + rcContent.right / 2 - (int)(cxButtons >> 1);
    else if ( byAlign == ALIGN_RIGHT )
        x = rcContent.left + rcContent.right - (int)cxButtons;
    int y = rcContent.bottom / 2 + rcContent.top - 7;

    RECT rc;
    POINT pt;
    m_pFirstMark->GetRect(&rc);
    m_pFirstMark->MoveTo(x - rc.right, y);
    m_pPrevButton->GetRect(&rc);
    m_pFirstMark->GetPosition(&pt);
    m_pPrevButton->MoveTo(pt.x - rc.right - ARROW_GAP, y);
    for ( int nButton = 0; nButton < m_byShownButtons; ++nButton )
    {
        m_ppPageButtons[nButton]->MoveTo(x, y);
        x += m_nButtonWidth;
    }
    m_pLastMark->MoveTo(x, y);
    m_pLastMark->GetRect(&rc);
    m_pNextButton->MoveTo(rc.left + rc.right + ARROW_GAP, y);
    m_byAlign = byAlign;
    return byAlign;
}

// 0x4865B0
void CNIFPageManager::SelectPage(int nButton)
{
    // The old current button gets the normal look, the clicked one the selected look.
    CNGFontTexture& oldFont = m_ppPageButtons[m_nCurrentPage - m_nFirstPage]->m_font;
    oldFont.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwNormalColor);
    oldFont.ClearMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
    oldFont.SelectState(CNGFontTexture::SLOT_NORMAL);
    CNGFontTexture& newFont = m_ppPageButtons[nButton]->m_font;
    newFont.SetColorSlot(CNGFontTexture::SLOT_NORMAL, m_dwSelectedColor);
    newFont.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, CNGFontTexture::STYLE_BOLD);
    newFont.SelectState(CNGFontTexture::SLOT_NORMAL);
    m_nCurrentPage = m_nFirstPage + nButton;
    ReportPage();
}

// 0x4866C0
void CNIFPageManager::SetPages(unsigned int nPage, unsigned int nPageCount)
{
    if ( !m_ppPageButtons )
        return;
    m_nCurrentPage = nPage;
    m_nFirstPage = 0;
    if ( nPage && m_byGroupSize <= nPage )
    {
        do
            m_nFirstPage += m_byGroupSize;
        while ( m_nFirstPage + m_byGroupSize <= m_nCurrentPage );
    }
    m_nPageCount = nPageCount;
    if ( nPageCount >= m_byGroupSize )
    {
        m_byShownButtons = (BYTE)(nPageCount - m_nFirstPage);
        if ( m_byShownButtons > m_byGroupSize )
            m_byShownButtons = m_byGroupSize;
    }
    else
    {
        m_byShownButtons = (BYTE)nPageCount;
    }

    RECT rcContent = GetContentRect(this);
    int cxButtons = m_nButtonWidth * m_byShownButtons;
    if ( cxButtons > rcContent.right )
        SetExtentAlias(cxButtons, rcContent.bottom);

    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        CNIFButton* pButton = m_ppPageButtons[nButton];
        if ( nButton >= m_byShownButtons )
        {
            pButton->SetVisible(0);
            continue;
        }
        pButton->SetVisible(1);
        ApplyButtonLook(nButton);
        wchar_t szText[10];
        swprintf_s(szText, 10, L"%d", m_nFirstPage + nButton + 1);
        pButton->SetText(szText);
    }

    m_pFirstMark->SetVisible(m_nPageCount ? 1 : 0);
    m_pLastMark->SetVisible(m_nPageCount ? 1 : 0);
    LayoutButtons(m_byAlign);
    UpdateArrows();
}
