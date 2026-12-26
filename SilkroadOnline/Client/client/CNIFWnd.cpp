#include "CNIFWnd.h"
#include "SGWndRuntimeClass.h"
#include "CNIFHelperBubbleWindow.h"   // the tooltip bubble; g_CNIFHelperBubbleWindowRuntimeClass
#include "CNIFTextBox.h"
#include "CNIFTabButton.h"                 // g_CNIFTabButtonRuntimeClass, the tab group id
#include "CNInterfaceManager.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DTSS_*, D3DTOP_*, D3DTA_*
#include <new>                                  // placement new
#include <stdlib.h>                             // _itoa_s
#include <wchar.h>                              // wcslen
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "CNGFontCharManager.h"            // g_NGFontCharManager.m_fonts: the default font
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)

// --- runtime-class records ---
// 0x0115DEA0 (registered at 0xD64563): "CNIFWnd", sizeof 0x348, base CGWnd, type id 1001.
SGWndRuntimeClass g_CNIFWndRuntimeClass("CNIFWnd", CNIFWnd::CreateObject, CNIFWnd::DestroyObject,
                                        &g_CGWndRuntimeClass, sizeof(CNIFWnd), 1001);

// 0xE15F38: the CNIFWnd message map {base map 0xE08E2C (CObjChild's), entries 0xEE5DA0}: command
// 0x4001 -> OnWindowCreatedMessage (0x46C810), 0x4006 -> OnWindowMovedMessage (0x46C830). The entry
// table is filled by a dynamic initializer (0xD64570) and walked by CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFWnd, CObjChild)
    MSGMAP_ENTRY(0x4001, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWnd::OnWindowCreatedMessage)   // 0x46C810
    MSGMAP_ENTRY(0x4006, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWnd::OnWindowMovedMessage)     // 0x46C830
END_MSGMAP()




// --- frame time ---

using IFDraw::DrawQuadFan;

namespace
{
    // Command ids of the interface (CGWnd message numbering).
    const UINT MSG_HOVER_ENTER   = 0x4009;   // CGWnd::SetHoverWindow -> new hover window
    const UINT MSG_HOVER_LEAVE   = 0x400A;   // CGWnd::SetHoverWindow -> previous hover window
    const UINT MSG_STYLE_CHANGED = 0x400B;   // CNIFWnd::SetStyle / AddStyle / RemoveStyle
    const int  CMD_FADE_COMPLETE = 0x8064;   // CNIFWnd::OnFadeComplete

    // The tooltip bubble: created 120 x 120 with control id 100000, its text list sized 200 x 1.
    const int  TOOLTIP_INITIAL_SIZE = 120;
    const int  TOOLTIP_CONTROL_ID   = 100000;
    const int  TOOLTIP_TEXT_WIDTH   = 200;

    // The pre-overlay colour of the interface-editor resize handles (ARGB, -32576 in the original).
    const DWORD BORDER_COLOR = 0xFFFF80C0;

    // Empty UTF-16 literal (word_E17460 = L"").
    const wchar_t s_emptyWide[] = L"";
}

CNIFHelperBubbleWindow* CNIFWnd::s_pTooltipWnd = NULL;   // 0x0111A030

