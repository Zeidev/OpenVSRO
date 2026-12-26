#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LList, LSet, LVector
#include "CNIFMainFrame.h"
#include "SMapQuad.h"
#include <d3dx9math.h>   // D3DXVECTOR3

struct SGWndRuntimeClass;
struct IDirect3DTexture9;
class CNIFButton;
class CNIFCheckBox;
class CNIFVerticalSpinButtonCtrl;
class CIFMessageBox;
class CIFButtonPopup;
class CNIFWorldMapGuide;
class CWorldMapGuideData;
class CWorldMap_DungeonMapInfo;
class CWorldMap_MapInfo;
class CWorldMap_InstanceInfo;
struct SMapOverlay;           // SMapOverlay.h
struct SMapMarker;            // SMapMarker.h
struct SCustomMapTile;        // SCustomMapTile.h
struct SGuildMarkGroup;       // SGuildMarkGroup.h
class CIFHelperBubbleWindow;
class CIGIDObject;
struct SEventZoneRecord;       // CGlobalDataManager.h
struct SStructNameRecord;      // CGlobalDataManager.h

// CNIFWorldMap (RTTI .?AVCNIFWorldMap@@, sriflib; source NIFWorldMap.cpp): the world map window
// (NIF 28): the world overview (33 x 11 tiles map_world_<x>x<z>.ddj), the local maps, the dungeon maps
// (32 x 32 tiles), a custom map picture, the markers (player, party, quest NPCs, hunting points,
// fortresses, destinations, guild marks), the overlays and the guide panel (CNIFWorldMapGuide).
// sizeof 0x229EC (the factory CreateObject 0x621E60 allocates 141804 bytes). Runtime-class record
// 0xEE933C (registered at 0xD6A120, deleter 0x60F2E0), base CNIFMainFrame. Also the base of
// CNIFFortressMapFrame (its members start at 0x229F4).
//
// Primary vtable 0xD99B94 (CNIFMainFrame's layout + slot 51); overrides:
//   0 0x620F40 GetClassMetadataAddress   1 0x620F60 GetClassMetadataValue
//   2 0x622B40 ~CNIFWorldMap             3 0x60F330 GetSharedDispatchMetadata
//   5 0x6191D0 OnTimer                  10 0x60F340 OnCreate
//  12 0x624360 UpdateChildrenAndOrder   13 0x624380 DispatchEnabledPhases (the draw)
//  17 0x623220 DispatchInputTree        23 0x624550 SetVisible
//  38 0x620550 MoveTo                   39 0x621090 MoveToAlias        40 0x6160D0 VirtualHook40
//   new: 51 0x60F4D0 UpdateViewport
// The map's parts: SMapQuad (tiles, edge, markers), SMapMarker (structures, destinations),
// SMapOverlay (labels, icons), SCustomMapTile (monster areas), SGuildMarkGroup (fortress guilds).
// Secondary (CNIFTextBoard, 0xD99B4C): only the destructor thunk (0x620F50).
// Message map 0xD99074 (entries stored by the dynamic initializer 0xD6A130): OnBindControls
// (0x620F70), OnToggleSize (0x61EE80), OnShowWorldOverview (0x6231E0), OnToggleGuidePanel (0x617ED0), OnToggleAutoMove (0x617EB0),
// OnMonsterAreaToggle (0x6255C0), OnDestinationConfirmed (0x60F5F0).
class CNIFWorldMap : public CNIFMainFrame
{
public:
    enum
    {
        WORLD_TILE_COLUMNS   = 33,
        WORLD_TILE_ROWS      = 11,
        DUNGEON_TILE_COUNT   = 32,    // per side
        BORDER_QUAD_COUNT    = 4,
        DUNGEON_MAP_ID_FIRST = 2000,  // map ids above are dungeon maps
    };
    // m_nSizeMode
    enum
    {
        SIZE_LARGE = 0,   // the 640 x 384 view
        SIZE_SMALL = 1,   // the 256 x 256 view
    };
    // m_nMapMode
    enum
    {
        MAP_MODE_WORLD   = 0,
        MAP_MODE_LOCAL   = 1,
        MAP_MODE_DUNGEON = 2,
    };
    // Timers.
    enum
    {
        TIMER_MARKER_FRAME = 10,   // 500 ms: the animated markers' frame (OnBindControls)
        TIMER_REFRESH      = 11,   // 60 ms while the map refreshes (SetRefreshTimerEnabled)
        TIMER_BLINK        = 12,   // 500 ms: the blinking structure markers (OnRegionChanged)
        TIMER_DESTINATION  = 13,   // 500 ms: the destination marker frame (SetDestinationMode)
    };

    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x620F40): the CNIFWorldMap runtime-class record (0xEE933C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x620F60): the record's +0x0C dword (0xEE9348, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x621ED0 (scalar deleting 0x622B40 frees through MemCacheFree).
    virtual ~CNIFWorldMap();
    // slot 3 (0x60F330): the message map 0xD99074.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x6191D0): 10 the animated markers' frame, 11 the effect frame of the selected marker,
    // 12 the blink phase of the structure markers, 13 the destination marker frame.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x60F340): CNIFMainFrame::OnCreate; 1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x624360): the first update after the local player exists initializes the map.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x624380): the frame, the map (tiles, overlays, guild marks, markers, the player),
    // the auto move follows the player to the map at its position; the window edge; the floor
    // selector follows the shown dungeon floor.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x623220): hover (tooltips, the hovered destination), press, release and drag on the map;
    // the right button is swallowed. CGWnd's input is not called.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x624550): shown: the map at the player's position, the markers of a fortress map,
    // whether the player's union holds the fortress; hidden: a pending destination box closes.
    virtual int SetVisible(unsigned char bVisible);
    // slot 38 (0x620550): move the window; the map scrolls with it, the border and the player marker
    // follow.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x621090): MoveTo.
    virtual void MoveToAlias(int x, int y);
    // slot 40 (0x6160D0): LoadMapTextures: the window edge and sign textures, every world overview
    // tile and every dungeon tile; the player marker.
    virtual void VirtualHook40();
    // --- new virtual slot 51 ---
    // slot 51 (0x60F4D0): the view rectangle inside the window (by the size mode).
    virtual void UpdateViewport();

