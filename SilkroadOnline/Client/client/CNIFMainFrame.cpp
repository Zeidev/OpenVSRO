#include "CNIFMainFrame.h"
#include "CNIFDragableArea.h"                   // g_CNIFDragableAreaRuntimeClass (0x0115E0B0)
#include "SGWndRuntimeClass.h"
#include "CNIFButton.h"                         // the close button (g_CNIFButtonRuntimeClass)
#include "CNGFontCharManager.h"                 // g_NGFontCharManager.m_fonts: the default font
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records (built by the unported class-registration code) ---
// 0x0115DFA8 (registered at 0xD647C0): "CNIFMainFrame", sizeof 0x798, base CNIFFrame.
SGWndRuntimeClass g_CNIFMainFrameRuntimeClass("CNIFMainFrame", CNIFMainFrame::CreateObject, CNIFMainFrame::DestroyObject,
                                              &g_CNIFFrameRuntimeClass, sizeof(CNIFMainFrame), 0);
extern SGWndRuntimeClass g_CNIFStaticRuntimeClass;   // 0x0115E090  CNIFStatic (registered 0xD64A10)

// 0xE15F20: the CNIFMainFrame message map {base map 0xE15F38 (CNIFWnd's), entries 0xEE5EB8}: one entry
// {1, 0, control 0xFFFD .. 0xFFFD, 0x0C, handler 0x479E20 OnCloseButtonClicked} - the close button's
// click. The entry's handler is stored by a dynamic initializer (0xD647D0); the dispatcher is the
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFMainFrame, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 65533, 65533, MSGSIG_V, CNIFMainFrame::OnCloseButtonClicked)   // 0x479E20
END_MSGMAP()

namespace
{
    // Caption child: no content margins, the default font, layout values 1 / 0.
    void SetupCaptionChild(CNIFWnd* pChild, const RECT* pNoMargins)
    {
        pChild->SetContentMargins(pNoMargins);
        // The default font (checked access: an empty table is a range failure, 0x4942B0).
        SNGFont* pFont = g_NGFontCharManager.m_fonts[0];
        pChild->m_fontContextHandle = (DWORD_PTR)pFont;
        pChild->m_font.SetFont(pFont);
        pChild->SetLayoutValue1(1);
        pChild->SetLayoutValue2(0);
    }
}

// 0x4799C0
CNIFMainFrame::CNIFMainFrame()   // : CNIFFrame() (0x473600, inlined: CNIFTileWnd() 0x474800)
{
    m_pTitle = NULL;
    m_pCloseButton = NULL;
    m_pDragArea = NULL;
}

// 0x479A30 (scalar deleting 0x479A00, CNIFTextBoard thunk 0x479E30)
CNIFMainFrame::~CNIFMainFrame()
{
    // ~CNIFFrame (inlined: ~CNIFTileWnd 0x4748C0) - implicit; the children are destroyed with the
    // window tree.
}

// 0x479900
CNIFMainFrame* CNIFMainFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMainFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMainFrame();
}

// 0x479990
void CNIFMainFrame::DestroyObject(CNIFMainFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMainFrame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4798E0)
void* CNIFMainFrame::GetClassMetadataAddress()
{
    return &g_CNIFMainFrameRuntimeClass;
}

// slot 1 (0x4798F0): the dword at record+0x0C (0x115DFB4).
INT_PTR CNIFMainFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMainFrameRuntimeClass.pParent;
}

// slot 3 (0x4799B0)
void* CNIFMainFrame::GetSharedDispatchMetadata()
{
    return &g_CNIFMainFrameMessageMap;
}

// 0x479E20
char CNIFMainFrame::OnCloseButtonClicked()
{
    return CloseWindow();
}

// slot 10 (0x479A50)
char CNIFMainFrame::OnCreate(int nParam)
{
    CNIFFrame::OnCreate(nParam);   // inlined in the original

    RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWnd;
    GetRect(&rcWnd);   // {x, y, cx, cy}

    RECT rc;           // child rects {x, y, cx, cy}, relative to this window
    rc.left = 10;  rc.top = 12;  rc.right = rcWnd.right - 21;  rc.bottom = 12;
    m_pTitle = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc, CONTROL_TITLE,
                                                       0));
    rc.top = 0;  rc.bottom = 34;
    m_pDragArea = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFDragableAreaRuntimeClass, &rc,
                                                         CONTROL_DRAG_AREA, 0));
    rc.left = rcWnd.right - 26;  rc.top = 10;  rc.right = 16;  rc.bottom = 16;
    m_pCloseButton = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc,
                                                            CONTROL_CLOSE_BUTTON, 0));
    m_pCloseButton->SetPrimaryTextureName(LString("interface\\ifcommon\\com_windowclose.ddj"), 0, 0);

    SetupCaptionChild(m_pTitle, &rcNoMargins);
    SetupCaptionChild(m_pDragArea, &rcNoMargins);
    SetupCaptionChild(m_pCloseButton, &rcNoMargins);
    return 1;
}

// 0x479D20
void CNIFMainFrame::LayoutCaptionControls()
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

// slot 21 (0x479DD0)
int CNIFMainFrame::SetExtentAlias(int cx, int cy)
{
    // CNIFWnd's body inlined: CGWndBase resize, RebuildGeometry (virtual), LayoutBorderWindows.
    int nResult = CNIFWnd::SetExtentAlias(cx, cy);
    LayoutCaptionControls();
    return nResult;
}

// slot 47 (0x479E10)
char CNIFMainFrame::SetText(const wchar_t* pszText)
{
    return m_pTitle->SetText(pszText);
}
