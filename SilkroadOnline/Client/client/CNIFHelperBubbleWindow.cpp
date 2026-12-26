#include "CNIFHelperBubbleWindow.h"
#include "CNIFTextBox.h"                        // the text lines; g_CNIFTextBoxRuntimeClass (0x0115E070)
#include "CNIFStatic.h"                         // the marks; g_CNIFStaticRuntimeClass (0x0115E090)
#include "CNGFontTexture.h"                     // the row widths
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CNInterfaceResource.h"   // g_NInterfaceResource: the sriflib settings (0x115DD40)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x0115E260: "CNIFHelperBubbleWindow", sizeof 0x7C8, base CNIFStretchWnd.
SGWndRuntimeClass g_CNIFHelperBubbleWindowRuntimeClass("CNIFHelperBubbleWindow",
                                                       CNIFHelperBubbleWindow::CreateObject,
                                                       CNIFHelperBubbleWindow::DestroyObject,
                                                       &g_CNIFStretchWndRuntimeClass,
                                                       sizeof(CNIFHelperBubbleWindow), 0);

namespace
{
    const unsigned char BUBBLE_ALPHA_CREATE = 0x80;
    const unsigned char BUBBLE_ALPHA_SHOWN  = 196;
    const DWORD         BUBBLE_BACK_COLOR   = 0xB51A2345;   // the flat background (alpha 0xB5)
    const int           ROW_HEIGHT_SINGLE   = 14;
    const int           ROW_HEIGHT_MULTI    = 18;
    const int           TEXT_BOX_SIZE       = 100;          // the text box's creation size
    const int           MARK_SIZE           = 12;           // the marks' creation size
    const int           FRAME_PIECE_SIZE    = 8;
    const DWORD         SHOW_TEXT_COLOR     = 0xFFFFFFFF;
    const DWORD         SHOW_TEXT_MASK      = 1;
}

// Inlined into 0x4967D0
CNIFHelperBubbleWindow::CNIFHelperBubbleWindow()   // : CNIFStretchWnd() (0x498E20)
    : m_nTextWidth(0), m_nTextHeight(0), m_dw7AC(0)
{
}

// Inlined into the scalar deleting destructor 0x4968C0 (CNIFTextBoard thunk 0x4977B0)
CNIFHelperBubbleWindow::~CNIFHelperBubbleWindow()
{
    // ~CNIFStretchWnd (0x498FD0) - implicit; the children belong to the window tree.
}

// 0x4967D0
CNIFHelperBubbleWindow* CNIFHelperBubbleWindow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFHelperBubbleWindow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFHelperBubbleWindow();
}

// 0x496860
void CNIFHelperBubbleWindow::DestroyObject(CNIFHelperBubbleWindow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFHelperBubbleWindow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4967B0)
void* CNIFHelperBubbleWindow::GetClassMetadataAddress()
{
    return &g_CNIFHelperBubbleWindowRuntimeClass;
}

// slot 1 (0x4967C0): the dword at record+0x0C (0x115E26C).
INT_PTR CNIFHelperBubbleWindow::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFHelperBubbleWindowRuntimeClass.pParent;
}

// slot 10 (0x496910)
char CNIFHelperBubbleWindow::OnCreate(int /*nParam*/)
{
    SetAlpha(BUBBLE_ALPHA_CREATE);

    RECT rc = { 0, 0, TEXT_BOX_SIZE, TEXT_BOX_SIZE };   // {x, y, cx, cy}
    m_pTextBox = static_cast<CNIFTextBox*>(CGWnd::CreateWnd(this, &g_CNIFTextBoxRuntimeClass, &rc,
                                                            CONTROL_TEXT, 0));
    rc.right = MARK_SIZE;
    rc.bottom = MARK_SIZE;
    m_pItemSign1 = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc,
                                                             CONTROL_ITEM_SIGN1, 0));
    m_pItemSign2 = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc,
                                                             CONTROL_ITEM_SIGN2, 0));
    m_pDiamond = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc,
                                                           CONTROL_DIAMOND, 0));
    m_pItemSign1->SetPrimaryTextureName(LString("interface\\ifcommon\\com_itemsign.ddj"), 0, 0);
    m_pItemSign2->SetPrimaryTextureName(LString("interface\\ifcommon\\com_itemsign.ddj"), 0, 0);
    m_pDiamond->SetPrimaryTextureName(LString("interface\\ifcommon\\com_diamond.ddj"), 0, 0);

    m_pTextBox->SetRowHeight(ROW_HEIGHT_MULTI);
    m_pTextBox->m_bNoInheritedAlpha = 1;
    m_pTextBox->m_byInputOption = 0;
    m_pTextBox->m_bySelectionOption = 1;
    m_pTextBox->SetLayoutValue1(0);
    m_pItemSign2->SetVisible(0);
    m_pDiamond->SetVisible(0);

    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_aCornerSize[i].cx = FRAME_PIECE_SIZE;
        m_aCornerSize[i].cy = FRAME_PIECE_SIZE;
        m_aEdgeSize[i].cx = FRAME_PIECE_SIZE;
        m_aEdgeSize[i].cy = FRAME_PIECE_SIZE;
    }
    LoadSharedCornerTexture(LString("interface\\ifcommon\\com_tooltip_corner.ddj"));
    LoadSharedEdgeTexture(LString("interface\\ifcommon\\com_tooltip_edge.ddj"));
    SetCornerOrientation(0);
    SetEdgeOrientation(1);
    return 1;
}

