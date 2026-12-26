#include "CIFScrollManager.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EECAD4 (registered at 0xD740D0): "CIFScrollManager", sizeof 0x7E4, base CIFFrame.
SGWndRuntimeClass g_CIFScrollManagerRuntimeClass("CIFScrollManager", CIFScrollManager::CreateObject,
                                                 CIFScrollManager::DestroyObject, &g_CIFFrameRuntimeClass,
                                                 sizeof(CIFScrollManager), 0);

// 0xDD1A18: the CIFScrollManager message map (entries 0xEC2060: OnScrollChanged), walked by the
// unported dispatcher.
BEGIN_MSGMAP(CIFScrollManager, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x1, 10, 10, MSGSIG_V_MESSAGE_HWND, CIFScrollManager::OnScrollChanged)   // 0x812820
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifscrollmanager.txt";

    const int SCROLL_BAR_WIDTH  = 16;
    const int SCROLL_BAR_INSET  = 16;   // the bar sits this far inside the right edge and below the top
    const int SCROLL_BAR_SHRINK = 48;   // the bar is this much (plus both margins) shorter than the window
    const int INITIAL_STEPS     = 10;   // ConfigureMargins' range 0 .. 10
}

// 0x812630: one column, the scroll bar always shown, five items a page, no margins.
CIFScrollManager::CIFScrollManager()   // : CIFFrame() (0x8151E0)
    : m_nColumnCount(1),
      m_bAlwaysShowScrollBar(1),
      m_bKeepItemVisibility(0),
      m_bLayoutFlag(0),
      m_nMarginX(0),
      m_nMarginY(0),
      m_nTopOffset(0),
      m_nColumnWidth(0),
      m_nVisibleItems(5),
      m_nItemCount(0),
      m_pScrollBar(NULL)
{
    // m_nRowHeight is left uninitialised (the owner sets it).
}

// 0x8125A0 (scalar deleting 0x812610, CTextBoard thunk 0x8125F0): the item list, then ~CIFFrame
// (0x815210). The item windows belong to their parents.
CIFScrollManager::~CIFScrollManager()
{
}

// 0x8126F0
CIFScrollManager* CIFScrollManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFScrollManager));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFScrollManager();
}

// 0x812360
void CIFScrollManager::DestroyObject(CIFScrollManager* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFScrollManager();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x8125E0)
void* CIFScrollManager::GetClassMetadataAddress()
{
    return &g_CIFScrollManagerRuntimeClass;
}

// slot 1 (0x812600): the dword at record+0x0C (0xEECAE0).
INT_PTR CIFScrollManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFScrollManagerRuntimeClass.pParent;
}

// slot 3 (0x812380)
void* CIFScrollManager::GetSharedDispatchMetadata()
{
    return &g_CIFScrollManagerMessageMap;
}

// slot 10 (0x812760)
char CIFScrollManager::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pScrollBar = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL_BAR, true));
    ConfigureMargins(0, 0);
    return 1;
}

// slot 12 (0x812390)
void CIFScrollManager::UpdateChildrenAndOrder()
{
}

// slot 23 (0x812BB0)
int CIFScrollManager::SetVisible(unsigned char bVisible)
{
    int nResult = CIFWnd::SetVisible(bVisible);
    if ( !m_bKeepItemVisibility && !m_items.empty() )
    {
        for ( LList<CIFWnd*>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it )
            (*it)->SetVisible(bVisible);
    }
    return nResult;
}

// slot 36 (0x8123A0)
int CIFScrollManager::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);   // one line step
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollBy(0);
    return 1;
}

// 0x812420
void CIFScrollManager::ConfigureMargins(int nMarginX, int nMarginY)
{
    m_nMarginX = nMarginX;
    m_nMarginY = nMarginY;
    RECT rcWnd;   // {x, y, cx, cy}
    GetRect(&rcWnd);
    const int nBarX      = rcWnd.right - nMarginX + rcWnd.left - SCROLL_BAR_INSET;
    const int nBarY      = rcWnd.top + m_nTopOffset + nMarginY + SCROLL_BAR_INSET;
    const int nBarHeight = rcWnd.bottom - (2 * nMarginY + SCROLL_BAR_SHRINK);
    m_pScrollBar->SetVisible(1);
    m_pScrollBar->SetExtentAlias(SCROLL_BAR_WIDTH, nBarHeight);
    m_pScrollBar->MoveTo(nBarX, nBarY);
    m_pScrollBar->Initialize((short)nBarHeight, 0, INITIAL_STEPS, 1);
}

// 0x812560
void CIFScrollManager::ClearItems()
{
    m_items.clear();
    m_nItemCount = 0;
}

// 0x812580 (same body as ClearItems)
void CIFScrollManager::ClearItemList()
{
    m_items.clear();
    m_nItemCount = 0;
}

