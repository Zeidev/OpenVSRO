#include "CIFListCtrl.h"
#include "CGFontTexture.h"                      // the rows' laid-out texts
#include "CNGFontCharManager.h"                 // SNGFont (the window's font context)
#include "SIFColorVertex.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds, the render-state flush
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DVIEWPORT9, D3DTSS_*, D3DPT_TRIANGLEFAN
#include <new>                                  // placement new
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)

// --- runtime-class records ---
// 0x00EE9580 (registered at 0xD6A810): "CIFListCtrl", sizeof 0x3CC, base CIFWnd.
SGWndRuntimeClass g_CIFListCtrlRuntimeClass("CIFListCtrl", CIFListCtrl::CreateObject,
                                            CIFListCtrl::DestroyObject, &g_CIFWndRuntimeClass,
                                            sizeof(CIFListCtrl), 0);

// --- render-state caches (the stage-0 texture-stage states) ---

namespace
{
    // What the handlers of the row messages (0x806D / 0x806E) get in place of a MSG: two pointers, to
    // an argument and to an info block.
    struct SListNotifyMessage
    {
        void* pArgument;   // +0x00 0x806D: the row's list iterator; 0x806E: an unset int
        int*  pInfo;       // +0x04 0x806D: pInfo[3] = the selected row; 0x806E: pInfo[1]
    };
    C_ASSERT(sizeof(SListNotifyMessage) == 8);

    enum
    {
        NOTIFY_INFO_DWORDS    = 4,
        SELECTED_INFO_ROW     = 3,
        ACTIVATED_INFO_ROW    = 1,
    };

    const DWORD kSelectionRectColor = 0xFF0686C2;
    const int   kDefaultRowHeight   = 23;
    const int   kNoLimit            = 0x7FFFFFFF;

    // The vertical text alignment of the text board (CTextBoard::m_layoutValue2) and the horizontal one
    // (m_layoutValue1).
    enum { VALIGN_CENTER = 1, VALIGN_BOTTOM = 2 };
    enum { HALIGN_CENTER = 1, HALIGN_RIGHT = 2 };

    int ClampToZero(int n)
    {
        return n < 0 ? 0 : n;
    }
}

// 0x639680
CIFListCtrl::CIFListCtrl()   // : CIFWnd() (0x654520), CLinkedScroll() (0x65A5E0), m_items (empty)
{
    m_nSelectedRow = -1;
    m_nHoverRow = -1;
    m_dwDefaultTextColor = 0xFFFFFFFF;
    m_dwSelectedTextColor = 0xFFFFFFFF;
    m_dwHoverTextColor = 0xFFFFFFFF;
    m_nMaxVisibleRows = kNoLimit;
    m_nMaxItems = kNoLimit;
    m_nFirstVisibleRow = 0;
    m_nRowHeight = kDefaultRowHeight;
    m_bBottomAlign = 0;
    m_bTextHitTest = 0;
    m_bTrackHover = 0;
    m_nItemCount = 0;
    m_bShowHoverRect = 0;
    m_bShowSelectionRect = 0;
    m_bFullRowHitTest = 0;
    m_bFullRowHeightRect = 0;
    m_bTextWidthRect = 0;
    m_by388 = 0;
    m_nTextOffsetX = 0;
    m_nTextOffsetY = 0;
    m_dwSelectionRectColor = kSelectionRectColor;
    m_dwHoverRectColor = 0;
    m_bTextRows = 1;
}

// 0x63AC60 (scalar deleting 0x63B0C0, CTextBoard thunk 0x6397C0)
CIFListCtrl::~CIFListCtrl()
{
    DeleteAllItems();
    // m_items (cleared again and its head freed), ~CLinkedScroll (0x65A5F0), ~CIFWnd (0x653720) -
    // implicit.
}

// 0x6398F0
CIFListCtrl* CIFListCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFListCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFListCtrl();
}

// 0x638AD0
void CIFListCtrl::DestroyObject(CIFListCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFListCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6397B0)
void* CIFListCtrl::GetClassMetadataAddress()
{
    return &g_CIFListCtrlRuntimeClass;
}

// slot 1 (0x6397D0): the dword at record+0x0C (0xEE958C).
INT_PTR CIFListCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFListCtrlRuntimeClass.pParent;
}

// slot 10 (0x638B20)
char CIFListCtrl::OnCreate(int /*nParam*/)
{
    return 1;
}

// CLinkedScroll slot 1 (0x638C80)
void CIFListCtrl::OnScrollPos(int nPos)
{
    m_nFirstVisibleRow = ClampToZero(nPos);
}

