#include "CIFPractice.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface (ClearMessageBoxReference)
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB1DC (registered at 0xD6E690): "CIFPractice", sizeof 0x7C0, base CIFFrame.
SGWndRuntimeClass g_CIFPracticeRuntimeClass("CIFPractice", CIFPractice::CreateObject, CIFPractice::DestroyObject,
                                            &g_CIFFrameRuntimeClass, sizeof(CIFPractice), 0);

// --- unported callees ---

namespace
{
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 11;
    const int   TITLE_HEIGHT        = 12;
    const int   DRAG_AREA_HEIGHT    = 34;
}

// 0x705D00
CIFPractice::CIFPractice()   // : CIFFrame() (0x8151E0)
    : m_pTitle(NULL)
    , m_pDragArea(NULL)
{
}

// 0x706010 (scalar deleting 0x706120)
CIFPractice::~CIFPractice()
{
    CTextBoard::ReplacePrimaryTextureName(LString(""), 0, 0);
    g_pCGInterface->ClearMessageBoxReference(this);
}

// 0x705E40
CIFPractice* CIFPractice::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPractice));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPractice();
}

// 0x705CE0
void CIFPractice::DestroyObject(CIFPractice* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPractice();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x705D30)
void* CIFPractice::GetClassMetadataAddress()
{
    return &g_CIFPracticeRuntimeClass;
}

// slot 1 (0x705E30): the dword at record+0x0C (0xEEB1E8).
INT_PTR CIFPractice::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPracticeRuntimeClass.pParent;
}

// slot 10 (0x705EB0)
char CIFPractice::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);
    LayoutHeader();
    return 1;
}

// slot 21 (0x705DE0)
int CIFPractice::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    return LayoutHeader();
}

// slot 23 (0x705E00)
int CIFPractice::SetVisible(unsigned char bVisible)
{
    return CIFWnd::SetVisible(bVisible);
}

// slot 45 (0x705E10)
char CIFPractice::SetText(const wchar_t* pszText)
{
    return m_pTitle->SetText(pszText);
}

// slot 50 (0x705D40)
void CIFPractice::SetMode(int /*nMode*/)
{
}

// 0x705D60
int CIFPractice::LayoutHeader()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int cxHeader = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(cxHeader, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    return m_pDragArea->SetExtentAlias(cxHeader, DRAG_AREA_HEIGHT);
}
