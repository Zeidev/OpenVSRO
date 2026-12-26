#include "CIFWnd.h"
#include "CIFQuestInfo.h"                      // g_CIFQuestInfoRuntimeClass (0x00EEB848)
#include "CIFWndResizer.h"                    // the resizer child, g_CIFWndResizerRuntimeClass
#include "CIFSelectableArea.h"                // g_CIFSelectableAreaRuntimeClass
#include "CGFontTexture.h"                      // the text board's colour slots
#include "CIFButton.h"                                 // g_CIFButtonRuntimeClass
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame: the default font
#include "CGInterface.h"
#include "CIFHelperBubbleWindow.h"              // the tooltip bubble
#include "CIFTextBox.h"
#include "CGEffSoundBody.h"                  // g_pSoundBody
#include "CNInterfaceManager.h"                 // RefreshContainedWindows
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "CD3DApplication.h"                    // g_nBackBufferWidth / g_nBackBufferHeight
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DDevice9, D3DTSS_*, D3DFVF_*, D3DPT_TRIANGLEFAN
#include <new>                                  // placement new
#include <wchar.h>                              // wcslen
#include <stdarg.h>                             // va_list
#include <stdio.h>                              // vswprintf_s
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "CRStateMgr.h"                      // g_RStateMgr (0x01112428)
#include "CIFStore.h"                          // g_CIFStoreRuntimeClass (0x00EEAD90)

// --- runtime-class records ---
// 0x00EE9808 (registered at 0xD6B1B3): "CIFWnd", sizeof 0x36C, base CGWnd, type id 1000.
SGWndRuntimeClass g_CIFWndRuntimeClass("CIFWnd", CIFWnd::CreateObject, CIFWnd::DestroyObject,
                                       &g_CGWndRuntimeClass, sizeof(CIFWnd), 1000);
extern SGWndRuntimeClass g_CNIFEnchantWndRuntimeClass;     // 0x00EE82D4  CNIFEnchantWnd
extern SGWndRuntimeClass g_CIFNewItemMallRuntimeClass;     // 0x00EEC5E8  CIFNewItemMall

// 0xD9E6CC: the CIFWnd message map {base map 0xE08E2C (CObjChild's), entries 0xEB6A68}: command
// 0x4001 -> OnWindowCreatedMessage (0x652390), 0x4006 -> OnWindowMovedMessage (0x6523B0). The entry
// table is filled by a dynamic initializer (0xD6B1C0) and walked by CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFWnd, CObjChild)
    MSGMAP_ENTRY(0x4001, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFWnd::OnWindowCreatedMessage)   // 0x652390
    MSGMAP_ENTRY(0x4006, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFWnd::OnWindowMovedMessage)     // 0x6523B0
END_MSGMAP()

// --- the game interface (CGInterface, g_pCGInterface 0x110F80C) and the sound manager ---



// --- frame time / input mode ---
// 0x00EB6A48 (initially 1): a plain left click (no Ctrl/Shift/Alt) on a pick-up window (CGWnd +0x64)
// makes it the drag window instead of a button release.
extern int   g_bClickToDrag;

using IFDraw::DrawQuadFan;

namespace
{
    // Command ids of the interface (CGWnd message numbering).
    const UINT MSG_HOVER_ENTER   = 0x4009;   // CGWnd::SetHoverWindow -> new hover window
    const UINT MSG_HOVER_LEAVE   = 0x400A;   // CGWnd::SetHoverWindow -> previous hover window
    const UINT MSG_STYLE_CHANGED = 0x400B;   // CIFWnd::SetStyle / AddStyle / RemoveStyle
    const int  CMD_FADE_COMPLETE = 0x8064;   // CIFWnd::OnFadeComplete

    const int  SOUND_VALUE_WINDOW = 0x95;    // CGInterface::SetBaseValue argument of SetVisible

    // Empty UTF-16 literal (word_E17460 = L"").
    const wchar_t s_emptyWide[] = L"";
}

