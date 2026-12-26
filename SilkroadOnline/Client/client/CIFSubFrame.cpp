#include "CIFSubFrame.h"
#include "CIFStatic.h"                          // the title line; g_CIFStaticRuntimeClass (0xEE9720)
#include "CGFXMainFrame.h"                      // g_pMainFrame: the interface fonts
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EECBB4: "CIFSubFrame", sizeof 0x7B4, base CIFFrame.
SGWndRuntimeClass g_CIFSubFrameRuntimeClass("CIFSubFrame", CIFSubFrame::CreateObject, CIFSubFrame::DestroyObject,
                                            &g_CIFFrameRuntimeClass, sizeof(CIFSubFrame), 0);

// 0x81A490
CIFSubFrame::CIFSubFrame()   // : CIFFrame() (0x8151E0)
    : m_pTitle(NULL)
{
    SetTileFlag(0);
}

// 0x81A510 (scalar deleting 0x81A6E0, CTextBoard thunk 0x81A650)
CIFSubFrame::~CIFSubFrame()
{
    // ~CIFFrame (0x815210) - implicit; the title static belongs to the window tree.
}

// 0x81A670
CIFSubFrame* CIFSubFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSubFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSubFrame();
}

// 0x81A470
void CIFSubFrame::DestroyObject(CIFSubFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSubFrame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x81A500)
void* CIFSubFrame::GetClassMetadataAddress()
{
    return &g_CIFSubFrameRuntimeClass;
}

// slot 1 (0x81A660): the dword at record+0x0C (0xEECBC0).
INT_PTR CIFSubFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSubFrameRuntimeClass.pParent;
}

// slot 10 (0x81A530)
char CIFSubFrame::OnCreate(int nParam)
{
    RECT rcMargins = { 0, 0, 0, 0 };
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}

    // The title line: 10 px in from both sides, 7 px down, 12 px high.
    RECT rcTitle;
    rcTitle.left   = 10;
    rcTitle.top    = 7;
    rcTitle.right  = rc.right - 20;
    rcTitle.bottom = 12;
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcTitle, 0, 0));
    m_pTitle->SetClientMargins(&rcMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);

    CIFFrame::OnCreate(nParam);
    return 1;
}

// slot 45 (0x81A610)
char CIFSubFrame::SetText(const wchar_t* pszText)
{
    return m_pTitle->SetText(pszText);
}

// 0x81A620
bool CIFSubFrame::IsTitleHovered()
{
    return m_pTitle && m_pTitle == CGWnd::GetHoverWindow();
}
