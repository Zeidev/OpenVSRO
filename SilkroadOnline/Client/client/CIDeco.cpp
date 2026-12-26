#include "CIDeco.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree

// 0x0110A750 (registered at 0xD7707D): "CIDeco", sizeof 0x54, base CIEntity.
SGWndRuntimeClass g_CIDecoRuntimeClass("CIDeco", CIDeco::CreateObject, CIDeco::DestroyObject,
                                       &g_CIEntityRuntimeClass, sizeof(CIDeco), 0);

// 0xA47C80
CIDeco::CIDeco()
{
    // The CIEntity base ctor (0xB93AF0) runs first, then the CIDeco vptr is stored.
}

// 0xA47CE0
CIDeco::~CIDeco()
{
    // The vptr is set to CIDeco's vftable, then ~CIEntity (0xB94080) runs.
}

// 0xA47E70
CIDeco* CIDeco::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDeco));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDeco();
}

// 0xA47C60
void CIDeco::DestroyObject(CIDeco* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0xA48010).
    if (pObject)
    {
        pObject->~CIDeco();
        MemCacheFree(pObject);
    }
}

// 0xA47CA0 (slot 0)
void* CIDeco::GetClassMetadataAddress()
{
    return &g_CIDecoRuntimeClass;
}

// 0xA47E60 (slot 1)
INT_PTR CIDeco::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDecoRuntimeClass.pParent;
}

// 0xA47CB0 (slot 14)
int CIDeco::IsRunning()
{
    return 0;
}

// 0xA47CC0 (slot 15)
void CIDeco::Draw()
{
}

// 0xA47CD0 (slot 16)
void CIDeco::OnRegionShift(const D3DXVECTOR3* /*pOffset*/)
{
}
