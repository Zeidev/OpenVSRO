#include "CIFOListCtrl.h"
#include "CIFListCtrl.h"
#include "CIFSimpleListCtrl.h"                  // the column windows
#include "CGFontTexture.h"                      // the rows' laid-out texts (FindRowByText)
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CControler.h"                         // g_pControler: the cursor position
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DVIEWPORT9, D3DTSS_*
#include <new>                                  // placement new
#include <wchar.h>                              // wcslen
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)

// --- runtime-class records ---
// 0x00EECA74 (registered at 0xD73FE0): "CIFOListCtrl", sizeof 0x4DC, base CIFWnd.
SGWndRuntimeClass g_CIFOListCtrlRuntimeClass("CIFOListCtrl", CIFOListCtrl::CreateObject,
                                             CIFOListCtrl::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFOListCtrl), 0);

// 0xDD13D0: the CIFOListCtrl message map {CIFWnd's map, entries}; the entries (notifications 0x806D /
// 0x806E from id 10000 -> NotifyParentItemSelected / NotifyParentItemActivated) are filled by the
// dynamic initializer near 0xD73FF0 and walked by CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFOListCtrl, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806D, 10000, 10000, MSGSIG_V_MESSAGE_HWND, CIFOListCtrl::NotifyParentItemSelected)    // 0x80CDF0
    MSGMAP_ENTRY(0x2, 0x806E, 10000, 10000, MSGSIG_V_MESSAGE_HWND, CIFOListCtrl::NotifyParentItemActivated)   // 0x80CE30
END_MSGMAP()

// --- render-state caches (the stage-0 texture-stage states) ---

namespace
{
    // What the handlers of the row messages (0x806D / 0x806E) get in place of a MSG (as CIFListCtrl
    // sends them): two pointers, to an argument and to an info block.
    struct SListNotifyMessage
    {
        void* pArgument;   // +0x00
        int*  pInfo;       // +0x04
    };
    C_ASSERT(sizeof(SListNotifyMessage) == 8);

    const DWORD kColumnTextColorSlot3 = 0xFFB4B4B4;   // the columns' colour slot 3 (light grey)
    const int   kDefaultRowHeight     = 23;
    const int   kNoLimit              = 0x7FFFFFFF;
}

// 0x80E820
CIFOListCtrl::CIFOListCtrl()   // : CIFWnd() (0x654520); the column vector and the texture names empty
{
    m_nRowCount = 0;
    m_by398 = 0;
    m_nFirstVisibleRow = 0;
    m_nRowHeight = kDefaultRowHeight;
    m_nSelectedRow = -1;
    m_nHoverRow = -1;
    m_nMaxVisibleRows = kNoLimit;
    m_nColumnMaxItems = kNoLimit;
    // Both bars: depth 1.0, rhw 0.1, and the window's texture coordinates (vertex 4 repeats corner 0).
    SIFVertex* apQuads[2] = { m_aSelectionQuad, m_aHoverQuad };
    for ( int q = 0; q < 2; ++q )
    {
        SIFVertex* pQuad = apQuads[q];
        for ( int i = 0; i < QUAD_VERTICES; ++i )
        {
            pQuad[i].z = 1.0f;
            pQuad[i].rhw = 0.1f;
        }
        pQuad[0].u = m_uvQuad.uTL;  pQuad[0].v = m_uvQuad.vTL;
        pQuad[1].u = m_uvQuad.uTR;  pQuad[1].v = m_uvQuad.vTR;
        pQuad[2].u = m_uvQuad.uBR;  pQuad[2].v = m_uvQuad.vBR;
        pQuad[3].u = m_uvQuad.uBL;  pQuad[3].v = m_uvQuad.vBL;
        pQuad[4].u = m_uvQuad.uTL;  pQuad[4].v = m_uvQuad.vTL;
    }
    SetHighlightRect(0, 0, 0, 0);
    m_pSelectionTexture = NULL;
    m_pHoverTexture = NULL;
}