// 0x654520
CIFWnd::CIFWnd()   // : CGWnd() (0xB9E270), CTextBoard() (0x655B50), then the members in order
{
    // The two vptr stores, m_wstrText, m_resource (0x8B5BA0), m_wstrTooltip and m_animFrames are the
    // compiler-emitted base / member construction.
    m_animSettings.bRestart = 0;
    m_animSettings.bDelayInCycle = 0;
    m_animSettings.byFrameCount = 0;
    m_fadeElapsed = 0.0f;
    m_by1B9 = 0;
    m_fadeDuration = 0.0f;
    m_bIgnoreParentAlpha = 0;
    m_currentAlpha = 0xFF;
    m_bConsumeMouse = 1;
    m_dwBackColor = 0;
    m_dwFrontColor = 0;
    m_by1B8 = 0;
    m_dwStyle = 0;

    SetFontHandle(g_pMainFrame->GetFontHandle(0));
    CIFWnd::SetText(s_emptyWide);
    m_currentPrimaryTexture = 0;
    FontTexture().SetAllColorSlots(0xFFFFFFFF);
    m_nFadeVisibilityMode = 0;
    m_wstrTooltip.assign(s_emptyWide, (size_t)0);

    m_fExtentMulX = 1.0f;
    m_dw1EC = 0;
    m_fExtentMulY = 1.0f;
    m_pResizer = 0;
    m_dwTooltipAnchor = 0;

    m_uvQuad.uTL = 0.0f; m_uvQuad.vTL = 0.0f;
    m_uvQuad.uTR = 1.0f; m_uvQuad.vTR = 0.0f;
    m_uvQuad.uBR = 1.0f; m_uvQuad.vBR = 1.0f;
    m_uvQuad.uBL = 0.0f; m_uvQuad.vBL = 1.0f;

    m_rcMargins.left = 0;
    m_rcMargins.top = 0;
    m_rcMargins.right = 0;
    m_rcMargins.bottom = 0;

    InitializeFlatVertices();
    InitVertexUVs();
    SetByteProperty(0);

    m_bAnimating = 0;
    m_animSettings.bRestart = 0;
    m_animSettings.bDelayInCycle = 0;
    m_animSettings.byFrameCount = 0;   // the original zeroes +0x340..+0x358 as dwords
    m_animSettings.byCurFrame = 0;
    m_animSettings.byColumns = 0;
    m_animSettings.byPad0B = 0;
    m_animSettings.dwFrameTime = 0;
    m_animSettings.dwRestartDelay = 0;
    m_animSettings.dwSheetWidth = 0;
    m_animSettings.dwSheetHeight = 0;
}

// 0x653720 (scalar deleting thunk 0x653870)
CIFWnd::~CIFWnd()
{
    // m_animFrames, m_wstrTooltip, m_resource (0x8B5AE0) and m_wstrText are destroyed by their
    // implicit member destructors, then ~CTextBoard (0x655900) and ~CGWnd (0xB9D7A0) - the original's
    // exact order.
}

// 0x654870
CIFWnd* CIFWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWnd();
}

// 0x652330
void CIFWnd::DestroyObject(CIFWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x653840)
void* CIFWnd::GetClassMetadataAddress()
{
    return &g_CIFWndRuntimeClass;
}

// slot 1 (0x653860): the dword at record+0x0C (0xEE9814).
INT_PTR CIFWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWndRuntimeClass.pParent;
}

// slot 3 (0x652380)
void* CIFWnd::GetSharedDispatchMetadata()
{
    return &g_CIFWndMessageMap;
}

// 0x652390
int CIFWnd::OnWindowCreatedMessage(int /*wParam*/, int /*lParam*/)
{
    RebuildGeometry();
    return 1;
}

// 0x6523B0
int CIFWnd::OnWindowMovedMessage(int /*wParam*/, int /*lParam*/)
{
    RebuildGeometry();
    return 1;
}

