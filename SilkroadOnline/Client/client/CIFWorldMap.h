#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LWString, LList
#include "CIFMainFrame.h"
#include "SMapQuad.h"
#include <d3dx9math.h>        // D3DXVECTOR3

struct SGWndRuntimeClass;
struct IDirect3DTexture9;
class CIFButtonPopup;
class CIFMessageBox;
class CIFHelperBubbleWindow;
class CIGIDObject;
class CWorldMap_MapInfo;
struct SMapOverlay;           // SMapOverlay.h
struct SMapMarker;            // SMapMarker.h
struct SEventZoneRecord;
struct SStructNameRecord;

// CIFWorldMap (RTTI .?AVCIFWorldMap@@, source IFWorldMap.cpp): the older (CIF) world map window, the
// sibling of CNIFWorldMap without dungeon maps, custom overlays, guild marks or the guide panel: the
// world overview (33 x 11 tiles map_world_<x>x<z>.ddj), the local and fortress maps (one picture),
// the markers (player, party, training camp, quest NPCs, hunting points, fortress structures, gates,
// destinations) and the overlays of worldmap_localinfo.txt. sizeof 0x99C0 (the factory CreateObject
// 0x690CE0 allocates 39360 bytes). Runtime-class record 0xEEA55C (registered at 0xD6BF40, deleter
// 0x68E0D0), base CIFMainFrame. Its members mirror CNIFWorldMap's from +0x7BC (CNIFWorldMap +0x798)
// up to the destination state.
//
// Primary vtable 0xDA4F34 (CIFMainFrame's 50 slots + slot 50); overrides:
//   0 0x6905E0 GetClassMetadataAddress   1 0x690600 GetClassMetadataValue
//   2 0x692C50 ~CIFWorldMap              3 0x68E0F0 GetSharedDispatchMetadata
//   5 0x692060 OnTimer                  10 0x6964E0 OnCreate
//  12 0x697E70 UpdateChildrenAndOrder   13 0x697E90 DispatchEnabledPhases (the draw)
//  17 0x697140 DispatchInputTree        23 0x698000 SetVisible
//  38 0x692BF0 MoveTo                   39 0x6938A0 MoveToAlias        40 0x690610 VirtualHook40
//   new: 50 0x68E280 UpdateViewport
// Secondary (CTextBoard): only the destructor thunk (0x6905F0).
// Message map 0xDA4EE0 (entries stored by the dynamic initializer 0xD6BF50): OnToggleSize
// (0x692BB0), OnShowWorldOverview (0x697120), OnToggleAutoMove (0x68EC00), OnDestinationConfirmed
// (0x68E3A0).
class CIFWorldMap : public CIFMainFrame
{
public:
    enum
    {
        WORLD_TILE_COLUMNS   = 33,
        WORLD_TILE_ROWS      = 11,
        BORDER_QUAD_COUNT    = 4,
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
        MAP_MODE_WORLD = 0,
        MAP_MODE_LOCAL = 1,
    };
    // Timers.
    enum
    {
        TIMER_MARKER_FRAME = 10,   // 500 ms: the animated markers' frame (OnCreate)
        TIMER_REFRESH      = 11,   // the strut effect frame
        TIMER_BLINK        = 12,   // 500 ms: the blinking structure markers (OnRegionChanged)
        TIMER_DESTINATION  = 13,   // 500 ms: the destination marker frame (SetDestinationMode)
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6905E0): the CIFWorldMap runtime-class record (0xEEA55C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x690600): the record's +0x0C dword (0xEEA568, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x692560 (scalar deleting 0x692C50 frees through MemCacheFree).
    virtual ~CIFWorldMap();
    // slot 3 (0x68E0F0): the message map 0xDA4EE0.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x692060): 10 the animated markers' frame, 11 the effect frame of the selected marker,
    // 12 the blink phase of the structure markers, 13 the destination marker frame.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6964E0): CIFMainFrame::OnCreate; the controls of resinfo\ifworldmap.txt, the auto
    // move on, the markers, the marker frame timer, the destination markers. 1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x697E70): the first update after the local player exists initializes the map.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x697E90): the frame, the map (tiles, overlays, markers, the player); the auto move
    // follows the player to the map at its position; the window edge.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x697140): hover (tooltips, the hovered destination), press, release and drag on the
    // map; while the auto move runs only the hover. CIFWnd's input is not called.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x698000): shown: the map at the player's position, the markers of a fortress map,
    // whether the player's union holds the fortress; hidden: a pending destination box closes.
    virtual int SetVisible(unsigned char bVisible);
    // slot 38 (0x692BF0): move the window; the map scrolls with it, the border and the player marker
    // follow.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x6938A0): MoveTo.
    virtual void MoveToAlias(int x, int y);
    // slot 40 (0x690610): LoadMapTextures: the window edge and sign textures and every world overview
    // tile; the player marker.
    virtual void VirtualHook40();
    // --- new virtual slot 50 ---
    // slot 50 (0x68E280): the view rectangle inside the window (by the size mode).
    virtual void UpdateViewport();

public:
    // 0x690400
    CIFWorldMap();

