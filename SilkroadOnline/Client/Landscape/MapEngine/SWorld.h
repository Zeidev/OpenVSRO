#pragma once

// SWorld: the game world -- terrain, map objects, sky, water and shadows of the regions around the
// camera ("D:\vss-od\Silkroad\Client\Landscape\MapEngine\Map.cpp"). RTTI SWorld : IMAP, one
// vftable 0xDE4FB4 (47 slots, all SWorld's).
//
// The only instance is the static object g_World (0x01101950): constructor 0xA2F370 from the static
// initialiser 0xD768F0, destructor 0xA30320 at exit (0xD7D200). Nothing allocates an SWorld; the rest
// of the client reaches it through the inlined accessor 0x9EDD60 (and addresses some members as
// absolute globals, e.g. 0x01103CC6 = +0x2376).
//
// Map.cpp builds under #pragma pack(1): members sit at odd offsets (DWORDs at +0x2385, +0x2731, ...).
// The library types inside keep their own layout (the std containers, CETime, SGFXCamera, the pools).
// sizeof 0x7BB4: the last member, the pointer at +0x7BB0 (SetCameraDistanceIndex, slot 12), ends there; the
// three hash maps before it end at +0x7BB0.
//
// Layout (F1): every member the constructor / destructor and the ported slots touch is named; the
// ranges no ported code touches yet are reserved byte arrays named by their offset (F2..F7 name them
// when they port the functions that use them; plan in VSRO_Analysis work/GPT_tmp/SWorld_portanalysis.md).
// C_ASSERTs pin every member: pack(1) makes every offset depend on the sizes before it.

#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>                          // D3DXVECTOR3 / D3DXMATRIX

#include "BSLib/PoolStl.h"                      // LVector / LList / LHashMap / LString
#include "EngineCommon/InstPool.h"              // CInstPool
#include "EngineCommon/MemPool.h"               // CMemPool
#include "gfx/gfxmainframe/ETime.h"             // CETime
#include "client/SGFXCamera.h"
#include "Landscape/MapEngine/IMAP.h"
#include "Landscape/MapEngine/SRefCache.h"
#include "Landscape/MapEngine/SRefCacheEx.h"
#include "Landscape/MapEngine/SBlockCache.h"
#include "Landscape/MapEngine/SRegionCache.h"
#include "Landscape/MapEngine/SIsBig.h"
#include "Landscape/MapEngine/SMapDungeon.h"
#include "Landscape/MapEngine/SMapObjectSource.h"
#include "Landscape/MapEngine/SLOD.h"
#include "Landscape/MapEngine/SDecalObj2.h"
#include "Landscape/MapEngine/SNamedHashMap.h"
#include "Landscape/MapEngine/SModelNameEntry.h"
#include "Landscape/MapEngine/SEnvironmentGroup.h"
#include "Landscape/MapEngine/SWorldSlotArray.h"
#include "Landscape/MapEngine/SShadowSlot.h"
#include "Landscape/MapEngine/SShadowBatchList.h"
#include "Landscape/MapEngine/SBlockCacheHandle.h"
#include "Landscape/MapEngine/SAtmosphere.h"
#include "Landscape/MapEngine/SObjExtInfo.h"
#include "Landscape/MapEngine/fast_set.h"
#include "Landscape/MapEngine/fast_multi_map.h"
#include "Landscape/MapEngine/SObjectString.h"
#include "Landscape/MapEngine/STileAtlasLayout.h"

class CFrustum;
class IIBStaticW;
class IVBStatic;
class CCompoundObj;
class IDungeonObj;
struct STile2DInfo;
struct SEnvironmentRecord;

#pragma pack(push, 1)

struct SWorld : public IMAP
{
    // The pool tags ("MAP001" .. "MAP005").
    enum
    {
        kPoolBlockCache     = 500,
        kPoolRegionCache    = 50,
        kPoolObject         = 500,
        kOptionCount        = 63,       // the DWORD option table +0x2E50 .. +0x2F4C
        kTerrainTextureCount = 768,
        kShadowSlotCount    = 10,
        kTileAtlasLayoutCount = 18,     // s_aTileAtlasLayout
    };
    static const unsigned __int64 kTagBlockCache    = 0x4D41503030310000ui64;   // "MAP001"
    static const unsigned __int64 kTagRegionCache   = 0x4D41503030320000ui64;   // "MAP002"
    static const unsigned __int64 kTagLargeObject   = 0x4D41503030330000ui64;   // "MAP003"
    static const unsigned __int64 kTagLodObject     = 0x4D41503030340000ui64;   // "MAP004"
    static const unsigned __int64 kTagDecalObject   = 0x4D41503030350000ui64;   // "MAP005"

    // The caches and the names Map.cpp's asserts give them (UnloadWorldCaches 0xA1B390).
    typedef SRefCache<WORD, SRegionCache*>                          RegionCache;    // "m_RegionCache"
    typedef SRefCache<DWORD, SBlockCache*>                          BlockCache;     // "m_BlockCache"
    typedef SRefCacheEx<DWORD, SIsBig*, SMapObjectSource>           ObjectCache;    // "m_Object"
    typedef SRefCacheEx<DWORD, SMapDungeon*, SMapObjectSource>      DungeonCache;   // "m_Dungeon"
    typedef SRefCache<LString, CCompoundObj*>                       ResourceCache;  // "m_sCObj"
    typedef LHashMap<DWORD, SObjExtInfo>::Type                      ObjExtInfoMap;  // "m_sObjExtInfo"

    // The view frustums of the resource manager (LoadEnvironmentAndObjectInfo): FindRegion's field and
    // dungeon ones and two more.
    enum
    {
        FRUSTUM_FIELD   = 0,
        FRUSTUM_DUNGEON = 2,
        kFrustumCount   = 4,
    };

    // 0xA2F370
    SWorld();
    // 0xA30320
    ~SWorld();