public:
    // 0x620C80
    CNIFWorldMap();

    // 0x621E60: factory create entry of the runtime-class record: MemCacheAlloc(0x229EC) + ctor; NULL
    // when the allocation fails.
    static CNIFWorldMap* CreateObject();
    // 0x60F2E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFWorldMap* pObject);

    // --- message-map handlers ---
    // 0x620F70: the controls, the markers, the destination markers, the floor selector, the guide.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x61EE80: toggle the size; the map centres on the player; a window pushed off the left screen
    // edge moves back.
    void OnToggleSize();
    // 0x6231E0: the world overview centred on the player (the auto move is suspended); the floor
    // selector hides.
    void OnShowWorldOverview();
    // 0x617EB0: the auto move toggles; the move controls follow.
    void OnToggleAutoMove();
    // 0x617ED0: the guide panel toggles.
    void OnToggleGuidePanel();
    // 0x6255C0: the monster areas of the hunting guides near the player's level are tinted on the
    // map (when the check box is set); the auto move is suspended.
    void OnMonsterAreaToggle();
    // 0x60F5F0: the destination dwDestination was chosen: the pending destination message box (type
    // m_nDestinationBoxType) is answered; the map hides. 0.
    int  OnDestinationConfirmed(DWORD dwDestination, int nArg);

    // --- inline accessors of the original ---
    // 0x60FC00 / 0x60FC10 / 0x60FC20 / 0x60FC30 / 0x60FC40 / 0x60FC50 / 0x60F650
    BYTE  IsAutoMovePending() const           { return m_bAutoMovePending; }
    void  SetAutoMovePending(BYTE bPending)   { m_bAutoMovePending = bPending; }
    BYTE  IsAutoMoveSuspended() const         { return m_bAutoMoveSuspended; }
    void  SetAutoMoveSuspended(BYTE bSuspend) { m_bAutoMoveSuspended = bSuspend; }
    BYTE  IsDestinationMode() const           { return m_bDestinationMode; }
    int   GetSizeMode() const                 { return m_nSizeMode; }
    DWORD GetDestinationSelection() const     { return m_dwDestinationSelection; }

    // --- geometry ---
    // 0x60F350: the four 4 x 4 corner quads of the window edge at the corners of m_rcViewport.
    void UpdateBorderVertices();
    // 0x60F530: pPoint lies in m_rcViewport.
    bool IsPointInViewport(POINT point) const;
    // 0x60F5B0: the refresh timer (60 ms) runs / stops.
    void SetRefreshTimerEnabled(BYTE bEnabled);
    // 0x60F660: the player's position on the dungeon map picture.
    void UpdateDungeonPlayerPosition(int nUnused);
    // 0x60F7D0: on a dungeon map the scroll *pDelta is clamped so the tiles keep covering the view,
    // then every dungeon tile moves by it.
    void ClampAndScrollDungeonTiles(POINT* pDelta);
    // 0x60FA90: the picture position of the instance (dungeon) entrance of the instance region
    // wRegion, into *pX / *pY (unchanged without its instance info or a current map).
    void ProjectDungeonEntrance(WORD wRegion, float* pX, float* pY);
    // 0x610980: the floor selector is taken from the controls; the player's position on the current
    // map picture (on a dungeon map: UpdateDungeonPlayerPosition) and the position of the instance
    // entrance when the player is in an instance region.
    void UpdatePlayerMapPosition(int nUnused);
    // 0x610D30: the local map (ids 1 .. m_nLocalMapCount - 1) whose area holds the position vPos of
    // region wRegion; 0 when none.
    DWORD FindMapIdAtPosition(WORD wRegion, D3DXVECTOR3 vPos);
    // 0x610ED0: wRegion is an instance region and the height of pPos is floor nFloor (1-based) of a
    // dungeon map (the floor bands below 70, 210, 350 and above).
    bool IsOnDungeonFloor(int nUnused, int nFloor, short wRegion, const D3DXVECTOR3* pPos);
    // 0x612E60 (stdcall, this unused): the quest dwQuestId has a place to show on the map (a target
    // list quest: target ids; else QUEST guides of its code name); otherwise the system message
    // UIIT_MSG_MAP_ERR. The quest must be one of the local player's.
    bool ValidateMapDestination(DWORD dwQuestId);
    // 0x612FD0: the title of the map dwMapId (bLocal 0: the world overview; a fortress map adds its
    // occupying guild); the world button shows on a local map.
    void UpdateMapTitle(int bLocal, DWORD dwMapId);
    // 0x613260: the tooltip next to rcTarget ({x, y, cx, cy}) of a fortress link of the world overview
    // (dwId its fortress map: the fortress, its guild and master) or of a fortress structure (dwId its
    // event zone, pMarker its marker: its state, rank, durability, defence and next upgrade).
    void ShowFortressTooltip(DWORD dwId, RECT rcTarget, SMapMarker* pMarker);
    // ShowFortressTooltip part (ours): size, place and raise the bubble.
    static void FinishTooltip(CIFHelperBubbleWindow* pBubble, const RECT* pTarget);
    // 0x6145E0: the title of the dungeon map dwMapId (its region name; in an instance region the
    // instance's name); the world button shows.
    void UpdateDungeonMapTitle(DWORD dwMapId);
    // 0x614890: the player marker is drawn (bAutoMove, or not on another floor of the dungeon).
    BYTE ShouldDrawPlayerMarker(BYTE bAutoMove);
    // 0x614950: the tooltip (200 wide) of the text key strTextKey next to the rectangle rcTarget
    // ({x, y, cx, cy}); only on a local or dungeon map or with custom overlays, else it hides.
    void ShowOverlayTooltip(LWString strTextKey, RECT rcTarget);
    // 0x616870: the auto move button (its picture and tooltip), the world button and the floor
    // selector by the map mode.
    void UpdateAutoMoveControls();
    // 0x616A20: the title of the size mode (the small view of a fortress map shows the occupying
    // guild only).
    void RefreshTitle();
    // 0x616B80: the auto move flag; the move controls follow.
    void SetAutoMove(BYTE bAutoMove);
    // 0x616BA0: the guide panel shows / hides; its two side buttons move along.
    void SetGuidePanelVisible(BYTE bVisible);
    // 0x6189C0: the structure markers, the markers +0x9840 and the animated markers (their textures
    // released); the blink timer stops.
    void ClearMapMarkers();
    // 0x619070: the overlays (the icon pictures released), then ClearMapMarkers.
    void ClearMapOverlays();
    // 0x6192F0: the destination markers (CGlobalDataManager 0x927850) with their normal / focus /
    // press pictures; the destination quad frames; the window control 30.
    void LoadDestinationMarkers();
    // 0x6196D0: the dungeon tiles at the view (dungeon maps), the overlays and the custom overlays at
    // their map positions.
    void UpdateDungeonGeometry();
    // 0x619AE0: a custom icon overlay of the map strMapName at (nX, nY) (on the world overview:
    // region (nRegionX, nRegionZ)) with the picture strTexture and the tooltip strTooltip.
    void AddCustomMapOverlay(LWString strMapName, int nRegionX, int nRegionZ, int nX, int nY,
                             LWString strTooltip, LWString strTexture);
    // 0x61A620: the custom tiles and overlays (when active).
    void ClearCustomMapOverlays();
    // 0x61B510: the map picture (one picture or the world overview tiles) at the view; the overlays,
    // the custom overlays and the guild marks follow.
    void UpdateMapGeometry();
    // 0x61BAC0: the NPCs of the selected quest (CNIFQuest::s_dwSelectedQuestId).
    void DrawQuestNpcMarkers();
    // 0x61BE40: the objects skills placed (CSkillRunTimeManager entries) with the hunting point sign,
    // turned by their yaw.
    void DrawHuntingPointMarkers();
    // 0x61C360: the icon overlays, then the text overlays.
    void DrawMapOverlays();
    // 0x61C4E0: the four window edge corners.
    void DrawWindowBorder();
    // 0x61C5A0: the map scrolls by (dx, dy), clamped so the picture keeps covering the view; the
    // overlays and guild marks move along.
    void ScrollMap(int dx, int dy);
    // 0x61CE40: the markers of a fortress map: the structures (not the barricades), the markers
    // +0x9840 and the animated markers when shown.
    void DrawStructureMarkers();
    // 0x61D700: the selected marker with the strut effect over it.
    void DrawSelectedMarker();
    // 0x61DD30: the structure markers of the current fortress map take their structures' icons
    // again and the picture of their state.
    void RefreshFortressMap();
    // 0x61E270: the destination markers (the hovered one takes the animated destination frame).
    void DrawDestinationMarkers();
    // 0x61E5E0: the dungeon tiles.
    void DrawDungeonTiles();
    // 0x61E700: the custom tiles of the current map (when active).
    void DrawCustomMapTiles();
    // 0x61E890: the custom overlays of the current map.
    void DrawCustomMapOverlays();
    // 0x61EEC0: the training camp members of the player's area, the party members (the name of the
    // first one under the cursor shown above it) and the player's sign turned by its yaw.
    void DrawPlayerAndPartyMarkers();
    // DrawPlayerAndPartyMarkers parts (ours): a member marker's map position (false: not shown), its
    // quad (returns its unrounded top) and the cursor test of a marker.
    bool LocateMemberMarker(WORD wRegionId, const D3DXVECTOR3& vPlace, CIGIDObject* pObject, float* pfCenterX,
                            float* pfCenterY);
    float SetMemberMarkerQuad(SMapQuad* pQuad, float fCenterX, float fCenterY);
    bool IsCursorOnMarker(const SMapQuad& quad) const;
    // 0x620400: the map picture (dungeon tiles, one picture or the world overview tiles).
    void DrawMapTiles();
    // 0x6205B0: the markers of the current fortress map (ids 1000 .. 2000): a gate per barricade zone,
    // a structure marker (24 x 24, the picture of its state) per structure zone.
    void RefreshMapMarkers();
    // 0x620C10: the guild marks (on the world overview).
    void DrawGuildMarks();
    // 0x6210B0: the overlays of the map dwMapId (worldmap_localinfo.txt), then the markers.
    void LoadMapOverlays(DWORD dwMapId);
    // 0x6217E0: the dungeon map dwMapId becomes the current one: its title, tiles, world rectangle and
    // scale, the floor selector, the overlays.
    void SelectDungeonMap(DWORD dwMapId);
    // 0x621DD0: the guild marks.
    void ClearGuildMarks();
    // 0x622750: a guild mark for every fortress whose guild or union has an emblem.
    void LoadGuildMarks();
    // 0x622A90 (index lib; CNetProcessSecond, a fortress changed owner): while a map is shown, the guild
    // marks again, placed at the viewport and moved by the current scroll of the map picture.
    void RefreshGuildMarks();
    // 0x619EE0 (index lib): the scroll of the map picture: how far the quad of the first icon overlay
    // with a picture stands from its map position; *pDelta stays when there is no such overlay.
    void GetOverlayScroll(POINT* pDelta);
    // 0x622DD0: the destination mode (nMode 1: the world overview centred on the player, the
    // controls hidden, the destination box nBoxType waits); otherwise back to normal.
    void SetDestinationMode(int nMode, int nBoxType);
    // 0x622F00: the map of strMapName at (nX, nY) (on the world overview: region (nRegionX,
    // nRegionZ)) becomes the current one with that point at the centre.
    void CenterOnMapLocation(LWString strMapName, int nRegionX, int nRegionZ, int nX, int nY);
    // 0x624A50: the region of the player changed: on a fortress map the structure markers follow
    // their structures (blinking while damaged), the gates of the player's union's fortress follow
    // their barricades; the blink timer runs.
    void OnRegionChanged();
    // DispatchInputTree parts (ours): the three mouse messages and their marker / overlay lookups.
    char OnMapMouseMove(int x, int y);
    char OnMapButtonDown(int x, int y);
    char OnMapButtonUp(int x, int y);
    bool IsOverlayOfCurrentMap(const SMapOverlay* pOverlay, bool bWorldModes) const;
    static SMapMarker* FindMarkerAt(LList<SMapMarker*>::Type* pList, int x, int y);
    SMapMarker* FindPressedMarkerAt(LList<SMapMarker*>::Type* pList, int x, int y);
    // RefreshFortressMap / RefreshMapMarkers / OnRegionChanged parts (ours).
    void CollectFortressZones(CWorldMap_MapInfo* pInfo, LVector<SEventZoneRecord*>::Type* pZones);
    static SMapMarker* FindMarkerById(LList<SMapMarker*>::Type* pList, DWORD dwID);
    static void SetMarkerPlace(SMapMarker* pMarker, const SEventZoneRecord* pZone);
    static void SelectStructurePicture(SMapMarker* pMarker, const SStructNameRecord* pStruct, const LString* pstrIcon);
    // 0x624F40: the monster area of the MONSTER guide pGuideData: its icon (the monster's name as
    // the tooltip) on its map, the map centred on it, and its tiles with the area's cells tinted
    // dwColor (cells an earlier area tinted stay). Without bKeepOthers the earlier areas are cleared
    // first (the check box unset) and the custom map shows.
    void AddMonsterAreaOverlay(CWorldMapGuideData* pGuideData, BYTE bKeepOthers, DWORD dwColor);
    // 0x6256E0: the places of the quest dwQuestId on the map: a target list quest centres the
    // map at each target NPC (its local map or the world overview); otherwise its QUEST guides show
    // the monster areas or quest icons of their names. The custom map shows.
    void ShowTargetLocations(DWORD dwQuestId);
    // 0x612920 (free): the dungeon floor byFloor of the dungeon strName (floor label "<n>F" or
    // "<c><n>") compared with the local player's instance floor text (lstrcmpW; 1 without one).
    static int CompareDungeonInstance(BYTE byFloor, LWString strName);

    // --- the NIFWorldMap.cpp helpers (free functions of the original) ---
    // 0x60FBD0: the instance info of the region wRegion (NULL without instance infos).
    static CWorldMap_InstanceInfo* FindDungeonRegion(WORD wRegion);
    // 0x614170: the name (Option1 column) of the fortress map whose region rectangle holds wRegion
    // (its id into *pMapId); empty when none.
    static LWString FindMapContainingRegion(WORD wRegion, D3DXVECTOR3 vPos, DWORD* pMapId);
    // 0x614280 (thiscall, this unused): the dungeon map of the region wRegion (the local player's
    // instance of it); 0 when none.
    static DWORD FindDungeonMapForRegion(WORD wRegion);
    // 0x6143B0: the dungeon map of the same dungeon as dwMapId on floor nFloor; 0 when none.
    static DWORD FindDungeonFloorMap(DWORD dwMapId, int nFloor);
    // 0x621C60: the floor nFloor of the current dungeon map is shown.
    void SelectDungeonFloor(int nUnused, int nFloor);
    // 0x61CA20: the large view (650 x 422) becomes the small one (268 x 296) or back; the buttons
    // move along; the title and the map geometry follow.
    void ToggleMapSize();
    // 0x61CC30: the map scrolls so that the player marker is at the centre of the view.
    void CenterOnPlayer();
    // 0x622B60: the map dwMapId (bLocal 0: the world overview) becomes the current one: its title,
    // picture, world rectangle and scale, overlays and guild marks.
    void SelectMap(int bLocal, DWORD dwMapId);
    // 0x623060 (UpdateChildrenAndOrder, once): the local map count; with the auto move the map at the
    // player's position (a local map, the world overview or a dungeon map) is selected.
    void InitializeCurrentMap();

