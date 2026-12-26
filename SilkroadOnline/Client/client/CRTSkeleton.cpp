#include "CRTSkeleton.h"
#include "EngineCommon/MemPool.h"   // CMemPool: the pools defined here
#include "CRTSocket.h"       // the socket dirty traversals

// ==================================================================================================
// Foreign boundaries reached from here. The runtime socket (CRTSocket base) is only ever passed around
// as an opaque pointer, so the forward-declared CRTSocket suffices. CRTBranch is REAL (ported): its members and
// its ResetResolvedAttachment/ResolveAttachment/CreateSockets methods are called directly. Branch methods
// NOT in CRTBranch.h, the branch object pool, and the free socket-dirty helpers are reached through typed
// externs at their original addresses (VC2005 forbids a free __thiscall function, so the ECX receiver is
// the first pointer parameter). These are unresolved externs in the FAST client_lib (a .lib, no exe link)
// and resolve when their owners land.
// ==================================================================================================

// --- branch object pool. New() is the original's 0xC51840 (pool Alloc + the CRTBranch constructor
//     0xC513C0), Delete() its 0xC4B100 (destructor + free-list push). --
CMemPool<0x5330303035350000ui64, CRTBranch, 1000, 1> g_runtimeBranchPool;   // 0x1114518 "S00055" (static initialiser 0xD7A690)

// --------------------------------------------------------------------------------------------------
// Lifecycle
// --------------------------------------------------------------------------------------------------

// 0xC50710
CRTSkeleton::CRTSkeleton()
{
    // The vptr and both container members (branch map, root list) are compiler-constructed here, matching
    // the original's inlined map-sentinel (0xC4CD40) and list-sentinel (0xC4CAD0) head allocations.
    m_owner = 0;
}

// 0xC50420 (reached from the slot-0 deleting thunk 0xC507A0, which the compiler generates).
CRTSkeleton::~CRTSkeleton()
{
    DestroyBranches();
    // m_roots then m_branches tear themselves down here (compiler-generated reverse member destruction),
    // matching the original's inlined list/map teardown including sentinels.
    // BUG("DestroyBranches leaves root-list pointers dangling until a rebuild or destruction"): the roots
    // still reference the just-released branches until this member destruction clears the list.
}

// --------------------------------------------------------------------------------------------------
// Registry teardown
// --------------------------------------------------------------------------------------------------

// 0xC4C920
void CRTSkeleton::DestroyBranches()
{
    // The original inlines the pool-release contract (CheckFree + virtual dtor flag 0 + free-list push +
    // live-count decrement + backing-chunk release) at each node; it is the shared 0xC4B100 implementation.
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
        g_runtimeBranchPool.Delete(it->second);
    m_branches.clear();
    // BUG("DestroyBranches leaves root-list pointers dangling until a rebuild or destruction"): only the
    // registry is cleared; m_roots is intentionally left untouched.
}

// --------------------------------------------------------------------------------------------------
// Queries
// --------------------------------------------------------------------------------------------------

// 0xC2C890
CRTBranch* CRTSkeleton::FindBranchContainingSocket(const LString& name, CRTSocket** outSocket)
{
    // BUG("FindBranchContainingSocket leaves outSocket unchanged for an empty registry"): outSocket is
    // written only inside the loop, so an empty map leaves the caller's value untouched. Do not initialise
    // it at entry.
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
    {
        CRTBranch* branch = it->second;
        CRTSocket* socket = branch->FindSocket(name);
        if (outSocket)
            *outSocket = socket;
        if (socket)
            return branch;
    }
    return NULL;
}

// 0xC47AC0
BOOL CRTSkeleton::SetOwner(DWORD_PTR owner)
{
    m_owner = owner;
    return TRUE;
}

// --------------------------------------------------------------------------------------------------
// Socket dirty-state maintenance
// --------------------------------------------------------------------------------------------------

// 0xC4C240
void CRTSkeleton::RefreshBranchRoots()
{
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
    {
        CRTBranch* branch = it->second;
        CRTSocket* firstSocket = branch->m_sockets.empty() ? NULL : branch->m_sockets.front();
        CRTSocket::ClearDirtyRecursive(firstSocket);   // 0xC4BFA0
    }
}

// 0xC4D1A0
void CRTSkeleton::InvalidateSocketChain(const LString& name, int branchId)
{
    BranchMap::iterator it = m_branches.find(branchId);
    if (it == m_branches.end())
        return;
    CRTSocket* socket = it->second->FindSocket(name);
    if (socket)
        socket->MarkAncestorsDirty();   // 0xC47A40
}

// 0xBF0580
CRTBranch* CRTSkeleton::FindBranch(int branchId)
{
    BranchMap::iterator it = m_branches.find(branchId);
    return it == m_branches.end() ? NULL : it->second;
}

// 0xC4C2E0
CRTBranch* CRTSkeleton::GetPrimaryBranch()
{
    return m_roots.empty() ? NULL : m_roots.front();
}

// 0xC4FE80
void CRTSkeleton::RemoveBranch(int branchId)
{
    BranchMap::iterator it = m_branches.find(branchId);
    if (it != m_branches.end())
    {
        g_runtimeBranchPool.Delete(it->second);
        m_branches.erase(it);
    }
    RebuildBranchHierarchy();
}

// --------------------------------------------------------------------------------------------------
// Hierarchy build
// --------------------------------------------------------------------------------------------------

// 0xC4FD70
void CRTSkeleton::RebuildBranchHierarchy()
{
    m_roots.clear();

    // Pass 1: reset EVERY branch's resolved attachment before resolving any of them. Interleaving reset and
    // resolve would erase child links already appended to a later branch, so keep the two passes separate.
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
        it->second->ResetResolvedAttachment();

    // Pass 2: resolve each attachment; a branch that cannot resolve a parent becomes a root. ResolveAttachment
    // searches the whole registry (including this branch) with no cycle exclusion, as in the original.
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
        if (!it->second->ResolveAttachment())
            m_roots.push_back(it->second);

    EvaluateRootBranches(0);
}

// 0xC52080
BOOL CRTSkeleton::CreateBranch(int branchId, CPrimBranch* primitive)
{
    // Duplicate detection tests the mapped POINTER, not mere key existence: a pre-existing (id, NULL) entry
    // is replaced rather than rejected.
    BranchMap::iterator existing = m_branches.find(branchId);
    if (existing != m_branches.end() && existing->second != NULL)
        return FALSE;

    CRTBranch* branch = g_runtimeBranchPool.New();
    // BUG("CreateBranch does not check pool allocation for NULL before CreateSockets"): a dry pool returns
    // NULL and CreateSockets is called on it immediately.
    if (!branch->CreateSockets(this, primitive, branchId))
    {
        g_runtimeBranchPool.Delete(branch);
        return FALSE;
    }

    m_branches[branchId] = branch;
    RebuildBranchHierarchy();
    return TRUE;
}

// 0xC4C320
void CRTSkeleton::EvaluateRootBranches(int bOnlyDirty)
{
    for (RootList::iterator it = m_roots.begin(); it != m_roots.end(); ++it)
        (*it)->EvaluateHierarchy(bOnlyDirty);   // 0xC4BFF0
}

// 0xC4C370
void CRTSkeleton::FlushBlends(int bOnlyDirty)
{
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
        it->second->FlushSocketBlends(bOnlyDirty);
}

// 0xC4C3F0
void CRTSkeleton::ResetBlends(int bOnlyDirty)
{
    for (BranchMap::iterator it = m_branches.begin(); it != m_branches.end(); ++it)
        it->second->ResetSocketBlends(bOnlyDirty);
}
