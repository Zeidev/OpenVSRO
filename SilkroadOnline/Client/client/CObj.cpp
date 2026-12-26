#include "CObj.h"
#include "SGWndRuntimeClass.h"

// 0x0110F8FC (registered at 0xD78E54): the root record, no factories, no base.
SGWndRuntimeClass g_CObjRuntimeClass("CObj", NULL, sizeof(CObj), 0);

// 0xB92870
CObj::CObj()
{
    // Only the CObj vftable is installed (mov [this], &CObj::`vftable'; return this). No members.
}

// 0x5CD450 (scalar deleting destructor 0x5CD480)
CObj::~CObj()
{
    // Reset the vftable only; no field cleanup and no free. The scalar deleting thunk the compiler
    // emits for vslot 2 performs the operator delete (-> MemCacheFree 0xB96130), freeing this when
    // its flags bit 0 is set, and returns the original this.
}

// 0x5CD460
void* CObj::GetClassMetadataAddress()
{
    return &g_CObjRuntimeClass;
}

// 0x5CD470
INT_PTR CObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CObjRuntimeClass.pParent;
}

// 0xB94B90
bool CObj::IsKindOf(const SGWndRuntimeClass* pClass)
{
    if ( this == NULL )
        return false;
    return SGWndRuntimeClass::IsDerivedFrom(static_cast<SGWndRuntimeClass*>(GetClassMetadataAddress()), pClass);
}

// 0xB94B70
bool CObj::IsExactKindOf(const SGWndRuntimeClass* pClass)
{
    if ( this == NULL )
        return false;
    return GetClassMetadataAddress() == pClass;
}

// 0xB94BB0
bool CObj::IsDerivedKindOf(const SGWndRuntimeClass* pClass)
{
    if ( this == NULL )
        return false;
    return static_cast<SGWndRuntimeClass*>(GetClassMetadataAddress())->IsBaseDerivedFrom(pClass);
}
