#include "CFxModManager.h"
#include "CRTModSet.h"                 // CRTModSet (ported): m_modifiers / RemoveModifierBySourceId / CreateAndAttachModifier
#include "CRTGeometry.h"              // CRTGeometry (ported): m_resource (the palette-descriptor holder)
#include "CResObject.h"               // CResObject::m_pPalette
#include "CRTMod.h"                   // CRTMod (ported): the modifier base whose slot 6/7 virtuals are driven here
#include "CCompoundObj.h"              // FindRuntimeGeometry (0xC1F720)
#include "CModDataSet.h"              // the temporary set descriptor
#include "EngineCommon/MemPool.h"     // CMemPool<tag,T,count,flag> : the engine's typed object pool
#include <new>                        // placement new over a pool block (inlined by CMemPool::New)
#include <intrin.h>                   // __debugbreak
#include "BSLib/BSDebug.h"            // BSAssertDialog (0x49E490)
#include "IModData.h"
#include "ModDataMultiTex.h"
#include "ModDataMultiTexRev.h"
#include "CRTModMtrl.h"
#include "CRTModTexAni.h"
#include "CRTModMultiTex.h"
#include "CRTModMultiTexRev.h"
#include "CRTModParticle.h"           // g_modParticlePool (0x11149E8, S00013)
#include "CRTModEnvMap.h"
#include "CRTModBumpEnv.h"
#include "CRTModSound.h"
#include "CRTModDyVertex.h"
#include "CRTModDyJoint.h"
#include "CRTModDyLattice.h"
#include "CRTModProgEquipPow.h"

// The runtime-modifier pools (static initialisers 0xD7A970..0xD7AC80, destroyed at exit by
// 0xD7EB10..0xD7EBC0). The particle pool S00013 (0x11149E8) is defined in CRTModParticle.cpp.
CMemPool<0x5330303030390000ui64, CRTModMtrl,         1000, 1> g_modMtrlPool;           // 0x1114888 "S00009"
CMemPool<0x5330303031300000ui64, CRTModTexAni,       1000, 1> g_modTexAniPool;         // 0x11148E0 "S00010"
CMemPool<0x5330303031310000ui64, CRTModMultiTex,     1000, 1> g_modMultiTexPool;       // 0x1114938 "S00011"
CMemPool<0x5330303031320000ui64, CRTModMultiTexRev,  1000, 1> g_modMultiTexRevPool;    // 0x1114990 "S00012"
CMemPool<0x5330303031340000ui64, CRTModEnvMap,       1000, 1> g_modEnvMapPool;         // 0x1114A40 "S00014"
CMemPool<0x5330303031350000ui64, CRTModBumpEnv,      1000, 1> g_modBumpEnvPool;        // 0x1114A98 "S00015"
CMemPool<0x5330303031360000ui64, CRTModSound,        1000, 1> g_modSoundPool;          // 0x1114AF0 "S00016"
CMemPool<0x5330303031370000ui64, CRTModDyVertex,     1000, 1> g_modDyVertexPool;       // 0x1114B48 "S00017"
CMemPool<0x5330303031380000ui64, CRTModDyJoint,      1000, 1> g_modDyJointPool;        // 0x1114BA0 "S00018"
CMemPool<0x5330303031390000ui64, CRTModDyLattice,    1000, 1> g_modDyLatticePool;      // 0x1114BF8 "S00019"
CMemPool<0x5330303032300000ui64, CRTModProgEquipPow, 1000, 1> g_modProgEquipPowPool;   // 0x1114C50 "S00020"

static const char s_szFxModManagerFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\FxModManager.cpp";

// The palette pool, a GLOBAL (not a member): CMemPool<"S00021",CRTModPalette,1000,1> at 0x1114CA8.
// CRTModPalette is complete, so New()/Delete() re-inline the original's free-list pop/push and the
// ctor/dtor exactly. Unresolved in the FAST client_lib; resolves to the real global when it lands.
CMemPool<0x5330303032310000ui64, CRTModPalette, 1000, 1> g_modPalettePool;   // 0x1114CA8 (static initialiser 0xD7ACB0)

// --------------------------------------------------------------------------------------------------
// Foreign members / descriptors reached from here (typed __thiscall function pointers; VC2005 forbids a
// free __thiscall declaration, so the ECX receiver is the first pointer parameter).
// --------------------------------------------------------------------------------------------------