    // --- IMAP ---
    virtual bool  PrepareRegionArea(WORD wRegionId, const D3DXVECTOR3* pPosition);          // 0  0xA2ACD0
    virtual bool  SetCurrentRegion(WORD wRegionId);                                         // 1  0xA178B0
    virtual WORD* GetCurrentRegion(WORD* pwRegionOut);                                      // 2  0xA30260
    virtual bool  SetCurrentInterior(int nInteriorIndex);                                   // 3  0x9F6690
    virtual int   UpdateWorld(SGFXCamera* pCamera);                                         // 4  0xA2CF60
    virtual int   Draw(BYTE byPass);                                                        // 5  0xA2DA50
    virtual bool  GetOffsetFromCurrentRegion(WORD wRegionId, D3DXVECTOR3* pOut);            // 6  0x9F7020
    virtual bool  GetRegionOffset(WORD wRegionId, WORD wOriginRegionId, D3DXVECTOR3* pOut); // 7  0x9FC110
    virtual CFrustum* FindRegion(const WORD* pwRegionId);                                   // 8  0x9FB150
    virtual void  SetFileManagers(IFileManager* pMapFM, IFileManager* pDataFM);             // 9  0x9EF420
    virtual void  SetTextureCacheCallbacks(PFN_ACQUIRE_TEXTURE pfnAcquire,
                                           PFN_RELEASE_TEXTURE pfnRelease);                 // 10 0x9EF440
    virtual void  SetControlBinder(PFN_BIND_CONTROL pfnBind);                               // 11 0x9EF460
    virtual void  SetCameraDistanceIndex(fast_multi_map<DWORD, DWORD>* pIndex);             // 12 0x9F66A0
    virtual int   LoadEnvironmentAndObjectInfo();                                           // 13 0xA291A0
    virtual void  ResetWorldCaches();                                                       // 14 0xA26A30
    virtual void  RebuildObjectCacheAssociations();                                         // 15 0xA1B550
    virtual void  UnloadWorldCaches();                                                      // 16 0xA1B390
    virtual void  SetObjectContext(DWORD dwContext);                                        // 17 0xA30280
    virtual DWORD GetObjectContext();                                                       // 18 0xA30290
    virtual float GetTimeOfDay();                                                           // 19 0xA302A0
    virtual void  SetTimeOfDay(float fDayFraction, int nUnused);                            // 20 0x9F6FB0
    virtual void  SetMoonPhase(short nPhase);                                               // 21 0xA302B0
    virtual void  RenderProjectedShadow(IDirect3DTexture9* pTexture, const D3DXVECTOR3* pPosition,
                                        float fSize, float fAngle, D3DCOLOR dwColor, BOOL bOnWater,
                                        const SDecalObj2* pTransform);                      // 22 0x9F42D0
    virtual void  RenderProjectedShadowWithTexture(IDirect3DTexture9* pTexture,
                                                   IDirect3DTexture9* pTexture2,
                                                   const D3DXVECTOR3* pPosition, float fSize,
                                                   float fAngle, D3DCOLOR dwColor, DWORD dwUnused6,
                                                   DWORD dwUnused7, DWORD dwUnused8);       // 23 0x9F4BB0
    virtual void  RenderObjectShadowDecals(const fast_multi_map<DWORD, DWORD>* pObjects);  // 24 0xA182F0
    virtual void  RenderObjectShadowTargets(const fast_multi_map<DWORD, DWORD>* pObjects); // 25 0xA17AB0
    virtual SDecalObj2* CreateProjectedShadow(const LString* pstrTexture, int nLifeTime,
                                              const D3DXVECTOR3* pPosition, float fWidth,
                                              float fHeight, float fAngle, D3DCOLOR dwColor,
                                              DWORD dwParam);                               // 26 0x9F2C20
    virtual IDirect3DTexture9* GetWaterWaveTexture(int nIndex);                             // 27 0xA302C0
    virtual IDirect3DTexture9* GetRainTexture(int nIndex);                                  // 28 0xA302D0
    virtual IDirect3DTexture9* GetSnowTexture(int nIndex);                                  // 29 0xA302E0
    virtual bool  IntersectVisibleWorld(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd,
                                        D3DXVECTOR3* pHit, int nUnused);                    // 30 0xA142B0
    virtual float GetCachedWaterHeightOrDefault(const D3DXVECTOR3* pPosition, float fDefault); // 31 0xA23490
    virtual float GetWaterHeight();                                                         // 32 0xA302F0
    virtual void* GetEnvironmentColorData();                                                // 33 0xA30300
    virtual BOOL  IntersectWorldSegment(const NavPlace* pPlace, D3DXVECTOR3 vOrigin,
                                        D3DXVECTOR3 vDirection, WORD* pwRegionId,
                                        D3DXVECTOR3* pPosition);                            // 34 0xA01310
    virtual int   OnDeviceCreated();                                                        // 35 0x9EFC60 (F6)
    virtual int   OnDeviceDeleted();                                                        // 36 0x9EF470
    virtual int   OnDeviceRestored();                                                       // 37 0x9F0AF0
    virtual int   OnDeviceInvalidated();                                                    // 38 0x9F0BF0
    virtual BOOL  LoadMapInfo();                                                            // 39 0xA0D6E0
    virtual void  SetRenderPhaseCallback(PFN_RENDER_PHASE pfnCallback);                     // 40 0x9F7040
    virtual float GetRegionLightFactor(WORD wRegionId, const Vector3* pPos);                // 41 0xA19430
    virtual SEnvironmentRecord* GetCurrentEnvironment();                                    // 42 0xA30310
    virtual int   SetOption(UINT nOption, int nValue);                                      // 43 0xA194A0
    virtual int   IsOptionEnabled(int nOption);                                             // 44 0x9F7050
    virtual void  RegisterWorldObject(const char* pszCodeName, WORD wRegionId, const Vector3* pPos,
                                      float fAngle, DWORD dwKey);                           // 45 0xA284D0
    virtual void  SetEnvironmentGroupEnabled(BOOL bEnable, DWORD dwKey);                    // 46 0xA28820

    // --- non-virtual members the ported slots call (F2..F7) ---
    // Inline (CreateBlockCache 0xA35C50): the map has region wRegionId (its bit in m_abRegionMap,
    // most significant bit first).
    BOOL IsRegionPresent(WORD wRegionId) const
    {
        return (m_abRegionMap[wRegionId >> 3] & (0x80 >> (wRegionId & 7))) != 0;
    }
    // 0x9F6830 (index PositionToClampedBlockKey; through the inlined wrapper 0x9F6900): the block key
    // (x << 8 | z << 20) of *pPosition (relative to the current field region), clamped to the map.
    DWORD* PositionToClampedBlockKey(DWORD* pdwKey, const D3DXVECTOR3* pPosition);
    // 0x9F6980: the same without the clamp.
    DWORD* PositionToBlockKey(DWORD* pdwKey, const D3DXVECTOR3* pPosition);
    // 0x9F6A10: the field region of *pPosition (relative to the current field region); 0xFFFF off
    // the map.
    WORD  PositionToRegionId(const D3DXVECTOR3* pPosition);

    // 0xA0D1B0 (1313 bytes): the sky, sun, moon, weather and water textures of the map pack
    // (LoadMapInfo).
    void  LoadEnvironmentTextures();
    // 0x9F66B0 (index ReleaseTerrainDeviceResources): every texture LoadEnvironmentTextures loads.
    void  ReleaseEnvironmentTextures();
    // 0xA1B360 (LoadEnvironmentAndObjectInfo): the region, block, object and model caches cleared.
    void  ClearObjectCaches();
    // 0x9FB180 (104 bytes; index BindShadowRenderSurface; Draw): with OPTION_GLOW and m_pScreenTexture the
    // frame is drawn into m_pScreenTexture (the render target saved), else OPTION_GLOW is cleared.
    void  BeginGlowCapture();
    // 0xA26F60 (2321 bytes): the scene (Draw, DrawReflectionTexture): the sky around the eye, the fog,
    // the field or dungeon scene, the grid overlay of the editor views.
    void  DrawWorldScene();
    // 0xA1D790 (3474 bytes; index RenderProjectedShadow; Draw): with OPTION_GLOW, the captured frame
    // darkened and thresholded into a 512x512 glow texture, blurred across and down with tinted taps,
    // then the frame and the glow drawn onto the saved render target.
    void  ApplyGlow();
    // 0xA21280 (3618 bytes): the sun flare (Draw): with the sun high enough and in view, its
    // occlusion sampled at five points, the eased visibility m_fSunFlareAlpha; over 0.1 the 30 lens
    // sprites along the line from the sun through the screen centre.
    void  DrawSunFlare();
    // 0xA1BAF0 (6639 bytes; UpdateWorld): the environment of the nearest visible block sampled at the
    // time of day into the colours / fog / light of the frame, the device light 0 and material set.
    void  UpdateEnvironment();
    // 0xA19160 (359 bytes; DrawOutdoorWorld / DrawWorldScene, F5): the texture stages of the lit
    // passes, the light 0 with the environment's ambient and the fixed direction, set on the device and
    // on the object renderer.
    void  ApplyWorldLight();

    // --- the shadows (DynamicShadow.cpp, F6) ---
    // 0x9EF640 (index FindTerrainCellNeighborhood; free, on g_World): *pdwKey = the block key of *pPos,
    // its block held in *pHandle; with the block, s_adwShadowNeighbourKeys = that key and the three
    // blocks towards the corner nearest *pPos. FALSE when the block is not in the cache.
    BOOL  FindShadowNeighbourhood(DWORD* pdwKey, SBlockCacheHandle* pHandle, const D3DXVECTOR3* pPos);
    // 0x9F0D40 (index GatherTerrainTrianglesForShadow): the terrain cells within fRadius (+1 cell) of
    // vCenter into pMesh: 4 world vertices and 2 triangles each (the diagonal of the checkerboard).
    void  GatherTerrainTriangles(D3DXVECTOR3 vCenter, float fRadius, SDecalObj2* pMesh);
    // 0x9F2F80 (index GatherBatchedTerrainTriangles): the cells within fRadius of (fX, fY, fZ) into
    // s_shadowBatches, seen through the shadow slot's light (s_pmatShadowView / s_pmatShadowViewProj):
    // alpha fading below the light's distance, cells wholly before it dropped.
    void  GatherShadowSlotTriangles(float fX, float fY, float fZ, float fRadius);
    // 0x9F3C10 (index GatherProjectedTerrainTriangles): the cells within fSize (+1 cell) of (fX, fY,
    // fZ) into s_shadowBatches with their texture coordinates through s_pmatShadowViewProj (fAngle is
    // not read).
    void  GatherProjectedTriangles(float fX, float fY, float fZ, float fSize, float fAngle);
    // 0x9F35F0 (index RenderProjectedShadowBatch): the slot's texture on the terrain around its object
    // (100 units), seen from the slot's light (pLightDirection is not read).
    void  RenderShadowSlotDecal(SShadowSlot* pSlot, const D3DXVECTOR3* pLightDirection);