// slot 13 (0x496C00)
int CNIFHelperBubbleWindow::DispatchEnabledPhases()
{
    if ( m_dwPreOverlayColor )
        RenderOverlay(m_dwPreOverlayColor);
    Render();                      // CNIFTextBoard slot 2
    RenderWithOpacity(m_currentAlpha);
    RenderOverlay(BUBBLE_BACK_COLOR);
    RenderAtPosition(&m_vLastScreenPos);

    // A bubble of a loaded layout goes when the layout or the window it describes is hidden.
    if ( m_pLayoutRoot )
    {
        if ( !m_pTargetWnd || !m_pLayoutRoot->IsVisible() || !m_pTargetWnd->IsVisible() )
            SetVisible(0);
    }
    return 0;
}

// 0x496C90
void CNIFHelperBubbleWindow::ResizeToText()
{
    m_nTextWidth = 0;
    int nLines = 0;
    LList<SNIFListItem>::Type* pRows = m_pTextBox->GetItems();
    for ( LList<SNIFListItem>::Type::iterator it = pRows->begin(); it != pRows->end(); ++it, ++nLines )
    {
        const int nWidth = it->pFont->GetTextWidth();
        if ( nWidth > m_nTextWidth )
            m_nTextWidth = nWidth;
    }

    m_pTextBox->SetRowHeight(nLines == 1 ? ROW_HEIGHT_SINGLE : ROW_HEIGHT_MULTI);
    m_nTextHeight = nLines * m_pTextBox->GetRowHeight();

    RECT rcText, rcBubble;
    m_pTextBox->GetRect(&rcText);   // read but unused
    GetRect(&rcBubble);             // read but unused
    POINT pos;
    GetPosition(&pos);

    // The original scales the height by 100.0 / 100.0 on the FPU.
    const int nBoxHeight = (int)((double)(nLines * m_pTextBox->GetRowHeight()) / 100.0 * 100.0);
    m_pTextBox->SetExtentAlias(m_nTextWidth, nBoxHeight);
    SetExtentAlias(m_nTextWidth, m_nTextHeight);
    m_stretchSize.cx = m_nTextWidth;
    m_stretchSize.cy = m_nTextHeight;

    m_pItemSign1->MoveToAlias(pos.x, pos.y);
    m_pDiamond->MoveTo(pos.x, pos.y + m_nDiamondOffsetY);
    m_nDiamondOffsetY = 0;
}

// 0x4972B0
char CNIFHelperBubbleWindow::ShowText(const LWString* pText)
{
    CNIFHelperBubbleWindow* pBubble = CNIFWnd::s_pTooltipWnd;
    pBubble->m_pItemSign1->SetVisible(0);
    pBubble->m_pItemSign2->SetVisible(0);
    pBubble->m_pDiamond->SetVisible(0);
    CNIFTextBox* pTextBox = pBubble->m_pTextBox;
    pTextBox->Clear();
    pTextBox->AddTextW(*pText, 0, SHOW_TEXT_COLOR, SHOW_TEXT_COLOR, SHOW_TEXT_COLOR, 0, SHOW_TEXT_MASK);
    return 1;
}

// 0x497350
void CNIFHelperBubbleWindow::PositionNear(const RECT* pTarget, DWORD dwAnchor)
{
    CNIFHelperBubbleWindow* pBubble = CNIFWnd::s_pTooltipWnd;
    pBubble->SetAlpha(BUBBLE_ALPHA_SHOWN);

    // pTarget is {x, y, cx, cy} (CGWnd::GetRect).
    int x, y;
    if ( dwAnchor == ANCHOR_ABOVE )
    {
        x = pTarget->left;
        y = pTarget->top - 40;
    }
    else
    {
        if ( pTarget->right + pBubble->m_nTextWidth + pTarget->left + 20 <= g_NInterfaceResource.m_sizeScreen.cx )
            x = pTarget->right + pTarget->left + 8;
        else
            x = pTarget->left - pBubble->m_nTextWidth - 8;
        y = pTarget->top + 8;
        if ( pBubble->m_nTextHeight + y >= g_NInterfaceResource.m_sizeScreen.cy - 15 )
            y = g_NInterfaceResource.m_sizeScreen.cy - pBubble->m_nTextHeight - 15;
    }
    pBubble->MoveTo(x, y);

    D3DXVECTOR3 vCenter((float)(x + pBubble->m_nTextWidth / 2), (float)(y + pBubble->m_nTextHeight / 2), 1.0f);
    pBubble->SetCenteredPosition(&vCenter);
    pBubble->m_vLastScreenPos = vCenter;
}