// slot 5 (0x6548E0)
void CIFWnd::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case 1:   // next frame
        AdvanceAnimationFrame();
        break;
    case 2:   // restart after the delay
        KillTimer(2);
        SeekAnimationTime(0);
        break;
    case 3:   // the rest of a partial frame elapsed: show the next frame, then run at the frame rate
        if ( m_bAnimating )
        {
            AdvanceAnimationFrame();
            if ( m_animSettings.byCurFrame < m_animSettings.byFrameCount )
                AddTimer(1, m_animSettings.dwFrameTime);
        }
        KillTimer(3);
        break;
    }
}

// slot 10 (0x537950)
char CIFWnd::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 11 (0x4F4D30)
char CIFWnd::OnDestroy()
{
    return 1;
}

// slot 12 (0x6528A0)
void CIFWnd::UpdateChildrenAndOrder()
{
    UpdateFade(g_fElapsedTime);   // CTextBoard slot 1
}

// slot 13 (0x6550C0)
int CIFWnd::DispatchEnabledPhases()
{
    if ( HasStyle(STYLE_NO_DRAW) )
        return 1;
    if ( m_dwBackColor )
        DrawFlatBuffered(m_dwBackColor);
    Render();                      // CTextBoard slot 2
    if ( m_dwFrontColor )
        DrawFlatBuffered(m_dwFrontColor);
    return 0;
}