    // DynamicShadow.cpp's statics.
    static SShadowBatchList s_shadowBatches;    // 0xEF1EB0

    // --- the terrain and water draws (F4) ---
    // 0xA1FDB0 (2544 bytes; DrawOutdoorWorld 0xA24E30): with option 19 and m_bTerrainEnabled, the
    // terrain range's blocks: the lighting pass (per tile batch: the layer's alpha atlas over the
    // tile texture), the modulation pass with the region textures (option 56), the far blocks in the
    // fog colour; then the decals of m_listDecals.
    void  RenderTerrainPasses();
    // 0xA18740 / 0xA18B20: the states of the lighting pass and back (EndTerrainLighting uses no member).
    void  BeginTerrainLighting();
    static void EndTerrainLighting();
    // 0xA18D10 / 0xA18F00: the states of the modulation pass and back.
    void  BeginTerrainModulation();
    static void EndTerrainModulation();
    // 0xA19020 / 0xA19120: the states of the fog-colour pass of the far blocks and back.
    void  BeginTerrainColorPass();
    static void EndTerrainColorPass();
    // 0xA2DF70 (5044 bytes; index DrawTerrainPasses; DrawOutdoorWorld): with water in view
    // (m_bWaterVisible) the reflection texture drawn, then the water quads of the object range's
    // blocks: from above, the bump-mapped reflection with the blocks' depth alpha (type 0) and the plain
    // water texture (type 1) (option 52); from below, a tinted quad. The fog range is handed to the
    // object renderer.
    void  DrawWaterSurfaces();
    // 0xA2DC20 (844 bytes; index DrawReflectionTexture): the scene mirrored at fWaterHeight (clip
    // plane on the water) into m_pReflectionTexture, the blocks re-sorted for the mirrored camera.
    void  DrawReflectionTexture(float fWaterHeight);
    // 0xA1EBD0 (4569 bytes; DrawWorldScene, the editor views): over the 32 nearest sorted blocks, the
    // tile cells whose attribute byte meets m_dwTileAttributeMask (bTileAttributes), the steep cells
    // (m_bShowSlopeOverlay) and the cells in the tile range pnSelectMin .. pnSelectMax (both given;
    // tile x, z in the world) as textured quads; with bGrid the vertex rows and columns as lines (a
    // region border in red).
    void  RenderTerrainGridOverlay(bool bGrid, bool bTileAttributes, const int* pnSelectMin,
                                   const int* pnSelectMax);

    // --- the sky (F5) ---
    // 0x9FB1F0 (17 bytes; the sky draws of DrawWorldScene): the current region is a field region.
    BOOL  IsOutdoorRegion() const { return !(m_wCurrentRegion & 0x8000); }
    // 0xA192D0 (index RenderSkyGeometry): in the field, the sky dome (no blending, no texture).
    void  RenderSkyGeometry();
    // 0xA19330 (index RenderCloudGeometry): the cloud plane, blended, in m_fCloudAlpha.
    void  RenderCloudGeometry();
    // 0xA207A0 (1462 bytes): by day (time 0.25 .. 0.875) the sun on its circle (m_vSunPosition), a
    // quad in the sun colour when it projects into the view (m_vSunScreenPosition).
    void  DrawSun();
    // 0xA20D60 (1312 bytes): by night (outside 0.5 .. 0.75) the moon texture of m_wMoonPhase on its
    // own circle (phases 29 and up: no moon).
    void  DrawMoon();

    // --- the scene (F5) ---
    // 0xA24E30 (1930 bytes): the field: the terrain passes, the map objects, the characters of the
    // camera index under the water line, the water (reflection / plain), the queued objects, the
    // entities, then the characters above the water line.
    void  DrawOutdoorWorld();
    // 0xA255C0 (1530 bytes): the current dungeon block and its linked blocks (the block's fog, ambient
    // light and clear colour), its characters lit by the nearest block light, the water; through an
    // entrance the field outside (DrawOutdoorWorld from m_camera2); then the entities.
    void  DrawDungeonWorld();
    // 0xA1E530 (1686 bytes): with option 21, the map objects of the frame (a new
    // m_nTextureLodGeneration marks them drawn): the sorted regions' large objects, then per object-range
    // block (farthest first, horizon-tested only) the near objects and detail objects of the nine
    // nearest, the dungeons and the objects in the view frustum.
    void  RenderVisibleObjects();
    // 0xA1D4E0 (219 bytes): a model at *pPosition: under the water line it goes to the renderer at once,
    // else to the object queue of the pass (FlushGlobalObjectQueue draws it after the water).
    void  QueueVisibleObjectByHeight(const D3DXVECTOR3* pPosition, CCompoundObj* pModel);
    // 0xA185F0 (334 bytes, free in the index): the object queue byQueue (0: the scene, 1: the
    // reflection) drawn by the renderer and emptied.
    static void FlushGlobalObjectQueue(BYTE byQueue);
    // 0xA220B0 (4584 bytes; index DrawEnvironmentObjects): with option 52, the water without the
    // reflection: in the field the blocks' water planes (type 0 through the depth alpha, type 1 the
    // plain texture), in a dungeon the water of the linked blocks, in the animated water texture.
    void  DrawPlainWaterSurfaces();

    // --- the visible blocks (the visibility sets below; F2) ---
    // 0xA2B370 (6937 bytes; UpdateWorld, F3): the blocks of the frame around the eye (fX, fY, fZ): the
    // cells under the view pyramid (and the eye's cell) acquired into the other visible-block buffer
    // with their terrain layer by distance, the ones in the view frustum sorted by distance, their
    // horizon quads tested / drawn (m_visibleSlots), the edge vertices of a block stitched to its
    // neighbours' layers, PrepareVisibleBlocks, the water state, then the last frame's blocks released.
    void  CollectVisibleWorldBlocks(float fX, float fY, float fZ);
    // 0xA2CE90 (the reflection pass 0xA2DC20): the visible blocks in the view frustum sorted again by
    // distance, then PrepareVisibleBlocks.
    void  RebuildVisibleBlockOrder();
    // 0xA2B030 (831 bytes): from the blocks sorted by distance: m_ppSortedBlocks, the terrain and
    // object ranges (m_nTerrainBlocks / m_nObjectBlocks), the regions' textures, the terrain layers of
    // the terrain range, the near objects of the 10 nearest, the dungeons / objects / alpha textures of
    // the object range and the regions' large objects.
    void  PrepareVisibleBlocks();

    // The visibility sets (constant-initialised globals; arenas made by LoadEnvironmentAndObjectInfo).
    static fast_set<DWORD>                      s_setVisibleCells;      // 0xEC54BC cells z | x << 16 under the view pyramid (10000)
    static fast_multi_map<DWORD, SBlockCache*>  s_mapBlocksByDistance;  // 0xEC54E0 squared block distance -> visible block in the frustum (10000)
    static fast_set<DWORD_PTR>                      s_setSortedRegions;     // 0xEC5504 the regions (SRegionCache*) of the sorted blocks (1000)
    static fast_set<WORD>                       s_setTerrainLayerKeys;  // 0xEC5528 SBlockCache::BuildTerrainLayer: the layer's tile sort keys (1024)

    // The alpha atlas layouts of the terrain layers (SBlockCache::BuildTerrainLayer; the layer sizes and
    // the layout by tile count are filled by OnDeviceCreated 0x9EFC60, F6).
    static STileAtlasLayout s_aTileAtlasLayout[kTileAtlasLayoutCount];  // 0xEC5190
    static int s_anTileAtlasLayoutByCount[SLOD::kMaxTiles + 1];       // 0xEF1DE0 (-1 until OnDeviceCreated)
    // 0x011015B8: the place of each vertex of a block's 17x17 grid in the drawing order of the vertex
    // buffers (the top and bottom rows, the left and right columns, then the inner vertices; built by
    // the constructor).
    static WORD s_awGridVertexRemap[17 * 17];
    // 0x01101924: the LOD of the terrain textures (SetOption 5: 2 - option value, at least 0).
    static int s_nTerrainTextureLod;

    // 0x9FE760 (399 bytes; the index files it as the free LoadResourceByExtension, the callers pass
    // g_World in ecx): the model of strName from the resource
    // manager by the name's last letter ('d': a compound, 'r': a resource made into a compound with
    // dwOption, prepared when bPrepare); NULL and a trace "LoadResource(%s) Fail" when it fails.
    CCompoundObj* LoadObjectModel(const LString& strName, DWORD dwOption, DWORD bPrepare);

