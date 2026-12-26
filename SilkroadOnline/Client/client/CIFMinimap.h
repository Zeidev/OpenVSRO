#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LList
#include "CIFWnd.h"
#include <d3dx9math.h>        // D3DXVECTOR3

struct SGWndRuntimeClass;
struct IDirect3DTexture9;
class CIFStatic;

// CIFMinimap (RTTI .?AVCIFMinimap@@, IFMinimap.cpp): the round minimap at the top right of the
// screen (CGInterface control 10, layout resinfo\ifminimap.txt section "Create"): the 3 x 3 region
// tiles around the player (minimap\<x>x<y>.ddj in the field, minimap_d\<region>\<floor>_<x>x<y>.ddj
// in a dungeon) seen through the round mask of control 1, the signs of the characters around
// (monsters, uniques, animals, NPCs, other players), the training camp members, the party members
// and the NPCs of the selected quest (arrows at the edge when they are farther), the hunting points
// and the player's own sign turned by its heading; the area name and the X / Y coordinates; zoom in /
// out buttons and the world map button. sizeof 0x43C (the factory CreateObject 0x660F00 allocates
// 1084 bytes). Runtime-class record 0xEE9AC8 (registered at 0xD6BC10, deleter 0x6605E0), base CIFWnd.
//
// Primary vtable 0xDA0BBC (CIFWnd's 49 slots); overrides:
//   0 0x660CE0 GetClassMetadataAddress   1 0x660D00 GetClassMetadataValue   2 0x6624F0 ~CIFMinimap
//   3 0x660610 GetSharedDispatchMetadata 10 0x660F70 OnCreate              11 0x661600 OnDestroy
//  12 0x662510 UpdateChildrenAndOrder   13 0x662BD0 DispatchEnabledPhases (the draw)
//  23 0x6606B0 SetVisible
// Secondary (CTextBoard, 0xDA0B74): only the destructor thunk (0x660CF0).
// Message map 0xDA0B54 (entries stored by the dynamic initializer 0xD6BC20): OnZoomIn (0x660620),
// OnZoomOut (0x660660), OnToggleWorldMap (0x6606A0).
class CIFMinimap : public CIFWnd
{
public:
    enum
    {
        TILE_COLUMNS = 3,
        TILE_ROWS    = 3,
    };
    // The controls of resinfo\ifminimap.txt.
    enum
    {
        CONTROL_MASK          = 1,    // the round mask picture (hidden; its texture masks the tiles)
        CONTROL_AREA_NAME     = 2,
        CONTROL_X             = 3,
        CONTROL_Y             = 4,
        CONTROL_ZOOM_IN       = 5,
        CONTROL_ZOOM_OUT      = 6,
        CONTROL_WORLD_MAP     = 8,
        CONTROL_FLOOR_NAME    = 10,   // the dungeon floor (shown in a dungeon only)
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x660CE0): the CIFMinimap runtime-class record (0xEE9AC8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x660D00): the record's +0x0C dword (0xEE9AD4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x661C10 (scalar deleting 0x6624F0 frees through MemCacheFree).
    virtual ~CIFMinimap();
    // slot 3 (0x660610): the message map 0xDA0B54.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x660F70): the sign textures, the controls of resinfo\ifminimap.txt, the world map
    // button's tooltip, the floor name's text style. 1. (CIFWnd::OnCreate is not called.)
    virtual char OnCreate(int nParam);
    // slot 11 (0x661600): the sign textures OnCreate loaded are released. 1.
    virtual char OnDestroy();
    // slot 12 (0x662510): the first call after the local player exists takes its region; the zoom
    // moves towards the target zoom (0.05 per elapsed ms) and the map follows.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x662BD0): the tiles through the mask, the character signs, the children, the
    // training camp / party / quest NPC signs, the hunting points, the player's sign.
    virtual int DispatchEnabledPhases();
    // slot 23 (0x6606B0): the world map button follows, then CIFWnd::SetVisible.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x660BF0
    CIFMinimap();

    // 0x660F00: factory create entry of the runtime-class record: MemCacheAlloc(0x43C) + ctor; NULL
    // when the allocation fails.
    static CIFMinimap* CreateObject();
    // 0x6605E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMinimap* pObject);