// Name of the implicit "program modifier" set (12 chars; same constant CRTModDriver uses).
static const char PROG_MODSET_NAME[] = "!prog_modset";

// The program-modifier descriptor passed by the caller (CRTModDriver::ActivateProgramModSet). Only its
// +0x04 primitive id is read here (by CRTModSet::FindRuntimeModByPrimitive).
struct SProgramModifierDesc
{
    DWORD field00;        // +0x00
    DWORD m_primitiveId;  // +0x04
};
C_ASSERT(offsetof(SProgramModifierDesc, m_primitiveId) == 0x04);

// --------------------------------------------------------------------------------------------------
// Lifecycle
// --------------------------------------------------------------------------------------------------

// 0xC7EED0: vptr install + null owner (the palette map default-constructs: its sentinel allocation
// 0xC7C260 is the inlined container construction).
CFxModManager::CFxModManager()
{
    m_pOwner = NULL;
}

// Vftable slot 0 (scalar deleting destructor) is 0xC7EF10; this is its real-destructor body.
CFxModManager::~CFxModManager()
{
    ReleaseAllPalettes();
    // m_palettes tears itself down here (now empty), matching the original's inlined tree teardown.
}

// 0xC7BEA0
void CFxModManager::ReleaseAllPalettes()
{
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = m_palettes.begin(); it != m_palettes.end(); ++it)
        g_modPalettePool.Delete(it->second);
    m_palettes.clear();
}

// --------------------------------------------------------------------------------------------------
// Queries
// --------------------------------------------------------------------------------------------------

// 0xC7C000
CRTModPalette* CFxModManager::FindPalette(DWORD id)
{
    LMap<DWORD, CRTModPalette*>::Type::iterator it = m_palettes.find(id);
    if (it == m_palettes.end())
        return NULL;
    return it->second;
}

// 0xC7C060
CRTModSet* CFxModManager::GetActiveSet(DWORD id)
{
    CRTModPalette* pPalette = FindPalette(id);
    if (!pPalette)
        return NULL;
    return pPalette->m_pProgramSet;
}

// --------------------------------------------------------------------------------------------------
// Palette registration
// --------------------------------------------------------------------------------------------------

// 0xC7DA80
int CFxModManager::RemovePalette(DWORD id)
{
    LMap<DWORD, CRTModPalette*>::Type::iterator it = m_palettes.find(id);
    if (it != m_palettes.end())
    {
        g_modPalettePool.Delete(it->second);   // 0xC7A6E0
        m_palettes.erase(it);
    }
    return 1;
}

// 0xC80050
BOOL CFxModManager::InitializeFxModManager(CCompoundObj* pOwner)
{
    m_pOwner = pOwner;
    LMap<DWORD, CResObject*>::Type* pResources = pOwner->GetResourceStorage();   // slot 69
    for (LMap<DWORD, CResObject*>::Type::iterator it = pResources->begin(); it != pResources->end(); ++it)
    {
        const DWORD id = it->first;
        CResObject* pResource = it->second;
        if (!pResource->HasResourceRenderEntries())
            continue;

        CRTModPalette* pPalette = g_modPalettePool.New();   // BUG: the pool New is not null-checked
        if (!pPalette->InitializeRuntimeModPalette(pOwner, id, pResource->m_pPalette))
        {
            g_modPalettePool.Delete(pPalette);
            return FALSE;
        }
        m_palettes[id] = pPalette;
    }
    return TRUE;
}

// 0xC80140
int CFxModManager::EnsureRuntimeModPalette(DWORD id, CResObject* pResource)
{
    if (!pResource->HasResourceRenderEntries())
        return 1;
    if (m_palettes.find(id) != m_palettes.end())
        return 1;

    CRTModPalette* pPalette = g_modPalettePool.New();   // BUG: the pool New is not null-checked
    if (!pPalette->InitializeRuntimeModPalette(m_pOwner, id, pResource->m_pPalette))
    {
        g_modPalettePool.Delete(pPalette);
        return 0;
    }
    m_palettes[id] = pPalette;
    return 1;
}

// --------------------------------------------------------------------------------------------------
// Program-modifier management
// --------------------------------------------------------------------------------------------------