    // --- the cache callbacks (MapCallBack.cpp; __thiscall on the owner in the original, the rewrite's
    // caches pass the owner explicitly) ---
    static BOOL LoadRegionCache(void* pOwner, const WORD& wRegionId, SRegionCache** ppRegion);          // 0xA361B0
    static void ReleaseRegionCache(void* pOwner, SRegionCache* pRegion);                                // 0xA36BB0
    static BOOL CreateBlockCache(void* pOwner, const DWORD& dwBlockKey, SBlockCache** ppBlock);         // 0xA35C50
    static void ReleaseBlockCache(void* pOwner, SBlockCache* pBlock);                                   // 0xA35390
    static BOOL CreateMapObject(void* pOwner, const SMapObjectSource& source, SIsBig** ppObject);       // 0xA33530
    static void ReleaseMapObject(void* pOwner, SIsBig* pObject);                                        // 0xA31CD0
    static BOOL CreateMapDungeon(void* pOwner, const SMapObjectSource& source, SMapDungeon** ppDungeon); // 0xA335B0
    static void ReleaseMapDungeon(void* pOwner, SMapDungeon* pDungeon);                                 // 0xA306C0
    static BOOL LoadObjectResource(void* pOwner, const LString& strName, CCompoundObj** ppResource);    // 0xA306F0
    static void ReleaseObjectResource(void* pOwner, CCompoundObj* pResource);                           // 0xA30720

