#include "CNIFDragableArea.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E0B0 (registered at 0xD64A60): "CNIFDragableArea", sizeof 0x358, base CNIFWnd.
SGWndRuntimeClass g_CNIFDragableAreaRuntimeClass("CNIFDragableArea",
                                                 CNIFDragableArea::CreateObject,
                                                 CNIFDragableArea::DestroyObject,
                                                 &g_CNIFWndRuntimeClass,
                                                 sizeof(CNIFDragableArea), 0);

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\JMX_Library\\sriflib\\sriflib\\NIFDraggableArea.cpp";
}

// (inlined into 0x482660)
CNIFDragableArea::CNIFDragableArea()   // : CNIFWnd() (0x46C3D0)
{
    // m_nGrabX / m_nGrabY are set by the first button press, as in the original.
    SetFlag1F4(0);
}

// (inlined into the scalar deleting 0x482740): ~CNIFWnd (0x46C690).
CNIFDragableArea::~CNIFDragableArea()
{
}

// 0x482660
CNIFDragableArea* CNIFDragableArea::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFDragableArea));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFDragableArea();
}

// 0x4826F0
void CNIFDragableArea::DestroyObject(CNIFDragableArea* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFDragableArea();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x482640)
void* CNIFDragableArea::GetClassMetadataAddress()
{
    return &g_CNIFDragableAreaRuntimeClass;
}

// slot 1 (0x482650): the dword at record+0x0C (0x115E0BC).
INT_PTR CNIFDragableArea::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFDragableAreaRuntimeClass.pParent;
}

// slot 10 (0x482790)
char CNIFDragableArea::OnCreate(int /*nParam*/)
{
    RequestHeadReorder();
    return 1;
}

// slot 12 (0x4827A0)
void CNIFDragableArea::UpdateChildrenAndOrder()
{
    if ( !GetParent()->IsVisible() && GetFlag1F4() )
        SetFlag1F4(0);
}

// slot 30 (0x4827D0)
int CNIFDragableArea::StubReturnZero30(int /*nFlags*/, int x, int y)
{
    GetParent()->RequestTailReorder();
    RequestTailReorder();
    SetCapture();
    SetFlag1F4(1);
    POINT ptParent;
    GetParent()->GetPosition(&ptParent);
    m_nGrabX = x - ptParent.x;
    m_nGrabY = y - ptParent.y;
    return 1;
}

// slot 29 (0x482840)
int CNIFDragableArea::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    RequestHeadReorder();
    ReleaseCapture();
    SetFlag1F4(0);
    return 1;
}

// slot 17 (0x482860)
char CNIFDragableArea::DispatchInputTree(MSG* pMsg)
{
    CNIFWnd* pParent = static_cast<CNIFWnd*>(GetParent());
    if ( !pParent && !BSAssertDialog(66, s_szSourceFile, "") )     // byte_E1869C: an empty text
        __debugbreak();

    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        if ( GetFlag1F4() )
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
