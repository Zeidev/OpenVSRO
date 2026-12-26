#pragma once

#include <stddef.h>               // offsetof
#include "CICharactor.h"

struct SSkillEffectDef;

// CIParticleObj (RTTI .?AVCIParticleObj@@): a short-lived character-like object that emits the
// effect of an item's skill row a number of times (every 2 s) at the position of a source character,
// then removes itself once the last emitted effect has finished. Base CICharactor @0 directly (ctor
// 0x9C5010 calls CICharactor's 0x9D2AD0; no CICNonuser list entry), dtor 0x9C50A0 ends in
// ~CICharactor 0x9D2900. sizeof 0x79C: the factory CreateObject (0x9C5140) allocates 1948 bytes.
//
// Primary vftable 0xDE1FE4 (55 slots, no new slot), CAnimationCallback table (CICharactor's
// entries). Overrides slots 0-2, 7 OnCreate, 9 Update and 10 Render. Runtime-class record 0xEEF6D0,
// class id 0xEEF6DC.
class CIParticleObj : public CICharactor
{
public:
    // 0x9C5090 (slot 0): the runtime-class record 0x00EEF6D0. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9C5130 (slot 1): the class id dword 0x00EEF6DC. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9C50A0; scalar deleting dtor 0x9C51B0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIParticleObj();

    // 0x9C5340 (slot 7, InitializeFromCharacter): pCreateParam is a SParticleObjCreateParam. Take the
    // source character's place, server position and world position, find the skill row of the item's
    // code name, load the item's drop model, raise the bounds by 500, and emit the row's first effect
    // entry's repeat count of effects, one every 2000 ms.
    virtual void OnCreate(void* pCreateParam);
    // 0x9C5460 (slot 9): CICharactor's update; then emit the next effect when its time has come, or,
    // after the last one, remove the object once no effect is attached any more.
    virtual void Update();
    // 0x9C50C0 (slot 10): CICharactor's render (the table entry is a jump thunk to it).
    virtual void Render();

public:
    // 0x9C5010: CICharactor base, then a plain CCObjAnimation model (operator new 0x30).
    CIParticleObj();

    // 0x9C5140: factory create entry: MemCacheAlloc(0x79C) + ctor; NULL when the allocation fails.
    static CIParticleObj* CreateObject();
    // 0x9C4FF0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIParticleObj* pObject);

public:
    // The ctor leaves the four fields unset; OnCreate initializes them.
    DWORD                   m_dwEmittedCount;   // +0x78C effects started so far
    DWORD                   m_dwEmitCount;      // +0x790 effects to start (the entry's repeat count)
    DWORD                   m_dwEmitIntervalMs; // +0x794 2000: effect n starts at m_dwElapsedTime n * interval
    const SSkillEffectDef*  m_pSkillRow;        // +0x798 the skill effect definition of the item's code name

private:
    CIParticleObj(const CIParticleObj&);              // not defined
    CIParticleObj& operator=(const CIParticleObj&);   // not defined
};

C_ASSERT(offsetof(CIParticleObj, m_dwEmittedCount)   == 0x78C);
C_ASSERT(offsetof(CIParticleObj, m_dwEmitCount)      == 0x790);
C_ASSERT(offsetof(CIParticleObj, m_dwEmitIntervalMs) == 0x794);
C_ASSERT(offsetof(CIParticleObj, m_pSkillRow)        == 0x798);
C_ASSERT(sizeof(CIParticleObj) == 0x79C);

// 0x00EEF6D0: the CIParticleObj runtime-class record (defined in CIParticleObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIParticleObjRuntimeClass;
