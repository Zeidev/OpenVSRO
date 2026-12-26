#include "CIFPageManager.h"
#include "CIFButton.h"
#include "CGFontTexture.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE95C0 (registered at 0xD6AC20): "CIFPageManager", sizeof 0x3A8, base CIFWnd.
SGWndRuntimeClass g_CIFPageManagerRuntimeClass("CIFPageManager", CIFPageManager::CreateObject,
                                               CIFPageManager::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFPageManager), 0);

// 0xD9D838: the CIFPageManager message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPageManager, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFPageManager::OnPrevGroupClicked)       // 0x6493F0
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFPageManager::OnNextGroupClicked)       // 0x6495A0
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CIFPageManager::OnPageButton0Clicked)   // 0x6498A0
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CIFPageManager::OnPageButton1Clicked)   // 0x6498B0
    MSGMAP_ENTRY(0x1, 0x0, 52, 52, MSGSIG_V, CIFPageManager::OnPageButton2Clicked)   // 0x6498C0
    MSGMAP_ENTRY(0x1, 0x0, 53, 53, MSGSIG_V, CIFPageManager::OnPageButton3Clicked)   // 0x6498D0
    MSGMAP_ENTRY(0x1, 0x0, 54, 54, MSGSIG_V, CIFPageManager::OnPageButton4Clicked)   // 0x6498E0
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CIFPageManager::OnPageButton5Clicked)   // 0x6498F0
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CIFPageManager::OnPageButton6Clicked)   // 0x649900
    MSGMAP_ENTRY(0x1, 0x0, 57, 57, MSGSIG_V, CIFPageManager::OnPageButton7Clicked)   // 0x649910
    MSGMAP_ENTRY(0x1, 0x0, 58, 58, MSGSIG_V, CIFPageManager::OnPageButton8Clicked)   // 0x649920
    MSGMAP_ENTRY(0x1, 0x0, 59, 59, MSGSIG_V, CIFPageManager::OnPageButton9Clicked)   // 0x649930
END_MSGMAP()

namespace
{
    const char* const  s_szLayout          = "resinfo\\ifpagemanager.txt";
    const DWORD        DEFAULT_NORMAL_COLOR = 0xFFFFFFFF;
    const DWORD        DEFAULT_HIGHLIGHT    = 0xFFFF9951;
    const int          DEFAULT_BUTTON_WIDTH = 20;
    const int          BUTTON_HEIGHT        = 14;
    const int          MARK_WIDTH           = 4;
    const int          ARROW_GAP            = 13;

    // The message data of MSG_PAGE_SELECTED (the CGWnd bubble convention: pInfo[3] / pInfo[5]).
    struct SPageMessage
    {
        int*  pArgument;   // +0x00 (not set)
        int*  pInfo;       // +0x04 pInfo[3] = the page, pInfo[5] = the page count
    };
    C_ASSERT(sizeof(SPageMessage) == 8);
}

// 0x6488B0
CIFPageManager::CIFPageManager()   // : CIFWnd() (0x654520)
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

// 0x648940 (scalar deleting 0x6493A0): the page buttons array, then ~CIFWnd (0x653720).
CIFPageManager::~CIFPageManager()
{
    if ( m_ppPageButtons )
    {
        free(m_ppPageButtons);   // operator new maps to malloc in this CRT
        m_ppPageButtons = NULL;
    }
}

// 0x649330
CIFPageManager* CIFPageManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPageManager));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPageManager();
}

// 0x648880
void CIFPageManager::DestroyObject(CIFPageManager* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPageManager();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x648930)
void* CIFPageManager::GetClassMetadataAddress()
{
    return &g_CIFPageManagerRuntimeClass;
}

// slot 1 (0x649320): the dword at record+0x0C (0xEE95CC).
INT_PTR CIFPageManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPageManagerRuntimeClass.pParent;
}

// slot 3 (0x6488A0)
void* CIFPageManager::GetSharedDispatchMetadata()
{
    return &g_CIFPageManagerMessageMap;
}

// slot 10 (0x649940)
char CIFPageManager::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPrevButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_PREV, true));
    m_pNextButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_NEXT, true));
    m_pFirstMark  = m_resource.FindValueByKey(CONTROL_FIRST_MARK, true);
    m_pLastMark   = m_resource.FindValueByKey(CONTROL_LAST_MARK, true);
    m_pPrevButton->SetVisible(0);
    m_pNextButton->SetVisible(0);
    m_pFirstMark->SetVisible(0);
    m_pLastMark->SetVisible(0);
    return 1;
}