// 0xC801F0
CRTModSet* CFxModManager::CreateProgramModifier(DWORD id, DWORD_PTR param)
{
    CRTGeometry* pGeom = m_pOwner->FindRuntimeGeometry(id);
    if (!pGeom)
        return NULL;

    LString name(PROG_MODSET_NAME, 12);

    CRTModPalette* pPalette = FindPalette(id);
    CRTModSet* pSet;
    if (!pPalette)
    {
        pPalette = g_modPalettePool.New();          // BUG: the pool New is not null-checked
        const CModPalette* pDesc = pGeom->m_resource->m_pPalette;   // the resource's palette descriptor
        if (!pPalette->InitializeRuntimeModPalette(m_pOwner, id, pDesc))
        {
            g_modPalettePool.Delete(pPalette);
            return NULL;
        }
        m_palettes[id] = pPalette;
        pSet = NULL;                                 // take the create path below
    }
    else
    {
        pSet = pPalette->FindModSet(name);
        if (pSet)
        {
            // The program set already exists: if it already carries a modifier for this primitive keep
            // it as is; otherwise fall through and attach a new modifier to it.
            const SProgramModifierDesc* pModDesc = reinterpret_cast<const SProgramModifierDesc*>(param);
            if (pSet->FindModifier(pModDesc->m_primitiveId))
                return pSet;
        }
    }

    if (!pSet)
    {
        // Build the program set from a temporary (empty) descriptor (ctor 0xC0ACE0 / dtor 0xC0A0A0).
        CModDataSet tmpDesc;
        pSet = pPalette->CreateRuntimeModSet(id, name, &tmpDesc);
    }

    CRTMod* pModifier = static_cast<CRTMod*>(
        pSet->CreateAndAttachModifier(reinterpret_cast<INT_PTR>(m_pOwner),
                                      static_cast<int>(id), static_cast<int>(param)));
    if (pModifier)
    {
        // The original dispatches these two modifier virtuals (slots 7 and 6).
        pModifier->Reserved07();
        pModifier->Reserved06(1);
    }
    return pSet;
}

// 0xC7DB00
int CFxModManager::RemoveProgramModifier(DWORD id, DWORD param)
{
    LString name(PROG_MODSET_NAME, 12);

    CRTModPalette* pPalette = FindPalette(id);
    if (!pPalette)
        return 0;

    CRTModSet* pSet = pPalette->FindModSet(name);
    if (!pSet)
        return 0;

    if (pSet->m_modifiers.size() > 1)
    {
        // More than one modifier on the program set: remove only this program's modifier.
        pSet->RemoveModifierBySourceId(static_cast<int>(param));
        return 1;   // the original returns the set pointer (nonzero)
    }

    // The program modifier is the last one: drop the whole set.
    pPalette->RemoveModSet(name);
    return 0;
}

// ==================================================================================================
// The runtime-modifier factory
// ==================================================================================================

namespace
{
    // The modifier categories of a source record's kind (its high word) and the type ids the modifiers
    // stamp in CRTMod::m_field18.
    enum
    {
        MODKIND_MATERIAL = 0,   // 0 CRTModMtrl
        MODKIND_TEXTURE  = 1,   // 0 CRTModTexAni, 1 CRTModMultiTex, 2 CRTModMultiTexRev
        MODKIND_PARTICLE = 3,   // 0 CRTModParticle
        MODKIND_ENVMAP   = 4,   // 0 CRTModEnvMap, 1 CRTModBumpEnv
        MODKIND_SOUND    = 5,   // 0 CRTModSound
        MODKIND_DYNAMIC  = 6,   // 0 CRTModDyVertex, 1 CRTModDyJoint, 2 CRTModDyLattice
        MODKIND_PROGRAM  = 7    // 0 CRTModProgEquipPow
    };
    enum
    {
        MODTYPE_MTRL = 0, MODTYPE_MULTITEX, MODTYPE_TEXANI, MODTYPE_ENVMAP, MODTYPE_BUMPENV, MODTYPE_PARTICLE,
        MODTYPE_SOUND, MODTYPE_DYJOINT, MODTYPE_DYVERTEX, MODTYPE_DYLATTICE, MODTYPE_MULTITEXREV,
        MODTYPE_PROGEQUIPPOW
    };

