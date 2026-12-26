#include "CIDPMover.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree

// 0x0110A94C (registered at 0xD77290): "CIDPMover", sizeof 0x138, base CIDecoStopObj.
SGWndRuntimeClass g_CIDPMoverRuntimeClass("CIDPMover", CIDPMover::CreateObject, CIDPMover::DestroyObject,
                                          &g_CIDecoStopObjRuntimeClass, sizeof(CIDPMover), 0);

// 0xA579C0
CIDPMover::CIDPMover()
{
    // The CIDecoStopObj base ctor (0xA556B0) runs first, then both vptrs; nothing of its own.
}

// 0xA579F0
CIDPMover::~CIDPMover()
{
    // Only the vptrs; ~CIDecoStopObj (0xA55340) follows.
}

// 0xA57A20
CIDPMover* CIDPMover::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDPMover));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDPMover();
}

// 0xA579A0
void CIDPMover::DestroyObject(CIDPMover* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA57A90).
    if (pObject)
    {
        pObject->~CIDPMover();
        MemCacheFree(pObject);
    }
}

// 0xA579E0 (slot 0)
void* CIDPMover::GetClassMetadataAddress()
{
    return &g_CIDPMoverRuntimeClass;
}

// 0xA57A10 (slot 1)
INT_PTR CIDPMover::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDPMoverRuntimeClass.pParent;
}
