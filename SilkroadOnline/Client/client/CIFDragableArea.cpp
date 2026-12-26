#include "CIFDragableArea.h"
#include "CGInterface.h"                        // g_pCGInterface->RaiseOverlayWindows
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA6BC (registered at 0xD6C330): "CIFDragableArea", sizeof 0x37C, base CIFWnd.
SGWndRuntimeClass g_CIFDragableAreaRuntimeClass("CIFDragableArea",
                                                CIFDragableArea::CreateObject,
                                                CIFDragableArea::DestroyObject,
                                                &g_CIFWndRuntimeClass,
                                                sizeof(CIFDragableArea), 0);

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFDragableArea.cpp";
}

// 0x6A18A0
CIFDragableArea::CIFDragableArea()   // : CIFWnd() (0x654520)
{
    // m_nGrabX / m_nGrabY are set by the first button press, as in the original.
    SetByteProperty(0);
}

// 0x6A1920 (scalar deleting 0x6A1B70): ~CIFWnd (0x653720).
CIFDragableArea::~CIFDragableArea()
{
}

// 0x6A1B00
CIFDragableArea* CIFDragableArea::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDragableArea));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDragableArea();
}

// 0x6A1B90
void CIFDragableArea::DestroyObject(CIFDragableArea* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDragableArea();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6A1910)
void* CIFDragableArea::GetClassMetadataAddress()
{
    return &g_CIFDragableAreaRuntimeClass;
}

// slot 1 (0x6A1AF0): the dword at record+0x0C (0xEEA6C8).
INT_PTR CIFDragableArea::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDragableAreaRuntimeClass.pParent;
}

// slot 10 (0x6A1940)
char CIFDragableArea::OnCreate(int /*nParam*/)
{
    RequestHeadReorder();
    return 1;
}

// slot 12 (0x6A1950)
void CIFDragableArea::UpdateChildrenAndOrder()
{
    if ( !GetParent()->IsVisible() && GetByteProperty() )
        SetByteProperty(0);
}

// slot 30 (0x6A1980)
int CIFDragableArea::StubReturnZero30(int /*nFlags*/, int x, int y)
{
    GetParent()->RequestTailReorder();
    RequestTailReorder();
    SetCapture();
    SetByteProperty(1);
    POINT ptParent;
    GetParent()->GetPosition(&ptParent);
    m_nGrabX = x - ptParent.x;
    m_nGrabY = y - ptParent.y;
    if ( g_pCGInterface )
        g_pCGInterface->RaiseOverlayWindows();
    return 1;
}

// slot 29 (0x6A1A00)
int CIFDragableArea::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    RequestHeadReorder();
    ReleaseCapture();
    SetByteProperty(0);
    return 1;
}

// slot 17 (0x6A1A30)
char CIFDragableArea::DispatchInputTree(MSG* pMsg)
{
    CIFWnd* pParent = static_cast<CIFWnd*>(GetParent());
    if ( !pParent && !BSAssertDialog(76, s_szSourceFile, "") )
        __debugbreak();

    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        if ( GetByteProperty() )
            pParent->MoveTo(pMsg->pt.x - m_nGrabX, pMsg->pt.y - m_nGrabY);
        break;
    case WM_LBUTTONDOWN:
        StubReturnZero30(0, pMsg->pt.x, pMsg->pt.y);
        break;
    case WM_LBUTTONUP:
        StubReturnZero29(0, pMsg->pt.x, pMsg->pt.y);
        break;
    }
    return 0;
}