// CLinkedScroll slot 2 (0x638CD0)
int CIFListCtrl::GetContentExtent()
{
    return m_nItemCount;
}

// CLinkedScroll slot 3 (0x638BA0)
int CIFListCtrl::GetVisibleExtent()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    int nRows = rc.bottom / m_nRowHeight;
    if ( rc.bottom % m_nRowHeight > m_nRowHeight / 2 )
        ++nRows;
    return nRows;
}

// slot 13 (0x639AB0)
int CIFListCtrl::DispatchEnabledPhases()
{
    CIFWnd::DispatchEnabledPhases();

    RECT rcClient;   // {x, y, cx, cy}
    GetClientAreaRect(&rcClient);
    // A plain list (not a derived one) clips its rows to the client area.
    if ( IsExactKindOf(&g_CIFListCtrlRuntimeClass) )
    {
        D3DVIEWPORT9 viewport;
        viewport.X = rcClient.left;
        viewport.Y = rcClient.top;
        viewport.Width = rcClient.right;
        viewport.Height = rcClient.bottom;
        viewport.MinZ = 0.0f;
        viewport.MaxZ = 1.0f;
        g_RStateMgr.m_pDevice->SetViewport(&viewport);
    }

    int nRowLeft = rcClient.left;
    int nRowTop = rcClient.top;
    int nRowRight = rcClient.left + rcClient.right;
    SNGFont* pWindowFont = reinterpret_cast<SNGFont*>(m_fontContextHandle);
    LWString strText;
    SIZE sizeText;
    switch ( m_layoutValue2 )
    {
    case VALIGN_CENTER:
        if ( m_bTextRows )
        {
            // The window text, replaced by the first row's text when there is one.
            strText = GetText();
            if ( !m_items.empty() )
                m_items.front().pFont->GetText(&strText);
            pWindowFont->MeasureWideString(&sizeText, &strText, SNGFont::STYLE_REGULAR);
            nRowTop += (m_nRowHeight - sizeText.cy) / 2;
        }
        else
        {
            int nHeight = 0;
            if ( !m_items.empty() )
            {
                SIZE sizeWnd;
                m_items.front().pWnd->GetSize(&sizeWnd);
                nHeight = sizeWnd.cy;
            }
            nRowTop += (int)((unsigned int)(m_nRowHeight - nHeight) >> 1);
        }
        break;
    case VALIGN_BOTTOM:
        // The first row's text, then replaced by the window text (the order of the original).
        if ( !m_items.empty() )
            m_items.front().pFont->GetText(&strText);
        strText = GetText();
        pWindowFont->MeasureWideString(&sizeText, &strText, SNGFont::STYLE_REGULAR);
        nRowTop += m_nRowHeight - sizeText.cy;
        break;
    }

    if ( m_bBottomAlign )
    {
        int nCount = GetContentExtent();
        if ( nCount < m_nMaxVisibleRows )
            nRowTop += GetRowHeight() * (m_nMaxVisibleRows - nCount);
    }

    SIZE sizeRow = { 0, 0 };   // kept from the previous row when an image row has no window
    int nRow = 0;
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++nRow )
    {
        SIFListItem& item = *it;
        if ( item.byType == SIFListItem::TYPE_IMAGE && item.pWnd )
            item.pWnd->SetVisible(0);

        int nFirst = m_nFirstVisibleRow;
        if ( nRow < nFirst || nRow >= ClampToZero(nFirst) + m_nMaxVisibleRows )
            continue;

        if ( item.byType == SIFListItem::TYPE_IMAGE )
        {
            if ( item.pWnd )
                item.pWnd->GetSize(&sizeRow);
        }
        else
        {
            sizeRow.cx = item.pFont->GetTextWidth();
            sizeRow.cy = item.pFont->GetTextHeight();
        }
        float fWidth = (float)sizeRow.cx;
        float fHeight = (float)sizeRow.cy;

        // The horizontal alignment moves the row's left edge (kept for the next rows).
        switch ( m_layoutValue1 )
        {
        case HALIGN_CENTER:
            nRowLeft += (int)((double)(nRowRight - nRowLeft) - fWidth) / 2;
            nRowRight = nRowLeft + (int)fWidth;
            break;
        case HALIGN_RIGHT:
            nRowLeft = (int)((double)nRowRight - fWidth);
            break;
        }

        if ( nRow == m_nSelectedRow && m_bShowSelectionRect )
        {
            float fBarHeight = m_bFullRowHeightRect ? (float)m_nRowHeight : fHeight;
            float fBarWidth = m_bTextWidthRect ? fWidth + (float)m_nTextOffsetX : (float)rcClient.right;
            RenderSelectionRect(rcClient.left, (int)(fBarWidth + (float)rcClient.left), nRowTop,
                                (int)((float)nRowTop + fBarHeight), 0);
        }
        if ( nRow == m_nHoverRow && m_bShowHoverRect )
        {
            float fBarHeight = m_bFullRowHeightRect ? (float)m_nRowHeight : fHeight;
            float fBarWidth = m_bTextWidthRect ? fWidth + (float)m_nTextOffsetX : (float)rcClient.right;
            RenderSelectionRect(rcClient.left, (int)(fBarWidth + (float)rcClient.left), nRowTop,
                                (int)((float)nRowTop + fBarHeight), 1);
        }

        float fTextX = (float)(nRowLeft + m_nTextOffsetX);
        float fTextY = (float)(nRowTop + m_nTextOffsetY);
        if ( item.pFont )
            item.pFont->DrawTextAt((int)fTextX, (int)fTextY, GetAlpha());
        RestoreTextureAlphaModes();
        if ( item.byType == SIFListItem::TYPE_IMAGE )
        {
            item.pWnd->MoveTo(nRowLeft, nRowTop);
            item.pWnd->SetVisible(1);
        }
        nRowTop += m_nRowHeight;
    }

    if ( IsExactKindOf(&g_CIFListCtrlRuntimeClass) )
        RestoreFullViewport();
    return 0;
}