    // --- message-map handlers ---
    // 0x660620: the target zoom 19.2 larger (256 at most).
    void OnZoomIn();
    // 0x660660: the target zoom 19.2 smaller (64 at least).
    void OnZoomOut();
    // 0x6606A0: CGInterface::ToggleWorldMapGuide.
    void OnToggleWorldMap();

    // 0x661CE0: the player's region and place; the coordinates (field) or the dungeon's area and
    // floor names; the tile offsets by the zoom; a new region (or bForce, or a dungeon change) loads
    // the 3 x 3 tiles around it and releases the old ones. Called by UpdateChildrenAndOrder and
    // CGInterface 0x777A70.
    void UpdateMapRegion(bool bForce);

private:
    // 0x662600: the hunting points (the CSkillRunTimeManager entries) turned by their yaw; at the
    // edge (47 pixels) when farther.
    void DrawHuntingPoints();
    // 0x662BD0 (part): a training camp / party / quest NPC sign at vDelta (relative to the player);
    // at the edge (47 pixels) as an arrow pointing at it when farther.
    void DrawTrackedSign(const D3DXVECTOR3& vDelta, float fCenterX, float fCenterY, IDirect3DTexture9* pNearTex,
                         float fNearHalf, IDirect3DTexture9* pArrowTex, float fArrowHalf);

public:
    IDirect3DTexture9*  m_pPartyArrowTex;          // +0x36C mm_sign_partyarrow.ddj
    IDirect3DTexture9*  m_pMaskTex;                // +0x370 control 1's picture
    IDirect3DTexture9*  m_pCharacterTex;           // +0x374 mm_sign_character.ddj
    IDirect3DTexture9*  m_apTileTex[TILE_COLUMNS * TILE_ROWS];   // +0x378 [column * 3 + row], NULL when absent
    IDirect3DTexture9*  m_pPartyTex;               // +0x39C mm_sign_party.ddj
    IDirect3DTexture9*  m_pApprenticeTex;          // +0x3A0 mm_sign_apprenticeship.ddj
    IDirect3DTexture9*  m_pApprenticeArrowTex;     // +0x3A4 mm_sign_apprenticeshiparrow.ddj
    DWORD               m_dw3A8;                   // +0x3A8 (never accessed)
    IDirect3DTexture9*  m_pMonsterTex;             // +0x3AC mm_sign_monster.ddj
    IDirect3DTexture9*  m_pUniqueTex;              // +0x3B0 mm_sign_unique.ddj
    IDirect3DTexture9*  m_pNpcTex;                 // +0x3B4 mm_sign_npc.ddj
    IDirect3DTexture9*  m_pOtherPlayerTex;         // +0x3B8 mm_sign_otherplayer.ddj
    DWORD               m_dw3BC;                   // +0x3BC (never accessed)
    IDirect3DTexture9*  m_pQuestArrowTex;          // +0x3C0 mm_sign_questarrow.ddj
    IDirect3DTexture9*  m_pQuestNpcTex;            // +0x3C4 mm_sign_questnpc.ddj
    IDirect3DTexture9*  m_pAnimalTex;              // +0x3C8 mm_sign_animal.ddj
    IDirect3DTexture9*  m_pHuntingPointTex;        // +0x3CC worldmap\wmap_sign_huntingpoint.ddj
    LList<LString>::Type m_listTileNames;          // +0x3D0 the names of the loaded tiles (released by name)
    BYTE                m_bInitialized;            // +0x3DC the first region was taken (UpdateChildrenAndOrder)
    BYTE                m_pad3DD[3];               // +0x3DD
    D3DXVECTOR3         m_vPlayerPos;              // +0x3E0 the player's place (in a dungeon: in its 1920 cell)
    float               m_fHeading;                // +0x3EC the player's yaw minus pi / 2
    float               m_f3F0;                    // +0x3F0 (ctor NaN, never read)
    float               m_f3F4;                    // +0x3F4 (ctor NaN, never read)
    DWORD               m_dw3F8;                   // +0x3F8 (never accessed)
    float               m_fZoom;                   // +0x3FC pixels per region (160)
    float               m_fTargetZoom;             // +0x400 OnZoomIn / OnZoomOut, [64, 256]
    float               m_fTileOffsetX;            // +0x404 the player's place inside its tile, pixels
    float               m_fTileOffsetY;            // +0x408 (from the tile's top)
    CIFWnd*             m_pZoomInButton;           // +0x40C control 5
    CIFWnd*             m_pZoomOutButton;          // +0x410 control 6
    CIFWnd*             m_pWorldMapButton;         // +0x414 control 8
    CIFStatic*          m_pAreaName;               // +0x418 control 2
    CIFStatic*          m_pCoordX;                 // +0x41C control 3
    CIFStatic*          m_pCoordY;                 // +0x420 control 4
    int                 m_nRegionX;                // +0x424 the player's region (-1 until known)
    int                 m_nRegionY;                // +0x428
    int                 m_nLoadedRegionX;          // +0x42C the region whose tiles are loaded
    int                 m_nLoadedRegionY;          // +0x430
    BYTE                m_bInDungeon;              // +0x434 the last update was in a dungeon
    BYTE                m_pad435;                  // +0x435
    WORD                m_wLoadedRegionId;         // +0x436
    const LString*      m_pFloorKey;               // +0x438 the dungeon floor name key shown last

private:
    CIFMinimap(const CIFMinimap&);            // not defined
    CIFMinimap& operator=(const CIFMinimap&); // not defined
};

