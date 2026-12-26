#include "CIFPMLEx.h"
#include "CIFPML.h"                              // g_CIFPMLRuntimeClass
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE7980 (registered at 0xD65B50): "CIFPMLEx", sizeof 0x34C, base CNIFWnd.
SGWndRuntimeClass g_CIFPMLExRuntimeClass("CIFPMLEx", CIFPMLEx::CreateObject, CIFPMLEx::DestroyObject,
                                   &g_CNIFWndRuntimeClass, sizeof(CIFPMLEx), 0);

// 0xD89780: the CIFPMLEx message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPMLEx, CNIFWnd)
END_MSGMAP()

// 0x55DA60
CIFPMLEx::CIFPMLEx()   // : CNIFWnd() (0x46C3D0)
{
    m_pPML = NULL;
}

// 0x55DAA0: ~CNIFWnd (0x46C690).
CIFPMLEx::~CIFPMLEx()
{
}

// 0x55DB20
CIFPMLEx* CIFPMLEx::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPMLEx));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPMLEx();
}

// 0x55DA30
void CIFPMLEx::DestroyObject(CIFPMLEx* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPMLEx();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55DA90)
void* CIFPMLEx::GetClassMetadataAddress()
{
    return &g_CIFPMLExRuntimeClass;
}

// slot 1 (0x55DB10): the dword at record+0x0C.
INT_PTR CIFPMLEx::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPMLExRuntimeClass.pParent;
}

// slot 3 (0x55DA50)
void* CIFPMLEx::GetSharedDispatchMetadata()
{
    return &g_CIFPMLExMessageMap;
}

// slot 10 (0x55DAC0)
char CIFPMLEx::OnCreate(int /*nParam*/)
{
    RECT rcPML;
    GetRect(&rcPML);    // {x, y, cx, cy}: keep the extent, place it at the host's origin
    rcPML.left = 0;
    rcPML.top  = 0;
    m_pPML = static_cast<CIFPML*>(CGWnd::CreateWnd(this, &g_CIFPMLRuntimeClass, &rcPML, CONTROL_PML, 0));
    return 1;
}