// slot 17 (0x63AD10)
char CIFListCtrl::DispatchInputTree(MSG* pMsg)
{
    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        if ( m_bTrackHover )
        {
            ClearHover();
            int nRow = HitTestItem(pMsg);
            if ( nRow >= 0 )
                SetItemGroupState(nRow, 1);
        }
        return 0;

    case WM_LBUTTONDOWN:
    {
        SetCapture();
        if ( m_nHoverRow >= 0 )
            return 1;
        int nRow = HitTestItem(pMsg);
        if ( nRow >= 0 )
            SetItemGroupState(nRow, 2);
        return 0;
    }

    case WM_LBUTTONUP:
    {
        if ( !IsCapture() )
            return 0;
        ReleaseCapture();
        int x = pMsg->pt.x;
        int y = pMsg->pt.y;
        if ( !ContainsPoint(x, y) )
            return 1;

        RECT rcClient;   // {x, y, cx, cy}
        GetClientAreaRect(&rcClient);
        if ( y - rcClient.top < 0 )
            return 1;
        int nRow = (y - rcClient.top) / m_nRowHeight;
        if ( m_bBottomAlign && GetContentExtent() < m_nMaxVisibleRows )
            nRow += GetContentExtent() - m_nMaxVisibleRows;
        nRow += ClampToZero(m_nFirstVisibleRow);
        if ( nRow < 0 || nRow >= GetContentExtent() )
            return 1;

        // A copy of the released row (its text width decides a text-only hit).
        SIFListItem item;
        LList<SIFListItem>::Type::iterator it = m_items.begin();
        for ( int i = 0; it != m_items.end(); ++it, ++i )
        {
            if ( i == nRow )
            {
                item = *it;
                break;
            }
        }
        if ( !m_bTextHitTest || x <= rcClient.left + item.pFont->GetTextWidth() )
        {
            SetSelectedRow(nRow);
            int anInfo[NOTIFY_INFO_DWORDS];   // only the row is set
            anInfo[SELECTED_INFO_ROW] = m_nSelectedRow;
            SListNotifyMessage msg;
            msg.pArgument = &it;
            msg.pInfo = anInfo;
            BubbleMessage(GetControlId(), MSG_ITEM_SELECTED, reinterpret_cast<const MSG*>(&msg), NULL);
        }
        return 1;
    }

    case WM_LBUTTONDBLCLK:
    {
        int nArgument;                    // passed unset
        int anInfo[NOTIFY_INFO_DWORDS];   // only the row is set - at [1], unlike 0x806D's [3]
        anInfo[ACTIVATED_INFO_ROW] = m_nSelectedRow;
        SListNotifyMessage msg;
        msg.pArgument = &nArgument;
        msg.pInfo = anInfo;
        BubbleMessage(GetControlId(), MSG_ITEM_ACTIVATED, reinterpret_cast<const MSG*>(&msg), NULL);
        return 1;
    }
    }
    return 0;
}