// slot 17 (0x652540)
char CIFWnd::DispatchInputTree(MSG* pMsg)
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
        if ( g_bClickToDrag
            && GetKeyState(VK_CONTROL) >= 0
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

// slot 18 (0x6523D0)
char CIFWnd::RejectMessageArgument(const MSG* pMsg)
{
    UINT nMessage = pMsg->message;
    if ( nMessage <= WM_MOUSEMOVE )
    {
        switch ( nMessage )
        {
        case WM_MOUSEMOVE:
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYDOWN:
        case WM_SYSKEYUP:
            return 0;
        default:
            return 1;
        }
    }

    switch ( nMessage )
    {
    case WM_LBUTTONDOWN:
    {
        CGWnd* pHover = GetHoverWindow();
        if ( !pHover )
            return 1;
        if ( pHover->IsKindOf(&g_CIFButtonRuntimeClass) || pHover->IsKindOf(&g_CIFSelectableAreaRuntimeClass) )
            return 0;
        return 1;
    }
    case WM_LBUTTONUP:
    {
        CGWnd* pWnd = GetHoverWindow();
        if ( !pWnd )
        {
            SetDragWindow(NULL);
            return 1;
        }
        if ( (pWnd->IsCapture() && pWnd->IsKindOf(&g_CIFButtonRuntimeClass))
            || pWnd->IsKindOf(&g_CIFSelectableAreaRuntimeClass) )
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
        SetDragWindow(NULL);
        return 1;
    }
    case WM_RBUTTONDOWN:
        SetDragWindow(NULL);
        return 1;
    default:
        return 1;
    }
}

// slot 19 (0x652FB0)
void CIFWnd::OnWndMessage(const MSG* pMsg)
{
    if ( HasStyle(STYLE_TOOLTIP) )
    {
        if ( pMsg->message == MSG_HOVER_ENTER )
            ShowTooltip();
        else if ( pMsg->message == MSG_HOVER_LEAVE )
            g_pCGInterface->m_pHelperBubble->SetVisible(0);
        return;
    }
    if ( pMsg->message == MSG_HOVER_ENTER || pMsg->message == MSG_HOVER_LEAVE )
    {
        CGWnd* pParent = GetParent();
        if ( pParent && pParent->IsKindOf(&g_CIFWndRuntimeClass) )
            pParent->OnWndMessage(pMsg);
    }
}

// slot 20 (0x652BC0)
char CIFWnd::RequestTailReorder()
{
    CGWndBase::RequestTailReorder();
    CNInterfaceManager::GetInstance()->RefreshContainedWindows();
    return 0;   // the original returns the refresh's EAX residue
}

// slot 21 (0x652970)
int CIFWnd::SetExtentAlias(int cx, int cy)
{
    CGWndBase::SetExtentAlias(cx, cy);
    RebuildGeometry();
    return 0;   // the original returns the slot-41 call's EAX residue
}

// slot 22 (0x652950)
int CIFWnd::SetExtent(int cx, int cy)
{
    return SetExtentAlias(cx, cy);   // virtual slot 21
}

// slot 23 (0x652B70)
int CIFWnd::SetVisible(unsigned char bVisible)
{
    unsigned char bCurrent = IsVisible();
    if ( bCurrent == bVisible )
        return bCurrent;
    CGWndBase::SetVisible(bVisible);
    RebuildGeometry();
    if ( g_pCGInterface )
        g_pCGInterface->SetBaseValue(SOUND_VALUE_WINDOW);
    CNInterfaceManager::GetInstance()->RefreshContainedWindows();
    return 0;   // the original returns the refresh's EAX residue
}

// slot 37 (0x652660)
void CIFWnd::OnGeometryChanged()
{
    RebuildGeometry();
}

// slot 38 (0x6529A0): CGWndBase::OffsetWindowPosition (0xB90D90, inline forwarder) = SetPosition.
void CIFWnd::MoveTo(int x, int y)
{
    SetPosition(x, y);
    RebuildGeometry();
}

// slot 39 (0x653040)
void CIFWnd::MoveToAlias(int x, int y)
{
    CIFWnd::MoveTo(x, y);
}

// slot 40 (0x4F4D40)
void CIFWnd::VirtualHook40()
{
}

// slot 41 (0x6529D0)
void CIFWnd::RebuildGeometry()
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    float fX = (float)rc.left;
    float fLeft = fX - 0.5f;
    float fRight = (float)((double)(int)(fX + m_fExtentMulX * (double)rc.right) - 0.5);
    float fY = (float)rc.top;
    float fTop = fY - 0.5f;
    float fBottom = (float)((double)(int)(fY + m_fExtentMulY * (double)rc.bottom) - 0.5);

    // Fill quad 0..3 (and its fifth vertex), outline 5..9 - half-texel aligned.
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

// slot 42 (0x652AF0)
void CIFWnd::OnContentChanged()
{
}

// slot 43 (0x652C00)
char CIFWnd::CloseWindow()
{
    if ( IsKindOf(&g_CIFStoreRuntimeClass) && g_pCGInterface->m_by7B4 )
    {
        g_pSoundBody->PlayUiSound(L"snd_window_close");   // slot 10
        g_pCGInterface->ToggleNpcTradeWnd(0, 0);
        return 0;
    }
    if ( IsExactKindOf(&g_CNIFEnchantWndRuntimeClass) )
    {
        g_pCGInterface->ToggleEnchantWnd(0);
        return 1;
    }
    if ( IsExactKindOf(&g_CIFQuestInfoRuntimeClass) )
    {
        g_pCGInterface->ShowQuestInfo(0);
        return 1;
    }
    if ( IsExactKindOf(&g_CIFNewItemMallRuntimeClass) )
    {
        g_pCGInterface->ToggleNewItemMallWnd(0);
        return 1;
    }
    SetVisible(0);
    GetParent()->SetFocusWindow();   // the original calls it with a NULL parent too
    g_pCGInterface->OnWndToggled(this);
    return 1;
}

// slot 44 (0x652740)
bool CIFWnd::ContainsPoint(int x, int y)
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    return x >= rc.left && x <= rc.left + rc.right && y >= rc.top && y <= rc.top + rc.bottom;
}

// slot 45 (0x653AC0)
char CIFWnd::SetText(const wchar_t* pszText)
{
    if ( !pszText )
        return 0;
    m_wstrText.assign(pszText, wcslen(pszText));
    CTextBoard::SetText(m_wstrText.c_str());
    OnContentChanged();
    return 1;
}

// slot 46 (0x653350)
const wchar_t* CIFWnd::GetText()
{
    return m_wstrText.c_str();
}

// slot 47 (0x4F4D50)
void CIFWnd::VirtualHook47(int /*nParam*/)
{
}

