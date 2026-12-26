#include "CIFVScrollColumnView.h"
#include "CIFVerticalScroll.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9450 (registered at 0xD6A530): "CIFVScrollColumnView", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFVScrollColumnViewRuntimeClass("CIFVScrollColumnView", CIFVScrollColumnView::CreateObject,
                                                     CIFVScrollColumnView::DestroyObject, &g_CIFWndRuntimeClass,
                                                     sizeof(CIFVScrollColumnView), 0);

// 0xD9A66C: the CIFVScrollColumnView message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFVScrollColumnView, CIFWnd)
END_MSGMAP()

namespace
{
    const int kScrollBarInset      = 19;   // FitVerticalTrack's x: one pixel left of the bar's rect
    const int kScrollBarHeightTrim = 10;
}

// 0x62EB40
CIFVScrollColumnView::CIFVScrollColumnView()   // : CIFWnd() (0x654520), CLinkedScroll() (0x65A5E0)
    : m_nContentWidth(0)
    , m_nContentHeight(0)
    , m_n38C(0)
    , m_nLineHeight(DEFAULT_LINE_HEIGHT)
    , m_n394(0)
    , m_nScrollOffset(0)
{
    // m_pVScroll is left unset until OnCreate, as in the original.
}

// 0x62EA10 (scalar deleting 0x62EBF0, CTextBoard thunk 0x62EAC0)
CIFVScrollColumnView::~CIFVScrollColumnView()
{
    // m_vecColumns (each column's page map), ~CLinkedScroll (0x65A5F0), ~CIFWnd (0x653720) - implicit.
}

// 0x62EC10
CIFVScrollColumnView* CIFVScrollColumnView::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFVScrollColumnView));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFVScrollColumnView();
}

// 0x62DCF0
void CIFVScrollColumnView::DestroyObject(CIFVScrollColumnView* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFVScrollColumnView();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x62EAA0)
void* CIFVScrollColumnView::GetClassMetadataAddress()
{
    return &g_CIFVScrollColumnViewRuntimeClass;
}

// slot 1 (0x62EAD0): the dword at record+0x0C (0xEE945C).
INT_PTR CIFVScrollColumnView::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFVScrollColumnViewRuntimeClass.pParent;
}

// slot 3 (0x62DD10)
void* CIFVScrollColumnView::GetSharedDispatchMetadata()
{
    return &g_CIFVScrollColumnViewMessageMap;
}

// slot 10 (0x62DD20)
char CIFVScrollColumnView::OnCreate(int /*nParam*/)
{
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    const RECT rcBar = { rcView.left + rcView.right - SCROLL_BAR_WIDTH, 0, SCROLL_BAR_WIDTH,
                         rcView.bottom - kScrollBarHeightTrim };
    m_pVScroll = static_cast<CIFVerticalScroll*>(CGWnd::CreateWnd(this, &g_CIFVerticalScrollRuntimeClass, &rcBar,
                                                                  CONTROL_SCROLL_BAR, 0));
    m_pVScroll->SetVisible(1);
    SetScrollBar(m_pVScroll);
    m_pVScroll->FitVerticalTrack(rcView.left + rcView.right - kScrollBarInset, rcView.top, (short)rcView.bottom,
                                 0, 0, 0, 0, 0);
    return 1;
}

// slot 12 (0x62EAE0)
void CIFVScrollColumnView::UpdateChildrenAndOrder()
{
    for ( ColumnVector::iterator it = m_vecColumns.begin(); it != m_vecColumns.end(); ++it )
    {
        if ( it->pCurrentPage )
            it->pCurrentPage->CGWndBase::UpdateChildrenAndOrder();
    }
}

// slot 13 (0x62E530)
int CIFVScrollColumnView::DispatchEnabledPhases()
{
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    SetClippedViewport(&rcView);
    for ( ColumnVector::iterator it = m_vecColumns.begin(); it != m_vecColumns.end(); ++it )
    {
        if ( it->pCurrentPage )
            it->pCurrentPage->CGWndBase::DispatchEnabledPhases();
    }
    RestoreFullViewport();
    if ( m_pVScroll )
        return m_pVScroll->CGWndBase::DispatchEnabledPhases();
    return 0;
}

// slot 14 (0x62EAB0)
int CIFVScrollColumnView::OnPhaseMiddle()
{
    return 0;   // an empty function; EAX is left as it was
}

// slot 36 (0x62E6E0)
int CIFVScrollColumnView::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pVScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pVScroll->ScrollBy(0);
    m_nScrollOffset = m_nLineHeight * m_pVScroll->m_nPos;
    MovePagesToScrollOffset();
    return 1;
}

// slot 49 (0x62E5C0)
void CIFVScrollColumnView::RefreshLayout()
{
    LayoutColumns();
    if ( !m_pVScroll )
        return;
    const int nHidden = GetContentExtent() - GetVisibleExtent();
    if ( nHidden > 0 )
        m_pVScroll->SetRange(0, (m_nLineHeight + nHidden - 1) / m_nLineHeight, 1);
    else
        m_pVScroll->SetRange(0, 0, 0);
    m_pVScroll->SetPos(0);
    m_nScrollOffset = 0;
}

