#include "CIFVerticalScroll.h"
#include "CIFButton.h"
#include "CControler.h"                         // g_pControler: the cursor position
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds, the quad draw,
                                                // RestoreTextureAlphaModes
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9968 (registered at 0xD6B6F0): "CIFVerticalScroll", sizeof 0x3BC, base CIFScrollBar.
SGWndRuntimeClass g_CIFVerticalScrollRuntimeClass("CIFVerticalScroll", CIFVerticalScroll::CreateObject,
                                                  CIFVerticalScroll::DestroyObject,
                                                  &g_CIFScrollBarRuntimeClass,
                                                  sizeof(CIFVerticalScroll), 0);

// 0xD9F784: the CIFVerticalScroll message map: CONTROL_UP ScrollUp, CONTROL_DOWN ScrollDown,
// CONTROL_THUMB ScrollToCursor (the handler pointers are stored by the dynamic initializer around
// 0xD6B700). Walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFVerticalScroll, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 0, 0, MSGSIG_V, CIFVerticalScroll::ScrollUp)         // 0x65A350
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFVerticalScroll::ScrollDown)       // 0x65A370
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFVerticalScroll::ScrollToCursor)   // 0x65A720
END_MSGMAP()

namespace
{
    const int   PART_HEIGHT    = 16;     // the arrows are 16 pixels high
    const int   CURSOR_GRAB    = 10;     // ScrollToCursor: the cursor holds the thumb 10 pixels in
    const float TRACK_SHIFT    = 16.0f;  // DrawPrimaryTexture: the track's lower edge moved down
    const int   DEFAULT_MAX    = 100;    // OnCreate's range 0 .. 100, step 1
    const char* const s_szLayout       = "resinfo\\ifverticalscroll.txt";
    const char* const s_szTrackTexture = "interface\\ifcommon\\com_scroll_bar.ddj";
}

// 0x65A2B0
CIFVerticalScroll::CIFVerticalScroll()   // : CIFScrollBar() (0x658F40)
{
    m_bHorizontal = 0;
    m_bDrawTrack = 1;
}

// 0x65A2F0 (scalar deleting 0x65A700, CTextBoard thunk 0x65A670)
CIFVerticalScroll::~CIFVerticalScroll()
{
    // ~CIFScrollBar (0x658F80) - implicit.
}

// 0x65A690
CIFVerticalScroll* CIFVerticalScroll::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFVerticalScroll));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFVerticalScroll();
}

// 0x65A280
void CIFVerticalScroll::DestroyObject(CIFVerticalScroll* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFVerticalScroll();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65A2E0)
void* CIFVerticalScroll::GetClassMetadataAddress()
{
    return &g_CIFVerticalScrollRuntimeClass;
}

// slot 1 (0x65A680): the dword at record+0x0C (0xEE9974).
INT_PTR CIFVerticalScroll::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFVerticalScrollRuntimeClass.pParent;
}

// slot 3 (0x65A2A0)
void* CIFVerticalScroll::GetSharedDispatchMetadata()
{
    return &g_CIFVerticalScrollMessageMap;
}

// slot 10 (0x65A9C0)
char CIFVerticalScroll::OnCreate(int nParam)
{
    CIFScrollBar::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString(s_szTrackTexture), 0, 0);
    m_pUpButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_UP, true));
    m_pDownButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_DOWN, true));
    m_pThumbButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_THUMB, true));
    m_bHorizontal = 0;
    BindButtons(m_pUpButton, m_pDownButton, m_pThumbButton);
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    Initialize((short)rc.bottom, 0, DEFAULT_MAX, 1);
    return 1;
}

// slot 49 (0x65A310)
void CIFVerticalScroll::SetChildrenEnabled(unsigned char bEnabled)
{
    m_pUpButton->CGWnd::SetEnabled(bEnabled);
    m_pDownButton->CGWnd::SetEnabled(bEnabled);
    m_pThumbButton->CGWnd::SetEnabled(bEnabled);
    CGWnd::SetEnabled(bEnabled);
}

