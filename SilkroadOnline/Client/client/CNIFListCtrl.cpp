#include "CNIFListCtrl.h"
#include "CNGFontTexture.h"                     // the rows' laid-out texts
#include "CNGFontCharManager.h"                 // SNGFont (the window's font context)
#include "SIFColorVertex.h"
#include "IFDrawHelpers.h"                      // RestoreTextureAlphaModes
#include "CD3DApplication.h"                    // g_nBackBufferWidth / g_nBackBufferHeight
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DVIEWPORT9, D3DTSS_*, D3DPT_TRIANGLEFAN
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)

// --- runtime-class records ---
// 0x0115E0F0 (registered at 0xD64AC0): "CNIFListCtrl", sizeof 0x3A4, base CNIFWnd.
SGWndRuntimeClass g_CNIFListCtrlRuntimeClass("CNIFListCtrl", CNIFListCtrl::CreateObject,
                                             CNIFListCtrl::DestroyObject, &g_CNIFWndRuntimeClass,
                                             sizeof(CNIFListCtrl), 0);

namespace
{
    // What the handlers of the row messages (0x2806E / 0x2806F) get in place of a MSG: two pointers,
    // to an argument and to an info block.
    struct SListNotifyMessage
    {
        void* pArgument;   // +0x00 0x2806E: the row number; 0x2806F: an unset int
        int*  pInfo;       // +0x04 0x2806E: pInfo[3] = the selected row; 0x2806F: pInfo[1]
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
    const DWORD_PTR kNoNotifyData       = 0xFFFFFFFF;   // rows with this value do not notify a release

    // The vertical text alignment of the text board (CNIFTextBoard::m_layoutValue2) and the horizontal
    // one (m_layoutValue1).
    enum { VALIGN_CENTER = 1, VALIGN_BOTTOM = 2 };
    enum { HALIGN_CENTER = 1, HALIGN_RIGHT = 2 };

    int ClampToZero(int n)
    {
        return n < 0 ? 0 : n;
    }
}

// 0x483130
void SNIFListItem::CreateText(SNGFont* pWindowFont, DWORD dwColorAll, LWString strText, DWORD dwStateFlags)
{
    pFont = new CNGFontTexture(pWindowFont);
    pFont->SetAllColorSlots(dwColorAll);
    pFont->SetMaskSlot(CNGFontTexture::SLOT_ALL, dwStateFlags);
    pFont->SetText(strText.c_str());
}

// 0x483200
CNIFListCtrl::CNIFListCtrl()   // : CNIFWnd() (0x46C3D0), CNLinkedScroll() (0x479510), m_items (empty)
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
    m_by364 = 0;
    m_nTextOffsetX = 0;
    m_nTextOffsetY = 0;
    m_dwSelectionRectColor = kSelectionRectColor;
    m_dwHoverRectColor = 0;
}

// 0x483390 (scalar deleting 0x483330, CNIFTextBoard thunk 0x4854B0)
CNIFListCtrl::~CNIFListCtrl()
{
    DeleteAllItems();
    // m_items (cleared again, 0x484DF0, and its head freed), ~CNLinkedScroll (0x479520), ~CNIFWnd
    // (0x46C690) - implicit.
}

// 0x483050
CNIFListCtrl* CNIFListCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFListCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFListCtrl();
}

// 0x4830C0
void CNIFListCtrl::DestroyObject(CNIFListCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFListCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x483030)
void* CNIFListCtrl::GetClassMetadataAddress()
{
    return &g_CNIFListCtrlRuntimeClass;
}

// slot 1 (0x483040): the dword at record+0x0C (0x115E0FC).
INT_PTR CNIFListCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFListCtrlRuntimeClass.pParent;
}

// slot 10 (0x483440)
char CNIFListCtrl::OnCreate(int /*nParam*/)
{
    return 1;
}

// CNLinkedScroll slot 1 (0x484BC0)
void CNIFListCtrl::OnScrollPos(int nPos)
{
    m_nFirstVisibleRow = ClampToZero(nPos);
}