// 0x80D950 (scalar deleting 0x80DDA0, CTextBoard thunk 0x80DAB0)
CIFOListCtrl::~CIFOListCtrl()
{
    SetSelectionTexture(LString(""));
    SetHoverTexture(LString(""));
    // The texture names, m_columns (the columns themselves are child windows) and ~CIFWnd (0x653720) -
    // implicit.
}

// 0x80EB60
CIFOListCtrl* CIFOListCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOListCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOListCtrl();
}

// 0x80F010
void CIFOListCtrl::DestroyObject(CIFOListCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOListCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x80DAA0)
void* CIFOListCtrl::GetClassMetadataAddress()
{
    return &g_CIFOListCtrlRuntimeClass;
}

// slot 1 (0x80DAC0): the dword at record+0x0C (0xEECA80).
INT_PTR CIFOListCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOListCtrlRuntimeClass.pParent;
}

// slot 3 (0x80CBA0)
void* CIFOListCtrl::GetSharedDispatchMetadata()
{
    return &g_CIFOListCtrlMessageMap;
}

// slot 4 (0x80D0F0)
int CIFOListCtrl::ReturnMinusOneForArgument(void* arg)
{
    UINT nId = (UINT)(UINT_PTR)arg;
    if ( nId < COLUMN_ID_BASE )
        return -1;
    if ( nId >= m_columns.size() + COLUMN_ID_BASE )
        return -1;
    return COLUMN_ID_BASE;
}

// slot 12 (0x80D130)
void CIFOListCtrl::UpdateChildrenAndOrder()
{
    int x = g_pControler->m_nMouseX;
    int y = g_pControler->m_nMouseY;
    int nRow = -1;
    if ( ContainsPoint(x, y) )
    {
        RECT rcClient;   // {x, y, cx, cy}
        GetClientAreaRect(&rcClient);
        int nOffset = y - rcClient.top;
        if ( nOffset >= 0 )
        {
            nRow = m_nFirstVisibleRow + nOffset / m_nRowHeight;
            if ( nRow >= m_nRowCount )
                nRow = -1;
        }
    }
    m_nHoverRow = nRow;
    UpdateHoverVertices();
}

// slot 13 (0x80EBD0)
int CIFOListCtrl::DispatchEnabledPhases()
{
    CIFWnd::DispatchEnabledPhases();

    RECT rcClient;   // {x, y, cx, cy}
    GetClientAreaRect(&rcClient);
    D3DVIEWPORT9 viewport;
    viewport.X = rcClient.left;
    viewport.Y = rcClient.top;
    viewport.Width = rcClient.right;
    viewport.Height = rcClient.bottom;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    g_RStateMgr.m_pDevice->SetViewport(&viewport);

    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    ApplyTextureFactor(0);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    if ( m_nSelectedRow != -1 )
    {
        g_RStateMgr.SetTexture(0, m_pSelectionTexture);
        IFDraw::DrawQuadFan(m_aSelectionQuad);
    }
    if ( m_nHoverRow != -1 )
    {
        g_RStateMgr.SetTexture(0, m_pHoverTexture);
        IFDraw::DrawQuadFan(m_aHoverQuad);
    }
    RestoreTextureAlphaModes();
    RestoreFullViewport();
    return 0;
}

// slot 19 (0x80CDE0)
void CIFOListCtrl::OnWndMessage(const MSG* /*pMsg*/)
{
}

// 0x80CDF0
int CIFOListCtrl::NotifyParentItemSelected(int* pInfo, void* pArgument)
{
    SListNotifyMessage msg;
    msg.pArgument = pArgument;
    msg.pInfo = pInfo;
    return BubbleMessage(GetControlId(), CIFListCtrl::MSG_ITEM_SELECTED, reinterpret_cast<const MSG*>(&msg),
                         NULL);
}

// 0x80CE30
int CIFOListCtrl::NotifyParentItemActivated(int* pInfo, void* pArgument)
{
    SListNotifyMessage msg;
    msg.pArgument = pArgument;
    msg.pInfo = pInfo;
    return BubbleMessage(GetControlId(), CIFListCtrl::MSG_ITEM_ACTIVATED, reinterpret_cast<const MSG*>(&msg),
                         NULL);
}