    // 0x690CE0: factory create entry of the runtime-class record: MemCacheAlloc(0x99C0) + ctor; NULL
    // when the allocation fails.
    static CIFWorldMap* CreateObject();
    // 0x68E0D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWorldMap* pObject);

    // --- message-map handlers ---
    // 0x692BB0: toggle the size; the map centres on the player; a window pushed off the left screen
    // edge moves back.
    void OnToggleSize();
    // 0x697120: the world overview centred on the player.
    void OnShowWorldOverview();
    // 0x68EC00: the auto move toggles; the move controls follow.
    void OnToggleAutoMove();
    // 0x68E3A0: the destination dwDestination was chosen: the pending destination message box (type
    // m_nDestinationBoxType) is answered; the map hides. 0.
    int  OnDestinationConfirmed(DWORD dwDestination, int nArg);

    // --- geometry ---
    // 0x68E100: the four 4 x 4 corner quads of the window edge at the corners of m_rcViewport.
    void UpdateBorderVertices();
    // 0x68E2E0: point lies in m_rcViewport.
    bool IsPointInViewport(POINT point) const;
    // 0x68E360: run (60 ms) or stop the strut effect timer (TIMER_REFRESH).
    void EnableRefreshTimer(bool bEnable);
    // 0x68E510: the player's position on the current map picture and the position of the instance
    // entrance when the player is in an instance region.
    void UpdatePlayerMapPosition(int nUnused);
    // 0x68E8B0: the local map (ids 1 .. m_nLocalMapCount - 1) whose area holds the position vPos of
    // region wRegion; 0 when none.
    DWORD FindMapIdAtPosition(WORD wRegion, D3DXVECTOR3 vPos);
    // 0x68EAE0: the auto move button's text and the world button by the auto move.
    void UpdateAutoMoveControls();
    // 0x68EBA0: the auto move flag; the move controls follow.
    void SetAutoMove(BYTE bAutoMove);
    // 0x68EF80: the title of the map dwMapId (bLocal 0: the world overview; a fortress map adds its
    // occupying guild); the world button shows on a local map.
    void UpdateMapTitle(int bLocal, DWORD dwMapId);
    // 0x68F200: the tooltip next to rcTarget ({x, y, cx, cy}) of a fortress link of the world overview
    // (dwId its fortress map) or of a fortress structure (dwId its event zone, pMarker its marker).
    void ShowFortressTooltip(DWORD dwId, RECT rcTarget, SMapMarker* pMarker);
    // 0x68FFA0 (stdcall, this unused): the name (Option1 column) of the fortress map whose region
    // rectangle holds wRegion (its id into *pMapId); empty when none.
    static LWString FindMapContainingRegion(WORD wRegion, D3DXVECTOR3 vPos, DWORD* pMapId);
    // 0x6900B0: the title of the size mode (the small view of a fortress map shows the occupying
    // guild only).
    void RefreshTitle();
    // 0x690E40: the map picture (one picture or the world overview tiles) at the view; the overlays
    // follow.
    void UpdateMapGeometry();
    // 0x691290: the map scrolls by (dx, dy), clamped so the picture keeps covering the view; the
    // overlays move along.
    void ScrollMap(int dx, int dy);
    // 0x6915B0: the large view (652 x 424) becomes the small one (268 x 296) or back; the buttons
    // move along.
    void ToggleMapSize();
    // 0x6916E0: the structure markers, the markers +0x9860 and the animated markers (their textures
    // released); the blink timer stops.
    void ClearMapMarkers();
    // 0x691D90: the overlays (the icon pictures released), then ClearMapMarkers.
    void ClearMapOverlays();
    // 0x691EE0: the map scrolls so that the player marker is at the centre of the view.
    void CenterOnPlayer();
    // 0x692180: the destination markers (CGlobalDataManager 0x927850) with their normal / focus /
    // press pictures; the destination quad frames; the window control 30.
    void LoadDestinationMarkers();
    // 0x692C70: the NPCs of the quest selected in the quest window.
    void DrawQuestNpcMarkers();
    // 0x693000: the objects skills placed (CSkillRunTimeManager entries) with the hunting point sign,
    // turned by their yaw.
    void DrawHuntingPointMarkers();
    // 0x693520: the map picture (one picture or the world overview tiles).
    void DrawMapTiles();
    // 0x693660: the icon overlays, then the text overlays.
    void DrawMapOverlays();
    // 0x6937E0: the four window edge corners.
    void DrawWindowBorder();
    // 0x6938C0: the markers of a fortress map: the structures (not the barricades), the markers
    // +0x9860 and the animated markers when shown.
    void DrawStructureMarkers();
    // 0x694180: the selected marker with the strut effect over it.
    void DrawSelectedMarker();
    // 0x6947B0: the destination markers (the hovered one takes the animated destination frame).
    void DrawDestinationMarkers();
    // 0x694B20: the training camp members and party members of the player's area in the field (the
    // name of the first one under the cursor shown above it) and the player's sign turned by its yaw.
    void DrawPlayerAndPartyMarkers();
    // 0x695940: the structure markers of the current fortress map take their structures' icons again
    // and the picture of their state.
    void RefreshFortressMap();
    // 0x695E80: the markers of the current fortress map: a gate per barricade zone, a structure marker
    // per structure zone.
    void RefreshMapMarkers();
    // 0x696590: the overlays of the map dwMapId (worldmap_localinfo.txt), then the markers.
    void LoadMapOverlays(DWORD dwMapId);
    // 0x696CA0: the map dwMapId becomes the current one (bLocal its map mode): its title, picture,
    // world rectangle and scale, its overlays.
    void SelectMap(int bLocal, DWORD dwMapId);
    // 0x696F10: the destination mode (nMode 1: the world overview centred on the player, the controls
    // hidden, the destination box nBoxType waits); otherwise back to normal.
    void SetDestinationMode(int nMode, int nBoxType);
    // 0x697000: the map at the player's position becomes the current one (the first update).
    void InitializeCurrentMap();
    // 0x6984B0: the region of the player changed: on a fortress map the structure markers follow
    // their structures (blinking while damaged), the gates of the player's union's fortress follow
    // their barricades; the blink timer runs.
    void OnRegionChanged();