// 0x46C3D0
CNIFWnd::CNIFWnd()   // : CGWnd() (0xB9E270), CNIFTextBoard() (0x470400), then the members in order
{
    // The two vptr stores, m_wstrText, m_wstrTooltip, m_strPath and m_vecBorderWnds are the
    // compiler-emitted base / member construction.
    m_fadeElapsed = 0.0f;
    m_bNoInheritedAlpha = 0;
    m_fadeDuration = 0.0f;
    m_currentAlpha = 0xFF;
    m_bConsumeMouse = 1;
    m_dwPreOverlayColor = 0;
    m_dwPostOverlayColor = 0;
    m_dwStyle = 0;

    // The default font (checked access: an empty table is a range failure, 0x4942B0).
    SNGFont* pFont = g_NGFontCharManager.m_fonts[0];
    m_fontContextHandle = (DWORD_PTR)pFont;
    m_font.SetFont(pFont);
    CNIFWnd::SetText(s_emptyWide);
    m_currentPrimaryTexture = 0;
    m_font.SetAllColorSlots(0xFFFFFFFF);   // the font colours, all white

    m_fScaleX = 1.0f;
    m_fScaleY = 1.0f;
    m_nFadeMode = 0;
    m_dwTooltipAnchor = 0;

    m_uvQuad.uTL = 0.0f; m_uvQuad.vTL = 0.0f;
    m_uvQuad.uTR = 1.0f; m_uvQuad.vTR = 0.0f;
    m_uvQuad.uBR = 1.0f; m_uvQuad.vBR = 1.0f;
    m_uvQuad.uBL = 0.0f; m_uvQuad.vBL = 1.0f;

    m_rcMargins.left = 0;
    m_rcMargins.top = 0;
    m_rcMargins.right = 0;
    m_rcMargins.bottom = 0;

    // Overlay vertices 5..9: depth 1.0, rhw 0.1 (inlined here; CIFWnd has InitializeFlatVertices).
    for ( int i = 5; i < 10; ++i )
    {
        m_aVertices[i].z = 1.0f;
        m_aVertices[i].rhw = 0.1f;
    }
    InitVertexUVs();

    m_byFlag1F4 = 0;
    m_bBorderWndsVisible = 0;
    m_n340 = -1;
    m_pLayoutRoot = NULL;
    m_dw344 = 0;
    m_strPath.assign("");
    m_nPathKey = 0;
}

// 0x46C690 (scalar deleting thunk 0x46C620, secondary-base thunk 0x46FCF0)
CNIFWnd::~CNIFWnd()
{
    DestroyBorderWindows();
    // Any CNIFWnd going away takes the shared tooltip bubble with it (it is recreated on demand).
    if ( s_pTooltipWnd )
    {
        CGWnd::ScheduleWindowDelete(s_pTooltipWnd);
        s_pTooltipWnd = NULL;
    }
    // m_vecBorderWnds, m_strPath, m_wstrTooltip and m_wstrText are destroyed by their implicit member
    // destructors, then ~CNIFTextBoard (0x470570) and ~CGWnd (0xB9D7A0) - the original's exact order.
}

// 0x46C230
CNIFWnd* CNIFWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFWnd();
}

// 0x46C2A0
void CNIFWnd::DestroyObject(CNIFWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x46C210)
void* CNIFWnd::GetClassMetadataAddress()
{
    return &g_CNIFWndRuntimeClass;
}

// slot 1 (0x46C220): the dword at record+0x0C (0x115DEAC).
INT_PTR CNIFWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFWndRuntimeClass.pParent;
}

// slot 3 (0x46C3C0)
void* CNIFWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFWndMessageMap;
}

// 0x46C810
int CNIFWnd::OnWindowCreatedMessage(int /*wParam*/, int /*lParam*/)
{
    RebuildGeometry();
    return 1;
}

// 0x46C830
int CNIFWnd::OnWindowMovedMessage(int /*wParam*/, int /*lParam*/)
{
    RebuildGeometry();
    return 1;
}

// slot 10 (0x46C2C0)
char CNIFWnd::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 11 (0x46C2D0)
char CNIFWnd::OnDestroy()
{
    return 1;
}

// slot 12 (0x46CD80)
void CNIFWnd::UpdateChildrenAndOrder()
{
    UpdateFade(g_fElapsedTime);   // CNIFTextBoard slot 1
}

// slot 13 (0x46CDA0)
int CNIFWnd::DispatchEnabledPhases()
{
    if ( m_dwStyle & STYLE_NO_DRAW )
        return 1;
    if ( m_dwPreOverlayColor )
        RenderOverlay(m_dwPreOverlayColor);
    Render();                      // CNIFTextBoard slot 2
    if ( m_dwPostOverlayColor )
        RenderOverlay(m_dwPostOverlayColor);
    return 0;
}

