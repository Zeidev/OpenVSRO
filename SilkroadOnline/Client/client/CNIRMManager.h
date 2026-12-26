#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"          // LHashMap / LList / LString over the pooled allocator
#include "client/IRMResource.h"     // SIRMResource (0xF8), the resource record

// CNIRMManager (RTTI .?AVCNIRMManager@@, vftable 0xE19148). Root class, no base. sizeof==0x34.
// This is the new (sriflib) interface resource manager; it owns exactly the same three-level nested
// container as the already-ported CIRMManager (see IRMManager.h): a pooled stdext::hash_map of
// resource-file name -> group, each group a hash_map of resource name -> entry list, each list a
// std::list of SIRMResource*. The whole VC8 hash_map/list template surface (node alloc, 9-bucket
// vector resize 0x4912A0/0x491550, checked-iterator throwers 0x490860/0x490A90/0x490D00, range erase
// 0x490EE0/0x491150, storage destroy 0x490060/0x48FF60) is inlined in the dump; per the META-RULE it
// is NOT reproduced - the real containers below re-inline it. Only ClearOwnedResources (0x48E8B0)
// survives as a method (it owns the records), mirroring CIRMManager::Clear.

// The entries of one resource name (leaf list: 12-byte nodes).
typedef LList<SIRMResource*>::Type CNIRMResourceList;
// A group: resource name -> its entries (bare hash, no vptr, 0x28 bytes).
typedef LHashMap<LString, CNIRMResourceList*>::Type CNIRMGroup;

class CNIRMManager
{
public:
    // Inline ctor (only instance: CNInterfaceResource::Initialize 0x469350, new(0x34)): vptr, the
    // empty group map (0x4904E0), m_dw2C 0, m_mode 1.
    CNIRMManager() : m_dw2C(0), m_mode(1) {}
    // 0x48E850: reset the vptr, tear down every owned resource, then the m_hashGroup member dtor
    // (the original's outer-hash storage destroy 0x490060).
    virtual ~CNIRMManager();                                    // vslot 0 (scalar deleting thunk 0x48E800)

public:
    // 0x48E8B0: delete every resource record (and free() its animation), every list and every group,
    // then empty the group map. Returns this (the original passes this on the stack and returns it).
    void* ClearOwnedResources();

public:
    // +0x00 vptr.
    LHashMap<LString, CNIRMGroup*>::Type m_hashGroup;  // +0x04  resource file -> group
    DWORD_PTR m_dw2C;        // +0x2C  handle/setting, zero in the inline ctor
    BYTE  m_mode;        // +0x30  mode flag, inline ctor sets 1
    BYTE  m_pad31[3];    // +0x31  uninterpreted tail
};

C_ASSERT(sizeof(CNIRMManager) == 0x34);
C_ASSERT(offsetof(CNIRMManager, m_hashGroup) == 0x04);
C_ASSERT(offsetof(CNIRMManager, m_dw2C)      == 0x2C);
C_ASSERT(offsetof(CNIRMManager, m_mode)      == 0x30);
