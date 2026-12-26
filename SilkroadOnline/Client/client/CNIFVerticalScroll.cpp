#include "CNIFVerticalScroll.h"
#include "CNIFButton.h"
#include "CControler.h"                         // g_pControler: the cursor position
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115DF88 (registered at 0xD64710): "CNIFVerticalScroll", sizeof 0x398, base CNIFScrollBar.
SGWndRuntimeClass g_CNIFVerticalScrollRuntimeClass("CNIFVerticalScroll", CNIFVerticalScroll::CreateObject,
                                                   CNIFVerticalScroll::DestroyObject,
                                                   &g_CNIFScrollBarRuntimeClass,
                                                   sizeof(CNIFVerticalScroll), 0);

// 0xE15F28: the CNIFVerticalScroll message map {base map 0xE15F38 (CNIFWnd's), entries 0xEE5E18}.
// Three entries, each notify code 1, command 0, signature MSGSIG_V, one sender id: CONTROL_UP
// ScrollUp, CONTROL_DOWN ScrollDown, CONTROL_THUMB ScrollToMouse, then the end entry; the handler
// pointers are stored by the dynamic initializer 0xD64720. The dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFVerticalScroll, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 0, 0, MSGSIG_V, CNIFVerticalScroll::ScrollUp)        // 0x4790C0
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CNIFVerticalScroll::ScrollDown)      // 0x4790E0
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CNIFVerticalScroll::ScrollToMouse)   // 0x479100
END_MSGMAP()

namespace
{
    const int   PART_HEIGHT     = 16;    // the arrows and the thumb are 16 pixels high
    const int   CURSOR_GRAB     = 10;    // ScrollToMouse: the cursor holds the thumb 10 pixels in
    const float TRACK_SHIFT     = 16.0f; // DrawPrimaryTexture: the track's lower edge moved down

    const char* const s_szTrackTexture = "interface\\ifcommon\\com_scroll_bar.ddj";
    const char* const s_szUpTexture    = "interface\\chattingwnd\\chat_arrow_up.ddj";
    const char* const s_szDownTexture  = "interface\\chattingwnd\\chat_arrow_down.ddj";
    const char* const s_szThumbTexture = "interface\\ifcommon\\com_scroll_button.ddj";
}

// (inlined into 0x478CF0)
CNIFVerticalScroll::CNIFVerticalScroll()   // : CNIFScrollBar() (CNIFWnd 0x46C3D0, m_pLinkedScroll 0)
{
    m_bHorizontal = 0;
    m_bDrawTrack = 1;
}

// 0x478E20 (scalar deleting 0x478DF0, CNIFTextBoard thunk 0x4798B0)
CNIFVerticalScroll::~CNIFVerticalScroll()
{
    // ~CNIFScrollBar - implicit.
}

// 0x478CF0
CNIFVerticalScroll* CNIFVerticalScroll::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFVerticalScroll));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFVerticalScroll();
}

// 0x478D90
void CNIFVerticalScroll::DestroyObject(CNIFVerticalScroll* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFVerticalScroll();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x478CD0)
void* CNIFVerticalScroll::GetClassMetadataAddress()
{
    return &g_CNIFVerticalScrollRuntimeClass;
}

// slot 1 (0x478CE0): the dword at record+0x0C (0x115DF94).
INT_PTR CNIFVerticalScroll::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFVerticalScrollRuntimeClass.pParent;
}

// slot 3 (0x478DB0)
void* CNIFVerticalScroll::GetSharedDispatchMetadata()
{
    return &g_CNIFVerticalScrollMessageMap;
}

// slot 10 (0x478E40)
char CNIFVerticalScroll::OnCreate(int nParam)
{
    CNIFScrollBar::OnCreate(nParam);
    CNIFTextBoard::SetPrimaryTextureName(LString(s_szTrackTexture), 0, 0);

    RECT rc;   // {x, y, cx, cy}; each part keeps the bar's width
    GetRect(&rc);
    rc.left = 0;
    rc.top = -PART_HEIGHT;
    rc.bottom = PART_HEIGHT;
    m_pUpButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc, CONTROL_UP, 0));
    GetRect(&rc);
    rc.top = rc.bottom + PART_HEIGHT;   // below the bar (the bar's x is kept)
    rc.bottom = PART_HEIGHT;
    m_pDownButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc, CONTROL_DOWN, 0));
    rc.left = 0;
    rc.top = 0;
    rc.bottom = PART_HEIGHT;
    m_pThumbButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc, CONTROL_THUMB, 0));

    m_pUpButton->SetPrimaryTextureName(LString(s_szUpTexture), 0, 0);
    m_pDownButton->SetPrimaryTextureName(LString(s_szDownTexture), 0, 0);
    m_pThumbButton->SetPrimaryTextureName(LString(s_szThumbTexture), 0, 0);
    m_bHorizontal = 0;
    SetButtons(m_pUpButton, m_pDownButton, m_pThumbButton);

    GetRect(&rc);
    SetupVertical((short)rc.bottom, 0, 0, 1);
    return 1;
}