// slot 17 (0x46C8E0)
char CNIFWnd::DispatchInputTree(MSG* pMsg)
{
    int x = pMsg->pt.x;
    int y = pMsg->pt.y;
    int nResult = 0;
    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        nResult = StubReturnZero35(0, x, y);
        break;
    case WM_LBUTTONDOWN:
        nResult = StubReturnZero30(0, x, y);
        break;
    case WM_LBUTTONUP:
        if ( GetKeyState(VK_CONTROL) >= 0
            && GetKeyState(VK_SHIFT) >= 0
            && GetKeyState(VK_MENU) >= 0
            && GetFlag64() )
        {
            // Pick the window up: it follows the cursor until the next click drops it.
            if ( !GetCaptureWindow() )
                SetDragWindow(this);
            return 1;
        }
        nResult = StubReturnZero29(0, x, y);
        break;
    case WM_LBUTTONDBLCLK:
        nResult = StubReturnZero31(0, x, y);
        break;
    case WM_RBUTTONDOWN:
        nResult = StubReturnZero32(0, x, y);
        break;
    case WM_RBUTTONUP:
        nResult = StubReturnZero33(0, x, y);
        break;
    }
    if ( m_bConsumeMouse )
        nResult = 1;
    return nResult != 0;
}

// slot 18 (0x46C850)
char CNIFWnd::RejectMessageArgument(const MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP )
    {
        CGWnd* pWnd = GetHoverWindow();
        if ( pWnd )
        {
            if ( pWnd->IsCapture() )
                return 0;
            // Offer the release to the hover window and its ancestors until one takes it.
            int nDepth = 0;
            do
            {
                if ( pWnd->DefaultReject(this, 0, nDepth++) )
                    break;
                pWnd = pWnd->GetParent();
            }
            while ( pWnd );
        }
        SetDragWindow(NULL);
        return 1;
    }
    if ( pMsg->message == WM_RBUTTONDOWN )
    {
        SetDragWindow(NULL);
        return 1;
    }
    return 0;
}

// slot 19 (0x46CEE0)
void CNIFWnd::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message == MSG_HOVER_ENTER )
    {
        if ( m_dwStyle & STYLE_TOOLTIP )
        {
            ShowTooltip();
            return;
        }
    }
    else if ( pMsg->message == MSG_HOVER_LEAVE )
    {
        if ( m_dwStyle & STYLE_TOOLTIP )
        {
            if ( s_pTooltipWnd )
                s_pTooltipWnd->SetVisible(0);
            return;
        }
    }
    else
    {
        return;
    }
    // Without the tooltip style the hover notification goes to the parent (the original does not
    // check for a missing parent).
    GetParent()->OnWndMessage(pMsg);
}

// slot 20 (0x46CD60)
char CNIFWnd::RequestTailReorder()
{
    CGWndBase::RequestTailReorder();
    CNInterfaceManager::GetInstance()->RefreshContainedWindows();
    return 0;   // the original returns the refresh's EAX residue
}

// slot 21 (0x46CF70)
int CNIFWnd::SetExtentAlias(int cx, int cy)
{
    CGWndBase::SetExtentAlias(cx, cy);
    RebuildGeometry();
    LayoutBorderWindows();
    return 0;   // the original returns LayoutBorderWindows' EAX residue
}

// slot 22 (0x46CF50)
int CNIFWnd::SetExtent(int cx, int cy)
{
    return SetExtentAlias(cx, cy);   // virtual slot 21
}

// slot 23 (0x46D760)
int CNIFWnd::SetVisible(unsigned char bVisible)
{
    unsigned char bCurrent = IsVisible();
    if ( bCurrent == bVisible )
        return bCurrent;
    CGWndBase::SetVisible(bVisible);
    RebuildGeometry();
    CNInterfaceManager::GetInstance()->RefreshContainedWindows();
    return 0;   // the original returns the refresh's EAX residue
}

// slot 37 (0x46CA00)
void CNIFWnd::OnGeometryChanged()
{
    RebuildGeometry();
}

// slot 38 (0x46CFC0): CGWndBase::OffsetWindowPosition (0xB90D90, inline forwarder) = SetPosition.
void CNIFWnd::MoveTo(int x, int y)
{
    SetPosition(x, y);
    RebuildGeometry();
}

// slot 39 (0x46CFA0)
void CNIFWnd::MoveToAlias(int x, int y)
{
    MoveTo(x, y);   // virtual slot 38
}

// slot 40 (0x46DB40)
void CNIFWnd::VirtualHook40()
{
}