// CNLinkedScroll slot 2 (0x484C00)
int CNIFListCtrl::GetContentExtent()
{
    return m_nItemCount;
}

// CNLinkedScroll slot 3 (0x4841A0)
int CNIFListCtrl::GetVisibleExtent()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    int nRows = rc.bottom / m_nRowHeight;
    if ( rc.bottom % m_nRowHeight > m_nRowHeight / 2 )
        ++nRows;
    return nRows;
}

// slot 13 (0x483460)
int CNIFListCtrl::DispatchEnabledPhases()
{
    RECT rcContent;   // {x, y, cx, cy}
    GetContentRectangle(&rcContent);
    // A plain list (not a derived one) clips its rows to the content area.
    if ( IsExactKindOf(&g_CNIFListCtrlRuntimeClass) )
    {
        D3DVIEWPORT9 viewport;
        viewport.X = rcContent.left;
        viewport.Y = rcContent.top;
        viewport.Width = rcContent.right;
        viewport.Height = rcContent.bottom;
        viewport.MinZ = 0.0f;
        viewport.MaxZ = 1.0f;
        g_RStateMgr.m_pDevice->SetViewport(&viewport);
    }

    int nRowLeft = rcContent.left;
    int nRowTop = rcContent.top;
    int nRowRight = rcContent.left + rcContent.right;
    SNGFont* pWindowFont = reinterpret_cast<SNGFont*>(m_fontContextHandle);
    LWString strText;
    SIZE sizeText;
    switch ( m_layoutValue2 )
    {
    case VALIGN_CENTER:
        // The window text, replaced by the first row's text when there is one.
        strText = GetText();
        if ( !m_items.empty() )
            m_items.front().pFont->GetText(&strText);
        pWindowFont->MeasureWideString(&sizeText, &strText, SNGFont::STYLE_REGULAR);
        nRowTop += (m_nRowHeight - sizeText.cy) / 2;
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
            nRowTop += m_nRowHeight * (m_nMaxVisibleRows - nCount);
    }

    int nRow = 0;
    for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++nRow )
    {
        SNIFListItem& item = *it;
        int nFirst = m_nFirstVisibleRow;
        if ( nRow < nFirst || nRow >= ClampToZero(nFirst) + m_nMaxVisibleRows )
            continue;

        float fWidth = (float)item.pFont->GetTextWidth();
        float fHeight = (float)item.pFont->GetTextHeight();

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
            float fBarWidth = m_bTextWidthRect ? fWidth + (float)m_nTextOffsetX : (float)rcContent.right;
            RenderSelectionRect(rcContent.left, (int)(fBarWidth + (float)rcContent.left), nRowTop,
                                (int)((float)nRowTop + fBarHeight), 0);
        }
        if ( nRow == m_nHoverRow && m_bShowHoverRect )
        {
            float fBarHeight = m_bFullRowHeightRect ? (float)m_nRowHeight : fHeight;
            float fBarWidth = m_bTextWidthRect ? fWidth + (float)m_nTextOffsetX : (float)rcContent.right;
            RenderSelectionRect(rcContent.left, (int)(fBarWidth + (float)rcContent.left), nRowTop,
                                (int)((float)nRowTop + fBarHeight), 1);
        }

        float fTextX = (float)(nRowLeft + m_nTextOffsetX);
        float fTextY = (float)(nRowTop + m_nTextOffsetY);
        item.pFont->DrawTextAt((int)fTextX, (int)fTextY, GetAlpha());
        RestoreTextureAlphaModes();
        nRowTop += m_nRowHeight;
    }

    if ( IsExactKindOf(&g_CNIFListCtrlRuntimeClass) )
    {
        D3DVIEWPORT9 viewport;
        viewport.X = 0;
        viewport.Y = 0;
        viewport.Width = g_nBackBufferWidth;
        viewport.Height = g_nBackBufferHeight;
        viewport.MinZ = 0.0f;
        viewport.MaxZ = 1.0f;
        g_RStateMgr.m_pDevice->SetViewport(&viewport);
    }
    return 0;
}