// slot 19 (0x6493C0)
void CIFPageManager::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message == MSG_MOUSE_LEAVE )
        ClearPageHover();
    CIFWnd::OnWndMessage(pMsg);
}

// slot 35 (0x6489D0)
int CIFPageManager::StubReturnZero35(int /*nFlags*/, int x, int y)
{
    ClearPageHover();
    for ( int nButton = 0; nButton < m_byShownButtons; ++nButton )
    {
        if ( m_nCurrentPage == m_nFirstPage + nButton )
            continue;
        CIFButton* pButton = m_ppPageButtons[nButton];
        if ( pButton->ContainsPoint(x, y) )
            pButton->FontTexture().SelectState(CGFontTexture::SLOT_HOVER);
    }
    return 1;
}

// 0x648980
void CIFPageManager::ClearPageHover()
{
    for ( int nButton = 0; nButton < m_byShownButtons; ++nButton )
    {
        if ( m_nCurrentPage != m_nFirstPage + nButton )
            m_ppPageButtons[nButton]->FontTexture().SelectState(CGFontTexture::SLOT_NORMAL);
    }
}

void CIFPageManager::ShowPageButton(int nButton)
{
    CIFButton* pButton = m_ppPageButtons[nButton];
    CGFontTexture& font = pButton->FontTexture();
    if ( m_nCurrentPage == m_nFirstPage + nButton )
    {
        font.SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwSelectedColor);
        font.AddMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
    }
    else
    {
        font.SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwNormalColor);
        font.ClearMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
    }
    font.SelectState(CGFontTexture::SLOT_NORMAL);
    wchar_t szText[10];
    swprintf_s(szText, 10, L"%d", m_nFirstPage + nButton + 1);
    pButton->SetText(szText);
}

// 0x649090
void CIFPageManager::UpdatePrevNextButtons()
{
    m_pPrevButton->SetVisible(0);
    m_pNextButton->SetVisible(0);
    if ( m_nFirstPage )
        m_pPrevButton->SetVisible(1);
    if ( m_nFirstPage + m_byGroupSize < m_nPageCount )
        m_pNextButton->SetVisible(1);
}

void CIFPageManager::ReportPage()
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

// 0x648A80
void CIFPageManager::ConfigurePageButtons(unsigned int nPageCount, BYTE byGroupSize, int nButtonWidth)
{
    if ( m_ppPageButtons )
    {
        free(m_ppPageButtons);   // operator new maps to malloc in this CRT
        m_ppPageButtons = NULL;
    }
    if ( !byGroupSize )
        byGroupSize = (BYTE)nPageCount;
    m_nButtonWidth   = nButtonWidth ? nButtonWidth : DEFAULT_BUTTON_WIDTH;
    m_nCurrentPage   = 0;
    m_nFirstPage     = 0;
    m_nPageCount     = nPageCount;
    m_byGroupSize    = byGroupSize;
    m_byShownButtons = nPageCount < byGroupSize ? (BYTE)nPageCount : byGroupSize;

    RECT rcContent;
    GetClientAreaRect(&rcContent);
    const int cxButtons = m_nButtonWidth * m_byShownButtons;
    if ( cxButtons > rcContent.right )
        SetExtentAlias(cxButtons, rcContent.bottom);

    m_ppPageButtons = static_cast<CIFButton**>(::operator new(sizeof(CIFButton*) * m_byGroupSize));
    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        RECT rc = { rcContent.left + nButton * m_nButtonWidth, rcContent.top, m_nButtonWidth, BUTTON_HEIGHT };
        CIFButton* pButton = static_cast<CIFButton*>(
            CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rc, CONTROL_PAGE_FIRST + nButton, 0));
        m_ppPageButtons[nButton] = pButton;
        RECT rcMargins = { 0, 0, 0, 0 };
        pButton->SetClientMargins(&rcMargins);
        pButton->SetFontOption(0);
        pButton->SetLayoutValue1(1);
        pButton->SetLayoutValue2(1);
        pButton->SetShadow(1);
        pButton->FontTexture().SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwNormalColor);
        pButton->FontTexture().SetColorSlot(CGFontTexture::SLOT_HOVER, m_dwHoverColor);
        if ( nButton >= m_byShownButtons )
        {
            pButton->SetVisible(0);
            continue;
        }
        pButton->SetVisible(1);
        if ( m_nCurrentPage == m_nFirstPage + nButton )
        {
            pButton->FontTexture().SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwSelectedColor);
            pButton->FontTexture().AddMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
        }
        else
        {
            pButton->FontTexture().SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwNormalColor);
        }
        pButton->FontTexture().SelectState(CGFontTexture::SLOT_NORMAL);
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
    m_pFirstMark->SetText(L"[");                                         // 0xE18B24
    m_pLastMark->SetExtentAlias(MARK_WIDTH, BUTTON_HEIGHT);
    m_pLastMark->SetLayoutValue1(0);
    m_pLastMark->SetLayoutValue2(1);
    m_pLastMark->MoveTo(cxButtons + rcContent.left, rcContent.top);
    m_pLastMark->SetText(L"]");                                          // 0xE18B28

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