// slot 41 (0x46CFF0)
void CNIFWnd::RebuildGeometry()
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    float fX = (float)rc.left;
    float fLeft = fX - 0.5f;
    float fRight = (float)((double)(int)(fX + m_fScaleX * (double)rc.right) - 0.5);
    float fY = (float)rc.top;
    float fTop = fY - 0.5f;
    float fBottom = (float)((double)(int)(fY + m_fScaleY * (double)rc.bottom) - 0.5);

    // Textured quad 0..3 (and its fifth vertex), overlay 5..9 - half-texel aligned.
    m_aVertices[0].x = fLeft;  m_aVertices[0].y = fTop;
    m_aVertices[1].x = fRight; m_aVertices[1].y = fTop;
    m_aVertices[2].x = fRight; m_aVertices[2].y = fBottom;
    m_aVertices[3].x = fLeft;  m_aVertices[3].y = fBottom;
    m_aVertices[4].x = fLeft;  m_aVertices[4].y = fTop;
    m_aVertices[5].x = fLeft;  m_aVertices[5].y = fTop;
    m_aVertices[6].x = fRight; m_aVertices[6].y = fTop;
    m_aVertices[7].x = fRight; m_aVertices[7].y = fBottom;
    m_aVertices[8].x = fLeft;  m_aVertices[8].y = fBottom;
    m_aVertices[9].x = fLeft;  m_aVertices[9].y = fTop;

    OnContentChanged();
}

// slot 42 (0x46C2E0)
void CNIFWnd::OnContentChanged()
{
}

// slot 43 (0x46D7C0)
char CNIFWnd::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// slot 44 (0x46CDF0)
void CNIFWnd::ShowTooltip()
{
    if ( !s_pTooltipWnd )
    {
        RECT rc = { 0, 0, TOOLTIP_INITIAL_SIZE, TOOLTIP_INITIAL_SIZE };   // {x, y, cx, cy}
        s_pTooltipWnd = static_cast<CNIFHelperBubbleWindow*>(CGWnd::CreateWnd(m_pLayoutRoot->GetParent(),
            &g_CNIFHelperBubbleWindowRuntimeClass, &rc, TOOLTIP_CONTROL_ID, 0));
    }
    s_pTooltipWnd->SetVisible(1);
    s_pTooltipWnd->m_pTextBox->SetExtentAlias(TOOLTIP_TEXT_WIDTH, 1);
    s_pTooltipWnd->m_pTargetWnd = this;
    s_pTooltipWnd->m_pTextBox->Clear();
    CNIFHelperBubbleWindow::ShowText(&m_wstrTooltip);
    s_pTooltipWnd->ResizeToText();
    RECT rcWnd;
    GetRect(&rcWnd);
    CNIFHelperBubbleWindow::PositionNear(&rcWnd, m_dwTooltipAnchor);
    s_pTooltipWnd->RequestTailReorder();
}

// slot 45 (0x46C2F0)
void CNIFWnd::VirtualHook45()
{
}

// slot 46 (0x46CAF0)
bool CNIFWnd::ContainsPoint(int x, int y)
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    return x >= rc.left && x <= rc.left + rc.right && y >= rc.top && y <= rc.top + rc.bottom;
}

// slot 47 (0x46CC80)
char CNIFWnd::SetText(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    m_wstrText.assign(pszText, wcslen(pszText));
    CNIFTextBoard::SetText(m_wstrText.c_str());
    return 1;
}

// slot 48 (0x46CCF0)
const wchar_t* CNIFWnd::GetText()
{
    return m_wstrText.c_str();
}

// slot 49 (0x46C330)
void CNIFWnd::VirtualHook49(int /*nParam*/)
{
}

// secondary slot 4 (0x46D250)
void CNIFWnd::DrawText()
{
    POINT pos;
    GetPosition(&pos);
    unsigned char byAlpha = GetAlpha();   // virtual slot 8
    m_font.DrawTextAt(pos.x, pos.y, byAlpha);
}

// secondary slot 7 (0x46CD10)
void CNIFWnd::OnFadeComplete()
{
    SendCommandMessageAndParent(CMD_FADE_COMPLETE, 0, 0);
    if ( m_nFadeMode == 1 && !m_fadeEndAlpha && IsVisible() == 1 )
        SetVisible(0);
}

