#include "CIFStatRemovalBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB23C (registered at 0xD6E840): "CIFStatRemovalBox", sizeof 0x7C0, base CIFPractice.
SGWndRuntimeClass g_CIFStatRemovalBoxRuntimeClass("CIFStatRemovalBox", CIFStatRemovalBox::CreateObject, CIFStatRemovalBox::DestroyObject,
                                   &g_CIFPracticeRuntimeClass, sizeof(CIFStatRemovalBox), 0);

// 0x707970
CIFStatRemovalBox::CIFStatRemovalBox()   // : CIFPractice() (0x705D00)
{
}

// 0x7079A0: ~CIFPractice (0x706010).
CIFStatRemovalBox::~CIFStatRemovalBox()
{
}

// 0x7079E0
CIFStatRemovalBox* CIFStatRemovalBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStatRemovalBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStatRemovalBox();
}

// 0x707950
void CIFStatRemovalBox::DestroyObject(CIFStatRemovalBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStatRemovalBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x707990)
void* CIFStatRemovalBox::GetClassMetadataAddress()
{
    return &g_CIFStatRemovalBoxRuntimeClass;
}

// slot 1 (0x7079D0): the dword at record+0x0C.
INT_PTR CIFStatRemovalBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStatRemovalBoxRuntimeClass.pParent;
}
