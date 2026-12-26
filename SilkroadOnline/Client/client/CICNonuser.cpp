#include "CICNonuser.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CCObjAnimation.h"

// 0x00EC4D90: the auto-link flag of the list is 1 in the client, so every object links itself in its constructor.
template <> BOOL CClassLink<CICNonuser>::ms_bAutoLink = TRUE;

// The runtime-class record and class id of CICNonuser (data of the class registration).
// 0x00EF1AA4 (registered at 0xD764E0): "CICNonuser", sizeof 0x79C, base CICharactor.
SGWndRuntimeClass g_CICNonuserRuntimeClass("CICNonuser", CICNonuser::CreateObject, CICNonuser::DestroyObject,
                                           &g_CICharactorRuntimeClass, sizeof(CICNonuser), 0);

// 0x9D4280
CICNonuser::CICNonuser()
{
    // The non-user characters animate a plain model (characters with equipment use a CCObjCharacter).
    // CIObject's ctor left m_pAnimation NULL; CIObject's dtor deletes it.
    m_pAnimation = new CCObjAnimation();
}

// 0x9D4330; scalar deleting dtor 0x9D43D0.
CICNonuser::~CICNonuser()
{
    // m_nonuserLink unlinks itself (0x9D4170), then ~CICharactor (0x9D2900).
}

// 0x9D4360
CICNonuser* CICNonuser::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICNonuser));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICNonuser();
}

// 0x9D40E0
void CICNonuser::DestroyObject(CICNonuser* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICNonuser();
        MemCacheFree(pObject);
    }
}

// 0x9D4310 (slot 0)
void* CICNonuser::GetClassMetadataAddress()
{
    return &g_CICNonuserRuntimeClass;
}

// 0x9D4320 (slot 1)
INT_PTR CICNonuser::GetClassMetadataValue()
{
    return (INT_PTR)g_CICNonuserRuntimeClass.pParent;
}
