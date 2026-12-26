#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap : the client's pooled (allocator_nonthread) std::map
#include "CRTModPalette.h"    // CRTModPalette (value type of the palette map; its methods are called here)

// CFxModManager (RTTI .?AVCFxModManager@@, vftable 0xE0E69C, 1 slot = scalar deleting dtor 0xC7EF10).
// Source file: FxModManager.cpp. The per-compound-object registry of CRTModPalette instances: one
// palette per resource id. Embedded in every CCompoundObj at +0xFC. It owns the palettes it creates
// (they come from CMemPool<"S00021",CRTModPalette,1000,1> at 0x1114CA8), and CRTModDriver reaches it
// through m_palettes to look up / activate named modifier sets.
//
// 0x14 bytes: {vptr, CCompoundObj* owner @+0x04, LMap<DWORD,CRTModPalette*> palettes @+0x08}.

class CRTModSet;       // returned by GetActiveSet (ported; CRTModSet.h), used only as a pointer here
class CCompoundObj;    // the owning compound object (CCompoundObj.h)
class CResObject;      // a resource of the owner (CResObject.h)

class CFxModManager
{
public:
    // 0xC7EED0: vptr install + null owner; the palette map default-constructs. (m_pOwner is set by
    // InitializeFxModManager, not the ctor.)
    CFxModManager();

    // Vftable slot 0 is the scalar deleting destructor 0xC7EF10. The destructor releases every palette
    // back to the palette pool (ReleaseAllPalettes) and then the map tears itself down.
    virtual ~CFxModManager();

    // 0xC7C000: the palette registered under `id`, or NULL.
    CRTModPalette* FindPalette(DWORD id);

    // 0xC7C060: the active (program) set of the palette registered under `id`, or NULL.
    CRTModSet* GetActiveSet(DWORD id);

    // 0xC7DA80: pool-release and unregister the palette of `id` (if any). Always returns 1.
    int RemovePalette(DWORD id);

    // 0xC80050: bind to pOwner and create one palette per resource of the owner that has render entries,
    // initialised from that resource's palette descriptor. 0 when a palette fails to initialise.
    BOOL InitializeFxModManager(CCompoundObj* pOwner);

    // 0xC80140: when pResource has render entries and no palette is registered under `id`, create and
    // initialise one. 0 only when that initialisation fails.
    int EnsureRuntimeModPalette(DWORD id, CResObject* pResource);

    // 0xC801F0: ensure a palette exists for `id` (creating + initializing one from the geometry's
    // resource descriptor if absent), then create/find the "!prog_modset" set and attach the program
    // modifier described by `param`. Returns the set (NULL only when the geometry is absent).
    CRTModSet* CreateProgramModifier(DWORD id, DWORD_PTR param);

    // 0xC7DB00: if the "!prog_modset" set of palette `id` carries more than one modifier, remove just
    // this program's modifier and return nonzero; if it carries the last one, drop the whole set and
    // return 0; 0 also when there is no such palette or set.
    int RemoveProgramModifier(DWORD id, DWORD param);

private:
    // 0xC7BEA0: pool-release every palette in m_palettes, then empty the map. Called by the destructor.
    void ReleaseAllPalettes();

public:
    // Exact byte layout (sizeof 0x14). vptr occupies +0x00; the first declared member is at +0x04.
    CCompoundObj*                           m_pOwner;    // +0x04  owning compound object (borrowed)
    LMap<DWORD, CRTModPalette*>::Type       m_palettes;  // +0x08  resource id -> palette (owned, pool-deleted)
};

C_ASSERT(sizeof(CFxModManager) == 0x14);
C_ASSERT(offsetof(CFxModManager, m_pOwner)   == 0x04);
C_ASSERT(offsetof(CFxModManager, m_palettes) == 0x08);

class CRTMod;
struct IModData;

// The runtime-modifier factory of FxModManager.cpp. Each modifier class has its own pool (the
// S00009..S00020 CMemPools, 1000 objects). The source record's m_header is the kind: the category in
// the high word, the variant in the low word.
// 0xC797F0: a new modifier of that kind (not initialised; NULL for an unknown kind, and for a
// multi-texture kind whose record names no texture, after an assert).
CRTMod* CreateRuntimeModifier(DWORD dwKind, const IModData* pSource);
// 0xC7AFE0: give a modifier back to the pool of its type (CRTMod::m_field18); nothing for others.
void FreeRuntimeModifier(CRTMod* pModifier);