// 0x648F30
BYTE CIFPageManager::AlignButtons(BYTE byAlign)
{
    RECT rcContent;
    GetClientAreaRect(&rcContent);
    const unsigned int cxButtons = m_nButtonWidth * m_byShownButtons;
    int x = 0;
    if ( byAlign == ALIGN_LEFT )
        x = rcContent.left;
    else if ( byAlign == ALIGN_CENTER )
        x = rcContent.left + rcContent.right / 2 - (int)(cxButtons >> 1);
    else if ( byAlign == ALIGN_RIGHT )
        x = rcContent.left + rcContent.right - (int)cxButtons;
    const int y = rcContent.bottom / 2 + rcContent.top - 7;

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

// 0x6490F0
void CIFPageManager::SetPages(unsigned int nPage, unsigned int nPageCount)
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
    m_byShownButtons = nPageCount < m_byGroupSize ? (BYTE)nPageCount : m_byGroupSize;

    RECT rcContent;
    GetClientAreaRect(&rcContent);
    const int cxButtons = m_nButtonWidth * m_byShownButtons;
    if ( cxButtons > rcContent.right )
        SetExtentAlias(cxButtons, rcContent.bottom);

    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        if ( nButton >= m_byShownButtons )
        {
            m_ppPageButtons[nButton]->SetVisible(0);
            continue;
        }
        m_ppPageButtons[nButton]->SetVisible(1);
        ShowPageButton(nButton);
    }

    m_pFirstMark->SetVisible(m_nPageCount ? 1 : 0);
    m_pLastMark->SetVisible(m_nPageCount ? 1 : 0);
    AlignButtons(m_byAlign);
    UpdatePrevNextButtons();
}

// 0x6493F0
void CIFPageManager::OnPrevGroupClicked()
{
    // Leaving a short last group: the whole group shows again.
    bool bRealign = false;
    if ( m_nPageCount - m_nFirstPage < m_byGroupSize )
    {
        m_byShownButtons = m_byGroupSize;
        bRealign = true;
    }
    m_nCurrentPage = m_nFirstPage - 1;
    m_nFirstPage  -= m_byGroupSize;
    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        m_ppPageButtons[nButton]->SetVisible(1);
        ShowPageButton(nButton);
    }
    if ( bRealign )
        AlignButtons(m_byAlign);
    UpdatePrevNextButtons();
    ReportPage();
}

// 0x6495A0
void CIFPageManager::OnNextGroupClicked()
{
    const unsigned int nNextFirst = m_byGroupSize + m_nFirstPage;
    if ( nNextFirst > m_nPageCount )
        return;
    m_nFirstPage   = nNextFirst;
    m_nCurrentPage = nNextFirst;
    bool bRealign = false;
    if ( m_byGroupSize + nNextFirst > m_nPageCount )
    {
        bRealign = true;
        m_byShownButtons = (BYTE)(m_nPageCount - m_nFirstPage);
    }
    for ( int nButton = 0; nButton < m_byGroupSize; ++nButton )
    {
        if ( nButton >= m_byShownButtons )
        {
            m_ppPageButtons[nButton]->SetVisible(0);
            continue;
        }
        m_ppPageButtons[nButton]->SetVisible(1);
        ShowPageButton(nButton);
    }
    if ( bRealign )
        AlignButtons(m_byAlign);
    UpdatePrevNextButtons();
    ReportPage();
}

// 0x649790
void CIFPageManager::SelectPage(int nButton)
{
    // The old current button gets the normal look, the clicked one the selected look.
    CGFontTexture& oldFont = m_ppPageButtons[m_nCurrentPage - m_nFirstPage]->FontTexture();
    oldFont.SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwNormalColor);
    oldFont.ClearMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
    oldFont.SelectState(CGFontTexture::SLOT_NORMAL);
    CGFontTexture& newFont = m_ppPageButtons[nButton]->FontTexture();
    newFont.SetColorSlot(CGFontTexture::SLOT_NORMAL, m_dwSelectedColor);
    newFont.AddMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
    newFont.SelectState(CGFontTexture::SLOT_NORMAL);
    m_nCurrentPage = m_nFirstPage + nButton;
    ReportPage();
}
