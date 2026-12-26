#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LVector
#include "CGObj.h"

struct Vector3;
struct SGWndRuntimeClass;

// CGWorld (RTTI .?AVCGWorld@@, vftable 0xDE7D4C, 11 slots; sizeof 0x34 -- the factory CreateObject
// 0xAA2120 allocates 52 bytes). Base CGObj at +0. The region loader of the outdoor world: it keeps the
// regions around the local character's region (g_wOriginRegionId) loaded in the shared region manager
// (NavMesh_new g_pRegionManager) and drives the world (SWorld) update and draw. The constructor publishes
// the object in g_pGWorld (0x0110F810); the outer screens (CPSOuterInterface) update it once per frame.
//
// vftable (declaration order is slot order; slots 3..6 are CObjChild's through CGObj):
//   0 GetClassMetadataAddress 0xAA1710   7 Initialize 0xAA1020      9 UpdateLoadedRegions 0xAA2280
//   1 GetClassMetadataValue   0xAA1720   8 UnloadRegions 0xAA1FE0   10 Render 0xAA2070
//   2 ~CGWorld 0xAA16D0 (scalar deleting 0xAA1730)
class CGWorld : public CGObj
{
public:
    // slot 0 (0xAA1710): the CGWorld runtime-class record (0x0110AFC0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xAA1720): the record's base-class link (0x0110AFCC).
    virtual INT_PTR GetClassMetadataValue();
    // 0xAA16D0; scalar deleting thunk 0xAA1730 (slot 2, frees through MemCacheFree). Clears g_pGWorld,
    // frees the region list (the regions stay loaded), ~CGObj.
    virtual ~CGWorld();

    // slot 7 (0xAA1020, `ret 4`, a body shared with other one-line functions): nothing to prepare;
    // true. CGame::LoadGameData passes 0.
    virtual bool Initialize(int nUnused);
    // slot 8 (0xAA1FE0): release every loaded region (without the mesh visit) and empty the list. 1.
    virtual char UnloadRegions();
    // slot 9 (0xAA2280): per-frame update. When the local character's region changed: release the
    // loaded regions, then load the new region and its eight neighbours (only the region itself for a
    // dungeon region, bit 15), visit the meshes when any region was loaded. Then the world update
    // around the main frame's camera (SWorld slot 4).
    virtual void UpdateLoadedRegions();
    // slot 10 (0xAA2070): z-buffering on, then the world draw (SWorld slot 5 with 0).
    virtual int Render();

public:
    // 0xAA1F80: empty region list, no centre region (0xFFFF); publishes g_pGWorld.
    CGWorld();

    // 0xAA2120: factory create entry: MemCacheAlloc(0x34) + ctor; NULL when the allocation fails.
    static CGWorld* CreateObject();
    // 0xAA1000: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGWorld* pObject);

    // 0xAA1030 (index QueryRegionRenderFactor): the light factor of the terrain at pPos in region
    // wRegionId (SWorld slot 41); 1.0 in a dungeon region (bit 15). Does not use the object.
    float GetRegionLightFactor(WORD wRegionId, const Vector3* pPos);
    // 0xAA2190 (index RequestGlyphWithNeighbors): load region wRegionId with the mesh visit and, when
    // bNeighbours and it is not a dungeon region, the 3x3 block around it (the centre once more),
    // listing each region that loads; then visit the meshes.
    void LoadRegionWithNeighbours(WORD wRegionId, bool bNeighbours);

public:
    WORD                    m_wCenterRegionId;    // +0x20 region the loaded block is centred on (ctor 0xFFFF)
    BYTE                    m_abPad22[2];
    LVector<WORD>::Type     m_vecLoadedRegions;   // +0x24 the regions this object loaded

private:
    CGWorld(const CGWorld&);              // not defined
    CGWorld& operator=(const CGWorld&);   // not defined
};

C_ASSERT(offsetof(CGWorld, m_wCenterRegionId)  == 0x20);
C_ASSERT(offsetof(CGWorld, m_vecLoadedRegions) == 0x24);
C_ASSERT(sizeof(CGWorld) == 0x34);

// 0x0110AFC0: the CGWorld runtime-class record (defined in CGWorld.cpp).
extern SGWndRuntimeClass g_CGWorldRuntimeClass;
// 0x0110F810: the world loader (set by the constructor, cleared by the destructor).
extern CGWorld* g_pGWorld;