// slot 21 (0x479810)
int CNIFVerticalScroll::SetExtentAlias(int cx, int cy)
{
    CGWndBase::SetExtentAlias(cx, cy);
    RebuildGeometry();
    LayoutBorderWindows();

    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    int nBottom = rc.top + rc.bottom;
    m_pUpButton->SetExtentAlias(cx, PART_HEIGHT);
    m_pDownButton->MoveTo(rc.left, nBottom + PART_HEIGHT);
    m_pDownButton->SetExtentAlias(cx, PART_HEIGHT);
    return m_pThumbButton->SetExtentAlias(cx, PART_HEIGHT);
}

// slot 50 (0x479080)
void CNIFVerticalScroll::SetButtonsEnabled(unsigned char bEnabled)
{
    m_pUpButton->CGWnd::SetEnabled(bEnabled);
    m_pDownButton->CGWnd::SetEnabled(bEnabled);
    m_pThumbButton->CGWnd::SetEnabled(bEnabled);
    CGWnd::SetEnabled(bEnabled);
}

// secondary slot 11 (0x479370)
void CNIFVerticalScroll::DrawPrimaryTexture()
{
    if ( !m_bDrawTrack )
        return;
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    ApplyTextRenderState(0);
    m_aVertices[2].y += TRACK_SHIFT;
    m_aVertices[3].y += TRACK_SHIFT;
    IFDraw::DrawQuadFan(&m_aVertices[0]);
    m_aVertices[2].y -= TRACK_SHIFT;
    m_aVertices[3].y -= TRACK_SHIFT;
    RestoreTextRenderState();
    RECT rc;
    GetRect(&rc);   // read but unused
}

// 0x4790C0
void CNIFVerticalScroll::ScrollUp()
{
    SetPos(m_nPos - m_nLineStep);
}

// 0x4790E0
void CNIFVerticalScroll::ScrollDown()
{
    SetPos(m_nLineStep + m_nPos);
}

// 0x479100
void CNIFVerticalScroll::ScrollToMouse()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    if ( m_bHorizontal )
    {
        SetPos(m_nMin - rc.left + g_pControler->m_nMouseX - CURSOR_GRAB);
        return;
    }
    // Pixels to positions: half a position's height is added before scaling back.
    float fHeight = (float)rc.bottom;
    float fRange = (float)m_nRange;
    float fPixelsPerPos = fHeight / fRange;
    double dPixels = fPixelsPerPos * 0.5 + (double)(g_pControler->m_nMouseY - rc.top - CURSOR_GRAB);
    float fPosPerPixel = (float)(fRange / fHeight);
    SetPos(m_nMin + (int)(dPixels * fPosPerPixel));
}

// 0x4791C0
void CNIFVerticalScroll::SetupVertical(short nTrackLength, int nMin, int nMax, int nLineStep)
{
    m_bHorizontal = 0;
    m_wTrackLength = nTrackLength;
    // CNIFScrollBar::SetRange, inlined.
    int nUpper = nMax;
    if ( nMin > nMax )
        nUpper = nMin;
    int nStep = nLineStep;
    if ( nLineStep < 0 )
        nStep = 0;
    m_nMax = nUpper;
    m_nMin = nMin;
    m_nRange = nUpper - nMin;
    m_nLineStep = nStep;
    SetPos(nMin);

    RECT rc;
    GetRect(&rc);
    RECT rcThumb;
    m_pThumbButton->GetRect(&rcThumb);
    m_pThumbButton->MoveTo(rcThumb.left, rc.top);
    m_nTrackOrigin = rc.top;
    m_pDownButton->MoveTo(rc.left, nTrackLength + rc.top + PART_HEIGHT);
    RebuildGeometry();
}