// slot 17 (0x483F20)
char CNIFListCtrl::DispatchInputTree(MSG* pMsg)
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

        RECT rcContent;   // {x, y, cx, cy}
        GetContentRectangle(&rcContent);
        if ( y - rcContent.top < 0 )
            return 1;
        int nRow = (y - rcContent.top) / m_nRowHeight;
        if ( m_bBottomAlign && GetContentExtent() < m_nMaxVisibleRows )
            nRow += GetContentExtent() - m_nMaxVisibleRows;
        nRow += ClampToZero(m_nFirstVisibleRow);
        if ( nRow < 0 || nRow >= GetContentExtent() )
            return 1;

        // A copy of the released row (its text width decides a text-only hit, its value the notify).
        SNIFListItem item;
        int i = 0;
        for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
        {
            if ( i == nRow )
            {
                item = *it;
                break;
            }
        }
        if ( !m_bTextHitTest || x <= rcContent.left + item.pFont->GetTextWidth() )
        {
            SetSelectedRow(nRow);
            int anInfo[NOTIFY_INFO_DWORDS];   // only the row is set
            anInfo[SELECTED_INFO_ROW] = m_nSelectedRow;
            SListNotifyMessage msg;
            msg.pArgument = &nRow;
            msg.pInfo = anInfo;
            if ( item.dwData != kNoNotifyData )
                BubbleMessage(GetControlId(), MSG_ITEM_SELECTED, reinterpret_cast<const MSG*>(&msg), NULL);
        }
        return 1;
    }

    case WM_LBUTTONDBLCLK:
    {
        int nArgument;                    // passed unset
        int anInfo[NOTIFY_INFO_DWORDS];   // only the row is set - at [1], unlike 0x2806E's [3]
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

// slot 19 (0x484B60)
void CNIFListCtrl::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message == 0x400A && m_bTrackHover )   // mouse left the window
    {
        SetItemGroupState(m_nHoverRow, 0);
        m_nHoverRow = -1;
    }
    CNIFWnd::OnWndMessage(pMsg);
}

// slot 50 (0x483A70)
void CNIFListCtrl::RenderSelectionRect(int nLeft, int nRight, int nTop, int nBottom, char nKind)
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
    ApplyTextRenderState(0);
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

// 0x4845A0
int CNIFListCtrl::AddItem(int nIndex, LWString strText, DWORD_PTR dwData, DWORD dwColor)
{
    SNIFListItem item;
    item.byType = 0;
    item.dwData = dwData;
    item.dwColor = dwColor;
    item.pFont = new CNGFontTexture(reinterpret_cast<SNGFont*>(m_fontContextHandle));
    item.pFont->SetBackColor(0);
    item.pFont->SetAllColorSlots(dwColor);
    item.pFont->SetText(strText.c_str());
    item.byId = SNIFListItem::ID_GROUP_START;
    if ( !dwColor )
    {
        item.pFont->SetColorSlot(CNGFontTexture::SLOT_ALL, m_dwDefaultTextColor);
        item.pFont->SetColorSlot(CNGFontTexture::SLOT_SELECTED, m_dwSelectedTextColor);
        item.pFont->SetColorSlot(CNGFontTexture::SLOT_HOVER, m_dwHoverTextColor);
    }
    return InsertItem(nIndex, &item);
}

