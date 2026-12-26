#include "CIFLoading.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9AA8 (registered at 0xD6BBE0): "CIFLoading", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFLoadingRuntimeClass("CIFLoading", CIFLoading::CreateObject, CIFLoading::DestroyObject,
                                           &g_CIFWndRuntimeClass, sizeof(CIFLoading), 0);

// 0x660420
CIFLoading::CIFLoading()   // : CIFWnd() (0x654520)
{
}

// 0x660450: ~CIFWnd (0x653720).
CIFLoading::~CIFLoading()
{
}

// 0x660510
CIFLoading* CIFLoading::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFLoading));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFLoading();
}

// 0x660400
void CIFLoading::DestroyObject(CIFLoading* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFLoading();
        MemCacheFree(pObject);
    }
}

// 0x660440
void* CIFLoading::GetClassMetadataAddress()
{
    return &g_CIFLoadingRuntimeClass;
}

// 0x660500: the dword at record+0x0C (0xEE9AB4).
INT_PTR CIFLoading::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFLoadingRuntimeClass.pParent;
}

// 0x660470
char CIFLoading::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x660490
char CIFLoading::DispatchInputTree(MSG* /*pMsg*/)
{
    return IsVisible() != 0;
}