// secondary slot 8 (0x46CA10)
unsigned char CNIFWnd::GetAlpha()
{
    CGWnd* pParent = GetParent();
    if ( !pParent->IsKindOf(&g_CNIFWndRuntimeClass) || m_bNoInheritedAlpha )
        return m_currentAlpha;
    return (unsigned char)(m_currentAlpha * static_cast<CNIFWnd*>(pParent)->GetAlpha() / 255);
}

// secondary slot 11 (0x46D170)
void CNIFWnd::DrawPrimaryTexture()
{
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    DrawQuadFan(&m_aVertices[0]);
}

// 0x46D840
void CNIFWnd::SetStyle(DWORD dwStyle)
{
    m_dwStyle = dwStyle;
    RebuildGeometry();
    MSG msg = { 0 };   // the original leaves every field but the message uninitialized
    msg.message = MSG_STYLE_CHANGED;
    OnWndMessage(&msg);
}

// 0x46D880
DWORD CNIFWnd::AddStyle(DWORD dwMask)
{
    m_dwStyle |= dwMask;
    RebuildGeometry();
    MSG msg = { 0 };
    msg.message = MSG_STYLE_CHANGED;
    OnWndMessage(&msg);
    return m_dwStyle;
}

// 0x46D8C0
DWORD CNIFWnd::RemoveStyle(DWORD dwMask)
{
    m_dwStyle &= ~dwMask;
    RebuildGeometry();
    MSG msg = { 0 };
    msg.message = MSG_STYLE_CHANGED;
    OnWndMessage(&msg);
    return m_dwStyle;
}

// 0x46D740
int CNIFWnd::ToggleVisible()
{
    if ( !IsVisible() )
        return SetVisible(1);
    return SetVisible(0);
}

// 0x46CA80: the text-board fade fields are set inline (no CNIFTextBoard setter).
int CNIFWnd::ConfigureFade(unsigned char startAlpha, unsigned char endAlpha, float duration, float elapsed,
                           unsigned char byMode)
{
    m_fadeDuration = duration;
    m_fadeStartAlpha = startAlpha;
    m_currentAlpha = startAlpha;
    m_fadeElapsed = elapsed;
    m_fadeEndAlpha = endAlpha;
    m_nFadeMode = byMode;
    if ( byMode == 1 && m_fadeEndAlpha && !IsVisible() )
        return SetVisible(1);
    return byMode;
}

// 0x46CC00
int CNIFWnd::SetContentMargins(const RECT* pMargins)
{
    m_rcMargins = *pMargins;
    return m_rcMargins.bottom;
}

// 0x46CC30
int CNIFWnd::GetContentRectangle(RECT* pOut)
{
    GetRect(pOut);   // {x, y, cx, cy}
    pOut->left += m_rcMargins.left;
    pOut->right -= m_rcMargins.left + m_rcMargins.right;
    pOut->top += m_rcMargins.top;
    int nVertical = m_rcMargins.top + m_rcMargins.bottom;
    pOut->bottom -= nVertical;
    return nVertical;
}

// 0x46D5C0
void CNIFWnd::InitVertexUVs()
{
    for ( int i = 0; i < 5; ++i )
    {
        m_aVertices[i].z = 1.0f;
        m_aVertices[i].rhw = 0.1f;
    }
    m_aVertices[0].u = m_uvQuad.uTL; m_aVertices[0].v = m_uvQuad.vTL;
    m_aVertices[1].u = m_uvQuad.uTR; m_aVertices[1].v = m_uvQuad.vTR;
    m_aVertices[2].u = m_uvQuad.uBR; m_aVertices[2].v = m_uvQuad.vBR;
    m_aVertices[3].u = m_uvQuad.uBL; m_aVertices[3].v = m_uvQuad.vBL;
    m_aVertices[4].u = m_uvQuad.uTL; m_aVertices[4].v = m_uvQuad.vTL;
}