    // --- parts of the original bodies (ours) ---
    DWORD FindPlayerMapId();
    void  GetMarkerOffset(WORD wRegion, const D3DXVECTOR3* pPos, float* pdx, float* pdz);
    void  PlaceOverlay(SMapOverlay* pOverlay, int nX, int nY);
    void  SetOverlayQuad(SMapOverlay* pOverlay, int nScreenX, int nScreenY, int nWidth, int nHeight);
    void  LayoutOverlay(SMapOverlay* pOverlay);
    char  OnMapMouseMove(int x, int y);
    char  OnMapButtonDown(int x, int y);
    char  OnMapButtonUp(int x, int y);
    SMapMarker* FindPressedMarkerAt(LList<SMapMarker*>::Type* pList, int x, int y);
    void  GetMemberMarkerCenter(WORD wRegionId, const D3DXVECTOR3& vPlace, CIGIDObject* pObject, float* pfCenterX,
                                float* pfCenterY);
    float SetMemberMarkerQuad(SMapQuad* pQuad, float fCenterX, float fCenterY);
    void  ProjectToMapPicture(WORD wRegion, float fX, float fZ, float* pX, float* pY);
    static void FinishTooltip(CIFHelperBubbleWindow* pBubble, const RECT* pTarget);
    bool  IsCursorOnMarker(const SMapQuad& quad) const;
    void  CollectFortressZones(CWorldMap_MapInfo* pInfo, LVector<SEventZoneRecord*>::Type* pZones);

public:
    BYTE                        m_bMapInitialized;          // +0x7BC InitializeCurrentMap ran (ctor 0; SetVisible clears it when the map changed)
    BYTE                        m_ab7BD[3];
    POINT                       m_ptPrevCursor;             // +0x7C0 the cursor of the previous drag step
    POINT                       m_ptCursor;                 // +0x7C8 the cursor (the party draw names the marker under it)
    DWORD                       m_dwMapId;                  // +0x7D0 the current map (1 .. 1000 local, 1001 .. fortress; ctor 0)
    BYTE                        m_bCenteredOnce;            // +0x7D4 the first SetVisible centred on the player (ctor 0)
    BYTE                        m_bAutoMovePending;         // +0x7D5 the auto move (ctor 0; OnCreate 1)
    BYTE                        m_b7D6;                     // +0x7D6 (ctor 1)
    BYTE                        m_bShowMarkers9860;         // +0x7D7 the markers +0x9860 are drawn (fortress maps; ctor 0)
    BYTE                        m_bShowAnimatedMarkers;     // +0x7D8 the animated markers are drawn (fortress maps; ctor 0)
    BYTE                        m_bShowSelectedMarker;      // +0x7D9 the selected marker is drawn (ctor 0)
    BYTE                        m_bUnionHoldsFortress;      // +0x7DA the player's guild or union occupies the area's fortress (ctor 0)
    BYTE                        m_b7DB;
    LString                     m_strMapTexture;            // +0x7DC the picture of the current local map (SelectMap)
    IDirect3DTexture9*          m_pMapTexture;              // +0x7F8 its cached texture (ctor NULL)
    IDirect3DTexture9*          m_apEdgeTex[BORDER_QUAD_COUNT];   // +0x7FC wmap_window_edge_1 / 2 / 4 / 3 (ctor NULL)
    IDirect3DTexture9*          m_pCharacterSignTex;        // +0x80C mm_sign_character
    IDirect3DTexture9*          m_pPartySignTex;            // +0x810 wmap_sign_party
    IDirect3DTexture9*          m_pApprenticeSignTex;       // +0x814 wmap_sign_apprenticeship
    IDirect3DTexture9*          m_pQuestNpcSignTex;         // +0x818 wmap_sign_questnpc
    IDirect3DTexture9*          m_pHuntingPointSignTex;     // +0x81C wmap_sign_huntingpoint
    IDirect3DTexture9*          m_pStrutEffectTex;          // +0x820 icon\strut_effect
    IDirect3DTexture9*          m_aapWorldTileTex[WORLD_TILE_COLUMNS][WORLD_TILE_ROWS];     // +0x824
    SMapQuad                    m_aaWorldTileQuads[WORLD_TILE_COLUMNS][WORLD_TILE_ROWS];    // +0xDD0
    SMapQuad                    m_fullMapQuad;              // +0x95F0 the single-picture map
    SMapQuad                    m_aBorderQuads[BORDER_QUAD_COUNT];   // +0x9650 the window edge corners
    float                       m_fPlayerX;                 // +0x97D0 the player's position on the map picture
    float                       m_fPlayerY;                 // +0x97D4
    float                       m_fInstancePlayerX;         // +0x97D8 ... of the instance entrance in an instance region
    float                       m_fInstancePlayerY;         // +0x97DC
    D3DXVECTOR3                 m_vPlayerPos;               // +0x97E0 the player's position in its region (UpdatePlayerMapPosition)
    float                       m_fPlayerAngle;             // +0x97EC its yaw - PI / 2
    int                         m_nSizeMode;                // +0x97F0 SIZE_* (ctor 0)
    int                         m_nMapMode;                 // +0x97F4 MAP_MODE_* (ctor 0)
    DWORD                       m_dw97F8;                   // +0x97F8 (ctor 0)
    RECT                        m_rcViewport;               // +0x97FC {x, y, cx, cy} (UpdateViewport)
    int                         m_nMapLeft;                 // +0x980C the world X / Z the map picture covers (SelectMap)
    int                         m_nMapTop;                  // +0x9810
    int                         m_nMapRight;                // +0x9814
    int                         m_nMapBottom;               // +0x9818
    float                       m_fScaleX;                  // +0x981C world units per picture pixel
    float                       m_fScaleY;                  // +0x9820
    DWORD                       m_dwPressedLink;            // +0x9824 the link map of the map icon pressed (world overview; ctor 0)
    DWORD                       m_dwPressedMarkerId;        // +0x9828 the id of the marker pressed (local map; ctor 0)
    SMapMarker*                 m_pSelectedMarker;          // +0x982C the marker clicked last (ctor NULL)
    DWORD                       m_adw9830[2];               // +0x9830
    CIFWnd*                     m_pWnd7;                    // +0x9838 control 7, placed by ToggleMapSize
    CIFWnd*                     m_pWorldButton;             // +0x983C control 6: back to the world overview
    CWorldMap_MapInfo*          m_pMapInfo;                 // +0x9840 the current world / local map (ctor NULL)
    BYTE                        m_byMarkerFrame;            // +0x9844 the frame (0 / 1) of the animated markers (ctor 0)
    BYTE                        m_ab9845[3];
    LList<SMapOverlay*>::Type   m_listOverlays;             // +0x9848 the overlays of the current map (owned)
    LList<SMapMarker*>::Type    m_listStructureMarkers;     // +0x9854 the fortress structures (owned; "_d" / "_r" blink pictures)
    LList<SMapMarker*>::Type    m_listMarkers9860;          // +0x9860 the gates (owned)
    LList<SMapMarker*>::Type    m_listAnimatedMarkers;      // +0x986C the animated gates (owned; two frames side by side)
    LList<SMapMarker*>::Type    m_listDestinationMarkers;   // +0x9878 the destinations (owned)
    SMapQuad                    m_destinationQuad;          // +0x9884 the hovered destination's texture coordinates (timer 13)
    SMapQuad                    m_aDestinationFrames[2];    // +0x98E4 the two halves of the picture
    CIFButtonPopup*             m_pDestinationPopup;        // +0x99A4 control 30 (ctor NULL; the destructor deletes it)
    CIFMessageBox*              m_pDestinationBox;          // +0x99A8 (ctor NULL)
    DWORD                       m_dwDestinationSelection;   // +0x99AC (OnDestinationConfirmed)
    BYTE                        m_bDestinationMode;         // +0x99B0 (ctor 0)
    BYTE                        m_ab99B1[3];
    int                         m_nDestinationBoxType;      // +0x99B4 (ctor 0)
    BYTE                        m_byEffectFrameU;           // +0x99B8 the strut effect's texture coordinate offsets (timer 11; ctor 0)
    BYTE                        m_byEffectFrameV;           // +0x99B9 (ctor 0)
    BYTE                        m_bBlinkPhase;              // +0x99BA which blink picture the structure markers show (ctor 0)
    BYTE                        m_b99BB;
    int                         m_nLocalMapCount;           // +0x99BC the world map infos without the fortress maps (ctor 0)

private:
    CIFWorldMap(const CIFWorldMap&);            // not defined
    CIFWorldMap& operator=(const CIFWorldMap&); // not defined
};