// slot 48 (0x6528C0)
void CIFWnd::ShowTooltip()
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->m_pHelperBubble;   // inlined getter 0x798DB0
    if ( !pBubble )
        return;
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(200, 1);
    pBubble->m_pTargetWnd = this;
    pBubble->ResetBubble();
    pBubble->SetTipText(m_wstrTooltip, 0, 0xFFFFFFFF, 1);
    pBubble->ResizeToText();
    RECT rc;
    GetRect(&rc);
    pBubble->PositionNear(&rc, m_dwTooltipAnchor);
    pBubble->RequestTailReorder();
}

// secondary slot 7 (0x652850)
void CIFWnd::OnFadeComplete()
{
    SendCommandMessageAndParent(CMD_FADE_COMPLETE, 0, 0);
    if ( m_nFadeVisibilityMode == 1 && !m_fadeEndAlpha && IsVisible() == 1 )
        SetVisible(0);
}

// secondary slot 8 (0x652670)
unsigned char CIFWnd::GetAlpha()
{
    CGWnd* pParent = GetParent();
    if ( !pParent->IsKindOf(&g_CIFWndRuntimeClass) || m_bIgnoreParentAlpha )
        return m_currentAlpha;
    return (unsigned char)(m_currentAlpha * static_cast<CIFWnd*>(pParent)->GetAlpha() / 255);
}

// secondary slot 11 (0x654C30)
void CIFWnd::DrawPrimaryTexture()
{
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    DrawQuadFan(&m_aVertices[0]);
}

// 0x653890
int CIFWnd::CreateResizer(char bCreate, int cx, int cy, short nOffsetX, short nOffsetY, const LString* pTexture)
{
    if ( bCreate != 1 || m_pResizer )
        return 0;
    RECT rc = { 0, 0, cx, cy };   // {x, y, cx, cy}
    CIFWnd* pResizer = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFWndResizerRuntimeClass, &rc, 0, 0));
    pResizer->SetAnchoring(5, nOffsetX, 5, nOffsetY);
    pResizer->SetPrimaryTextureName(*pTexture, 0, 0);   // CTextBoard slot 13, name by value
    pResizer->RebuildGeometry();
    m_pResizer = pResizer;
    return 1;
}

// 0x6524E0
int CIFWnd::ConfigureResizer(int nMinX, int nMinY, int nMaxX, int nMaxY)
{
    if ( !m_pResizer )
        return 0;
    static_cast<CIFWndResizer*>(m_pResizer)->SetResizeBounds(nMinX, nMinY, nMaxX, nMaxY);
    return 1;
}

// 0x652CE0
void CIFWnd::SetStyle(DWORD dwStyle)
{
    m_dwStyle = dwStyle;
    RebuildGeometry();
    MSG msg = { 0 };   // the original leaves every field but the message uninitialized
    msg.message = MSG_STYLE_CHANGED;
    OnWndMessage(&msg);
}

// 0x652D20
DWORD CIFWnd::AddStyle(DWORD dwMask)
{
    m_dwStyle |= dwMask;
    RebuildGeometry();
    MSG msg = { 0 };
    msg.message = MSG_STYLE_CHANGED;
    OnWndMessage(&msg);
    return m_dwStyle;
}

// 0x652D60
DWORD CIFWnd::RemoveStyle(DWORD dwMask)
{
    m_dwStyle &= ~dwMask;
    RebuildGeometry();
    MSG msg = { 0 };
    msg.message = MSG_STYLE_CHANGED;
    OnWndMessage(&msg);
    return m_dwStyle;
}

// 0x652B50
int CIFWnd::ToggleVisible()
{
    if ( !IsVisible() )
        return SetVisible(1);
    return SetVisible(0);
}

// 0x6526E0
int CIFWnd::SetFadeMode(unsigned char startAlpha, unsigned char endAlpha, float duration, float elapsed,
                        unsigned char byMode)
{
    SetFade(startAlpha, endAlpha, duration, elapsed);
    m_nFadeVisibilityMode = byMode;
    if ( byMode == 1 && m_fadeEndAlpha && !IsVisible() )
        return SetVisible(1);
    return byMode;
}

