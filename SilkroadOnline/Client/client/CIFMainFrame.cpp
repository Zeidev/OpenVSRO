#include "CIFMainFrame.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFCloseButton.h"                     // g_CIFCloseButtonRuntimeClass
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame: the default font
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records (built by the unported class-registration code) ---
// 0x00EECB54 (registered at 0xD741E0): "CIFMainFrame", sizeof 0x7BC, base CIFFrame.
SGWndRuntimeClass g_CIFMainFrameRuntimeClass("CIFMainFrame", CIFMainFrame::CreateObject, CIFMainFrame::DestroyObject,
                                             &g_CIFFrameRuntimeClass, sizeof(CIFMainFrame), 0);
extern SGWndRuntimeClass g_CIFStaticRuntimeClass;   // 0x00EE9720  CIFStatic

// 0xDD1ED0: the CIFMainFrame message map {base map 0xD9E6CC (CIFWnd's), entries 0xEC2188}: one entry
// {1, 0, control 2 .. 2, 0x0C, handler 0x817240 OnCloseButtonClicked} - the close button's click. The
// entry's handler is stored by a dynamic initializer (0xD741F0); the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFMainFrame, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFMainFrame::OnCloseButtonClicked)   // 0x817240
END_MSGMAP()

namespace
{
    // Caption child: no client margins, the context's default font, layout values 1 / 0.
    void SetupCaptionChild(CIFWnd* pChild, const RECT* pNoMargins)
    {
        pChild->SetClientMargins(pNoMargins);
        pChild->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pChild->SetLayoutValue1(1);
        pChild->SetLayoutValue2(0);
    }
}

// 0x816F20
CIFMainFrame::CIFMainFrame()   // : CIFFrame() (0x8151E0)
{
    m_pTitle = NULL;
    m_pCloseButton = NULL;
    m_pDragArea = NULL;
}

// 0x816F60 (scalar deleting 0x8172E0, CTextBoard thunk 0x817250)
CIFMainFrame::~CIFMainFrame()
{
    // ~CIFFrame (0x815210) - implicit; the children are destroyed with the window tree.
}

// 0x817270
CIFMainFrame* CIFMainFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMainFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMainFrame();
}

// 0x816EF0
void CIFMainFrame::DestroyObject(CIFMainFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMainFrame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x816F50)
void* CIFMainFrame::GetClassMetadataAddress()
{
    return &g_CIFMainFrameRuntimeClass;
}

// slot 1 (0x817260): the dword at record+0x0C (0xEECB60).
INT_PTR CIFMainFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMainFrameRuntimeClass.pParent;
}

// slot 3 (0x816F10)
void* CIFMainFrame::GetSharedDispatchMetadata()
{
    return &g_CIFMainFrameMessageMap;
}

// 0x817240
char CIFMainFrame::OnCloseButtonClicked()
{
    return CloseWindow();
}

// slot 10 (0x816F80)
char CIFMainFrame::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);

    RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWnd;
    GetRect(&rcWnd);   // {x, y, cx, cy}

    RECT rc;           // child rects {x, y, cx, cy}, relative to this window
    rc.left = 10;  rc.top = 12;  rc.right = rcWnd.right - 21;  rc.bottom = 12;
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    rc.top = 0;  rc.bottom = 34;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    rc.left = rcWnd.right - 26;  rc.top = 10;  rc.right = 16;  rc.bottom = 16;
    m_pCloseButton = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFCloseButtonRuntimeClass, &rc,
                                                           CONTROL_CLOSE_BUTTON, 0));

    SetupCaptionChild(m_pTitle, &rcNoMargins);
    SetupCaptionChild(m_pDragArea, &rcNoMargins);
    SetupCaptionChild(m_pCloseButton, &rcNoMargins);
    return 1;
}

// 0x817170
void CIFMainFrame::LayoutCaptionControls()
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    int nCaptionWidth = rc.right - 21;
    m_pTitle->MoveTo(rc.left + 10, rc.top + 12);
    m_pTitle->SetExtentAlias(nCaptionWidth, 12);
    m_pDragArea->MoveTo(rc.left + 10, rc.top);
    m_pDragArea->SetExtentAlias(nCaptionWidth, 34);
    m_pCloseButton->MoveTo(rc.left + rc.right - 26, rc.top + 10);
}

// slot 21 (0x817210)
int CIFMainFrame::SetExtentAlias(int cx, int cy)
{
    int nResult = CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutCaptionControls();
    return nResult;
}

// slot 45 (0x817230)
char CIFMainFrame::SetText(const wchar_t* pszText)
{
    return m_pTitle->SetText(pszText);
}
