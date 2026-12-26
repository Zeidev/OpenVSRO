#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CRTBranch.h"       // ported CRTBranch + its LMap/LList/LString/CPrimBranch/CRTSocket deps

// CRTSkeleton (RTTI .?AVCRTSkeleton@@; vftable 0xE0DC08, slot 0 = scalar-deleting dtor 0xC507A0).
// Root polymorphic class (no base subobject, a single virtual slot: the destructor). It is the branch-tree
// manager of the skeleton render tree: it owns a pooled registry mapping a signed branch id to a pooled
// CRTBranch, plus an ordered root list rebuilt from that registry. sizeof 0x20.
//
// Reconstructed from the G910 seed bodies: ctor 0xC50710, dtor 0xC50420, scalar-deleting thunk 0xC507A0,
// FindBranchContainingSocket 0xC2C890, SetOwner 0xC47AC0, RefreshBranchRoots 0xC4C240,
// DestroyBranches 0xC4C920, InvalidateSocketChain 0xC4D1A0, RebuildBranchHierarchy 0xC4FD70,
// CreateBranch 0xC52080.

class CRTSocket;    // runtime bone/dummy socket (CRTSocket.h); fwd-declared in CRTBranch.h, only passed
                    // as an opaque pointer here (never dereferenced by skeleton code).

class CRTSkeleton
{
public:
    // Pooled registry (+0x08) and ordered root list (+0x14). The integer key is signed; the registry owns
    // the branch lifetimes through the branch pool, not through the STL allocator.
    typedef LMap<int, CRTBranch*>::Type BranchMap;   // 0x0C control block
    typedef LList<CRTBranch*>::Type     RootList;    // 0x0C control block

    // 0xC50710: empty registry/root list, owner = 0 (container sentinels are compiler-constructed).
    CRTSkeleton();

    // vtable slot 0 (dtor 0xC50420; scalar-deleting thunk 0xC507A0 is compiler-generated): destroy every
    // registered branch through the branch pool, then ordinary reverse member destruction. No base dtor.
    virtual ~CRTSkeleton();

    // 0xC2C890: walk the registry in signed-key order; for each branch look the name up in that branch's
    // socket map, write the result to the optional outSocket, and return the first branch that owns a
    // matching socket, else NULL.
    CRTBranch* FindBranchContainingSocket(const LString& name, CRTSocket** outSocket);

    // 0xC47AC0: store the owner handle and return TRUE (the argument is never dereferenced).
    BOOL SetOwner(DWORD_PTR owner);

    // 0xC4C240: for every registered branch, clear the socket-dirty flags down its first socket's subtree.
    // (Legacy name: it does NOT rebuild the root list.)
    void RefreshBranchRoots();

    // 0xC4C920: release every registered branch to the branch pool, then clear the registry.
    void DestroyBranches();

    // 0xC4D1A0: find the branch by id, find its named socket, and mark that socket plus its same-branch
    // ancestors dirty.
    void InvalidateSocketChain(const LString& name, int branchId);

    // 0xC4FD70: clear roots, reset every branch's resolved attachment, resolve every attachment, append
    // the unresolved branches as roots, then evaluate the root subtrees.
    void RebuildBranchHierarchy();

    // 0xC52080: reject a duplicate (non-null mapped) id, pool-construct a branch and create its sockets,
    // publish it in the registry and rebuild the hierarchy; on a socket-creation failure release the
    // branch to the pool and return FALSE.
    BOOL CreateBranch(int branchId, CPrimBranch* primitive);

    // 0xBF0580: the registered branch of that id, NULL when none.
    CRTBranch* FindBranch(int branchId);

    // 0xC4C320: evaluate every root branch's socket hierarchy (bOnlyDirty: the dirty sockets only).
    void EvaluateRootBranches(int bOnlyDirty);
    // 0xC4C370: every branch's FlushSocketBlends (after CAniMixer posed the sockets).
    void FlushBlends(int bOnlyDirty);
    // 0xC4C3F0: every branch's ResetSocketBlends (before CAniMixer poses the sockets).
    void ResetBlends(int bOnlyDirty);

    // 0xC4C2E0: the first root branch (the primary branch), NULL when there is none.
    CRTBranch* GetPrimaryBranch();

    // 0xC4FE80: release the branch of that id (when registered) to the branch pool and unregister it, then
    // rebuild the hierarchy.
    void RemoveBranch(int branchId);

    DWORD_PTR     m_owner;      // +0x04  owner handle (SetOwner); semantics unspecified by these bodies
    BranchMap m_branches;   // +0x08  signed branch id -> owned CRTBranch*
    RootList  m_roots;      // +0x14  non-owning ordered root branches (ascending id)
};

C_ASSERT(sizeof(void*) == 4);
C_ASSERT(sizeof(int) == 4);
C_ASSERT(offsetof(CRTSkeleton, m_owner)    == 0x04);
C_ASSERT(offsetof(CRTSkeleton, m_branches) == 0x08);
C_ASSERT(offsetof(CRTSkeleton, m_roots)    == 0x14);
C_ASSERT(sizeof(CRTSkeleton)               == 0x20);
C_ASSERT(sizeof(CRTSkeleton::BranchMap)    == 0x0C);
C_ASSERT(sizeof(CRTSkeleton::RootList)     == 0x0C);
C_ASSERT(sizeof(CRTSkeleton::BranchMap::value_type) == 0x08);   // pair<const int, CRTBranch*>
C_ASSERT(sizeof(CRTSkeleton::RootList::value_type)  == 0x04);   // CRTBranch*