    // A multi-texture modifier needs the texture its record names.
    bool HasTextureName(const LString& strName, int nLine)
    {
        if (!strName.empty())
            return true;
        if (!BSAssertDialog(nLine, s_szFxModManagerFile, "Texture"))
            __debugbreak();
        return false;
    }
}

// 0xC797F0
CRTMod* CreateRuntimeModifier(DWORD dwKind, const IModData* pSource)
{
    const int nVariant = (short)LOWORD(dwKind);
    switch ((DWORD)(int)(short)HIWORD(dwKind))
    {
    case MODKIND_MATERIAL:
        if (nVariant == 0)
            return g_modMtrlPool.New();
        break;
    case MODKIND_TEXTURE:
        if (nVariant == 0)
            return g_modTexAniPool.New();
        if (nVariant == 1)
        {
            if (HasTextureName(static_cast<const ModDataMultiTex*>(pSource)->m_name, 227))
                return g_modMultiTexPool.New();
            return NULL;
        }
        if (nVariant == 2)
        {
            if (HasTextureName(static_cast<const ModDataMultiTexRev*>(pSource)->m_name, 239))
                return g_modMultiTexRevPool.New();
            return NULL;
        }
        break;
    case MODKIND_PARTICLE:
        if (nVariant == 0)
            return g_modParticlePool.New();
        break;
    case MODKIND_ENVMAP:
        if (nVariant == 0)
            return g_modEnvMapPool.New();
        if (nVariant == 1)
            return g_modBumpEnvPool.New();
        break;
    case MODKIND_SOUND:
        if (nVariant == 0)
            return g_modSoundPool.New();
        break;
    case MODKIND_DYNAMIC:
        if (nVariant == 0)
            return g_modDyVertexPool.New();
        if (nVariant == 1)
            return g_modDyJointPool.New();
        if (nVariant == 2)
            return g_modDyLatticePool.New();
        break;
    case MODKIND_PROGRAM:
        if (nVariant == 0)
            return g_modProgEquipPowPool.New();
        break;
    }
    return NULL;
}

// 0xC7AFE0
void FreeRuntimeModifier(CRTMod* pModifier)
{
    switch (pModifier->m_field18)
    {
    case MODTYPE_MTRL:         g_modMtrlPool.Delete(static_cast<CRTModMtrl*>(pModifier));                 break;   // 0xC79B10
    case MODTYPE_MULTITEX:     g_modMultiTexPool.Delete(static_cast<CRTModMultiTex*>(pModifier));         break;   // 0xC79D20
    case MODTYPE_TEXANI:       g_modTexAniPool.Delete(static_cast<CRTModTexAni*>(pModifier));             break;   // 0xC79C20
    case MODTYPE_ENVMAP:       g_modEnvMapPool.Delete(static_cast<CRTModEnvMap*>(pModifier));             break;   // 0xC79FC0
    case MODTYPE_BUMPENV:      g_modBumpEnvPool.Delete(static_cast<CRTModBumpEnv*>(pModifier));           break;   // 0xC7A0C0
    case MODTYPE_PARTICLE:     g_modParticlePool.Delete(static_cast<CRTModParticle*>(pModifier));         break;   // 0xC29050
    case MODTYPE_SOUND:        g_modSoundPool.Delete(static_cast<CRTModSound*>(pModifier));               break;   // 0xC7A1D0
    case MODTYPE_DYJOINT:      g_modDyJointPool.Delete(static_cast<CRTModDyJoint*>(pModifier));           break;   // 0xC7A3D0
    case MODTYPE_DYVERTEX:     g_modDyVertexPool.Delete(static_cast<CRTModDyVertex*>(pModifier));         break;   // 0xC7A2D0
    case MODTYPE_DYLATTICE:    g_modDyLatticePool.Delete(static_cast<CRTModDyLattice*>(pModifier));       break;   // 0xC7A4D0
    case MODTYPE_MULTITEXREV:  g_modMultiTexRevPool.Delete(static_cast<CRTModMultiTexRev*>(pModifier));   break;   // 0xC79E20
    case MODTYPE_PROGEQUIPPOW: g_modProgEquipPowPool.Delete(static_cast<CRTModProgEquipPow*>(pModifier)); break;   // 0xC7A5E0
    }
}
