#include "CIFSlotWithHelpEx.h"
#include "CIFSlotWithHelp.h"                    // g_CIFSlotWithHelpRuntimeClass
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0xEEA4D0: "CIFSlotWithHelpEx", sizeof 0x34C, base CNIFWnd (registered at 0xD6BDB0).
SGWndRuntimeClass g_CIFSlotWithHelpExRuntimeClass("CIFSlotWithHelpEx", CIFSlotWithHelpEx::CreateObject,
                                     CIFSlotWithHelpEx::DestroyObject, &g_CNIFWndRuntimeClass,
                                     sizeof(CIFSlotWithHelpEx), 0);

// 0xDA49C4: the CIFSlotWithHelpEx message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSlotWithHelpEx, CNIFWnd)
END_MSGMAP()

// 0x687CE0
CIFSlotWithHelpEx::CIFSlotWithHelpEx()   // : CNIFWnd() (0x46C3D0)
    : m_pSlot(NULL)
{
}

// 0x687D20: ~CNIFWnd (0x46C690).
CIFSlotWithHelpEx::~CIFSlotWithHelpEx()
{
    m_pSlot = NULL;
}

// 0x687DE0
CIFSlotWithHelpEx* CIFSlotWithHelpEx::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSlotWithHelpEx));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSlotWithHelpEx();
}

// 0x687CB0
void CIFSlotWithHelpEx::DestroyObject(CIFSlotWithHelpEx* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSlotWithHelpEx();
        MemCacheFree(pObject);
    }
}

// 0x687D10
void* CIFSlotWithHelpEx::GetClassMetadataAddress()
{
    return &g_CIFSlotWithHelpExRuntimeClass;
}

// 0x687DD0: the dword at record+0x0C.
INT_PTR CIFSlotWithHelpEx::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSlotWithHelpExRuntimeClass.pParent;
}

// 0x687CD0
void* CIFSlotWithHelpEx::GetSharedDispatchMetadata()
{
    return &g_CIFSlotWithHelpExMessageMap;
}

// 0x687D40
char CIFSlotWithHelpEx::OnCreate(int /*nParam*/)
{
    RECT rcSlot;
    GetRect(&rcSlot);   // {x, y, cx, cy}: keep the extent, place it at the host's origin
    rcSlot.left = 0;
    rcSlot.top  = 0;
    m_pSlot = static_cast<CIFSlotWithHelp*>(
        CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcSlot, CONTROL_SLOT, 0));
    return 1;
}

// 0x687DB0
void CIFSlotWithHelpEx::OnDragEnd(INT_PTR nParam)
{
    GetParent()->OnDragEnd(nParam);
}

// 0x687D80
char CIFSlotWithHelpEx::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int nDepth)
{
    return GetParent()->DefaultReject(pSource, (INT_PTR)m_pSlot, nDepth + 1);
}
