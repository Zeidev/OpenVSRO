#include "CGObj.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree

// 0x0110FA90 (registered at 0xD78FCD): "CGObj", sizeof 0x20, base CObjChild.
SGWndRuntimeClass g_CGObjRuntimeClass("CGObj", CGObj::CreateObject, CGObj::DestroyObject,
                                      &g_CObjChildRuntimeClass, sizeof(CGObj), 0);

// 0xBA9930
CGObj* CGObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGObj));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGObj();
}

// 0xBA99A0
void CGObj::DestroyObject(CGObj* pObject)
{
    if ( pObject )
        delete pObject;   // scalar deleting destructor (slot 2), flags 1
}

// 0xBA9900
CGObj::CGObj()
{
    // CObjChild::CObjChild runs first (base subobject ctor), then the compiler installs the CGObj
    // vftable; no CGObj field is initialized. Matches: call base ctor at ECX, store vptr, return this.
}

// 0xBA9920 (scalar deleting destructor 0xBA99C0)
CGObj::~CGObj()
{
    // Installs the CGObj vptr (compiler dtor prologue), then the base CObjChild::~CObjChild runs as
    // the base subobject dtor. No CGObj-specific cleanup. The scalar deleting thunk the compiler emits
    // for slot 2 performs operator delete (-> MemCacheFree 0xB96130), freeing this when flags bit 0 is
    // set, and returns the original this.
}

// 0x629F60
void* CGObj::GetClassMetadataAddress()
{
    return &g_CGObjRuntimeClass;
}

// 0x629F70
INT_PTR CGObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CGObjRuntimeClass.pParent;
}