private:
    // The map at the player's position: a local map, a fortress map, the dungeon map of the region or
    // 0 (inlined by DispatchEnabledPhases and SetVisible).
    DWORD FindPlayerMapId();
    // The position on the current map picture of the point (fX, fZ) of region wRegion (inlined by the
    // player position, the quest NPCs and the destinations).
    void ProjectToMapPicture(WORD wRegion, float fX, float fZ, float* pX, float* pY);
    // The picture distance of the point *pPos of region wRegion from the player marker (x right, z up;
    // inlined by the marker draws).
    void GetMarkerOffset(WORD wRegion, const D3DXVECTOR3* pPos, float* pdx, float* pdz);
    // pOverlay's map position: (nX, nY) on its own map, else 32 pixels per region on the world overview.
    void PlaceOverlay(SMapOverlay* pOverlay, int nX, int nY);
    // pOverlay's quad at (nScreenX, nScreenY), nWidth x nHeight (the far edges take the texel offset twice).
    void SetOverlayQuad(SMapOverlay* pOverlay, int nScreenX, int nScreenY, int nWidth, int nHeight);
    // pOverlay at its map position in the view (a label centred, an icon's quad).
    void LayoutOverlay(SMapOverlay* pOverlay);

public:
    BYTE                        m_bMapInitialized;          // +0x798 InitializeCurrentMap ran (ctor 0; SetVisible clears it when the map changed)
    BYTE                        m_ab799[3];
    POINT                       m_ptPrevCursor;             // +0x79C the cursor of the previous drag step
    POINT                       m_ptCursor;                 // +0x7A4 the cursor (the party draw names the marker under it)
    DWORD                       m_dwMapId;                  // +0x7AC the current map (1 .. 1000 local, 1001 .. 1999 fortress, > 2000 dungeon; ctor 0)
    BYTE                        m_bCenteredOnce;            // +0x7B0 the first SetVisible centred on the player (ctor 0)
    BYTE                        m_bAutoMovePending;         // +0x7B1 (ctor 0)
    BYTE                        m_b7B2;                     // +0x7B2 (ctor 1)
    BYTE                        m_bShowMarkers9840;         // +0x7B3 the markers +0x9840 are drawn (fortress maps; ctor 0)
    BYTE                        m_bShowAnimatedMarkers;     // +0x7B4 the animated markers are drawn (fortress maps; ctor 0)
    BYTE                        m_bShowSelectedMarker;      // +0x7B5 the selected marker is drawn (ctor 0)
    BYTE                        m_bUnionHoldsFortress;      // +0x7B6 the player's guild or union occupies the area's fortress (ctor 0)
    BYTE                        m_b7B7;
    LString                     m_strMapTexture;            // +0x7B8 the picture of the current local map (SelectMap)
    IDirect3DTexture9*          m_pMapTexture;              // +0x7D4 its cached texture (AcquireCachedTextureByName; ctor NULL)
    IDirect3DTexture9*          m_apEdgeTex[BORDER_QUAD_COUNT];   // +0x7D8 wmap_window_edge_1 / 2 / 4 / 3 (ctor NULL)
    IDirect3DTexture9*          m_pCharacterSignTex;        // +0x7E8 mm_sign_character
    IDirect3DTexture9*          m_pPartySignTex;            // +0x7EC wmap_sign_party
    IDirect3DTexture9*          m_pApprenticeSignTex;       // +0x7F0 wmap_sign_apprenticeship
    IDirect3DTexture9*          m_pQuestNpcSignTex;         // +0x7F4 wmap_sign_questnpc
    IDirect3DTexture9*          m_pHuntingPointSignTex;     // +0x7F8 wmap_sign_huntingpoint
    IDirect3DTexture9*          m_pStrutEffectTex;          // +0x7FC icon\strut_effect
    IDirect3DTexture9*          m_aapWorldTileTex[WORLD_TILE_COLUMNS][WORLD_TILE_ROWS];     // +0x800
    SMapQuad                    m_aaWorldTileQuads[WORLD_TILE_COLUMNS][WORLD_TILE_ROWS];    // +0xDAC
    SMapQuad                    m_fullMapQuad;              // +0x95CC the single-picture map
    SMapQuad                    m_aBorderQuads[BORDER_QUAD_COUNT];   // +0x962C the window edge corners
    float                       m_fPlayerX;                 // +0x97AC the player's position on the map picture
    float                       m_fPlayerY;                 // +0x97B0
    float                       m_fInstancePlayerX;         // +0x97B4 ... of the instance entrance in an instance region (ctor 0)
    float                       m_fInstancePlayerY;         // +0x97B8 (ctor 0)
    D3DXVECTOR3                 m_vPlayerPos;               // +0x97BC the player's position in its region (UpdatePlayerMapPosition)
    float                       m_fPlayerAngle;             // +0x97C8 its yaw - PI / 2
    int                         m_nSizeMode;                // +0x97CC SIZE_* (ctor 0)
    int                         m_nMapMode;                 // +0x97D0 MAP_MODE_* (ctor 0)
    DWORD                       m_dw97D4;                   // +0x97D4 (ctor 0)
    RECT                        m_rcViewport;               // +0x97D8 {x, y, cx, cy} (UpdateViewport)
    int                         m_nMapLeft;                 // +0x97E8 the world X / Z the map picture covers (SelectMap)
    int                         m_nMapTop;                  // +0x97EC
    int                         m_nMapRight;                // +0x97F0
    int                         m_nMapBottom;               // +0x97F4
    float                       m_fScaleX;                  // +0x97F8 world units per picture pixel
    float                       m_fScaleY;                  // +0x97FC
    DWORD                       m_dwPressedLink;            // +0x9800 the link map of the fortress-link / map icon pressed (world overview; ctor 0)
    DWORD                       m_dwPressedMarkerId;        // +0x9804 the id of the marker pressed (local map; ctor 0)
    SMapMarker*                 m_pSelectedMarker;          // +0x9808 the marker clicked last (ctor NULL; CNIFFortressMapFrame watches it)
    DWORD                       m_adw980C[2];               // +0x980C
    CNIFWnd*                    m_pWnd9814;                 // +0x9814 control 7, placed by ToggleMapSize
    CNIFWnd*                    m_pWorldButton;             // +0x9818 control 6 (UIIT_PAG_WORLDMAP): back to the world overview
    CNIFWnd*                    m_pAutoMoveButton;          // +0x981C control 20: wmap_button_automatic / _passivity
    CWorldMap_MapInfo*          m_pMapInfo;                 // +0x9820 the current world / local map (ctor NULL)
    BYTE                        m_byMarkerFrame;            // +0x9824 the frame (0 / 1) of the animated markers (ctor 0)
    BYTE                        m_ab9825[3];
    LList<SMapOverlay*>::Type   m_listOverlays;             // +0x9828 the overlays of the current map (owned)
    LList<SMapMarker*>::Type    m_listStructureMarkers;     // +0x9834 the fortress structures (owned; "_d" / "_r" blink pictures)
    LList<SMapMarker*>::Type    m_listMarkers9840;          // +0x9840 (owned)
    LList<SMapMarker*>::Type    m_listAnimatedMarkers;      // +0x984C (owned; two frames side by side)
    LList<SMapMarker*>::Type    m_listDestinationMarkers;   // +0x9858 the destinations (owned)
    SMapQuad                    m_destinationQuad;          // +0x9864 the hovered destination's texture coordinates (timer 13)
    SMapQuad                    m_aDestinationFrames[2];    // +0x98C4 the two halves of the picture
    CIFButtonPopup*             m_pDestinationPopup;        // +0x9984 control 30, a CIFButtonPopup made by LoadDestinationMarkers (ctor NULL; the destructor deletes it)
    CIFMessageBox*              m_pDestinationBox;          // +0x9988 (ctor NULL)
    DWORD                       m_dwDestinationSelection;   // +0x998C (OnDestinationConfirmed)
    BYTE                        m_bDestinationMode;         // +0x9990 (ctor 0)
    BYTE                        m_ab9991[3];
    int                         m_nDestinationBoxType;      // +0x9994 (ctor 0)
    BYTE                        m_byEffectFrameU;           // +0x9998 the strut effect's texture coordinate offsets (timer 11; ctor 0)
    BYTE                        m_byEffectFrameV;           // +0x9999 (ctor 0)
    BYTE                        m_bBlinkPhase;              // +0x999A which blink picture the structure markers show (ctor 0)
    BYTE                        m_b999B;
    CNIFVerticalSpinButtonCtrl* m_pFloorSelector;           // +0x999C control 4, shown for a dungeon of more than one floor (ctor NULL)
    CWorldMap_DungeonMapInfo*   m_pDungeonInfo;             // +0x99A0 the current dungeon map (ctor NULL)
    IDirect3DTexture9*          m_aapDungeonTileTex[DUNGEON_TILE_COUNT][DUNGEON_TILE_COUNT];   // +0x99A4 (ctor zeroed)
    SMapQuad                    m_aaDungeonTileQuads[DUNGEON_TILE_COUNT][DUNGEON_TILE_COUNT];  // +0xA9A4 [column][row]
    CNIFWorldMapGuide*          m_pGuide;                   // +0x229A4 control 11, the guide panel
    CNIFCheckBox*               m_pMonsterAreaCheck;        // +0x229A8 control 31, shown in the large size (ctor NULL)
    BYTE                        m_bAutoMoveSuspended;       // +0x229AC (ctor 0)
    BYTE                        m_bCustomMapActive;         // +0x229AD the custom tiles / overlays are shown (ctor 0)
    BYTE                        m_ab229AE[2];
    LSet<DWORD>::Type           m_setCustom;                // +0x229B0 (AddMonsterAreaOverlay)
    LVector<SCustomMapTile*>::Type m_vecCustomTiles;        // +0x229BC (owned)
    LList<SMapOverlay*>::Type   m_listCustomOverlays;       // +0x229CC (owned)
    int                         m_nLocalMapCount;           // +0x229D8 the world map infos without the fortress maps (ctor 0)
    LVector<SGuildMarkGroup*>::Type m_vecGuildMarks;        // +0x229DC (owned)

