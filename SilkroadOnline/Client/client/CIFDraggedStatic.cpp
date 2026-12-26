#include "CIFDraggedStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9518 (registered at 0xD6A700): "CIFDraggedStatic", sizeof 0x388, base CIFStatic.
SGWndRuntimeClass g_CIFDraggedStaticRuntimeClass("CIFDraggedStatic", CIFDraggedStatic::CreateObject,
                                                 CIFDraggedStatic::DestroyObject, &g_CIFStaticRuntimeClass,
                                                 sizeof(CIFDraggedStatic), 0);

// 0x6349A0
CIFDraggedStatic::CIFDraggedStatic()   // : CIFStatic() (0x64D5F0)
    : m_nDragId(-1)
{
    // m_pDragSource is set by the window that starts a drag.
}

// 0x6349E0 (scalar deleting 0x634B10, CTextBoard thunk 0x634A80): ~CIFStatic (0x64D690).
CIFDraggedStatic::~CIFDraggedStatic()
{
}

// 0x634AA0
CIFDraggedStatic* CIFDraggedStatic::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDraggedStatic));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDraggedStatic();
}

// 0x634980
void CIFDraggedStatic::DestroyObject(CIFDraggedStatic* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDraggedStatic();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6349D0)
void* CIFDraggedStatic::GetClassMetadataAddress()
{
    return &g_CIFDraggedStaticRuntimeClass;
}

// slot 1 (0x634A90): the dword at record+0x0C (0xEE9524).
INT_PTR CIFDraggedStatic::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDraggedStaticRuntimeClass.pParent;
}

// slot 17 (0x634A20)
char CIFDraggedStatic::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// slot 23 (0x634A50)
int CIFDraggedStatic::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWnd::SetVisible(bVisible);
    if ( !bVisible )
        return nResult;
    RequestTailReorder();
    return SetCapture() != NULL;
}

// slot 52 (0x634A00)
char CIFDraggedStatic::VirtualHook52()
{
    return 0;
}