// 0x484340
int CNIFListCtrl::InsertItem(int nIndex, SNIFListItem* pItem)
{
    if ( nIndex < 0 )
    {
        if ( pItem->byId == SNIFListItem::ID_GROUP_START )
            pItem->byId = (BYTE)m_nItemCount;
        m_items.push_back(*pItem);
        ++m_nItemCount;
        SyncScrollBarOrTrim();
        return pItem->byId;
    }

    int nResult = nIndex;
    bool bInserted = false;
    if ( m_items.size() > (unsigned int)nIndex )
    {
        int i = 0;
        for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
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
    SyncScrollBarOrTrim();
    return nResult;
}

// InsertItem / RemoveFirstItem / CNIFTextBox::SetExtent tail (inlined in the original).
void CNIFListCtrl::SyncScrollBarOrTrim()
{
    if ( m_nItemCount <= m_nMaxItems )
        UpdateScrollRange();
    else
        RemoveFirstItem(0);   // calls back here until the rows fit
}

// 0x4846E0
char CNIFListCtrl::RemoveFirstItem(int /*nUnused*/)
{
    if ( m_items.empty() )
        return 0;
    if ( m_items.front().pFont )
        delete m_items.front().pFont;
    m_items.pop_front();
    --m_nItemCount;

    if ( m_nSelectedRow > 0 )
        --m_nSelectedRow;
    else if ( m_nSelectedRow == 0 )
        m_nSelectedRow = -1;
    if ( m_nFirstVisibleRow > 0 )
        --m_nFirstVisibleRow;
    SyncScrollBarOrTrim();
    return 1;
}

// 0x4847F0
void CNIFListCtrl::DeleteAllItems()
{
    for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it )
    {
        if ( it->pFont )
            delete it->pFont;
    }
    m_items.clear();
    m_nItemCount = 0;
    m_nFirstVisibleRow = 0;
}

// 0x484240
char CNIFListCtrl::GetItemText(int nIndex, LWString* pOut)
{
    int i = 0;
    for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( i == nIndex )
        {
            it->pFont->GetText(pOut);
            return 1;
        }
    }
    return 0;
}

// 0x4842B0
char CNIFListCtrl::GetItemData(int nIndex, DWORD_PTR* pOut)
{
    int i = 0;
    for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( i == nIndex )
        {
            *pOut = it->dwData;
            return 1;
        }
    }
    return 0;
}

// 0x484310
char CNIFListCtrl::SetSelectedRow(int nRow)
{
    if ( nRow < 0 || nRow >= GetContentExtent() )
    {
        m_nSelectedRow = -1;
        return 0;
    }
    m_nSelectedRow = nRow;
    return 1;
}

// 0x483DD0
int CNIFListCtrl::SetItemGroupState(int nRow, int nState)
{
    if ( nRow < 0 || nRow >= GetContentExtent() )
        return 0;

    // Find row nRow and the start of its group (the first row when no group start precedes it).
    LList<SNIFListItem>::Type::iterator itGroup = m_items.begin();
    int i = 0;
    for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( it->byId == SNIFListItem::ID_GROUP_START )
            itGroup = it;
        if ( i == nRow )
        {
            if ( nState == 1 )
                m_nHoverRow = nRow;
            break;
        }
    }

    // The group start and its following rows up to the next group start.
    itGroup->pFont->SelectState(nState);
    for ( ++itGroup; itGroup != m_items.end(); ++itGroup )
    {
        if ( itGroup->byId == SNIFListItem::ID_GROUP_START )
            break;
        itGroup->pFont->SelectState(nState);
    }
    return 0;
}

// 0x4849F0
void CNIFListCtrl::ClearHover()
{
    SetItemGroupState(m_nHoverRow, 0);
    m_nHoverRow = -1;
}

// 0x484A10
int CNIFListCtrl::HitTestItem(const MSG* pMsg)
{
    RECT rcContent;   // {x, y, cx, cy}; inlined GetContentRectangle
    GetContentRectangle(&rcContent);
    int x = pMsg->pt.x;
    int y = pMsg->pt.y;
    if ( y - rcContent.top < 0 )
        return -1;

    int nRow = (y - rcContent.top) / m_nRowHeight;
    if ( m_bBottomAlign && GetContentExtent() < m_nMaxVisibleRows )
        nRow += GetContentExtent() - m_nMaxVisibleRows;
    nRow += ClampToZero(m_nFirstVisibleRow);
    if ( nRow > GetContentExtent() )
        return -1;

    int i = 0;
    for ( LList<SNIFListItem>::Type::iterator it = m_items.begin(); it != m_items.end(); ++it, ++i )
    {
        if ( i != nRow )
            continue;
        int nRight = m_bFullRowHitTest ? rcContent.left + rcContent.right
                                       : rcContent.left + it->pFont->GetTextWidth();
        return x <= nRight ? nRow : -1;
    }
    return -1;
}