    // --- the cache visitors of SetCurrentRegion (the region shift s_vRegionShift) ---
    static void ShiftRegion(SRegionCache* pRegion);     // 0x9FB0B0
    static void ShiftBlock(SBlockCache* pBlock);        // 0xA14070

public:
    // +0x0000 vftable (IMAP)
    CETime                  m_timer;                    // +0x0004 frame rate 10
    BYTE                    m_bDrawing;                 // +0x0068 1 inside Draw
    BYTE                    m_b069;                     // +0x0069
    BYTE                    m_abRegionMap[0x2000];      // +0x006A mapinfo.mfo: the region table
    short                   m_nMapWidth;                // +0x206A mapinfo.mfo (the 12 bytes after the header): regions along x
    short                   m_nMapHeight;               // +0x206C regions along z
    BYTE                    m_abMapInfo206E[8];         // +0x206E
    D3DXVECTOR3             m_vMapMin;                  // +0x2076 LoadEnvironmentAndObjectInfo: x, z = 0 (y not written)
    D3DXVECTOR3             m_vMapMax;                  // +0x2082 x = m_nMapWidth * 1920, z = m_nMapHeight * 1920 (y not written)
    D3DXVECTOR3             m_vSunPosition;             // +0x208E (0, 1, 0); UpdateWorld: 20000 from the origin on the day circle (x, y; the sky colours)
    D3DXVECTOR3             m_vLightDirection;          // +0x209A (0, 1, 0); UpdateWorld: the sun's direction normalized (the moon's, reversed, deep in the night)
    D3DXVECTOR3             m_vEyePosition;             // +0x20A6 UpdateWorld: the eye of the frame (the objects' fade distances)
    SGFXCamera              m_camera;                   // +0x20B2
    SGFXCamera              m_camera2;                  // +0x2206
    SWorldSlotArray         m_visibleSlots;             // +0x235A sized by OnDeviceRestored, zeroed by Draw
    CFrustum*               m_apFrustum[kFrustumCount]; // +0x2366 FindRegion: FRUSTUM_FIELD / FRUSTUM_DUNGEON
    IDungeonObj*            m_pDungeon;                 // +0x2376 the current dungeon region's object (resource manager)
    CCompoundObj*           m_pDungeonModel;            // +0x237A released by UnloadWorldCaches
    WORD                    m_wCurrentRegion;           // +0x237E bit 15: a dungeon region
    WORD                    m_wFieldRegion;             // +0x2380 the last field region SetCurrentRegion entered
    WORD                    m_wCameraRegion;            // +0x2382 the camera block's region (CollectVisibleWorldBlocks)
    BYTE                    m_bTerrainEnabled;          // +0x2384 1: the blocks get vertex buffers and terrain layers, the terrain is drawn
    int                     m_nCurrentInterior;         // +0x2385 SetCurrentInterior
    BYTE                    m_b2389;                    // +0x2389
    BYTE                    m_b238A;                    // +0x238A 1
    BYTE                    m_bL8TextureSupported;     // +0x238B OnDeviceRestored: a 17x17 D3DFMT_L8 texture could be made
    BYTE                    m_b238C;                    // +0x238C 1
    WORD                    m_w238D;                    // +0x238D
    RegionCache             m_regionCache;              // +0x238F region -> SRegionCache (keeps none retired)
    BlockCache              m_blockCache;               // +0x23B7 block -> SBlockCache (SetOption 8: 800 .. 2048 retired)
    ObjectCache             m_objectCache;              // +0x23DF the regions' map objects by key (256 retired)
    DungeonCache            m_dungeonCache;             // +0x240B the dungeons placed on the map by key (64 retired)
    ResourceCache           m_resourceCache;            // +0x2437 name -> resource (256 retired)
    CInstPool<kTagBlockCache, SBlockCache, kPoolBlockCache, 1>    m_blockCachePool;   // +0x245F
    CInstPool<kTagRegionCache, SRegionCache, kPoolRegionCache, 1> m_regionCachePool;  // +0x24BB
    CInstPool<kTagLargeObject, SIsBig, kPoolObject, 1>            m_largeObjectPool;  // +0x2517
    CMemPool<kTagLodObject, SLOD, kPoolObject, 1>                 m_lodObjectPool;    // +0x2573
    CMemPool<kTagDecalObject, SDecalObj2, kPoolObject, 1>         m_decalObjectPool;  // +0x25C7
    BYTE                    m_b261B;                    // +0x261B
    ObjExtInfoMap           m_mapObjExtInfo;            // +0x261C "m_sObjExtInfo" (objext.ifo): placement key -> block name
    SNamedHashMap<DWORD, SObjectString> m_named2644;    // +0x2644 "m_sObjString" (objectstring.ifo): the line's key -> its values
    BYTE                    m_ab2689[0xE];              // +0x2689
    D3DXVECTOR3             m_vFocusPosition;           // +0x2697 UpdateWorld: the camera's focus point (the field's visible blocks are collected around it)
    float                   m_fTimeOfDay;               // +0x26A3 fraction of the day (0.5)
    float                   m_fSolarTime;               // +0x26A7 UpdateWorld: m_fTimeOfDay less a quarter day (0 .. 1; over 0.5 is night)
    int                     m_nSortedBlocks;            // +0x26AB entries of m_ppSortedBlocks
    int                     m_nVisibleBlocks;           // +0x26AF entries of m_ppVisibleBlocks
    DWORD                   m_dw26B3;                   // +0x26B3 cleared by CollectVisibleWorldBlocks
    SShadowSlot*            m_pShadowSlots;             // +0x26B7 kShadowSlotCount slots (OnDeviceCreated)
    BOOL                    m_bEyeBelowWater;           // +0x26BB CollectVisibleWorldBlocks: the eye under the water line (+0.5) of a camera block with water
    BOOL                    m_bWaterVisible;            // +0x26BF CollectVisibleWorldBlocks: water reflection on (option 6) and a terrain block has water
    BYTE                    m_bReflectionPass;          // +0x26C3 1 while DrawReflectionTexture draws the mirrored scene (Draw clears it): no sun flare, no render-phase callbacks, no grid overlay
    float                   m_fWaterHeight;             // +0x26C4
    BYTE                    m_ab26C8[8];                // +0x26C8
    DWORD                   m_nUpdateCount;             // +0x26D0 UpdateWorld counts up
    DWORD                   m_dwTileAttributeMask;      // +0x26D4 0; RenderTerrainGridOverlay: the tile attribute bits shown (low byte)
    DWORD                   m_bShowSlopeOverlay;        // +0x26D8 0; RenderTerrainGridOverlay: the steep tile cells shown
    BYTE                    m_ab26DC[5];                // +0x26DC
    DWORD                   m_bFogEnabled;              // +0x26E1 1; DrawWaterSurfaces: the fog range of the frame, else 10000 .. 10000
    DWORD                   m_dw26E5;                   // +0x26E5 1
    D3DXMATRIX              m_matTerrainWorld;          // +0x26E9 identity; the terrain draws set its translation to each block's corner
    float                   m_fViewDistance;            // +0x2729 SetOption 8: 1500 .. 5500 (3500)
    LVector<SModelNameEntry>::Type m_vecModelNames;     // +0x272D "m_sObjectInfo" (object.ifo) and RegisterWorldObject's names (room for 4096)
    BYTE                    m_b273D;                    // +0x273D
    LVector<STile2DInfo*>::Type m_vecTile2DInfo;        // +0x273E "m_s2DTileInfo" (tile2d.ifo); one per m_apTerrainTexture entry
    BYTE                    m_b274E;                    // +0x274E 1: tile2d.ifo is the "1000" format (no texture column; set per line)
    LHashMap<DWORD, DWORD>::Type m_mapTileTextureRefs;  // +0x274F "m_s2DTileCache": tile -> the terrain layers using its m_apTerrainTexture
    LList<SDecalObj2*>::Type m_listDecals;              // +0x2777 m_decalObjectPool's decals in use
    SBlockCache**           m_ppSortedBlocks;           // +0x2783 16 KB, zeroed (constructor): the visible blocks nearest first
    SBlockCache**           m_ppVisibleBlocks;          // +0x2787 one of m_apVisibleBlockBuffer: the visible blocks
    SBlockCache**           m_apVisibleBlockBuffer[2];  // +0x278B 16 KB each: m_ppVisibleBlocks alternates between them (CollectVisibleWorldBlocks)
    SBlockCache**           m_ppReflectionBlocks;       // +0x2793 16 KB, zeroed (constructor): m_ppSortedBlocks while DrawReflectionTexture re-sorts the blocks
    BYTE                    m_ab2797[0x10];             // +0x2797
    D3DMULTISAMPLE_TYPE     m_multiSampleType;          // +0x27A7 of the reflection depth-stencil surface
    BYTE                    m_ab27AB[0xC];              // +0x27AB
    IDirect3DTexture9*      m_pShadowMapTexture;        // +0x27B7 96x96 (SetOption 2 = 2)
    IDirect3DTexture9*      m_pReflectionTexture;       // +0x27BB 512x512 render target (SetOption 6)
    IDirect3DSurface9*      m_pReflectionDepth;         // +0x27BF 512x512 depth-stencil (SetOption 6)
    IDirect3DTexture9*      m_pScreenTexture;           // +0x27C3 back-buffer sized render target (SetOption 1)
    IDirect3DTexture9*      m_pGlowTexture1;            // +0x27C7 512x512 render target (SetOption 1)
    IDirect3DTexture9*      m_pGlowTexture2;            // +0x27CB 512x512 render target (SetOption 1)
    IDirect3DSurface9*      m_pSavedRenderTarget;       // +0x27CF BeginGlowCapture: the frame's render target while the scene goes to m_pScreenTexture (ApplyGlow sets it back)
    IDirect3DSurface9*      m_pScreenSurface;           // +0x27D3 BeginGlowCapture: level 0 of m_pScreenTexture (released by ApplyGlow)
    BYTE                    m_ab27D7[4];                // +0x27D7
    // The environment textures of the map pack (LoadEnvironmentTextures / ReleaseEnvironmentTextures).
    IDirect3DTexture9*      m_pSkyGlowTexture;          // +0x27DB skybox\glow.ddj
    IDirect3DTexture9*      m_pCloudTexture;            // +0x27DF skybox\cloud1.ddj
    DWORD                   m_adw27E3[4];               // +0x27E3 zeroed (constructor)
    IDirect3DTexture9*      m_apWaterTexture[30];       // +0x27F3 water\water101 .. 130.ddj
    DWORD                   m_adw286B[15];              // +0x286B zeroed (constructor)
    IDirect3DTexture9*      m_pWaterTexture2;           // +0x28A7 water\water201.ddj
    DWORD                   m_adw28AB[44];              // +0x28AB zeroed (constructor)
    IDirect3DTexture9*      m_apWaterWaveTexture[3];    // +0x295B water\wave1 .. 3.ddj
    IDirect3DTexture9*      m_apRainTexture[3];         // +0x2967 weather\rain1 .. 3.ddj
    IDirect3DTexture9*      m_apSnowTexture[2];         // +0x2973 weather\snow1 .. 2.ddj
    IDirect3DTexture9*      m_apLensTexture[8];         // +0x297B sun\lens1 .. 8.ddj
    IDirect3DTexture9*      m_apMoonTexture[30];        // +0x299B sun\moon01 .. 30.ddj
    IDirect3DTexture9*      m_apAttributeTexture[10];   // +0x2A13 weather\attrib01 .. 03.ddj (10 released): RenderTerrainGridOverlay's attribute / slope / selection quads
    BYTE                    m_ab2A3B[4];                // +0x2A3B
    IDirect3DTexture9*      m_pShadowSphereTexture;     // +0x2A3F skybox\shadowsphere.ddj
    SAtmosphere             m_atmosphere;               // +0x2A43 the sky (0x1C0)
    BYTE                    m_ab2C03[0xD];              // +0x2C03 (no reader found)
    D3DXMATRIX              m_matTextureRotation;       // +0x2C10 identity; UpdateWorld: _11 _12 / _21 _22 the rotation by 4.5 rad per second of the frame clock, scaled 0.04 (F4 / F5 read it)
    D3DXMATRIX              m_amatTextureScale[8];      // +0x2C50 xy scale 1, 0.5, 0.25, 2, 4; the rest 0
    DWORD                   m_adwOption[kOptionCount];  // +0x2E50 SetOption / IsOptionEnabled
    IIBStaticW*             m_apIndexBuffer[4];         // +0x2F4C by terrain layer: the whole grid's triangles (resource manager; F6)
    DWORD                   m_anIndexTriangles[4];      // +0x2F5C the triangles of m_apIndexBuffer
    IVBStatic*              m_apCellTexCoordBuffer[6][6]; // +0x2F6C [cell z][cell x]: the block's texture coordinates in the region texture (8-byte vertices; F6)
    IVBStatic*              m_apTileTexCoordBuffer[4][18][49]; // +0x2FFC [layer][atlas layout][tile]: the texture coordinates of the tile's atlas cell (16-byte vertices; F6)
    DWORD                   m_dwIntersectStamp;         // +0x671C IntersectVisibleWorld counts it up per call; SIsBig::dwIntersectStamp marks the objects tested in that call
    DWORD                   m_nTextureLodGeneration;    // +0x6720 SetOption 14 and every field-region change (SetCurrentRegion) count up; the objects compare it (SMapObjectFade::dwGeneration: the region shift, the fade's 50-generation keep)
    int                     m_nTerrainBlocks;           // +0x6724 PrepareVisibleBlocks: the sorted blocks within m_fFogEnd + 1280 (their terrain layers built)
    int                     m_nObjectBlocks;            // +0x6728 PrepareVisibleBlocks: the sorted blocks within s_fObjectViewDistance + 320 (their objects prepared)
    int                     m_nLoadedObjectModels;      // +0x672C SIsBig models loaded (ReleaseMapObject counts down)
    IDirect3DVertexDeclaration9* m_pTerrainLightingDeclaration;   // +0x6730 the lighting pass's streams (F6; released by OnDeviceDeleted)
    IDirect3DVertexDeclaration9* m_pTerrainModulationDeclaration; // +0x6734 the modulation pass's streams
    IDirect3DVertexDeclaration9* m_pSkyVertexDeclaration; // +0x6738 (made by F6; SAtmosphere::RenderSky reads it as the global 0x01108088)
    D3DXVECTOR3             m_vSunScreenPosition;       // +0x673C DrawSun: the sun's screen position (x, y in pixels, z depth) when it is in view
    BYTE                    m_ab6748[0x18];             // +0x6748
    BYTE                    m_bSunVisible;              // +0x6760 DrawSun clears it when the sun is out of view (no writer of 1 found)
    BYTE                    m_ab6761[3];                // +0x6761
    float                   m_fSunFlareAlpha;           // +0x6764 0; DrawSunFlare: the flare's eased visibility (drawn over 0.1)
    float                   m_af6768[4];                // +0x6768 0
    WORD                    m_wMoonPhase;               // +0x6778 15
    D3DLIGHT9               m_light;                    // +0x677A zeroed (constructor); UpdateEnvironment: the device light 0 (directional)
    DWORD                   m_dwFogColor;               // +0x67E2 DrawWorldScene (F5): m_vFogColor as a D3DCOLOR; SAtmosphere::UpdateSkyColors
    DWORD                   m_dwFogColorSqrt;           // +0x67E6 DrawWorldScene: m_vFogColorSqrt as a D3DCOLOR, the fog colour of the frame
    SNamedHashMap<WORD, SEnvironmentRecord*> m_named67EA; // +0x67EA "m_cEnvironmentList" (environment.ifo): id -> record
    // The environment of the frame (UpdateEnvironment: the current environment record's tracks sampled
    // at m_fTimeOfDay; the colours clamped to 0 .. 1). The names follow what reads them.
    D3DXVECTOR3             m_vSunColor;                // +0x682F trackSunColor; the sun / moon draws (DrawWorldScene's texture factor before them, 0xA207A0)
    D3DXVECTOR3             m_vSkyTopColor;             // +0x683B trackSkyTopColor; the sky dome's colour up high (UpdateSkyColors), the material's emissive
    D3DXVECTOR3             m_vLightDiffuse;            // +0x6847 trackLightDiffuse; the light's / material's diffuse
    D3DXVECTOR3             m_vLightAmbient;            // +0x6853 trackLightAmbient; the light's / material's ambient (GetEnvironmentColorData)
    D3DXVECTOR3             m_vSunGlowColor;            // +0x685F trackSunGlowColor; the sky dome's colour at the sun (UpdateSkyColors)
    D3DXVECTOR3             m_vTerrainColor;            // +0x686B trackTerrainColor; the terrain lighting passes, DrawWorldScene's material
    D3DXVECTOR3             m_vSkyHorizonColor;         // +0x6877 trackSkyHorizonColor; the sky dome's colour at the horizon (UpdateSkyColors)
    D3DXVECTOR3             m_vTerrainColor2;           // +0x6883 trackTerrainColor2; the terrain lighting passes
    D3DXVECTOR3             m_vObjectColor;             // +0x688F trackObjectColor; DrawEnvironmentObjects, the terrain passes
    float                   m_fSunGlowSize;             // +0x689B 0; trackSunGlowSize (-1 .. 1 made 0 .. 1): the sun glow reaches 80000 * it (UpdateSkyColors)
    float                   m_fSkyGradient;             // +0x689F 1; 1 - trackSkyGradient (clamped -1 .. 1): the height scale of the sky dome's gradient
    D3DXVECTOR3             m_vFogColor;                // +0x68A3 trackFogColor; DrawWorldScene packs it into m_dwFogColor
    float                   m_fFogStart;                // +0x68AF 0; trackFogStart * the object view distance
    float                   m_fFogEnd;                  // +0x68B3 0; trackFogEnd * the object view distance; PrepareVisibleBlocks adds 1280 for the terrain range
    D3DXVECTOR3             m_vFogColorSqrt;            // +0x68B7 the square roots of m_vFogColor (DrawWorldScene)
    float                   m_fLightScale;              // +0x68C3 0.8 with OPTION_GLOW, else 0.6: the light's diffuse / ambient scale
    float                   m_fCloudAlpha;              // +0x68C7 trackCloudAlpha (-1 .. 1 made 0 .. 1); the clouds' alpha (RenderClouds)
    float                   m_fStarIntensity;           // +0x68CB -1; trackStarIntensity; SAtmosphere::SetStarIntensity (the stars show over 0)
    DWORD                   m_dwObjectContext;          // +0x68CF 1
    BYTE                    m_ab68D3[0xC];              // +0x68D3
    IDirect3DTexture9*      m_pWaterBumpTexture;        // +0x68DF SetOption 6 (InitializeWaterBumpTexture)
    DWORD                   m_adwGlowBlurAlpha[2][5];   // +0x68E3 ApplyGlow's alpha (texture factor) of the [horizontal / vertical] blur taps: 0x50, 0x46, 0x32, 0x28, 0x14 << 24 (the centre and two side taps used)
    BYTE                    m_byGlowBlurStep;           // +0x690B 13: ApplyGlow's blur taps sit (n * it) / 5 texels apart
    BYTE                    m_byGlowAlpha;              // +0x690C 0xC6: the glow's alpha over the frame
    BYTE                    m_byGlowBlendFactor;        // +0x690D 0xC0: the frame's grey blend factor under the glow
    BYTE                    m_byGlowBrightness;         // +0x690E 0x80: the grey the frame is modulated with into the glow texture
    BYTE                    m_byGlowThreshold;          // +0x690F 40: the grey subtracted before the blur (only the bright parts glow)
    int                     m_nCameraBlockX;            // +0x6910 the eye's block (CollectVisibleWorldBlocks)
    int                     m_nCameraBlockZ;            // +0x6914
    IDirect3DTexture9*      m_apTerrainTexture[kTerrainTextureCount]; // +0x6918 (SetOption 5: their LOD)
    D3DGAMMARAMP            m_gammaRamp;                // +0x7518 SetOption 0
    DWORD                   m_dwResourceModelOption;    // +0x7B18 LoadObjectResource's dwOption (0)
    DWORD                   m_bResourceModelPrepare;    // +0x7B1C LoadObjectResource's bPrepare (1)
    IFileManager*           m_pMapFM;                   // +0x7B20 SetFileManagers (Map.pk2)
    IFileManager*           m_pDataFM;                  // +0x7B24 SetFileManagers (Data.pk2)
    SEnvironmentRecord*     m_pEnvironment;             // +0x7B28 UpdateEnvironment: the record of the nearest sorted block's environment (NULL: none); GetCurrentEnvironment
    PFN_ACQUIRE_TEXTURE     m_pfnAcquireTexture;        // +0x7B2C
    PFN_RELEASE_TEXTURE     m_pfnReleaseTexture;        // +0x7B30
    PFN_BIND_CONTROL        m_pfnBindControl;           // +0x7B34
    LHashMap<LString, DWORD>::Type m_mapTile2DTextures; // +0x7B38 tile2d.ifo's texture names (cleared by LoadEnvironmentAndObjectInfo)
    LHashMap<DWORD, SEnvironmentGroup*>::Type m_mapEnvironmentGroups; // +0x7B60 region -> placed objects
    LHashMap<DWORD, DWORD>::Type m_mapPersistentObjects; // +0x7B88 object cache keys held across RebuildObjectCacheAssociations
    fast_multi_map<DWORD, DWORD>* m_pCameraDistanceIndex; // +0x7BB0 SetCameraDistanceIndex (CGame's render phase 2: g_distanceToCameraIndex; NULL: none): the characters the scene draws, farthest first
};