C_ASSERT(sizeof(CIFWorldMap) == 0x99C0);
C_ASSERT(offsetof(CIFWorldMap, m_bMapInitialized)      == 0x7BC);
C_ASSERT(offsetof(CIFWorldMap, m_ptPrevCursor)         == 0x7C0);
C_ASSERT(offsetof(CIFWorldMap, m_ptCursor)             == 0x7C8);
C_ASSERT(offsetof(CIFWorldMap, m_dwMapId)              == 0x7D0);
C_ASSERT(offsetof(CIFWorldMap, m_bAutoMovePending)     == 0x7D5);
C_ASSERT(offsetof(CIFWorldMap, m_bUnionHoldsFortress)  == 0x7DA);
C_ASSERT(offsetof(CIFWorldMap, m_strMapTexture)        == 0x7DC);
C_ASSERT(offsetof(CIFWorldMap, m_pMapTexture)          == 0x7F8);
C_ASSERT(offsetof(CIFWorldMap, m_apEdgeTex)            == 0x7FC);
C_ASSERT(offsetof(CIFWorldMap, m_pCharacterSignTex)    == 0x80C);
C_ASSERT(offsetof(CIFWorldMap, m_pStrutEffectTex)      == 0x820);
C_ASSERT(offsetof(CIFWorldMap, m_aapWorldTileTex)      == 0x824);
C_ASSERT(offsetof(CIFWorldMap, m_aaWorldTileQuads)     == 0xDD0);
C_ASSERT(offsetof(CIFWorldMap, m_fullMapQuad)          == 0x95F0);
C_ASSERT(offsetof(CIFWorldMap, m_aBorderQuads)         == 0x9650);
C_ASSERT(offsetof(CIFWorldMap, m_fPlayerX)             == 0x97D0);
C_ASSERT(offsetof(CIFWorldMap, m_vPlayerPos)           == 0x97E0);
C_ASSERT(offsetof(CIFWorldMap, m_fPlayerAngle)         == 0x97EC);
C_ASSERT(offsetof(CIFWorldMap, m_nSizeMode)            == 0x97F0);
C_ASSERT(offsetof(CIFWorldMap, m_nMapMode)             == 0x97F4);
C_ASSERT(offsetof(CIFWorldMap, m_rcViewport)           == 0x97FC);
C_ASSERT(offsetof(CIFWorldMap, m_nMapLeft)             == 0x980C);
C_ASSERT(offsetof(CIFWorldMap, m_fScaleY)              == 0x9820);
C_ASSERT(offsetof(CIFWorldMap, m_dwPressedLink)        == 0x9824);
C_ASSERT(offsetof(CIFWorldMap, m_pSelectedMarker)      == 0x982C);
C_ASSERT(offsetof(CIFWorldMap, m_pWnd7)                == 0x9838);
C_ASSERT(offsetof(CIFWorldMap, m_pMapInfo)             == 0x9840);
C_ASSERT(offsetof(CIFWorldMap, m_byMarkerFrame)        == 0x9844);
C_ASSERT(offsetof(CIFWorldMap, m_listOverlays)         == 0x9848);
C_ASSERT(offsetof(CIFWorldMap, m_listStructureMarkers) == 0x9854);
C_ASSERT(offsetof(CIFWorldMap, m_listMarkers9860)      == 0x9860);
C_ASSERT(offsetof(CIFWorldMap, m_listAnimatedMarkers)  == 0x986C);
C_ASSERT(offsetof(CIFWorldMap, m_listDestinationMarkers) == 0x9878);
C_ASSERT(offsetof(CIFWorldMap, m_destinationQuad)      == 0x9884);
C_ASSERT(offsetof(CIFWorldMap, m_aDestinationFrames)   == 0x98E4);
C_ASSERT(offsetof(CIFWorldMap, m_pDestinationPopup)    == 0x99A4);
C_ASSERT(offsetof(CIFWorldMap, m_dwDestinationSelection) == 0x99AC);
C_ASSERT(offsetof(CIFWorldMap, m_bDestinationMode)     == 0x99B0);
C_ASSERT(offsetof(CIFWorldMap, m_nDestinationBoxType)  == 0x99B4);
C_ASSERT(offsetof(CIFWorldMap, m_byEffectFrameU)       == 0x99B8);
C_ASSERT(offsetof(CIFWorldMap, m_nLocalMapCount)       == 0x99BC);

// 0x00EEA55C: the CIFWorldMap runtime-class record (defined in CIFWorldMap.cpp).
extern SGWndRuntimeClass g_CIFWorldMapRuntimeClass;
