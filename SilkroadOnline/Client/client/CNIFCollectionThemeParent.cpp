#include "CNIFCollectionThemeParent.h"
#include "CNIFCollectionWnd.h"
#include "CNIFScrollBar.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0xEE8230: "CNIFCollectionThemeParent", sizeof 0x348, base CNIFWnd (registered at 0xD66BF0).
SGWndRuntimeClass g_CNIFCollectionThemeParentRuntimeClass("CNIFCollectionThemeParent", CNIFCollectionThemeParent::CreateObject,
                                     CNIFCollectionThemeParent::DestroyObject, &g_CNIFWndRuntimeClass,
                                     sizeof(CNIFCollectionThemeParent), 0);

// 0xD8DE88: the CNIFCollectionThemeParent message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCollectionThemeParent, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionThemeParent::OnBindControls)   // 0x5895B0
END_MSGMAP()

// 0x589560
CNIFCollectionThemeParent::CNIFCollectionThemeParent()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x589590: ~CNIFWnd (0x46C690).
CNIFCollectionThemeParent::~CNIFCollectionThemeParent()
{
}

// 0x589E40
CNIFCollectionThemeParent* CNIFCollectionThemeParent::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionThemeParent));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionThemeParent();
}

// 0x589200
void CNIFCollectionThemeParent::DestroyObject(CNIFCollectionThemeParent* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionThemeParent();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x589580)
void* CNIFCollectionThemeParent::GetClassMetadataAddress()
{
    return &g_CNIFCollectionThemeParentRuntimeClass;
}

// slot 1 (0x589E30): the dword at record+0x0C.
INT_PTR CNIFCollectionThemeParent::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionThemeParentRuntimeClass.pParent;
}

// slot 3 (0x589550)
void* CNIFCollectionThemeParent::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionThemeParentMessageMap;
}

// slot 36 (0x58DCF0): only the low word of nDelta is tested.
int CNIFCollectionThemeParent::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    CNIFCollectionWnd* pCollectionWnd = static_cast<CNIFCollectionWnd*>(GetParent());
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        pCollectionWnd->m_pThemeScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        pCollectionWnd->m_pThemeScroll->ScrollForward(0);
    static_cast<CNIFCollectionWnd*>(GetParent())->OnThemeScrollChanged(0, 0);
    return 1;
}

// 0x5895B0
int CNIFCollectionThemeParent::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