// slot 19 (0x63ABA0)
void CIFListCtrl::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message == 0x400A && m_bTrackHover )   // mouse left the window
        ClearHover();
    CIFWnd::OnWndMessage(pMsg);
}

// slot 49 (0x63B0E0)
void CIFListCtrl::RenderSelectionRect(int nLeft, int nRight, int nTop, int nBottom, char nKind)
{
    SIFColorVertex aVertices[4];
    aVertices[0].x = (float)nLeft;   aVertices[0].y = (float)nTop;
    aVertices[1].x = (float)nRight;  aVertices[1].y = (float)nTop;
    aVertices[2].x = (float)nRight;  aVertices[2].y = (float)nBottom;
    aVertices[3].x = (float)nLeft;   aVertices[3].y = (float)nBottom;
    for ( int i = 0; i < 4; ++i )
    {
        aVertices[i].z = 1.0f;
        aVertices[i].rhw = 0.1f;
        // The original leaves the colour unset for any other nKind (never passed).
        if ( nKind == 0 )
            aVertices[i].dwColor = m_dwSelectionRectColor;
        else if ( nKind == 1 )
            aVertices[i].dwColor = m_dwHoverRectColor;
        else
            aVertices[i].dwColor = 0;
    }

    g_RStateMgr.SetFVF(SIFColorVertex::FVF);
    g_RStateMgr.SetTexture(0, NULL);
    ApplyTextureFactor(0);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aVertices, sizeof(SIFColorVertex));

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    RestoreTextureAlphaModes();
}

// 0x63A560
int CIFListCtrl::AddItem(int nIndex, LWString strText, DWORD_PTR dwData, DWORD dwColor)
{
    SIFListItem item;
    item.dwData = dwData;
    item.dwColor = dwColor;
    item.pFont = new CGFontTexture((int)m_fontContextHandle);
    item.pFont->SetBackColor(0);
    item.pFont->SetAllColorSlots(dwColor);
    item.pFont->SetText(&strText);
    item.byId = SIFListItem::ID_GROUP_START;
    if ( !dwColor )
    {
        item.pFont->SetColorSlot(5, m_dwDefaultTextColor);
        item.pFont->SetColorSlot(2, m_dwSelectedTextColor);
        item.pFont->SetColorSlot(1, m_dwHoverTextColor);
    }
    m_bTextRows = 1;
    return InsertItem(nIndex, &item);
}

// 0x63A380
int CIFListCtrl::InsertItem(int nIndex, SIFListItem* pItem)
{
    if ( nIndex < 0 )
    {
        // BUG(CL-2309): 0x63A395 zero-extends byId, then 0x63A399 compares it with DWORD -1, so
        // the original's "give a group start the row index" never runs; 0xFF stays in byId.
        m_items.push_back(*pItem);
        ++m_nItemCount;
        UpdateScrollBar(1);
        return pItem->byId;
    }

    int nResult = nIndex;
    bool bInserted = false;
    if ( m_items.size() > (unsigned int)nIndex )
    {
        int i = 0;
        for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
        {
            if ( i == nIndex )
            {
                m_items.insert(it, *pItem);
                bInserted = true;
                break;
            }
        }
    }
    if ( !bInserted )
        m_items.push_back(*pItem);

    ++m_nItemCount;
    if ( !bInserted )
        nResult = m_nItemCount - 1;
    int nVisible = GetVisibleExtent();
    if ( GetContentExtent() > nVisible )
        ++m_nFirstVisibleRow;
    if ( m_nSelectedRow >= 0 && m_nSelectedRow >= nIndex )
        ++m_nSelectedRow;
    UpdateScrollBar(1);
    return nResult;
}

// 0x63AFF0
char CIFListCtrl::DeleteItem(int nIndex)
{
    int i = 0;
    LList<SIFListItem>::Type::iterator it = m_items.begin();
    for ( ; ; ++it, ++i )
    {
        if ( it == m_items.end() )
            return 0;
        if ( i == nIndex )
            break;
    }
    if ( it->pFont )
        delete it->pFont;
    m_items.erase(it);
    --m_nItemCount;

    if ( m_nSelectedRow > nIndex )
        --m_nSelectedRow;
    else if ( m_nSelectedRow == nIndex )
        m_nSelectedRow = -1;
    if ( nIndex < m_nFirstVisibleRow || m_nFirstVisibleRow > 0 )
        --m_nFirstVisibleRow;
    UpdateScrollBar(0);
    return 1;
}

