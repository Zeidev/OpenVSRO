#include "CIRuntimeStruct.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CIRuntimeStruct (data of the class registration).
// 0x00EE7C44 (registered at 0xD660F0): "CIRuntimeStruct", sizeof 0x280, base CIGIDObject.
SGWndRuntimeClass g_CIRuntimeStructRuntimeClass("CIRuntimeStruct", CIRuntimeStruct::CreateObject, CIRuntimeStruct::DestroyObject,
                                                &g_CIGIDObjectRuntimeClass, sizeof(CIRuntimeStruct), 0);

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x56DE60
CIRuntimeStruct::CIRuntimeStruct()
{
}

// 0x56DEC0; scalar deleting dtor 0x56DF80.
CIRuntimeStruct::~CIRuntimeStruct()
{
    // m_strOwnerName, then ~CIGIDObject (0x9C2460).
}

// 0x56DF10
CIRuntimeStruct* CIRuntimeStruct::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIRuntimeStruct));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIRuntimeStruct();
}

// 0x56DE40
void CIRuntimeStruct::DestroyObject(CIRuntimeStruct* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CIRuntimeStruct();
        MemCacheFree(pObject);
    }
}

// 0x56DEA0 (slot 0)
void* CIRuntimeStruct::GetClassMetadataAddress()
{
    return &g_CIRuntimeStructRuntimeClass;
}

// 0x56DEB0 (slot 1)
INT_PTR CIRuntimeStruct::GetClassMetadataValue()
{
    return (INT_PTR)g_CIRuntimeStructRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x56DFA0 (slot 25)
void CIRuntimeStruct::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    ReadSpawnPosition(pMsg);                       // virtual (slot 23)
    pMsg->ReadBytes(&m_byUnknown260, 1);
    pMsg->ReadBytes(&m_byUnknown261, 1);
    pMsg->ReadBytes(&m_bHasOwner, 1);
    pMsg->ReadBytes(&m_byOwnerKind, 1);
    if (m_byOwnerKind == OWNER_NAMED)
        *pMsg >> m_strOwnerName;     // 0x4F7A70
    else
        pMsg->ReadBytes(&m_dwOwnerId, 4);
    pMsg->ReadBytes(&m_dwRequiredItemId, 4);
}
