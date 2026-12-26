#include "CIFCommunity.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB260 (registered at 0xD6E870): "CIFCommunity", sizeof 0x7BC, base CIFMainFrame.
SGWndRuntimeClass g_CIFCommunityRuntimeClass("CIFCommunity", CIFCommunity::CreateObject, CIFCommunity::DestroyObject,
                                   &g_CIFMainFrameRuntimeClass, sizeof(CIFCommunity), 0);

// 0xDAF910: the CIFCommunity message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFCommunity, CIFMainFrame)
END_MSGMAP()

// 0x707AA0
CIFCommunity::CIFCommunity()   // : CIFMainFrame() (0x816F20)
{
}

// 0x707AD0: ~CIFMainFrame (0x816F60).
CIFCommunity::~CIFCommunity()
{
}

// 0x707B20
CIFCommunity* CIFCommunity::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCommunity));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCommunity();
}

// 0x707A70
void CIFCommunity::DestroyObject(CIFCommunity* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCommunity();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x707AC0)
void* CIFCommunity::GetClassMetadataAddress()
{
    return &g_CIFCommunityRuntimeClass;
}

// slot 1 (0x707B10): the dword at record+0x0C.
INT_PTR CIFCommunity::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCommunityRuntimeClass.pParent;
}

// slot 3 (0x707A90)
void* CIFCommunity::GetSharedDispatchMetadata()
{
    return &g_CIFCommunityMessageMap;
}

// slot 10 (0x707AF0)
char CIFCommunity::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    return 1;
}