// 0x63A860
void CIFListCtrl::DeleteAllItems()
{
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it )
    {
        if ( it->pFont )
            delete it->pFont;
        if ( it->pWnd )
            CGWnd::ScheduleWindowDelete(it->pWnd);
    }
    m_items.clear();
    m_nItemCount = 0;
    m_nFirstVisibleRow = 0;
}

// 0x638B70
void CIFListCtrl::UpdateScrollBar(int /*nUnused*/)
{
    if ( m_nItemCount <= m_nMaxItems )
        SyncScrollBar();
    else
        DeleteItem(0);   // calls back here until the rows fit
}

// 0x63A260
char CIFListCtrl::GetItemText(int nIndex, LWString* pOut)
{
    int i = 0;
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( i == nIndex )
        {
            it->pFont->GetText(pOut);
            return 1;
        }
    }
    return 0;
}

// 0x63A2C0
char CIFListCtrl::GetItemData(int nIndex, DWORD_PTR* pOut)
{
    int i = 0;
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( i == nIndex )
        {
            *pOut = it->dwData;
            return 1;
        }
    }
    return 0;
}

// 0x63A940
SIFListItem* CIFListCtrl::GetSelectedItem()
{
    if ( m_items.empty() )
        return NULL;
    int i = 0;
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( i == m_nSelectedRow )
            return &*it;
    }
    return NULL;
}

// 0x63A0A0
int CIFListCtrl::MeasureItemWidths()
{
    int nWidth = 0;
    int nWidest = 0;
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it )
    {
        nWidth = it->pFont->GetTextWidth();
        if ( nWidth > nWidest )
            nWidest = nWidth;
    }
    // The original returns the last row's width.
    return nWidest;
}

// 0x638BE0
char CIFListCtrl::SetSelectedRow(int nRow)
{
    if ( nRow < 0 || nRow >= GetContentExtent() )
    {
        m_nSelectedRow = -1;
        return 0;
    }
    m_nSelectedRow = nRow;
    return 1;
}

// 0x63A100
int CIFListCtrl::SetItemGroupState(int nRow, int nState)
{
    if ( nRow < 0 || nRow >= GetContentExtent() )
        return 0;

    // Find row nRow and the start of its group (the first row when no group start precedes it).
    LList<SIFListItem>::Type::iterator itGroup = m_items.begin();
    int i = 0;
    for ( LList<SIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( it->byId == SIFListItem::ID_GROUP_START )
            itGroup = it;
        if ( i == nRow )
        {
            if ( nState == 1 )
                m_nHoverRow = nRow;
            break;
        }
    }

    // The group start and its following rows up to the next group start.
    if ( itGroup->pFont )
        itGroup->pFont->SelectState(nState);
    for ( ++itGroup; itGroup != m_items.end(); ++itGroup )
    {
        if ( itGroup->byId == SIFListItem::ID_GROUP_START )
            break;
        if ( itGroup->pFont )
            itGroup->pFont->SelectState(nState);
    }
    return 0;
}

// 0x63AA30
void CIFListCtrl::ClearHover()
{
    SetItemGroupState(m_nHoverRow, 0);
    m_nHoverRow = -1;
}

// 0x63AA50
int CIFListCtrl::HitTestItem(const MSG* pMsg)
{
    RECT rcClient;   // {x, y, cx, cy}
    GetClientAreaRect(&rcClient);
    int x = pMsg->pt.x;
    int y = pMsg->pt.y;
    if ( y - rcClient.top < 0 )
        return -1;

    int nRow = (y - rcClient.top) / m_nRowHeight;
    if ( m_bBottomAlign && GetContentExtent() < m_nMaxVisibleRows )
        nRow += GetContentExtent() - m_nMaxVisibleRows;
    nRow += ClampToZero(m_nFirstVisibleRow);
    if ( nRow > GetContentExtent() )
        return -1;

    int i = 0;
    LList<SIFListItem>::Type::iterator it = m_items.begin();
    for ( ; ; ++it, ++i )
    {
        if ( it == m_items.end() )
            return -1;
        if ( i == nRow )
            break;
    }

    int nRight;
    if ( m_bFullRowHitTest )
    {
        nRight = rcClient.left + rcClient.right;
    }
    else
    {
        if ( it->pFont && x <= rcClient.left + it->pFont->GetTextWidth() )
            return nRow;
        if ( !it->pWnd )
            return -1;
        SIZE sizeWnd;
        it->pWnd->GetSize(&sizeWnd);
        nRight = rcClient.left + sizeWnd.cx;
    }
    if ( x > nRight )
        return -1;
    return nRow;
}