// 0x46D110
void CNIFWnd::SetUVRect(float uTL, float vTL, float uTR, float vTR, float uBR, float vBR, float uBL, float vBL)
{
    m_uvQuad.uTL = uTL; m_uvQuad.vTL = vTL;
    m_uvQuad.uTR = uTR; m_uvQuad.vTR = vTR;
    m_uvQuad.uBR = uBR; m_uvQuad.vBR = vBR;
    m_uvQuad.uBL = uBL; m_uvQuad.vBL = vBL;
    InitVertexUVs();
}

// 0x46D6F0
void CNIFWnd::SetHorizontalTextureScale(float fScale)
{
    m_aVertices[1].u = m_uvQuad.uTR * fScale;
    m_aVertices[1].v = m_uvQuad.vTR;
    m_aVertices[2].u = fScale * m_uvQuad.uBR;
    m_aVertices[2].v = m_uvQuad.vBR;
}

// 0x46DA10
void CNIFWnd::SetDepth(float fDepth)
{
    for ( int i = 5; i < 10; ++i )
        m_aVertices[i].z = fDepth;
    for ( int i = 0; i < 5; ++i )
        m_aVertices[i].z = fDepth;

    LVector<DWORD>::Type childIds;
    CollectChildWindowIds(&childIds);
    for ( LVector<DWORD>::Type::iterator it = childIds.begin(); it != childIds.end(); ++it )
    {
        CGWnd* pChild = GetWindowById(*it);
        if ( pChild && pChild->IsKindOf(&g_CNIFWndRuntimeClass) )
            static_cast<CNIFWnd*>(pChild)->SetDepth(fDepth);
    }
}

// 0x46D7D0
void CNIFWnd::SetTooltipText(const LWString* pText)
{
    m_wstrTooltip.assign(*pText, 0, LWString::npos);
    if ( IsAncestorOf(GetHoverWindow()) && (m_dwStyle & STYLE_TOOLTIP) )
        ShowTooltip();
}

// 0x46D2A0
unsigned char CNIFWnd::RenderOverlay(DWORD dwColor)
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    float fLeft = (float)rc.left;
    int nRight = (int)(m_fScaleX * (double)rc.right + fLeft);
    float fTop = (float)rc.top;
    int nBottom = (int)(m_fScaleY * (double)rc.bottom + fTop);

    m_aVertices[5].x = fLeft;          m_aVertices[5].y = fTop;
    m_aVertices[6].x = (float)nRight;  m_aVertices[6].y = fTop;
    m_aVertices[7].x = (float)nRight;  m_aVertices[7].y = (float)nBottom;
    m_aVertices[8].x = fLeft;          m_aVertices[8].y = (float)nBottom;
    m_aVertices[9].x = fLeft;          m_aVertices[9].y = fTop;

    // The colour's alpha drives the text-board alpha while the quad is drawn.
    unsigned char savedAlpha = m_currentAlpha;
    m_currentAlpha = (unsigned char)(dwColor >> 24);

    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, NULL);
    ApplyTextRenderState((int)dwColor);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

    DrawQuadFan(&m_aVertices[5]);

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    RestoreTextRenderState();

    m_currentAlpha = savedAlpha;
    return savedAlpha;
}

// 0x46E060
CGWndBase* CNIFWnd::FindChildById(int nControlId)
{
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        if ( (*it)->m_nControlId == nControlId )
            return *it;
    }
    return NULL;
}

// 0x46E0D0
void CNIFWnd::CollectTabGroup(int nGroupId, LList<CNIFWnd*>::Type* pOut)
{
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWnd* pChild = static_cast<CGWnd*>(*it);
        if ( pChild->IsExactKindOf(&g_CNIFTabButtonRuntimeClass)
            && static_cast<CNIFTabButton*>(pChild)->m_nGroupId == nGroupId )
            pOut->push_back(static_cast<CNIFWnd*>(pChild));
    }
}

// 0x46E1B0
void CNIFWnd::BuildChildPath(const CNIFWnd* pParent)
{
    m_nPathKey = pParent->m_nPathKey;
    m_strPath.assign(pParent->m_strPath, 0, LString::npos);
    m_nPathKey += GetControlId();
    m_strPath.append("\\", 1);
    char szId[16];
    _itoa_s(GetControlId(), szId, sizeof(szId), 10);   // the original's IntToString (0x48FEA0)
    m_strPath.append(szId);
}

