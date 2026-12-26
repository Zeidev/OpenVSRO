#pragma once

#include <stddef.h>               // offsetof
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CICharactor.h"

// CICNonuser (RTTI .?AVCICNonuser@@): the characters that are not users - the common base of CICNPC
// (-> CICGuard), CICMonster (-> CICMonsterNPC), CICCos, CICATStruct and CICRide. Base CICharactor
// @0 (the CAnimationCallback base of CIObject stays at +0x54). sizeof 0x79C: the factory CreateObject
// (0x9D4360) allocates 1948 bytes. Its one own member is the entry in the CICNonuser object list
// (statics: auto-link flag 0xEC4D90, count 0xEC4D94, head 0xEC4D98, tail 0xEC4D9C, cursor 0xEC4DA0,
// cursor flags 0xEC4DA4; CClassLink<CICNonuser> ctor 0x9D41E0, unlink 0x9D4170, dtor 0x9D4240,
// scalar deleting dtor 0x9D4250, vftable 0xDE282C).
//
// Primary vftable 0xDE2844 (55 slots: CICharactor's 0-53, plus 54 = the shared nullsub 0x52EA50, i.e.
// CICharactor::OnPendingStateLeft); the CAnimationCallback table at 0xDE2834 keeps CICharactor's
// entries. Overrides only slots 0-2 (class record, class id, destructor). Runtime-class record
// 0xEF1AA4, class id 0xEF1AB0.
//
// (FR19 asked whether the 1948-byte ctor 0x9C5010 is CICNonuser's: it is not. 0x9C5010 builds a
// CIParticleObj straight on CICharactor (0x9D2AD0) without this list entry; CICRide (ctor 0x9DAAD0)
// is the CICNonuser descendant with no own members, hence the same 1948 bytes.)
class CICNonuser : public CICharactor
{
public:
    // 0x9D4310 (slot 0): the runtime-class record 0x00EF1AA4. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9D4320 (slot 1): the class id dword 0x00EF1AB0. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9D4330; scalar deleting dtor 0x9D43D0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICNonuser();

public:
    // 0x9D4280: CICharactor base, the list entry, then a plain CCObjAnimation model (operator new 0x30).
    CICNonuser();

    // 0x9D4360: factory create entry: MemCacheAlloc(0x79C) + ctor; NULL when the allocation fails.
    static CICNonuser* CreateObject();
    // 0x9D40E0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICNonuser* pObject);

public:
    CClassLink<CICNonuser>  m_nonuserLink;      // +0x78C entry in the CICNonuser object list

private:
    CICNonuser(const CICNonuser&);              // not defined
    CICNonuser& operator=(const CICNonuser&);   // not defined
};

C_ASSERT(sizeof(CClassLink<CICNonuser>) == 0x10);
C_ASSERT(offsetof(CICNonuser, m_nonuserLink) == 0x78C);
C_ASSERT(sizeof(CICNonuser) == 0x79C);

// 0x00EF1AA4: the CICNonuser runtime-class record (defined in CICNonuser.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICNonuserRuntimeClass;
