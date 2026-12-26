#include "CIFHScroll_Option.h"
#include "CIFButton.h"
#include "CControler.h"                         // g_pControler: the cursor position
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds, the quad draw,
                                                // RestoreTextureAlphaModes
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAFD8 (registered at 0xD6DBB0): "CIFHScroll_Option", sizeof 0x3B8, base CIFScrollBar.
SGWndRuntimeClass g_CIFHScroll_OptionRuntimeClass("CIFHScroll_Option", CIFHScroll_Option::CreateObject,
                                                  CIFHScroll_Option::DestroyObject,
                                                  &g_CIFScrollBarRuntimeClass,
                                                  sizeof(CIFHScroll_Option), 0);

// 0xDAB278: the CIFHScroll_Option message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB9F08}: the
// decrement arrow DecreaseValue (0x6ED230), the increment arrow IncreaseValue (0x6ED250), the thumb
// UpdateValueFromCursor (0x6ED320); the end entry. The handler pointers are stored by the dynamic
// initializer 0xD6DBC0; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFHScroll_Option, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 0, 0, MSGSIG_V, CIFHScroll_Option::DecreaseValue)           // 0x6ED230
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFHScroll_Option::IncreaseValue)           // 0x6ED250
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFHScroll_Option::UpdateValueFromCursor)   // 0x6ED320
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifhscroll_option.txt";

    const short DEFAULT_TRACK     = 186;     // OnCreate: the track length in pixels ...
    const int   DEFAULT_MAX       = 100;     // ... over 0 .. 100, step 1
    const int   INC_ARROW_GAP     = 16;      // ConfigureRange: the increment arrow after the track
    const int   INC_ARROW_RAISE   = 3;       // ... and 3 pixels up
    const int   CURSOR_GRAB       = 10;      // UpdateValueFromCursor: the cursor holds the thumb 10 pixels in
    const float TRACK_RAISE       = 5.0f;    // the track picture starts 5 pixels above the bar ...
    const float TRACK_EXTRA       = 8.0f;    // ... and reaches 8 pixels below its bottom
    const DWORD STYLE_HIDE_TRACK  = 0x20;
}

// 0x6ED130
CIFHScroll_Option::CIFHScroll_Option()   // : CIFScrollBar() (0x658F40)
{
    m_bHorizontal = 1;
}

// 0x6ED170 (scalar deleting 0x6ED300, CTextBoard thunk 0x6ED270)
CIFHScroll_Option::~CIFHScroll_Option()
{
    // ~CIFScrollBar (0x658F80) - implicit.
}

// 0x6ED290
CIFHScroll_Option* CIFHScroll_Option::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFHScroll_Option));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFHScroll_Option();
}

// 0x6ED100
void CIFHScroll_Option::DestroyObject(CIFHScroll_Option* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFHScroll_Option();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6ED160)
void* CIFHScroll_Option::GetClassMetadataAddress()
{
    return &g_CIFHScroll_OptionRuntimeClass;
}

// slot 1 (0x6ED280): the dword at record+0x0C (0xEEAFE4).
INT_PTR CIFHScroll_Option::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFHScroll_OptionRuntimeClass.pParent;
}

// slot 3 (0x6ED120)
void* CIFHScroll_Option::GetSharedDispatchMetadata()
{
    return &g_CIFHScroll_OptionMessageMap;
}

// slot 10 (0x6ED3C0)
char CIFHScroll_Option::OnCreate(int nParam)
{
    CIFScrollBar::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pDecrementButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_DECREMENT, true));
    m_pDecrementButton->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pIncrementButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INCREMENT, true));
    m_pIncrementButton->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pThumbButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_THUMB, true));
    m_bHorizontal = 1;
    BindButtons(m_pDecrementButton, m_pIncrementButton, m_pThumbButton);
    ConfigureRange(DEFAULT_TRACK, 0, DEFAULT_MAX, 1);
    return 1;
}

// 0x6ED190
void CIFHScroll_Option::ConfigureRange(short nTrackLength, int nMin, int nMax, int nLineStep)
{
    m_bHorizontal = 1;
    m_wTrackLength = (unsigned short)nTrackLength;   // inlined setter 0x6590E0
    SetRange(nMin, nMax, nLineStep);

    RECT rc;        // {x, y, cx, cy} of the bar
    GetRect(&rc);
    RECT rcThumb;   // of the thumb
    m_pThumbButton->GetRect(&rcThumb);
    m_pThumbButton->MoveTo(rc.left, rcThumb.top);
    m_nTrackOrigin = rc.left;
    m_pIncrementButton->MoveTo(nTrackLength + rc.left + INC_ARROW_GAP, rc.top - INC_ARROW_RAISE);
}

// 0x6ED230
void CIFHScroll_Option::DecreaseValue()
{
    SetPos(m_nPos - m_nLineStep);
}

// 0x6ED250
void CIFHScroll_Option::IncreaseValue()
{
    SetPos(m_nLineStep + m_nPos);
}

// 0x6ED320
void CIFHScroll_Option::UpdateValueFromCursor()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    POINT pt;
    m_pThumb->GetPosition(&pt);   // read but unused
    if ( m_bHorizontal )
    {
        // Pixels to positions over the track width less the cursor grab.
        float fPos = (float)(m_nRange * (g_pControler->m_nMouseX - rc.left)) / (float)(rc.right - CURSOR_GRAB);
        SetPos((int)(fPos + (float)m_nMin));
        return;
    }
    SetPos(m_nMin - rc.top + g_pControler->m_nMouseY - CURSOR_GRAB);
}

// slot 13 (0x6ED490)
int CIFHScroll_Option::DispatchEnabledPhases()
{
    GetText();   // slot 46, result unused (as in the original)
    if ( HasStyle(STYLE_HIDE_TRACK) || !m_currentPrimaryTexture )
        return 0;

    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    const float fLeft   = (float)rc.left;
    const float fTop    = (float)rc.top;
    const float fRaised = fTop - TRACK_RAISE;
    const float fRight  = fLeft + m_fExtentMulX * (float)rc.right;
    const float fBottom = fTop + m_fExtentMulY * (float)rc.bottom + TRACK_EXTRA;
    m_aVertices[0].x = fLeft;   m_aVertices[0].y = fRaised;
    m_aVertices[1].x = fRight;  m_aVertices[1].y = fRaised;
    m_aVertices[2].x = fRight;  m_aVertices[2].y = fBottom;
    m_aVertices[3].x = fLeft;   m_aVertices[3].y = fBottom;

    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    ApplyTextureFactor(0);
    IFDraw::DrawQuadFan(&m_aVertices[0]);
    RestoreTextureAlphaModes();
    return 0;   // the original returns RestoreTextureAlphaModes' residue
}
