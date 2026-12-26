#include "CIFBubbleWindow.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9498 (registered at 0xD6A590): "CIFBubbleWindow", sizeof 0x7D8, base CIFStatic.
SGWndRuntimeClass g_CIFBubbleWindowRuntimeClass("CIFBubbleWindow", CIFBubbleWindow::CreateObject,
                                                CIFBubbleWindow::DestroyObject, &g_CIFStaticRuntimeClass,
                                                sizeof(CIFBubbleWindow), 0);

// 0x630340
CIFBubbleWindow::CIFBubbleWindow()   // : CIFStatic() (0x64D5F0), m_frame() (0x62FBC0)
{
}

// 0x6303E0 (scalar deleting 0x6306E0, CTextBoard thunk 0x6303C0)
CIFBubbleWindow::~CIFBubbleWindow()
{
    // ~CIFBubbleFrame (0x62FD20), then ~CIFStatic (0x64D690) - implicit.
}

// 0x630450
CIFBubbleWindow* CIFBubbleWindow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFBubbleWindow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFBubbleWindow();
}

// 0x630D50 (the record's delete entry is the folded copy 0x62EC90)
void CIFBubbleWindow::DestroyObject(CIFBubbleWindow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFBubbleWindow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6303B0)
void* CIFBubbleWindow::GetClassMetadataAddress()
{
    return &g_CIFBubbleWindowRuntimeClass;
}

// slot 1 (0x6303D0): the dword at record+0x0C (0xEE94A4).
INT_PTR CIFBubbleWindow::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFBubbleWindowRuntimeClass.pParent;
}

// slot 10 (0x62F620)
char CIFBubbleWindow::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x630D30)
int CIFBubbleWindow::DispatchEnabledPhases()
{
    CIFStatic::DispatchEnabledPhases();
    m_frame.Draw(m_currentAlpha);
    return 0;
}

// slot 39 (0x62FBA0 -> 0x62F6B0)
void CIFBubbleWindow::MoveToAlias(int x, int y)
{
    CIFWnd::MoveTo(x, y);
}