#pragma pack(pop)

C_ASSERT(FIELD_OFFSET(SWorld, m_timer)                  == 0x0004);
C_ASSERT(FIELD_OFFSET(SWorld, m_bDrawing)               == 0x0068);
C_ASSERT(FIELD_OFFSET(SWorld, m_b069)                   == 0x0069);
C_ASSERT(FIELD_OFFSET(SWorld, m_abRegionMap)            == 0x006A);
C_ASSERT(FIELD_OFFSET(SWorld, m_nMapWidth)              == 0x206A);
C_ASSERT(FIELD_OFFSET(SWorld, m_nMapHeight)             == 0x206C);
C_ASSERT(FIELD_OFFSET(SWorld, m_abMapInfo206E)          == 0x206E);
C_ASSERT(FIELD_OFFSET(SWorld, m_vMapMin)                == 0x2076);
C_ASSERT(FIELD_OFFSET(SWorld, m_vMapMax)                == 0x2082);
C_ASSERT(FIELD_OFFSET(SWorld, m_vSunPosition)           == 0x208E);
C_ASSERT(FIELD_OFFSET(SWorld, m_vLightDirection)        == 0x209A);
C_ASSERT(FIELD_OFFSET(SWorld, m_vEyePosition)           == 0x20A6);
C_ASSERT(FIELD_OFFSET(SWorld, m_camera)                 == 0x20B2);
C_ASSERT(FIELD_OFFSET(SWorld, m_camera2)                == 0x2206);
C_ASSERT(FIELD_OFFSET(SWorld, m_visibleSlots)           == 0x235A);
C_ASSERT(FIELD_OFFSET(SWorld, m_apFrustum)              == 0x2366);
C_ASSERT(FIELD_OFFSET(SWorld, m_pDungeon)               == 0x2376);
C_ASSERT(FIELD_OFFSET(SWorld, m_pDungeonModel)          == 0x237A);
C_ASSERT(FIELD_OFFSET(SWorld, m_wCurrentRegion)         == 0x237E);
C_ASSERT(FIELD_OFFSET(SWorld, m_wFieldRegion)           == 0x2380);
C_ASSERT(FIELD_OFFSET(SWorld, m_wCameraRegion)          == 0x2382);
C_ASSERT(FIELD_OFFSET(SWorld, m_bTerrainEnabled)        == 0x2384);
C_ASSERT(FIELD_OFFSET(SWorld, m_nCurrentInterior)       == 0x2385);
C_ASSERT(FIELD_OFFSET(SWorld, m_b2389)                  == 0x2389);
C_ASSERT(FIELD_OFFSET(SWorld, m_b238A)                  == 0x238A);
C_ASSERT(FIELD_OFFSET(SWorld, m_bL8TextureSupported)    == 0x238B);
C_ASSERT(FIELD_OFFSET(SWorld, m_b238C)                  == 0x238C);
C_ASSERT(FIELD_OFFSET(SWorld, m_w238D)                  == 0x238D);
C_ASSERT(FIELD_OFFSET(SWorld, m_regionCache)            == 0x238F);
C_ASSERT(FIELD_OFFSET(SWorld, m_blockCache)             == 0x23B7);
C_ASSERT(FIELD_OFFSET(SWorld, m_objectCache)            == 0x23DF);
C_ASSERT(FIELD_OFFSET(SWorld, m_dungeonCache)           == 0x240B);
C_ASSERT(FIELD_OFFSET(SWorld, m_resourceCache)          == 0x2437);
C_ASSERT(FIELD_OFFSET(SWorld, m_blockCachePool)         == 0x245F);
C_ASSERT(FIELD_OFFSET(SWorld, m_regionCachePool)        == 0x24BB);
C_ASSERT(FIELD_OFFSET(SWorld, m_largeObjectPool)        == 0x2517);
C_ASSERT(FIELD_OFFSET(SWorld, m_lodObjectPool)          == 0x2573);
C_ASSERT(FIELD_OFFSET(SWorld, m_decalObjectPool)        == 0x25C7);
C_ASSERT(FIELD_OFFSET(SWorld, m_b261B)                  == 0x261B);
C_ASSERT(FIELD_OFFSET(SWorld, m_mapObjExtInfo)          == 0x261C);
C_ASSERT(FIELD_OFFSET(SWorld, m_named2644)              == 0x2644);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab2689)                 == 0x2689);
C_ASSERT(FIELD_OFFSET(SWorld, m_vFocusPosition)         == 0x2697);
C_ASSERT(FIELD_OFFSET(SWorld, m_fTimeOfDay)             == 0x26A3);
C_ASSERT(FIELD_OFFSET(SWorld, m_fSolarTime)             == 0x26A7);
C_ASSERT(FIELD_OFFSET(SWorld, m_nSortedBlocks)          == 0x26AB);
C_ASSERT(FIELD_OFFSET(SWorld, m_nVisibleBlocks)         == 0x26AF);
C_ASSERT(FIELD_OFFSET(SWorld, m_dw26B3)                 == 0x26B3);
C_ASSERT(FIELD_OFFSET(SWorld, m_pShadowSlots)           == 0x26B7);
C_ASSERT(FIELD_OFFSET(SWorld, m_bEyeBelowWater)         == 0x26BB);
C_ASSERT(FIELD_OFFSET(SWorld, m_bWaterVisible)          == 0x26BF);
C_ASSERT(FIELD_OFFSET(SWorld, m_bReflectionPass)        == 0x26C3);
C_ASSERT(FIELD_OFFSET(SWorld, m_fWaterHeight)           == 0x26C4);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab26C8)                 == 0x26C8);
C_ASSERT(FIELD_OFFSET(SWorld, m_nUpdateCount)           == 0x26D0);
C_ASSERT(FIELD_OFFSET(SWorld, m_dwTileAttributeMask)    == 0x26D4);
C_ASSERT(FIELD_OFFSET(SWorld, m_bShowSlopeOverlay)      == 0x26D8);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab26DC)                 == 0x26DC);
C_ASSERT(FIELD_OFFSET(SWorld, m_bFogEnabled)            == 0x26E1);
C_ASSERT(FIELD_OFFSET(SWorld, m_dw26E5)                 == 0x26E5);
C_ASSERT(FIELD_OFFSET(SWorld, m_matTerrainWorld)        == 0x26E9);
C_ASSERT(FIELD_OFFSET(SWorld, m_fViewDistance)          == 0x2729);
C_ASSERT(FIELD_OFFSET(SWorld, m_vecModelNames)          == 0x272D);
C_ASSERT(FIELD_OFFSET(SWorld, m_b273D)                  == 0x273D);
C_ASSERT(FIELD_OFFSET(SWorld, m_vecTile2DInfo)          == 0x273E);
C_ASSERT(FIELD_OFFSET(SWorld, m_b274E)                  == 0x274E);
C_ASSERT(FIELD_OFFSET(SWorld, m_mapTileTextureRefs)     == 0x274F);
C_ASSERT(FIELD_OFFSET(SWorld, m_listDecals)             == 0x2777);
C_ASSERT(FIELD_OFFSET(SWorld, m_ppSortedBlocks)         == 0x2783);
C_ASSERT(FIELD_OFFSET(SWorld, m_ppVisibleBlocks)        == 0x2787);
C_ASSERT(FIELD_OFFSET(SWorld, m_apVisibleBlockBuffer)   == 0x278B);
C_ASSERT(FIELD_OFFSET(SWorld, m_ppReflectionBlocks)     == 0x2793);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab2797)                 == 0x2797);
C_ASSERT(FIELD_OFFSET(SWorld, m_multiSampleType)        == 0x27A7);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab27AB)                 == 0x27AB);
C_ASSERT(FIELD_OFFSET(SWorld, m_pShadowMapTexture)      == 0x27B7);
C_ASSERT(FIELD_OFFSET(SWorld, m_pReflectionTexture)     == 0x27BB);
C_ASSERT(FIELD_OFFSET(SWorld, m_pReflectionDepth)       == 0x27BF);
C_ASSERT(FIELD_OFFSET(SWorld, m_pScreenTexture)         == 0x27C3);
C_ASSERT(FIELD_OFFSET(SWorld, m_pGlowTexture1)          == 0x27C7);
C_ASSERT(FIELD_OFFSET(SWorld, m_pGlowTexture2)          == 0x27CB);
C_ASSERT(FIELD_OFFSET(SWorld, m_pSavedRenderTarget)     == 0x27CF);
C_ASSERT(FIELD_OFFSET(SWorld, m_pScreenSurface)         == 0x27D3);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab27D7)                 == 0x27D7);
C_ASSERT(FIELD_OFFSET(SWorld, m_pSkyGlowTexture)        == 0x27DB);
C_ASSERT(FIELD_OFFSET(SWorld, m_pCloudTexture)          == 0x27DF);
C_ASSERT(FIELD_OFFSET(SWorld, m_adw27E3)                == 0x27E3);
C_ASSERT(FIELD_OFFSET(SWorld, m_apWaterTexture)         == 0x27F3);
C_ASSERT(FIELD_OFFSET(SWorld, m_adw286B)                == 0x286B);
C_ASSERT(FIELD_OFFSET(SWorld, m_pWaterTexture2)         == 0x28A7);
C_ASSERT(FIELD_OFFSET(SWorld, m_adw28AB)                == 0x28AB);
C_ASSERT(FIELD_OFFSET(SWorld, m_apWaterWaveTexture)     == 0x295B);
C_ASSERT(FIELD_OFFSET(SWorld, m_apRainTexture)          == 0x2967);
C_ASSERT(FIELD_OFFSET(SWorld, m_apSnowTexture)          == 0x2973);
C_ASSERT(FIELD_OFFSET(SWorld, m_apLensTexture)          == 0x297B);
C_ASSERT(FIELD_OFFSET(SWorld, m_apMoonTexture)          == 0x299B);
C_ASSERT(FIELD_OFFSET(SWorld, m_apAttributeTexture)     == 0x2A13);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab2A3B)                 == 0x2A3B);
C_ASSERT(FIELD_OFFSET(SWorld, m_pShadowSphereTexture)   == 0x2A3F);
C_ASSERT(FIELD_OFFSET(SWorld, m_atmosphere)             == 0x2A43);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab2C03)                 == 0x2C03);
C_ASSERT(FIELD_OFFSET(SWorld, m_matTextureRotation)     == 0x2C10);
C_ASSERT(FIELD_OFFSET(SWorld, m_amatTextureScale)       == 0x2C50);
C_ASSERT(FIELD_OFFSET(SWorld, m_adwOption)              == 0x2E50);
C_ASSERT(FIELD_OFFSET(SWorld, m_apIndexBuffer)          == 0x2F4C);
C_ASSERT(FIELD_OFFSET(SWorld, m_anIndexTriangles)       == 0x2F5C);
C_ASSERT(FIELD_OFFSET(SWorld, m_apCellTexCoordBuffer)   == 0x2F6C);
C_ASSERT(FIELD_OFFSET(SWorld, m_apTileTexCoordBuffer)   == 0x2FFC);
C_ASSERT(FIELD_OFFSET(SWorld, m_dwIntersectStamp)       == 0x671C);
C_ASSERT(FIELD_OFFSET(SWorld, m_nTextureLodGeneration)  == 0x6720);
C_ASSERT(FIELD_OFFSET(SWorld, m_nTerrainBlocks)         == 0x6724);
C_ASSERT(FIELD_OFFSET(SWorld, m_nObjectBlocks)          == 0x6728);
C_ASSERT(FIELD_OFFSET(SWorld, m_nLoadedObjectModels)    == 0x672C);
C_ASSERT(FIELD_OFFSET(SWorld, m_pTerrainLightingDeclaration)   == 0x6730);
C_ASSERT(FIELD_OFFSET(SWorld, m_pTerrainModulationDeclaration) == 0x6734);
C_ASSERT(FIELD_OFFSET(SWorld, m_pSkyVertexDeclaration) == 0x6738);
C_ASSERT(FIELD_OFFSET(SWorld, m_vSunScreenPosition)     == 0x673C);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab6748)                 == 0x6748);
C_ASSERT(FIELD_OFFSET(SWorld, m_bSunVisible)            == 0x6760);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab6761)                 == 0x6761);
C_ASSERT(FIELD_OFFSET(SWorld, m_fSunFlareAlpha)         == 0x6764);
C_ASSERT(FIELD_OFFSET(SWorld, m_af6768)                 == 0x6768);
C_ASSERT(FIELD_OFFSET(SWorld, m_wMoonPhase)             == 0x6778);
C_ASSERT(FIELD_OFFSET(SWorld, m_light)                  == 0x677A);
C_ASSERT(FIELD_OFFSET(SWorld, m_dwFogColor)             == 0x67E2);
C_ASSERT(FIELD_OFFSET(SWorld, m_dwFogColorSqrt)         == 0x67E6);
C_ASSERT(FIELD_OFFSET(SWorld, m_named67EA)              == 0x67EA);
C_ASSERT(FIELD_OFFSET(SWorld, m_vSunColor)              == 0x682F);
C_ASSERT(FIELD_OFFSET(SWorld, m_vSkyTopColor)           == 0x683B);
C_ASSERT(FIELD_OFFSET(SWorld, m_vLightDiffuse)          == 0x6847);
C_ASSERT(FIELD_OFFSET(SWorld, m_vLightAmbient)          == 0x6853);
C_ASSERT(FIELD_OFFSET(SWorld, m_vSunGlowColor)          == 0x685F);
C_ASSERT(FIELD_OFFSET(SWorld, m_vTerrainColor)          == 0x686B);
C_ASSERT(FIELD_OFFSET(SWorld, m_vSkyHorizonColor)       == 0x6877);
C_ASSERT(FIELD_OFFSET(SWorld, m_vTerrainColor2)         == 0x6883);
C_ASSERT(FIELD_OFFSET(SWorld, m_vObjectColor)           == 0x688F);
C_ASSERT(FIELD_OFFSET(SWorld, m_fSunGlowSize)           == 0x689B);
C_ASSERT(FIELD_OFFSET(SWorld, m_fSkyGradient)           == 0x689F);
C_ASSERT(FIELD_OFFSET(SWorld, m_vFogColor)              == 0x68A3);
C_ASSERT(FIELD_OFFSET(SWorld, m_fFogStart)              == 0x68AF);
C_ASSERT(FIELD_OFFSET(SWorld, m_fFogEnd)                == 0x68B3);
C_ASSERT(FIELD_OFFSET(SWorld, m_vFogColorSqrt)          == 0x68B7);
C_ASSERT(FIELD_OFFSET(SWorld, m_fLightScale)            == 0x68C3);
C_ASSERT(FIELD_OFFSET(SWorld, m_fCloudAlpha)            == 0x68C7);
C_ASSERT(FIELD_OFFSET(SWorld, m_fStarIntensity)         == 0x68CB);
C_ASSERT(FIELD_OFFSET(SWorld, m_dwObjectContext)        == 0x68CF);
C_ASSERT(FIELD_OFFSET(SWorld, m_ab68D3)                 == 0x68D3);
C_ASSERT(FIELD_OFFSET(SWorld, m_pWaterBumpTexture)      == 0x68DF);
C_ASSERT(FIELD_OFFSET(SWorld, m_adwGlowBlurAlpha)       == 0x68E3);
C_ASSERT(FIELD_OFFSET(SWorld, m_byGlowBlurStep)         == 0x690B);
C_ASSERT(FIELD_OFFSET(SWorld, m_byGlowAlpha)            == 0x690C);
C_ASSERT(FIELD_OFFSET(SWorld, m_byGlowBlendFactor)      == 0x690D);
C_ASSERT(FIELD_OFFSET(SWorld, m_byGlowBrightness)       == 0x690E);
C_ASSERT(FIELD_OFFSET(SWorld, m_byGlowThreshold)        == 0x690F);
C_ASSERT(FIELD_OFFSET(SWorld, m_nCameraBlockX)          == 0x6910);
C_ASSERT(FIELD_OFFSET(SWorld, m_nCameraBlockZ)          == 0x6914);
C_ASSERT(FIELD_OFFSET(SWorld, m_apTerrainTexture)       == 0x6918);
C_ASSERT(FIELD_OFFSET(SWorld, m_gammaRamp)              == 0x7518);
C_ASSERT(FIELD_OFFSET(SWorld, m_dwResourceModelOption)  == 0x7B18);
C_ASSERT(FIELD_OFFSET(SWorld, m_bResourceModelPrepare)  == 0x7B1C);
C_ASSERT(FIELD_OFFSET(SWorld, m_pMapFM)                 == 0x7B20);
C_ASSERT(FIELD_OFFSET(SWorld, m_pDataFM)                == 0x7B24);
C_ASSERT(FIELD_OFFSET(SWorld, m_pEnvironment)           == 0x7B28);
C_ASSERT(FIELD_OFFSET(SWorld, m_pfnAcquireTexture)      == 0x7B2C);
C_ASSERT(FIELD_OFFSET(SWorld, m_pfnReleaseTexture)      == 0x7B30);
C_ASSERT(FIELD_OFFSET(SWorld, m_pfnBindControl)         == 0x7B34);
C_ASSERT(FIELD_OFFSET(SWorld, m_mapTile2DTextures)      == 0x7B38);
C_ASSERT(FIELD_OFFSET(SWorld, m_mapEnvironmentGroups)   == 0x7B60);
C_ASSERT(FIELD_OFFSET(SWorld, m_mapPersistentObjects)   == 0x7B88);
C_ASSERT(FIELD_OFFSET(SWorld, m_pCameraDistanceIndex)   == 0x7BB0);
C_ASSERT(sizeof(SWorld) == 0x7BB4);

// The members' own sizes the packed layout relies on.
C_ASSERT(sizeof(SWorld::RegionCache)       == 0x28);
C_ASSERT(sizeof(SWorld::ObjectCache)       == 0x2C);
C_ASSERT(sizeof(SWorld::DungeonCache)      == 0x2C);
C_ASSERT(sizeof(SWorld::ResourceCache)     == 0x28);
C_ASSERT(sizeof(SNamedHashMap<WORD, SEnvironmentRecord*>) == 0x45);
C_ASSERT(sizeof(LHashMap<LString, DWORD>::Type) == 0x28);
C_ASSERT(sizeof(LHashMap<DWORD, DWORD>::Type) == 0x28);

// 0x01101950 (constructor 0xA2F370 from the static initialiser 0xD768F0; accessor 0x9EDD60 inlined).
extern SWorld g_World;

// 0x9ECFD0 (cdecl, free; the world map / minimap markers): the position *pPos of region *pwRegion
// relative to the current region (g_World.GetOffsetFromCurrentRegion), into *pOut.
void ComputeRegionPositionDelta(const WORD* pwRegion, const D3DXVECTOR3* pPos, D3DXVECTOR3* pOut);