C_ASSERT(sizeof(CIFMinimap) == 0x43C);
C_ASSERT(offsetof(CIFMinimap, m_pPartyArrowTex)     == 0x36C);
C_ASSERT(offsetof(CIFMinimap, m_pMaskTex)           == 0x370);
C_ASSERT(offsetof(CIFMinimap, m_apTileTex)          == 0x378);
C_ASSERT(offsetof(CIFMinimap, m_pPartyTex)          == 0x39C);
C_ASSERT(offsetof(CIFMinimap, m_pApprenticeArrowTex)== 0x3A4);
C_ASSERT(offsetof(CIFMinimap, m_pMonsterTex)        == 0x3AC);
C_ASSERT(offsetof(CIFMinimap, m_pOtherPlayerTex)    == 0x3B8);
C_ASSERT(offsetof(CIFMinimap, m_pQuestArrowTex)     == 0x3C0);
C_ASSERT(offsetof(CIFMinimap, m_pHuntingPointTex)   == 0x3CC);
C_ASSERT(offsetof(CIFMinimap, m_listTileNames)      == 0x3D0);
C_ASSERT(offsetof(CIFMinimap, m_bInitialized)       == 0x3DC);
C_ASSERT(offsetof(CIFMinimap, m_vPlayerPos)         == 0x3E0);
C_ASSERT(offsetof(CIFMinimap, m_fHeading)           == 0x3EC);
C_ASSERT(offsetof(CIFMinimap, m_fZoom)              == 0x3FC);
C_ASSERT(offsetof(CIFMinimap, m_fTargetZoom)        == 0x400);
C_ASSERT(offsetof(CIFMinimap, m_fTileOffsetX)       == 0x404);
C_ASSERT(offsetof(CIFMinimap, m_pZoomInButton)      == 0x40C);
C_ASSERT(offsetof(CIFMinimap, m_pWorldMapButton)    == 0x414);
C_ASSERT(offsetof(CIFMinimap, m_pAreaName)          == 0x418);
C_ASSERT(offsetof(CIFMinimap, m_pCoordY)            == 0x420);
C_ASSERT(offsetof(CIFMinimap, m_nRegionX)           == 0x424);
C_ASSERT(offsetof(CIFMinimap, m_nLoadedRegionX)     == 0x42C);
C_ASSERT(offsetof(CIFMinimap, m_bInDungeon)         == 0x434);
C_ASSERT(offsetof(CIFMinimap, m_wLoadedRegionId)    == 0x436);
C_ASSERT(offsetof(CIFMinimap, m_pFloorKey)          == 0x438);

// 0x00EE9AC8: the CIFMinimap runtime-class record (defined in CIFMinimap.cpp).
extern SGWndRuntimeClass g_CIFMinimapRuntimeClass;
