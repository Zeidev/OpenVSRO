#include "CIFSimpleListCtrl.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EECA54 (registered at 0xD73FB0): "CIFSimpleListCtrl", sizeof 0x3CC, base CIFListCtrl.
SGWndRuntimeClass g_CIFSimpleListCtrlRuntimeClass("CIFSimpleListCtrl", CIFSimpleListCtrl::CreateObject,
                                                  CIFSimpleListCtrl::DestroyObject,
                                                  &g_CIFListCtrlRuntimeClass, sizeof(CIFSimpleListCtrl), 0);

// inlined into 0x80D050
CIFSimpleListCtrl::CIFSimpleListCtrl()   // : CIFListCtrl() (0x639680)
{
}

// scalar deleting 0x80D0D0 (CTextBoard thunk 0x80D030)
CIFSimpleListCtrl::~CIFSimpleListCtrl()
{
    // ~CIFListCtrl (0x63AC60) - implicit.
}

// 0x80D050
CIFSimpleListCtrl* CIFSimpleListCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSimpleListCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSimpleListCtrl();
}

// 0x80CB00
void CIFSimpleListCtrl::DestroyObject(CIFSimpleListCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSimpleListCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x80CB50)
void* CIFSimpleListCtrl::GetClassMetadataAddress()
{
    return &g_CIFSimpleListCtrlRuntimeClass;
}

// slot 1 (0x80D040): the dword at record+0x0C (0xEECA60).
INT_PTR CIFSimpleListCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSimpleListCtrlRuntimeClass.pParent;
}

// slot 50 (0x80CB60)
void CIFSimpleListCtrl::VirtualHook50(int /*nParam1*/, int /*nParam2*/, int /*nParam3*/, int /*nParam4*/)
{
}