// 0x6527D0
int CIFWnd::SetClientMargins(const RECT* pMargins)
{
    m_rcMargins = *pMargins;
    return m_rcMargins.bottom;
}

// 0x652800
int CIFWnd::GetClientAreaRect(RECT* pOut)
{
    GetRect(pOut);   // {x, y, cx, cy}
    pOut->left += m_rcMargins.left;
    pOut->right -= m_rcMargins.left + m_rcMargins.right;
    pOut->top += m_rcMargins.top;
    int nVertical = m_rcMargins.top + m_rcMargins.bottom;
    pOut->bottom -= nVertical;
    return nVertical;
}

// 0x6531A0
void CIFWnd::SetClippedViewport(const RECT* pRect)
{
    D3DVIEWPORT9 viewport;
    viewport.X = pRect->left > 0 ? pRect->left : 0;
    viewport.Y = pRect->top > 0 ? pRect->top : 0;
    viewport.Width = (pRect->left < 0 ? pRect->left : 0) + pRect->right;
    viewport.Height = (pRect->top < 0 ? pRect->top : 0) + pRect->bottom;
    viewport.MinZ = 0.0f;
    viewport.MaxZ = 1.0f;
    g_RStateMgr.m_pDevice->SetViewport(&viewport);
}

// 0x653220
void CIFWnd::RestoreFullViewport()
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

// 0x652B00
void CIFWnd::InitializeFlatVertices()
{
    for ( int i = 5; i < 10; ++i )
    {
        m_aVertices[i].z = 1.0f;
        m_aVertices[i].rhw = 0.1f;
    }
}

// 0x653060
void CIFWnd::InitVertexUVs()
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

// 0x653370
void CIFWnd::SetUVRect(float uTL, float vTL, float uTR, float vTR, float uBR, float vBR, float uBL, float vBL)
{
    m_uvQuad.uTL = uTL; m_uvQuad.vTL = vTL;
    m_uvQuad.uTR = uTR; m_uvQuad.vTR = vTR;
    m_uvQuad.uBR = uBR; m_uvQuad.vBR = vBR;
    m_uvQuad.uBL = uBL; m_uvQuad.vBL = vBL;
    InitVertexUVs();
}

// 0x653140
void CIFWnd::ScaleHorizontalTextureCoordinates(int nMode, float fScale, int /*nUnused*/)
{
    if ( nMode )
        return;
    m_aVertices[1].u = m_uvQuad.uTR * fScale;
    m_aVertices[1].v = m_uvQuad.vTR;
    m_aVertices[2].u = fScale * m_uvQuad.uBR;
    m_aVertices[2].v = m_uvQuad.vBR;
}

// 0x654950
void CIFWnd::SetGeometryDepthRecursively(float fDepth)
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
        if ( pChild && pChild->IsKindOf(&g_CIFWndRuntimeClass) )
            static_cast<CIFWnd*>(pChild)->SetGeometryDepthRecursively(fDepth);
    }
}

// 0x64DC90
void* CIFWnd::SetTexture(void* pTexture)
{
    m_currentPrimaryTexture = pTexture;
    m_primaryDrawEnabled = 1;
    return pTexture;
}

// 0x653DC0
void CIFWnd::SetTooltipText(const LWString* pText)
{
    m_wstrTooltip.assign(*pText, 0, LWString::npos);
    if ( IsAncestorOf(GetHoverWindow()) && HasStyle(STYLE_TOOLTIP) )
        ShowTooltip();
}

// 0x654D10
unsigned char CIFWnd::DrawFlatBuffered(DWORD dwColor)
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    float fLeft = (float)rc.left;
    int nRight = (int)(m_fExtentMulX * (double)rc.right + fLeft);
    float fTop = (float)rc.top;
    int nBottom = (int)(m_fExtentMulY * (double)rc.bottom + fTop);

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
    ApplyTextureFactor((int)dwColor);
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
    RestoreTextureAlphaModes();

    m_currentAlpha = savedAlpha;
    return savedAlpha;
}