// 0x46DBA0
void CNIFWnd::CreateBorderWindows()
{
    RECT rc = { 0, 0, BORDER_WND_SIZE, BORDER_WND_SIZE };   // {x, y, cx, cy}
    CNIFWnd* apBorder[BORDER_WND_COUNT];
    for ( int i = 0; i < BORDER_WND_COUNT; ++i )
        apBorder[i] = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFWndRuntimeClass, &rc, 0, 0));
    for ( int i = 0; i < BORDER_WND_COUNT; ++i )
        m_vecBorderWnds.push_back(apBorder[i]);
    InitBorderWindowColors();
    LayoutBorderWindows();
    SetBorderWindowsVisible(1);
}

// 0x46DB50
void CNIFWnd::InitBorderWindowColors()
{
    for ( size_t i = 0; i < m_vecBorderWnds.size(); ++i )
        m_vecBorderWnds[i]->m_dwPreOverlayColor = BORDER_COLOR;
}

// 0x46DD00
void CNIFWnd::LayoutBorderWindows()
{
    if ( m_vecBorderWnds.empty() )
        return;
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    int nLeft = rc.left - BORDER_WND_SIZE;
    int nTop = rc.top - BORDER_WND_SIZE;
    int nRight = rc.left + rc.right;
    int nBottom = rc.top + rc.bottom;
    int nMidX = rc.right / 2 + rc.left - BORDER_WND_SIZE / 2;
    int nMidY = rc.bottom / 2 + rc.top - BORDER_WND_SIZE / 2;
    const POINT aPos[BORDER_WND_COUNT] =
    {
        { nLeft,  nTop    },   // 0 top-left
        { nRight, nTop    },   // 1 top-right
        { nLeft,  nBottom },   // 2 bottom-left
        { nRight, nBottom },   // 3 bottom-right
        { nMidX,  nTop    },   // 4 top
        { nLeft,  nMidY   },   // 5 left
        { nRight, nMidY   },   // 6 right
        { nMidX,  nBottom },   // 7 bottom
    };
    for ( int i = 0; i < BORDER_WND_COUNT; ++i )
        m_vecBorderWnds.at(i)->MoveTo(aPos[i].x, aPos[i].y);   // checked access, as the original
}

// 0x46DE20
void CNIFWnd::DestroyBorderWindows()
{
    for ( size_t i = 0; i < m_vecBorderWnds.size(); ++i )
        CGWnd::ScheduleWindowDelete(m_vecBorderWnds[i]);
}

// 0x46DE80
void CNIFWnd::SetBorderWindowsVisible(unsigned char bVisible)
{
    for ( size_t i = 0; i < m_vecBorderWnds.size(); ++i )
        m_vecBorderWnds[i]->SetVisible(bVisible);
    m_bBorderWndsVisible = bVisible;
}

// 0x46DED0
bool CNIFWnd::HitTestBorderWindows(int x, int y)
{
    for ( size_t i = 0; i < m_vecBorderWnds.size(); ++i )
    {
        if ( m_vecBorderWnds[i]->HitTestPoint(x, y) )
            return true;
    }
    return false;
}

// 0x46DF40: only the right, bottom and bottom-right handles resize; a hit on another handle keeps
// looking.
unsigned char CNIFWnd::HitTestBorderAndSetResizeCursor(int x, int y)
{
    for ( size_t i = 0; i < m_vecBorderWnds.size(); ++i )
    {
        if ( !m_vecBorderWnds[i]->HitTestPoint(x, y) )
            continue;
        switch ( i )
        {
        case BORDER_RIGHT:
            SetCursor(LoadCursorA(NULL, MAKEINTRESOURCEA(32644)));
            return BORDER_RIGHT;
        case BORDER_RIGHT_BOTTOM:
            SetCursor(LoadCursorA(NULL, MAKEINTRESOURCEA(32642)));
            return BORDER_RIGHT_BOTTOM;
        case BORDER_BOTTOM:
            SetCursor(LoadCursorA(NULL, MAKEINTRESOURCEA(32645)));
            return BORDER_BOTTOM;
        }
    }
    if ( HitTestPoint(x, y) )
        SetCursor(LoadCursorA(NULL, MAKEINTRESOURCEA(32646)));
    return BORDER_NONE;
}