// 0x80EED0
void CIFOListCtrl::AddColumn(int nX, int nWidth)
{
    int nIndex = (int)m_columns.size();
    RECT rcColumn;   // {x, y, cx, cy}: the list's height
    GetRect(&rcColumn);
    rcColumn.left = nX;
    rcColumn.top = 0;
    rcColumn.right = nWidth;
    CIFListCtrl* pColumn = static_cast<CIFListCtrl*>(
        CGWnd::CreateWnd(this, &g_CIFSimpleListCtrlRuntimeClass, &rcColumn, COLUMN_ID_BASE + nIndex, 0));
    pColumn->SetFontHandle((int)m_fontContextHandle);
    pColumn->SetLayoutValue1(m_layoutValue1);
    pColumn->FontTexture().SetAllColorSlots(FontTexture().m_dwDefaultColor);
    pColumn->FontTexture().SetColorSlot(3, kColumnTextColorSlot3);
    pColumn->SetUVRect(0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
    pColumn->InitVertexUVs();
    pColumn->m_nMaxItems = m_nColumnMaxItems;
    pColumn->m_nMaxVisibleRows = m_nMaxVisibleRows;
    m_columns.push_back(pColumn);
}

// 0x80E390
void CIFOListCtrl::SetColumnAlignment(int nColumn, int nAlign)
{
    if ( nColumn >= 0 && nColumn < (int)m_columns.size() )
        m_columns[nColumn]->SetLayoutValue1(nAlign);
}

// 0x80E4D0
void CIFOListCtrl::SetMaxVisibleRows(int nRows)
{
    m_nMaxVisibleRows = nRows;
    for ( int i = 0; i < (int)m_columns.size(); ++i )
    {
        // The columns' visible-row count, as AddColumn sets it (the original writes their item limit).
        m_columns[i]->m_nMaxVisibleRows = nRows;
    }
}

// 0x80E530
void CIFOListCtrl::SetRowHeight(int nHeight)
{
    m_nRowHeight = nHeight;
    for ( int i = 0; i < (int)m_columns.size(); ++i )
        m_columns[i]->SetRowHeight(nHeight);
    UpdateSelectionVertices();
    UpdateHoverVertices();
}

// 0x80DDC0
void CIFOListCtrl::ClearRows()
{
    m_nRowCount = 0;
    for ( unsigned int i = 0; i < m_columns.size(); ++i )
        m_columns[i]->DeleteAllItems();
}

// 0x80DE20
int CIFOListCtrl::InsertRow(int nRow, LWString strText, int nData, DWORD dwColor)
{
    if ( m_columns.empty() )
        return -1;
    int nAt = nRow;
    if ( nRow > m_nRowCount )
        nAt = m_nRowCount;
    else if ( nRow < 0 )
        nAt = 0;
    m_columns[0]->AddItem(nAt, strText, (DWORD)nData, dwColor);
    for ( unsigned int i = 1; i < m_columns.size(); ++i )
        m_columns[i]->AddItem(nAt, LWString(L""), 0, 0);
    ++m_nRowCount;
    return nAt;
}

// 0x80E130
char CIFOListCtrl::SetCellText(int nRow, int nColumn, LWString strText, int nData, DWORD dwColor)
{
    if ( nColumn < 0 || nColumn >= (int)m_columns.size() )
        return 0;
    CIFListCtrl* pColumn = m_columns[nColumn];
    if ( pColumn->DeleteItem(nRow) )
        pColumn->AddItem(nRow, strText, (DWORD)nData, dwColor);
    return 1;
}

// 0x80E260
void CIFOListCtrl::GetCellText(int nRow, int nColumn, LWString* pOut)
{
    if ( nColumn >= 0 && nColumn < (int)m_columns.size() )
        m_columns[nColumn]->GetItemText(nRow, pOut);
}

// 0x80E2C0
void CIFOListCtrl::GetCellData(int nRow, int nColumn, DWORD_PTR* pOut)
{
    if ( nColumn >= 0 && nColumn < (int)m_columns.size() )
        m_columns[nColumn]->GetItemData(nRow, pOut);
}

// 0x80E640
int CIFOListCtrl::FindRowByText(int nColumn, const wchar_t* pszText)
{
    // A bad column answers 0 (a row), not -1.
    if ( nColumn < 0 || nColumn >= (int)m_columns.size() )
        return 0;
    LList<SIFListItem>::Type* pItems = m_columns[nColumn]->GetItems();
    LWString strCell;
    int nRow = 0;
    for ( LList<SIFListItem>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it, ++nRow )
    {
        it->pFont->GetText(&strCell);
        if ( strCell.compare(0, strCell.size(), pszText, wcslen(pszText)) == 0 )
            return nRow;
    }
    return -1;
}

// 0x80E320
char CIFOListCtrl::SetSelectedRow(int nRow)
{
    m_nSelectedRow = nRow;
    for ( unsigned int i = 0; i < m_columns.size(); ++i )
        m_columns[i]->SetSelectedRow(nRow);
    UpdateSelectionVertices();
    return 1;
}

// 0x80E3F0
void CIFOListCtrl::SetFirstVisibleRow(int nRow)
{
    m_nFirstVisibleRow = nRow;
    for ( unsigned int i = 0; i < m_columns.size(); ++i )
        m_columns[i]->OnScrollPos(nRow);   // CLinkedScroll slot 1
    UpdateSelectionVertices();
    UpdateHoverVertices();
}

// 0x80CD50
void CIFOListCtrl::SetHighlightRect(int nX, int nY, int nCx, int nCy)
{
    m_rcHighlight.left = nX;
    m_rcHighlight.top = nY;
    m_rcHighlight.right = nCx;
    m_rcHighlight.bottom = nCy;
    UpdateSelectionVertices();
}

// 0x80D5D0
void CIFOListCtrl::SetSelectionTexture(LString strName)
{
    if ( m_pSelectionTexture )
        ReleaseCachedTextureByName(m_strSelectionTexture);
    if ( strName.size() )
    {
        m_pSelectionTexture = AcquireCachedTextureByName(strName);
        m_strSelectionTexture.assign(strName, 0, LString::npos);
    }
    else
    {
        m_strSelectionTexture.clear();
        m_pSelectionTexture = NULL;
    }
}

// 0x80D690
void CIFOListCtrl::SetHoverTexture(LString strName)
{
    if ( m_pHoverTexture )
        ReleaseCachedTextureByName(m_strHoverTexture);
    if ( strName.size() )
    {
        m_pHoverTexture = AcquireCachedTextureByName(strName);
        m_strHoverTexture.assign(strName, 0, LString::npos);
    }
    else
    {
        m_strHoverTexture.clear();
        m_pHoverTexture = NULL;
    }
}

// 0x80CBB0
void CIFOListCtrl::UpdateSelectionVertices()
{
    PlaceBar(m_aSelectionQuad, m_nSelectedRow);
}

// 0x80CC80
void CIFOListCtrl::UpdateHoverVertices()
{
    PlaceBar(m_aHoverQuad, m_nHoverRow);
}

// The shared body of 0x80CBB0 / 0x80CC80.
void CIFOListCtrl::PlaceBar(SIFVertex* pQuad, int nRow)
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    float fLeft = (float)(rc.left + m_rcHighlight.left);
    float fTop = (float)((double)(m_nRowHeight * (nRow - m_nFirstVisibleRow)) + (double)m_rcHighlight.top
                         + (double)rc.top);
    float fRight = (float)((double)m_rcHighlight.right + fLeft);
    float fBottom = (float)((double)m_rcHighlight.bottom + fTop);
    pQuad[0].x = fLeft;   pQuad[0].y = fTop;
    pQuad[1].x = fRight;  pQuad[1].y = fTop;
    pQuad[2].x = fRight;  pQuad[2].y = fBottom;
    pQuad[3].x = fLeft;   pQuad[3].y = fBottom;
    pQuad[4].x = fLeft;   pQuad[4].y = fBottom;
}