// 0x655110
int CIFWnd::SetAnimationFrames(const SIFAnimSettings* pSettings, unsigned int nFrameWidth,
                               unsigned int nFrameHeight)
{
    if ( !pSettings )
        return 0;
    m_animSettings = *pSettings;
    m_bAnimating = 1;

    float fCellU = (float)((double)nFrameWidth / (double)m_animSettings.dwSheetWidth);
    float fCellV = (float)((double)nFrameHeight / (double)m_animSettings.dwSheetHeight);
    int nFrameCount = m_animSettings.byFrameCount;
    for ( int i = 0; i < nFrameCount; ++i )
    {
        float fColumn = (float)(i % m_animSettings.byColumns);
        float fRow = (float)(i / m_animSettings.byColumns);
        SIFUvQuad frame;
        frame.uTL = fColumn * fCellU;
        frame.vTL = fRow * fCellV;
        frame.uTR = fCellU * (fColumn + 1.0f);
        frame.vTR = frame.vTL;
        frame.uBR = frame.uTR;
        frame.vBR = fCellV * (fRow + 1.0f);
        frame.uBL = frame.uTL;
        frame.vBL = frame.vBR;
        m_animFrames.push_back(frame);   // appends: the list is not cleared first
    }
    return SetVisible(0);
}

// 0x654730
void CIFWnd::SeekAnimationTime(DWORD dwTime)
{
    if ( !m_bAnimating )
        return;
    StopAnimationTimers();
    DWORD dwFrameTime = m_animSettings.dwFrameTime;
    DWORD dwCycle = dwFrameTime * m_animSettings.byFrameCount;
    // An animation without frames or frame time does not move (the original divides by zero).
    if ( !dwCycle )
        return;
    DWORD dwPos = m_animSettings.bDelayInCycle ? dwTime % (dwCycle + m_animSettings.dwRestartDelay)
                                               : dwTime % dwCycle;
    if ( dwPos >= dwCycle )
    {
        // Inside the restart delay: wait for the rest of it.
        StopAnimationTimers();
        if ( m_animSettings.bRestart )
            AddTimer(2, dwPos - dwCycle);
        return;
    }
    m_animSettings.byCurFrame = (BYTE)(dwPos / dwFrameTime);
    DWORD dwRemainder = dwPos % dwFrameTime;
    SetVisible(1);
    AdvanceAnimationFrame();
    if ( dwRemainder )
        AddTimer(3, dwRemainder);
    else
        AddTimer(1, m_animSettings.dwFrameTime);
}

// 0x654390
void CIFWnd::AdvanceAnimationFrame()
{
    if ( !m_bAnimating )
        return;
    if ( (size_t)m_animSettings.byFrameCount != m_animFrames.size() )
        return;
    if ( m_animSettings.byCurFrame == m_animSettings.byFrameCount )
    {
        StopAnimationTimers();
        if ( m_animSettings.bRestart )
            AddTimer(2, m_animSettings.dwRestartDelay);
        return;
    }
    SIFUvQuad frame = m_animFrames[m_animSettings.byCurFrame];
    SetUVRect(frame.uTL, frame.vTL, frame.uTR, frame.vTR, frame.uBR, frame.vBR, frame.uBL, frame.vBL);
    ++m_animSettings.byCurFrame;
}

// 0x652E10
void CIFWnd::StopAnimationTimers()
{
    if ( !m_bAnimating )
        return;
    KillTimer(1);
    KillTimer(2);
    KillTimer(3);
    SetVisible(0);
}

// ---------------------------------------------------------------------------------------------------
// Free helpers of IFWnd.cpp

// 0x653950
const wchar_t* FormatToStaticWString(const wchar_t* pszFormat, ...)
{
    wchar_t szBuffer[4096];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szBuffer, 4096, pszFormat, args);
    va_end(args);
    // 0x00EE97E8 (guard 0xEE9804, atexit 0xD7C1F0).
    static LWString s_strResult;
    s_strResult.assign(szBuffer, wcslen(szBuffer));
    return s_strResult.c_str();
}

// 0x6554C0
void RestoreTextureAlphaModes()
{
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
}