void CIFScrollManager::PlaceItem(CIFWnd* pItem, const RECT& rcWnd, int nIndex, int nRow)
{
    pItem->MoveTo(rcWnd.left + m_nMarginX + nIndex % m_nColumnCount * m_nColumnWidth,
                  rcWnd.top + m_nMarginY + m_nRowHeight * nRow);
}

// 0x812820
void CIFScrollManager::OnScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    RECT rcWnd;   // {x, y, cx, cy}
    GetRect(&rcWnd);
    int nFirstRow = 0;
    if ( m_pScrollBar && m_pScrollBar->GetLineStep() )
        nFirstRow = m_pScrollBar->m_nPos / m_pScrollBar->GetLineStep();

    int nIndex = 0;
    for ( LList<CIFWnd*>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++nIndex )
    {
        CIFWnd* pItem = *it;
        const int nRow = nIndex / m_nColumnCount;
        if ( nRow < nFirstRow || nRow >= nFirstRow + m_nVisibleItems / m_nColumnCount )
            pItem->SetVisible(0);
        else
            pItem->SetVisible(1);
        PlaceItem(pItem, rcWnd, nIndex, nRow - nFirstRow);
    }
}

// 0x812970
void CIFScrollManager::ArrangeItems()
{
    RECT rcWnd;   // {x, y, cx, cy}
    GetRect(&rcWnd);
    const int nTrackLength = rcWnd.bottom - (2 * m_nMarginY + SCROLL_BAR_SHRINK) - m_nTopOffset;
    int nOverflow = m_nItemCount - m_nVisibleItems;
    if ( nOverflow < 0 )
        nOverflow = 0;
    if ( m_nItemCount > m_nVisibleItems )
    {
        // One scroll step per row beyond the first page.
        int nSteps;
        if ( nOverflow == 1 )
        {
            nSteps = 1;
        }
        else
        {
            if ( !(nOverflow % m_nColumnCount) )
                --nOverflow;
            nSteps = nOverflow / m_nColumnCount + 1;
        }
        m_pScrollBar->Initialize((short)nTrackLength, 0, nSteps, 1);
        m_pScrollBar->SetVisible(1);
    }
    else
    {
        m_pScrollBar->Initialize((short)nTrackLength, 0, 0, 0);
        m_pScrollBar->SetVisible(m_bAlwaysShowScrollBar ? 1 : 0);
    }

    int nIndex = 0;
    for ( LList<CIFWnd*>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++nIndex )
    {
        CIFWnd* pItem = *it;
        PlaceItem(pItem, rcWnd, nIndex, nIndex / m_nColumnCount);
        pItem->SetVisible(nIndex < m_nVisibleItems ? 1 : 0);
    }
    m_pScrollBar->SetPos(m_pScrollBar->GetMin());
    m_pScrollBar->RequestTailReorder();
}

// 0x812C20
void CIFScrollManager::InsertItem(CIFWnd* pItem, int nMode, int nRef)
{
    typedef LList<CIFWnd*>::Type::iterator Iter;
    switch ( nMode )
    {
    case INSERT_BACK:
        m_items.push_back(pItem);
        break;
    case INSERT_FRONT:
        m_items.push_front(pItem);
        break;
    case INSERT_BEFORE_INDEX:
    case INSERT_AFTER_INDEX:
        {
            // The nRef-th item (1-based); stepping past the end is the checked iterator's error.
            Iter it = m_items.begin();
            for ( int n = 1; n < nRef; ++n )
                ++it;
            if ( nMode == INSERT_AFTER_INDEX )
            {
                if ( it == m_items.end() || ++it == m_items.end() )
                {
                    m_items.push_back(pItem);
                    break;
                }
            }
            m_items.insert(it, pItem);
        }
        break;
    case INSERT_BEFORE_ID:
        {
            Iter it = m_items.begin();
            while ( it != m_items.end() && (*it)->GetControlId() != nRef )
                ++it;
            m_items.insert(it, pItem);
        }
        break;
    case INSERT_AFTER_ID:
        {
            Iter it = m_items.begin();
            while ( it != m_items.end() && (*it)->GetControlId() != nRef )
                ++it;
            if ( it == m_items.end() || ++it == m_items.end() )
                m_items.push_back(pItem);
            else
                m_items.insert(it, pItem);
        }
        break;
    }
    // Any mode (also an unknown one) counts one more item.
    ++m_nItemCount;
    ArrangeItems();
}

// 0x812ED0
void CIFScrollManager::RemoveItem(CIFWnd* pItem)
{
    for ( LList<CIFWnd*>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it )
    {
        if ( *it == pItem )
        {
            m_items.erase(it);
            --m_nItemCount;
            ArrangeItems();
            return;
        }
    }
}