// CLinkedScroll slot 1 (0x62E640)
void CIFVScrollColumnView::OnScrollPos(int nPos)
{
    m_nScrollOffset = nPos * m_nLineHeight;
    MovePagesToScrollOffset();
}

// CLinkedScroll slot 2 (0x62DDD0)
int CIFVScrollColumnView::GetContentExtent()
{
    return m_nContentHeight;
}

// CLinkedScroll slot 3 (0x62DDE0)
int CIFVScrollColumnView::GetVisibleExtent()
{
    SIZE sizeView;
    GetSize(&sizeView);
    return sizeView.cy;
}

// The shown pages' tops m_nScrollOffset above the view's top (the loop of 0x62E640 / 0x62E6E0).
void CIFVScrollColumnView::MovePagesToScrollOffset()
{
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    for ( ColumnVector::iterator it = m_vecColumns.begin(); it != m_vecColumns.end(); ++it )
    {
        if ( it->pCurrentPage )
        {
            RECT rcPage;
            it->pCurrentPage->GetRect(&rcPage);
            it->pCurrentPage->MoveTo(rcPage.left, rcView.top - m_nScrollOffset);
        }
    }
}

// 0x62E0F0
void CIFVScrollColumnView::SetScrollBarTexture(const char* pszTexture)
{
    m_pVScroll->SetPrimaryTextureName(LString(pszTexture), 0, 0);
}

// 0x62E150
void CIFVScrollColumnView::SetScrollBarTextures(const char* pszUp, const char* pszDown, const char* pszThumb)
{
    if ( !m_pVScroll )
        return;
    m_pVScroll->SetUpTexture(LString(pszUp));
    m_pVScroll->SetDownTexture(LString(pszDown));
    m_pVScroll->SetThumbTexture(LString(pszThumb));
}

// 0x62E470
void CIFVScrollColumnView::LayoutColumns()
{
    POINT ptView;
    GetPosition(&ptView);
    m_nContentWidth = 0;
    m_nContentHeight = 0;
    for ( ColumnVector::iterator it = m_vecColumns.begin(); it != m_vecColumns.end(); ++it )
    {
        // The original moves the page without checking it (every column has a page here).
        it->pCurrentPage->MoveTo(ptView.x + m_nContentWidth, ptView.y);
        SIZE sizePage;
        it->pCurrentPage->GetSize(&sizePage);
        m_nContentWidth += it->nWidth;
        if ( m_nContentHeight <= sizePage.cy )
            m_nContentHeight = sizePage.cy;
    }
}

// 0x7DC940
int CIFVScrollColumnView::AddColumn(int nWidth)
{
    const int nCount = (int)m_vecColumns.size();
    if ( nCount )
    {
        const SVScrollColumn& last = m_vecColumns[nCount - 1];
        m_vecColumns.push_back(SVScrollColumn(nCount, last.nLeft + last.nWidth, nWidth));
    }
    else
    {
        m_vecColumns.push_back(SVScrollColumn(0, 0, nWidth));
    }
    return (int)m_vecColumns.size() - 1;
}

// 0x7DBAE0
CIFWnd* CIFVScrollColumnView::AddColumnControl(UINT nColumn, CIFWnd* pWnd, BOOL bShow)
{
    if ( m_vecColumns.empty() || m_vecColumns.size() <= nColumn || !pWnd )
        return NULL;
    SVScrollColumn& column = m_vecColumns.at(nColumn);
    column.mapPages.insert(SVScrollColumn::PageMap::value_type(pWnd->GetControlId(), pWnd));
    if ( bShow || !column.pCurrentPage )
    {
        if ( column.pCurrentPage )
            column.pCurrentPage->SetVisible(0);
        pWnd->SetVisible(1);
        column.pCurrentPage = pWnd;
        RefreshLayout();
        return pWnd;
    }
    pWnd->SetVisible(0);
    return pWnd;
}

// 0x7DBBF0
CIFWnd* CIFVScrollColumnView::SelectColumnPage(UINT nColumn, int nPageId)
{
    if ( m_vecColumns.empty() || nColumn >= m_vecColumns.size() )
        return NULL;
    CIFWnd* pPage = m_vecColumns[nColumn].SelectPage(nPageId);
    RefreshLayout();
    return pPage;
}

// 0x7E2F80
void CIFVScrollColumnView::RemoveColumnControl(UINT nColumn, CIFWnd* pWnd, int /*nUnused*/)
{
    if ( m_vecColumns.empty() || m_vecColumns.size() <= nColumn || !pWnd )
        return;
    SVScrollColumn::PageMap& pages = m_vecColumns.at(nColumn).mapPages;
    SVScrollColumn::PageMap::iterator it = pages.find(pWnd->GetControlId());
    if ( it == pages.end() )
        return;
    CGWnd::ScheduleWindowDelete(it->second);
    pages.erase(it);
}