// secondary slot 11 (0x65AAC0)
void CIFVerticalScroll::DrawPrimaryTexture()
{
    if ( !m_bDrawTrack )
        return;
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    ApplyTextureFactor(0);
    m_aVertices[2].y += TRACK_SHIFT;
    m_aVertices[3].y += TRACK_SHIFT;
    IFDraw::DrawQuadFan(&m_aVertices[0]);
    m_aVertices[2].y -= TRACK_SHIFT;
    m_aVertices[3].y -= TRACK_SHIFT;
    RestoreTextureAlphaModes();
    RECT rc;
    GetRect(&rc);   // read but unused
}

// 0x65A350
void CIFVerticalScroll::ScrollUp()
{
    SetPos(m_nPos - m_nLineStep);
}

// 0x65A370
void CIFVerticalScroll::ScrollDown()
{
    SetPos(m_nLineStep + m_nPos);
}

// 0x65A720
void CIFVerticalScroll::ScrollToCursor()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    POINT pt;
    GetPosition(&pt);   // read but unused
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

// 0x65A390
void CIFVerticalScroll::Initialize(short nTrackLength, int nMin, int nMax, int nLineStep)
{
    m_bHorizontal = 0;
    m_wTrackLength = nTrackLength;   // 0x6590E0, inlined
    SetRange(nMin, nMax, nLineStep);
    RECT rc;
    GetRect(&rc);
    RECT rcThumb;
    m_pThumbButton->GetRect(&rcThumb);
    m_pThumbButton->MoveTo(rcThumb.left, rc.top);
    m_nTrackOrigin = rc.top;
    m_pDownButton->MoveTo(rc.left, nTrackLength + rc.top + PART_HEIGHT);
    RebuildGeometry();
}

// 0x65A430
void CIFVerticalScroll::FitVerticalTrack(int x, int y, short nHeight, int nMin, int nMax, int nLineStep,
                                         int nTopInset, int nBottomInset)
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    SIZE sizeUp;
    m_pUpButton->GetSize(&sizeUp);
    SIZE sizeDown;
    m_pDownButton->GetSize(&sizeDown);
    MoveTo(x, y + sizeUp.cy - nTopInset);
    const int nTrackLength = nHeight - sizeDown.cy - sizeUp.cy + nTopInset + nBottomInset - PART_HEIGHT;
    SetExtentAlias(rc.right, nTrackLength);
    Initialize((short)nTrackLength, nMin, nMax, nLineStep);
}

// 0x65A500
void CIFVerticalScroll::SetTrackLength(short nTrackLength)
{
    m_bHorizontal = 0;
    m_wTrackLength = nTrackLength;   // 0x6590E0, inlined
    RECT rc;
    GetRect(&rc);
    RECT rcThumb;
    m_pThumbButton->GetRect(&rcThumb);
    m_pThumbButton->MoveTo(rcThumb.left, rc.top);
    m_nTrackOrigin = rc.top;
    m_pDownButton->MoveTo(rc.left, nTrackLength + rc.top + PART_HEIGHT);
    RebuildGeometry();
}

// 0x65A5A0
void CIFVerticalScroll::ScrollBackward(int nDelta)
{
    if ( !nDelta )
        nDelta = m_nLineStep;
    SetPos(m_nPos - nDelta);
}

// 0x65A7E0
void CIFVerticalScroll::SetUpTexture(LString strName)
{
    m_pUpButton->SetPrimaryTextureName(strName, 0, 0);
}

// 0x65A880
void CIFVerticalScroll::SetDownTexture(LString strName)
{
    m_pDownButton->SetPrimaryTextureName(strName, 0, 0);
}

// 0x65A920
void CIFVerticalScroll::SetThumbTexture(LString strName)
{
    m_pThumbButton->SetPrimaryTextureName(strName, 0, 0);
}
