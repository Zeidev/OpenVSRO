#include "CNIFCollectionItemParent.h"
#include "CNIFCollectionWnd.h"
#include "CNIFScrollBar.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0xEE8250: "CNIFCollectionItemParent", sizeof 0x348, base CNIFWnd (registered at 0xD66C70).
SGWndRuntimeClass g_CNIFCollectionItemParentRuntimeClass("CNIFCollectionItemParent", CNIFCollectionItemParent::CreateObject,
                                     CNIFCollectionItemParent::DestroyObject, &g_CNIFWndRuntimeClass,
                                     sizeof(CNIFCollectionItemParent), 0);

// 0xD8DE90: the CNIFCollectionItemParent message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCollectionItemParent, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionItemParent::OnBindControls)   // 0x589620
END_MSGMAP()

// 0x5895D0
CNIFCollectionItemParent::CNIFCollectionItemParent()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x589600: ~CNIFWnd (0x46C690).
CNIFCollectionItemParent::~CNIFCollectionItemParent()
{
}

// 0x589EC0
CNIFCollectionItemParent* CNIFCollectionItemParent::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionItemParent));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionItemParent();
}

// 0x589220
void CNIFCollectionItemParent::DestroyObject(CNIFCollectionItemParent* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionItemParent();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5895F0)
void* CNIFCollectionItemParent::GetClassMetadataAddress()
{
    return &g_CNIFCollectionItemParentRuntimeClass;
}

// slot 1 (0x589EB0): the dword at record+0x0C.
INT_PTR CNIFCollectionItemParent::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionItemParentRuntimeClass.pParent;
}

// slot 3 (0x5895C0)
void* CNIFCollectionItemParent::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionItemParentMessageMap;
}

// slot 36 (0x58D430): only the low word of nDelta is tested.
int CNIFCollectionItemParent::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    CNIFCollectionWnd* pCollectionWnd = static_cast<CNIFCollectionWnd*>(GetParent());
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        pCollectionWnd->m_pItemScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        pCollectionWnd->m_pItemScroll->ScrollForward(0);
    static_cast<CNIFCollectionWnd*>(GetParent())->OnItemScrollChanged(0, 0);
    return 1;
}

// 0x589620
int CNIFCollectionItemParent::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
