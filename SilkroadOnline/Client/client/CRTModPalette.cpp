#include "CRTModPalette.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include "CRTModSet.h"                 // CRTModSet (ported); the pooled element of every container here
#include "CRTGeometry.h"              // CRTGeometry (ported); SetNamedGeometryCacheValueB + the geometry type
#include "CCompoundObj.h"             // CCompoundObj::FindRuntimeGeometry (0xC1F720)
#include "EngineCommon/MemPool.h"     // CMemPool<tag,T,count,flag> : the engine's typed object pool
#include <new>                        // placement new over a pool block (inlined by CMemPool::New)
#include <intrin.h>                   // __debugbreak (assert-fail path)

// The modifier-set pool, a GLOBAL (not a palette member): CMemPool<"S00081",CRTModSet,100,1> at
// 0x1114D00. CRTModSet is complete, so New()/Delete() re-inline the original's free-list pop/push and
// the ctor/dtor exactly. Unresolved in the FAST client_lib (a .lib with no exe link); resolves to the
// real global when the pool's translation unit lands.
CMemPool<0x5330303038310000ui64, CRTModSet, 100, 1> g_modSetPool;   // 0x1114D00 (static initialiser 0xD7ACF0)

// The modifier-set assert dialog used by the original (0x49E490, AL = continue/stop); declared locally as
// in CRTGeometry.cpp / CGWndBase.cpp rather than via BSDebug.h (whose BSAssertDialog is the 0x411480 one).

// FxModManager.cpp assert path (lines 499 / 527), expression text "NULL".
static const char s_szFxModManagerFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\FxModManager.cpp";

// --------------------------------------------------------------------------------------------------
// Lifecycle
// --------------------------------------------------------------------------------------------------

// 0xC7F6D0
CRTModPalette::CRTModPalette()
{
    // The vftable store and the five container default-constructions are compiler-emitted; the original
    // explicitly nulls only these two pointers.
    m_pOwner = NULL;
    m_pProgramSet = NULL;
}

// 0xC7F780
CRTModPalette::~CRTModPalette()
{
    Clear();
    // m_auxSets, m_runtimeSets, m_descSets, m_geometrySets and m_namedSets tear themselves down here
    // (compiler-generated reverse member destruction), matching the original's inlined teardown.
}

// 0xC7BAC0
void CRTModPalette::ReleaseGeometrySets()
{
    for (LVector<CRTModSet*>::Type::iterator it = m_geometrySets.begin(); it != m_geometrySets.end(); ++it)
        g_modSetPool.Delete(*it);
    m_geometrySets.clear();
}

// 0xC7BC00
void CRTModPalette::ReleaseDescSets()
{
    for (LVector<CRTModSet*>::Type::iterator it = m_descSets.begin(); it != m_descSets.end(); ++it)
        g_modSetPool.Delete(*it);
    m_descSets.clear();
}

// 0xC7BD40
void CRTModPalette::ReleaseRuntimeSets()
{
    for (LSet<CRTModSet*>::Type::iterator it = m_runtimeSets.begin(); it != m_runtimeSets.end(); ++it)
        g_modSetPool.Delete(*it);
    m_runtimeSets.clear();
}

// 0xC7F000
void CRTModPalette::Clear()
{
    ReleaseGeometrySets();
    ReleaseDescSets();
    ReleaseRuntimeSets();
    m_pProgramSet = NULL;
    m_namedSets.clear();
    m_auxSets.clear();           // cleared without releasing: m_auxSets is non-owning
}

// --------------------------------------------------------------------------------------------------
// Build / query
// --------------------------------------------------------------------------------------------------

