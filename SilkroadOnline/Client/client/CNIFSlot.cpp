#include "CNIFSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E030 (registered at 0xD64950): "CNIFSlot", sizeof 0x348, base CNIFWnd.
SGWndRuntimeClass g_CNIFSlotRuntimeClass("CNIFSlot", CNIFSlot::CreateObject, CNIFSlot::DestroyObject,
                                         &g_CNIFWndRuntimeClass, sizeof(CNIFSlot), 0);

// 0x47F770
CNIFSlot::CNIFSlot()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x47F7C0 (scalar deleting 0x47F790, CNIFTextBoard thunk 0x47F820)
CNIFSlot::~CNIFSlot()
{
    // ~CNIFWnd (0x46C690) - implicit.
}

// 0x47F6E0
CNIFSlot* CNIFSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSlot();
}

// 0x47F750
void CNIFSlot::DestroyObject(CNIFSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x47F6C0)
void* CNIFSlot::GetClassMetadataAddress()
{
    return &g_CNIFSlotRuntimeClass;
}

// slot 1 (0x47F6D0): the dword at record+0x0C (0x115E03C).
INT_PTR CNIFSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSlotRuntimeClass.pParent;
}

// slot 29 (0x47F7E0)
int CNIFSlot::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// slot 31 (0x47F800)
int CNIFSlot::StubReturnZero31(int /*nFlags*/, int /*x*/, int /*y*/)
{
    BubbleMessage(GetControlId(), CMD_DOUBLE_CLICK, NULL, NULL);
    return 1;
}