private:
    CNIFWorldMap(const CNIFWorldMap&);            // not defined
    CNIFWorldMap& operator=(const CNIFWorldMap&); // not defined
};

C_ASSERT(sizeof(CNIFWorldMap) == 0x229EC);
C_ASSERT(offsetof(CNIFWorldMap, m_bMapInitialized)      == 0x798);
C_ASSERT(offsetof(CNIFWorldMap, m_ptPrevCursor)         == 0x79C);
C_ASSERT(offsetof(CNIFWorldMap, m_ptCursor)             == 0x7A4);
C_ASSERT(offsetof(CNIFWorldMap, m_dwMapId)              == 0x7AC);
C_ASSERT(offsetof(CNIFWorldMap, m_bAutoMovePending)     == 0x7B1);
C_ASSERT(offsetof(CNIFWorldMap, m_bUnionHoldsFortress)  == 0x7B6);
C_ASSERT(offsetof(CNIFWorldMap, m_strMapTexture)        == 0x7B8);
C_ASSERT(offsetof(CNIFWorldMap, m_pMapTexture)          == 0x7D4);
C_ASSERT(offsetof(CNIFWorldMap, m_apEdgeTex)            == 0x7D8);
C_ASSERT(offsetof(CNIFWorldMap, m_pCharacterSignTex)    == 0x7E8);
C_ASSERT(offsetof(CNIFWorldMap, m_pStrutEffectTex)      == 0x7FC);
C_ASSERT(offsetof(CNIFWorldMap, m_aapWorldTileTex)      == 0x800);
C_ASSERT(offsetof(CNIFWorldMap, m_aaWorldTileQuads)     == 0xDAC);
C_ASSERT(offsetof(CNIFWorldMap, m_fullMapQuad)          == 0x95CC);
C_ASSERT(offsetof(CNIFWorldMap, m_aBorderQuads)         == 0x962C);
C_ASSERT(offsetof(CNIFWorldMap, m_fPlayerX)             == 0x97AC);
C_ASSERT(offsetof(CNIFWorldMap, m_vPlayerPos)           == 0x97BC);
C_ASSERT(offsetof(CNIFWorldMap, m_fPlayerAngle)         == 0x97C8);
C_ASSERT(offsetof(CNIFWorldMap, m_nSizeMode)            == 0x97CC);
C_ASSERT(offsetof(CNIFWorldMap, m_rcViewport)           == 0x97D8);
C_ASSERT(offsetof(CNIFWorldMap, m_nMapLeft)             == 0x97E8);
C_ASSERT(offsetof(CNIFWorldMap, m_fScaleY)              == 0x97FC);
C_ASSERT(offsetof(CNIFWorldMap, m_dwPressedLink)        == 0x9800);
C_ASSERT(offsetof(CNIFWorldMap, m_pSelectedMarker)      == 0x9808);
C_ASSERT(offsetof(CNIFWorldMap, m_pWnd9814)             == 0x9814);
C_ASSERT(offsetof(CNIFWorldMap, m_pMapInfo)             == 0x9820);
C_ASSERT(offsetof(CNIFWorldMap, m_byMarkerFrame)        == 0x9824);
C_ASSERT(offsetof(CNIFWorldMap, m_listOverlays)         == 0x9828);
C_ASSERT(offsetof(CNIFWorldMap, m_listStructureMarkers) == 0x9834);
C_ASSERT(offsetof(CNIFWorldMap, m_listMarkers9840)      == 0x9840);
C_ASSERT(offsetof(CNIFWorldMap, m_listAnimatedMarkers)  == 0x984C);
C_ASSERT(offsetof(CNIFWorldMap, m_listDestinationMarkers) == 0x9858);
C_ASSERT(offsetof(CNIFWorldMap, m_destinationQuad)      == 0x9864);
C_ASSERT(offsetof(CNIFWorldMap, m_aDestinationFrames)   == 0x98C4);
C_ASSERT(offsetof(CNIFWorldMap, m_pDestinationPopup)    == 0x9984);
C_ASSERT(offsetof(CNIFWorldMap, m_dwDestinationSelection) == 0x998C);
C_ASSERT(offsetof(CNIFWorldMap, m_bDestinationMode)     == 0x9990);
C_ASSERT(offsetof(CNIFWorldMap, m_nDestinationBoxType)  == 0x9994);
C_ASSERT(offsetof(CNIFWorldMap, m_byEffectFrameU)       == 0x9998);
C_ASSERT(offsetof(CNIFWorldMap, m_pFloorSelector)       == 0x999C);
C_ASSERT(offsetof(CNIFWorldMap, m_pDungeonInfo)         == 0x99A0);
C_ASSERT(offsetof(CNIFWorldMap, m_aapDungeonTileTex)    == 0x99A4);
C_ASSERT(offsetof(CNIFWorldMap, m_aaDungeonTileQuads)   == 0xA9A4);
C_ASSERT(offsetof(CNIFWorldMap, m_pGuide)               == 0x229A4);
C_ASSERT(offsetof(CNIFWorldMap, m_pMonsterAreaCheck)    == 0x229A8);
C_ASSERT(offsetof(CNIFWorldMap, m_bAutoMoveSuspended)   == 0x229AC);
C_ASSERT(offsetof(CNIFWorldMap, m_setCustom)            == 0x229B0);
C_ASSERT(offsetof(CNIFWorldMap, m_vecCustomTiles)       == 0x229BC);
C_ASSERT(offsetof(CNIFWorldMap, m_listCustomOverlays)   == 0x229CC);
C_ASSERT(offsetof(CNIFWorldMap, m_nLocalMapCount)       == 0x229D8);
C_ASSERT(offsetof(CNIFWorldMap, m_vecGuildMarks)        == 0x229DC);

// 0x00EE933C: the CNIFWorldMap runtime-class record (defined in CNIFWorldMap.cpp).
extern SGWndRuntimeClass g_CNIFWorldMapRuntimeClass;