// 0xC7FA40
BOOL CRTModPalette::InitializeRuntimeModPalette(CCompoundObj* pOwner, DWORD dwKey, const CModPalette* pDesc)
{
    m_pOwner = pOwner;

    CRTGeometry* pGeom = pOwner->FindRuntimeGeometry(dwKey);
    const size_t nGeomSets = pGeom ? pDesc->m_geometrySets.size() : 0;

    m_namedSets.clear();
    ReleaseDescSets();
    m_descSets.reserve(pDesc->m_named.size());

    for (LMap<LString, CModDataSet*>::Type::const_iterator it = pDesc->m_named.begin();
         it != pDesc->m_named.end(); ++it)
    {
        const CModDataSet* pSetDesc = it->second;
        CRTModSet* pSet = g_modSetPool.New();
        // BUG: the pool New is never null-checked before InitializeRuntimeModSet; a dry pool is a null
        // `this` write. Kept as in the original.
        if (pSet->InitializeRuntimeModSet(pOwner, dwKey, pSetDesc))
        {
            m_descSets.push_back(pSet);
            if (pSetDesc->m_flags == 2)
                m_pProgramSet = pSet;           // the implicit "!prog_modset" set (flags == 2, not &2)
            else
                m_namedSets[it->first] = pSet;
        }
        else
        {
            // Dead in the original: InitializeRuntimeModSet returns 1 unconditionally. Kept intact.
            if (!BSAssertDialog(499, s_szFxModManagerFile, "NULL"))
                __debugbreak();
            g_modSetPool.Delete(pSet);
        }
    }

    if (pGeom)
    {
        ReleaseGeometrySets();
        m_geometrySets.reserve(nGeomSets);
        for (LVector<CModDataSet*>::Type::const_iterator it = pDesc->m_geometrySets.begin();
             it != pDesc->m_geometrySets.end(); ++it)
        {
            const CModDataSet* pSetDesc = *it;
            CRTModSet* pSet = g_modSetPool.New();
            if (pSet->InitializeRuntimeModSet(pOwner, dwKey, pSetDesc))
            {
                m_geometrySets.push_back(pSet);
                pGeom->SetNamedGeometryCacheValueB(pSetDesc->m_name, pSetDesc->m_dwKey,
                                                   reinterpret_cast<DWORD_PTR>(pSet));
            }
            else
            {
                if (!BSAssertDialog(527, s_szFxModManagerFile, "NULL"))
                    __debugbreak();
                g_modSetPool.Delete(pSet);
            }
        }
    }
    // BUG: when no geometry is found m_geometrySets is left stale (ReleaseGeometrySets only runs inside
    // the if); a re-Init also keeps old m_runtimeSets and a possibly dangling m_pProgramSet.
    return TRUE;
}

// 0xC7FFD0
CRTModSet* CRTModPalette::CreateRuntimeModSet(DWORD dwKey, const LString& name, const CModDataSet* pDesc)
{
    CRTModSet* pSet = g_modSetPool.New();           // BUG: not null-checked before InitializeRuntimeModSet
    if (!pSet->InitializeRuntimeModSet(m_pOwner, dwKey, pDesc))
    {
        g_modSetPool.Delete(pSet);
        return NULL;
    }
    m_runtimeSets.insert(pSet);
    // BUG: overwrites an existing m_namedSets[name] without releasing the previous set (it stays in
    // m_runtimeSets until Clear).
    m_namedSets[name] = pSet;
    pSet->SetHighPriority(TRUE);
    return pSet;
}

// 0xC7C880
CRTModSet* CRTModPalette::FindModSet(const LString& name)
{
    LHashMap<LString, CRTModSet*>::Type::iterator it = m_namedSets.find(name);
    if (it == m_namedSets.end())
        return NULL;
    return it->second;
}

// 0xC7D9A0
BOOL CRTModPalette::RemoveModSet(const LString& name)
{
    LHashMap<LString, CRTModSet*>::Type::iterator it = m_namedSets.find(name);
    if (it == m_namedSets.end())
        return FALSE;

    CRTModSet* pSet = it->second;
    m_namedSets.erase(it);

    LSet<CRTModSet*>::Type::iterator inRuntime = m_runtimeSets.find(pSet);
    if (inRuntime != m_runtimeSets.end())
        m_runtimeSets.erase(inRuntime);

    // BUG: a set owned by m_descSets/m_geometrySets is returned to the pool here but the owning vector
    // keeps the dangling pointer, so the next Clear()/dtor double-deletes it. Kept as in the original.
    g_modSetPool.Delete(pSet);
    return TRUE;
}
