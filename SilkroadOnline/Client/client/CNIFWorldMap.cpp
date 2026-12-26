#include "Landscape/MapEngine/SWorld.h"          // g_World, ComputeRegionPositionDelta (first: winsock2.h)
#include "NavMesh_new/RegionManagerBody.h"      // SNavCallBack (the event zones' objects)
#include "CNIFWorldMap.h"
#include "CNIFWorldMapGuide.h"
#include "CWorldMapGuideData.h"
#include "CNIFVerticalSpinButtonCtrl.h"
#include "CNIFCheckBox.h"
#include "CNIFEdit.h"                           // SetNIFClippedViewport / ResetViewport
#include "CIFMessageBox.h"
#include "CIFButtonPopup.h"
#include "CIFHelperBubbleWindow.h"
#include "CGInterface.h"                        // g_pCGInterface, GetMessageBoxManager, GetHelperBubble
#include "CMessageBoxManager.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestManager.h"
#include "SQuest.h"
#include "CQuestData.h"
#include "CNIFQuest.h"                          // CNIFQuest::s_dwSelectedQuestId
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName / ReleaseCachedTextureNow
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CRStateMgr.h"                         // g_RStateMgr
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildInfo.h"
#include "SAllianceGuild.h"
#include "CFTPRuntimeTexture.h"
#include "SSiegeFortressReward.h"
#include "SMapMarker.h"
#include "SMapOverlay.h"
#include "SCustomMapTile.h"
#include "SGuildMarkGroup.h"
#include "CICUser.h"
#include "SSiegeFortressRecord.h"
#include "SOptionalTeleport.h"
#include "WorldMapMapData.h"
#include "Data/CCharacterData.h"
#include "SStructNameRecord.h"
#include "SEventZoneRecord.h"
#include "WorldMapDungeonData.h"
#include "WorldMapInstanceData.h"
#include "CGFontTexture.h"
#include "SPartyMember.h"
#include "SPartyInfo.h"
#include "STrainingCampMember.h"
#include "STrainingCampInfo.h"
#include "LinearAlgebraAX.h"                    // CLinearAlgebraAX
#include "CIGIDObject.h"                        // GetGidObject
#include "CSkillRunTimeManager.h"               // g_pCGInterface->m_pSkillRunTime (hunting points)
#include "Data/SObjectDefinition.h"             // strNameStrID
#include "CGame.h"                              // g_Game.m_pMediaFM
#include "CD3DApplication.h"                    // g_pd3dDevice
#include "DDJTexture.h"                         // LoadJmxDdjTextureFromFileSystem
#include "StringConvert.h"                      // MultiToLWString / WideToLString
#include "WorldMap_DungeonMapInfo.h"
#include "WorldMap_InstanceInfo.h"
#include "WorldMap_LocalInfo.h"
#include "WorldMap_MapInfo.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CIFWnd.h"                             // FormatToStaticWString
#include "SIFTVariable.h"                       // Vector4
#include "IFTText.h"                            // IsPointInRect (0xB35290)
#include "NavMesh_new/RegionID.h"               // NavPlace
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>
#include <stdio.h>                              // _snprintf_s
#include <string.h>                             // memset
#include <wchar.h>                              // swprintf_s
#include <math.h>                               // fabs
#include <new>                                  // placement new
#include "WStringFormat.h"               // FormatWString (0x653A20)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE933C: "CNIFWorldMap", sizeof 0x229EC, base CNIFMainFrame (registered at 0xD6A120).
SGWndRuntimeClass g_CNIFWorldMapRuntimeClass("CNIFWorldMap", CNIFWorldMap::CreateObject,
                                             CNIFWorldMap::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                             sizeof(CNIFWorldMap), 0);

// 0xD99074: the CNIFWorldMap message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFWorldMap, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWorldMap::OnBindControls)           // 0x620F70
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFWorldMap::OnToggleSize)                              // 0x61EE80
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CNIFWorldMap::OnShowWorldOverview)                       // 0x6231E0
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CNIFWorldMap::OnToggleGuidePanel)                      // 0x617ED0
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CNIFWorldMap::OnToggleAutoMove)                        // 0x617EB0
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CNIFWorldMap::OnMonsterAreaToggle)                     // 0x6255C0
    MSGMAP_ENTRY(0x807A, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWorldMap::OnDestinationConfirmed)   // 0x60F5F0
END_MSGMAP()

// --- unported callees ---

namespace
{
    // The textures the window loads by name (released by the destructor).
    const char* const s_apszFixedTextures[] =
    {
        "interface\\worldmap\\wmap_window_edge_1.ddj",
        "interface\\worldmap\\wmap_window_edge_2.ddj",
        "interface\\worldmap\\wmap_window_edge_3.ddj",
        "interface\\worldmap\\wmap_window_edge_4.ddj",
        "interface\\minimap\\mm_sign_character.ddj",
        "interface\\worldmap\\wmap_sign_party.ddj",
        "interface\\worldmap\\wmap_sign_apprenticeship.ddj",
        "interface\\worldmap\\wmap_sign_questnpc.ddj",
        "interface\\worldmap\\wmap_sign_huntingpoint.ddj",
    };

    // The world overview tiles: map_world_<x>x<z>.ddj for x 46 .. 174 and z 113 .. 73 (step 4).
    const int kWorldTileFirstX = 46;
    const int kWorldTileEndX   = 178;
    const int kWorldTileFirstZ = 113;
    const int kWorldTileEndZ   = 69;
    const int kWorldTileStep   = 4;
    const int kWorldTileSize   = 128;   // pixels per world overview tile

    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFWorldMap.cpp";

    const DWORD kMapFVF        = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104
    const int kBorderSize      = 4;     // the window edge corner quads
    const int kRegionCellSize  = 192;   // world units / 10 per region
    const int kRegionOriginX   = 135;   // the region the world X / Z coordinates count from
    const int kRegionOriginZ   = 92;
    const int kRegionPixels    = 32;    // map pixels per region on the world overview
    const WORD kInstanceRegionBit = 0x8000;
    const DWORD kFortressMapIdFirst = 1001;   // the fortress maps 1001 ..
    const int   kDungeonMapIdFirst  = 2001;   // the dungeon maps 2001 ..
    const DWORD kLocalMapIdLast     = 1000;
    const float kHalfPi        = 1.5707964f;
    const float kTexelOffset   = 0.5f;
    enum
    {
        CONTROL_FLOOR_SELECTOR  = 4,
        CONTROL_WORLD_BUTTON    = 6,
        CONTROL_7               = 7,
        CONTROL_GUIDE           = 11,
        CONTROL_GUIDE_SIDE      = 13,
        CONTROL_GUIDE_SIDE_ARROW = 15,
        CONTROL_AUTO_MOVE       = 20,
        CONTROL_SIZE_BUTTON     = 26,
        CONTROL_30              = 30,
        CONTROL_MONSTER_AREA    = 31,
    };
    const int kTooltipWidth    = 200;   // the overlay / structure tooltips
    const DWORD kUntintedTexel = 0xFFFFFF;   // a monster area tile's cell left untinted
    const float kRegionUnits = 1920.0f;   // world units per region
    const WORD kStructureMarkerSize = 24;   // the fortress structure markers (RefreshMapMarkers)
    const unsigned short kPopupButtonWidth  = 155;   // the destination popup's buttons
    const unsigned short kPopupButtonHeight = 22;
    const wchar_t s_szBarricadeZone[] = L"BARRICADE";         // 0xD99A90: SEventZoneRecord::strZoneType
    const wchar_t s_szHeadquartersZone[] = L"HEADQUARTERS";   // 0xD9954C
    const char s_szGateTexture[] = "interface\\worldmap\\map\\gate.ddj";
    const char s_szAnimatedGateTexture[] = "interface\\worldmap\\map\\gate_ani.ddj";
    const int kDungeonQuadColumnBase = 124;   // DrawPlayerAndPartyMarkers: the dungeon row base quad's column origin
    const DWORD kQuestMonsterAreaColor = 0x80E9C624;   // the monster areas of a quest's targets (ShowTargetLocations)
    const wchar_t s_szQuestIcon[] = L"interface\\worldmap\\wmap_quest_icon.ddj";
    const wchar_t s_szFieldMapName[] = L"field";   // 0xD99DC0: the world overview's map name
    const wchar_t s_szMonsterAreaIcon[] = L"interface\\worldmap\\wmap_monster_icon.ddj";   // 0xD99D18
    const BYTE kQuestKindTargetList = 8;   // SQuestInfo::m_byte10: the quest lists its target ids (m_ids)
    const int kViewportLeft    = 6;
    const int kViewportTop     = 34;
    const int kMarkerFrameIntervalMs = 500;

    // 0x00EE9338: which destination frame timer 13 showed last.
    BYTE s_bDestinationFrame = 0;

    // The positions of quad pQuad: the rectangle (left, top) .. (right, bottom), clockwise from the top left.
    void SetQuadRect(SMapQuad* pQuad, int left, int top, int right, int bottom)
    {
        pQuad->SetRect((float)left, (float)top, (float)right, (float)bottom);
    }

    // (x, y) lies inside quad (strictly; its top left and right / bottom edges).
    bool IsPointInQuad(const SMapQuad& quad, int x, int y)
    {
        return quad.aVertices[0].x < (float)x && quad.aVertices[1].x > (float)x
            && quad.aVertices[0].y < (float)y && quad.aVertices[2].y > (float)y;
    }

    // The tooltip target of a marker / overlay quad: its rectangle {x, y, cx, cy} two pixels in.
    RECT GetTooltipTarget(const SMapQuad& quad)
    {
        RECT rc;
        rc.left = (int)quad.aVertices[0].x + 2;
        rc.top = (int)quad.aVertices[0].y + 2;
        rc.right = (int)(quad.aVertices[2].x - quad.aVertices[0].x) - 2;
        rc.bottom = (int)(quad.aVertices[2].y - quad.aVertices[0].y) - 2;
        return rc;
    }

    // The positions of pQuad moved by the texel offset.
    void ApplyTexelOffset(SMapQuad* pQuad)
    {
        pQuad->Offset(-kTexelOffset, -kTexelOffset);
    }

    // pTexture on pQuad (the FVF is set by the caller).
    void DrawQuad(IDirect3DTexture9* pTexture, const SMapQuad* pQuad)
    {
        g_RStateMgr.SetTexture(0, pTexture);
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, pQuad->aVertices, sizeof(SIFVertex));
    }

    // The text pszKey of the text table.
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }

    // The picture name without its ".ddj" plus pszSuffix and ".ddj".
    LString MakeVariantName(const LString& strPicture, const char* pszSuffix)
    {
        LString strName(strPicture.substr(0, strPicture.size() - 4));
        strName.append(pszSuffix);
        strName.append(".ddj");
        return strName;
    }
}

// 0x620C80
CNIFWorldMap::CNIFWorldMap()   // : CNIFMainFrame() (0x4799C0)
    : m_bMapInitialized(0),
      m_dwMapId(0),
      m_bCenteredOnce(0),
      m_bAutoMovePending(0),
      m_b7B2(1),
      m_bShowMarkers9840(0),
      m_bShowAnimatedMarkers(0),
      m_bShowSelectedMarker(0),
      m_bUnionHoldsFortress(0),
      m_pMapTexture(NULL),
      m_fInstancePlayerX(0.0f),
      m_fInstancePlayerY(0.0f),
      m_nSizeMode(SIZE_LARGE),
      m_nMapMode(MAP_MODE_WORLD),
      m_dw97D4(0),
      m_dwPressedLink(0),
      m_dwPressedMarkerId(0),
      m_pSelectedMarker(NULL),
      m_pMapInfo(NULL),
      m_byMarkerFrame(0),
      m_pDestinationPopup(NULL),
      m_pDestinationBox(NULL),
      m_bDestinationMode(0),
      m_nDestinationBoxType(0),
      m_byEffectFrameU(0),
      m_byEffectFrameV(0),
      m_bBlinkPhase(0),
      m_pFloorSelector(NULL),
      m_pDungeonInfo(NULL),
      m_pMonsterAreaCheck(NULL),
      m_bAutoMoveSuspended(0),
      m_bCustomMapActive(0),
      m_nLocalMapCount(0)
{
    m_strMapTexture.assign("");
    for ( int i = 0; i < BORDER_QUAD_COUNT; ++i )
        m_apEdgeTex[i] = NULL;
    memset(m_aapDungeonTileTex, 0, sizeof(m_aapDungeonTileTex));
}

// 0x621ED0: the custom map picture, the overlays, every texture the window loaded by name, the
// destination popup, the dungeon tiles, the custom overlays and the guild marks; the containers free
// themselves; then ~CNIFMainFrame (0x479A30).
CNIFWorldMap::~CNIFWorldMap()
{
    if ( !m_strMapTexture.empty() )
    {
        ReleaseCachedTextureNow(m_strMapTexture);
        m_strMapTexture.assign("");
        m_pMapTexture = NULL;
    }
    ClearMapOverlays();
    const int nFixedTextures = sizeof(s_apszFixedTextures) / sizeof(s_apszFixedTextures[0]);
    for ( int i = 0; i < nFixedTextures; ++i )
        ReleaseCachedTextureByName(LString(s_apszFixedTextures[i]));

    char szName[256];
    for ( int x = kWorldTileFirstX; x < kWorldTileEndX; x += kWorldTileStep )
    {
        for ( int z = kWorldTileFirstZ; z > kWorldTileEndZ; z -= kWorldTileStep )
        {
            _snprintf_s(szName, sizeof(szName), _TRUNCATE, "interface\\worldmap\\map\\map_world_%dx%d.ddj", x, z);
            ReleaseCachedTextureByName(LString(szName));
        }
    }
    // Not in the original (fix): 0x621ED0 frees the list nodes without releasing the markers.
    ClearMapDestinationMarkers(m_listDestinationMarkers);
    CGWnd::ScheduleWindowDelete(m_pDestinationPopup);

    if ( m_pDungeonInfo )
    {
        // The dungeon tiles: <prefix><x>x<z>.ddj, x from anArea[5] up, z from anArea[6] down.
        const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
        for ( int nColumn = 0; nColumn < pDungeon->anArea[1]; ++nColumn )
        {
            for ( int nRow = 0; nRow < pDungeon->anArea[2]; ++nRow )
            {
                _snprintf_s(szName, sizeof(szName), _TRUNCATE, "%s%dx%d.ddj", pDungeon->strTexture.c_str(),
                            pDungeon->anArea[5] + nColumn, pDungeon->anArea[6] - nRow);
                ReleaseCachedTextureByName(LString(szName));
            }
        }
    }
    ClearCustomMapOverlays();
    ClearGuildMarks();
}

// 0x621E60
CNIFWorldMap* CNIFWorldMap::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFWorldMap));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFWorldMap();
}

// 0x60F2E0
void CNIFWorldMap::DestroyObject(CNIFWorldMap* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFWorldMap();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x620F40)
void* CNIFWorldMap::GetClassMetadataAddress()
{
    return &g_CNIFWorldMapRuntimeClass;
}

// slot 1 (0x620F60): the dword at record+0x0C (0xEE9348).
INT_PTR CNIFWorldMap::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFWorldMapRuntimeClass.pParent;
}

// slot 3 (0x60F330)
void* CNIFWorldMap::GetSharedDispatchMetadata()
{
    return &g_CNIFWorldMapMessageMap;
}

// slot 5 (0x6191D0)
void CNIFWorldMap::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_MARKER_FRAME:
        if ( ++m_byMarkerFrame >= 2 )
            m_byMarkerFrame = 0;
        break;
    case TIMER_REFRESH:
        // The strut effect's texture coordinate offsets (each wraps at 1).
        if ( ++m_byEffectFrameU < 1 )
            break;
        ++m_byEffectFrameV;
        m_byEffectFrameU = 0;
        if ( m_byEffectFrameV < 1 )
            break;
        m_byEffectFrameV = 0;
        m_byEffectFrameU = 0;
        break;
    case TIMER_BLINK:
        m_bBlinkPhase = !m_bBlinkPhase;
        for ( LList<SMapMarker*>::Type::iterator it = m_listStructureMarkers.begin(); it != m_listStructureMarkers.end(); ++it )
        {
            SMapMarker* pMarker = *it;
            if ( pMarker->bBlink )
                pMarker->pTexture = pMarker->apTexAlt[m_bBlinkPhase];
        }
        break;
    case TIMER_DESTINATION:
        if ( s_bDestinationFrame )
        {
            m_destinationQuad = m_aDestinationFrames[0];
            s_bDestinationFrame = 0;
        }
        else
        {
            s_bDestinationFrame = 1;
            m_destinationQuad = m_aDestinationFrames[1];
        }
        break;
    }
}

// slot 10 (0x60F340)
char CNIFWorldMap::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 12 (0x624360)
void CNIFWorldMap::UpdateChildrenAndOrder()
{
    if ( !m_bMapInitialized && g_pLocalPlayer )
        InitializeCurrentMap();
}

// slot 13 (0x624380)
int CNIFWorldMap::DispatchEnabledPhases()
{
    CNIFFrame::DispatchEnabledPhases();
    SetNIFClippedViewport(&m_rcViewport);
    DrawMapTiles();
    DrawCustomMapTiles();
    DrawMapOverlays();
    DrawGuildMarks();
    DrawCustomMapOverlays();
    if ( m_bDestinationMode == 1 )
        DrawDestinationMarkers();
    DrawStructureMarkers();
    if ( m_bShowSelectedMarker )
        DrawSelectedMarker();
    DrawQuestNpcMarkers();
    DrawHuntingPointMarkers();
    DrawPlayerAndPartyMarkers();

    if ( m_bAutoMovePending )
    {
        // The auto move follows the player to the map at its position.
        const DWORD dwMapId = FindPlayerMapId();
        if ( m_dwMapId != dwMapId )
        {
            if ( dwMapId && dwMapId < DUNGEON_MAP_ID_FIRST )
            {
                SelectMap(MAP_MODE_LOCAL, dwMapId);
            }
            else if ( dwMapId <= DUNGEON_MAP_ID_FIRST )
            {
                // No map (0) or the map 2000: the world overview, unless the player is in a fortress.
                if ( !g_pLocalPlayer->QuerySiegeFortress() )
                    SelectMap(MAP_MODE_WORLD, 0);
            }
            else
            {
                m_nMapMode = MAP_MODE_DUNGEON;
                SelectDungeonMap(dwMapId);
            }
        }
        CenterOnPlayer();
    }
    DrawWindowBorder();
    ResetViewport();

    // The floor selector follows the floor of the shown dungeon map (the auto move steps it there, the
    // manual mode shows the floor it selects).
    if ( m_nMapMode == MAP_MODE_DUNGEON && m_pDungeonInfo )
    {
        const int nShownFloor = m_pDungeonInfo->GetData()->byType - 1;
        if ( !m_bAutoMovePending )
        {
            if ( m_pFloorSelector->m_nValue != nShownFloor )
                SelectDungeonFloor(m_dwMapId, m_pFloorSelector->m_nValue + 1);
        }
        else if ( m_pFloorSelector->m_nValue != nShownFloor )
        {
            while ( m_pFloorSelector->m_nValue > m_pDungeonInfo->GetData()->byType - 1 )
                m_pFloorSelector->OnDownButton();
            while ( m_pFloorSelector->m_nValue < m_pDungeonInfo->GetData()->byType - 1 )
                m_pFloorSelector->OnUpButton();
        }
    }
    return 0;
}

// slot 17 (0x623220)
char CNIFWorldMap::DispatchInputTree(MSG* pMsg)
{
    const int x = pMsg->pt.x;
    const int y = pMsg->pt.y;
    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        return OnMapMouseMove(x, y);
    case WM_LBUTTONDOWN:
        return OnMapButtonDown(x, y);
    case WM_LBUTTONUP:
        return OnMapButtonUp(x, y);
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        return 1;
    default:
        return 0;
    }
}

// 0x623220 (WM_MOUSEMOVE): a drag scrolls the map; otherwise the tooltips of the fortress links,
// overlays, custom overlays and structure markers under the cursor, and the hovered destination.
char CNIFWorldMap::OnMapMouseMove(int x, int y)
{
    if ( GetFlag1F4() )
    {
        m_ptPrevCursor = m_ptCursor;
        m_ptCursor.x = x;
        m_ptCursor.y = y;
        ScrollMap(m_ptCursor.x - m_ptPrevCursor.x, m_ptCursor.y - m_ptPrevCursor.y);
        UpdatePlayerMapPosition(0);
        return 1;
    }
    m_ptCursor.x = x;
    m_ptCursor.y = y;
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();   // 0x798DB0
    bool bShown = false;

    // The overlays: on the world overview the fortress links (a link map id 1001 .. 1999), on a
    // local or dungeon map the icons of the map.
    if ( m_nMapMode == MAP_MODE_WORLD )
    {
        for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        {
            SMapOverlay* pOverlay = *it;
            const DWORD dwLink = (DWORD)pOverlay->nDirection;   // an icon's link map
            if ( dwLink <= kLocalMapIdLast || dwLink >= (DWORD)DUNGEON_MAP_ID_FIRST || pOverlay->nType != SMapOverlay::TYPE_ICON )
                continue;
            if ( IsPointInQuad(pOverlay->quad, x, y) )
            {
                ShowFortressTooltip(dwLink, GetTooltipTarget(pOverlay->quad), NULL);
                bShown = true;
                break;
            }
            pBubble->SetVisible(0);
        }
    }
    else if ( m_nMapMode == MAP_MODE_LOCAL || m_nMapMode == MAP_MODE_DUNGEON )
    {
        for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        {
            SMapOverlay* pOverlay = *it;
            if ( pOverlay->nType != SMapOverlay::TYPE_ICON || !IsOverlayOfCurrentMap(pOverlay, false) )
                continue;
            if ( IsPointInQuad(pOverlay->quad, x, y) )
            {
                ShowOverlayTooltip(pOverlay->strTooltip, GetTooltipTarget(pOverlay->quad));
                bShown = true;
                break;
            }
        }
    }

    // The custom overlays of the current map (not the ones linking a local or fortress map).
    bool bCustomShown = false;
    for ( LList<SMapOverlay*>::Type::iterator it = m_listCustomOverlays.begin(); it != m_listCustomOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( !IsOverlayOfCurrentMap(pOverlay, true) )
            continue;
        const DWORD dwLink = (DWORD)pOverlay->nDirection;
        if ( dwLink && dwLink <= (DWORD)DUNGEON_MAP_ID_FIRST )
            continue;
        if ( IsPointInQuad(pOverlay->quad, x, y) )
        {
            ShowOverlayTooltip(pOverlay->strTooltip, GetTooltipTarget(pOverlay->quad));
            bCustomShown = true;
            break;
        }
    }
    if ( !bCustomShown && !bShown )
        pBubble->SetVisible(0);

    // The structure markers of a fortress map.
    for ( LList<SMapMarker*>::Type::iterator it = m_listStructureMarkers.begin(); it != m_listStructureMarkers.end(); ++it )
    {
        if ( m_dwMapId <= kLocalMapIdLast || m_dwMapId >= (DWORD)DUNGEON_MAP_ID_FIRST )
            continue;
        SMapMarker* pMarker = *it;
        if ( IsPointInQuad(pMarker->quad, x, y) )
        {
            ShowFortressTooltip(pMarker->dwID, GetTooltipTarget(pMarker->quad), pMarker);
            break;
        }
        pBubble->SetVisible(0);
    }

    // The destination under the cursor shows its focus picture; the others (unless pressed) their
    // normal one.
    for ( LList<SMapMarker*>::Type::iterator it = m_listDestinationMarkers.begin(); it != m_listDestinationMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        if ( IsPointInQuad(pMarker->quad, x, y) )
        {
            pMarker->pTexture = pMarker->apTexAlt[0];
            return 1;
        }
        if ( !pMarker->bBlink )
            pMarker->pTexture = pMarker->pTexNormal;
    }
    return 1;
}

// 0x623220 (WM_LBUTTONDOWN): in the view: the press of a fortress link (world overview) or a
// structure marker (local map) is remembered and a drag starts; a pending auto move is suspended.
char CNIFWorldMap::OnMapButtonDown(int x, int y)
{
    m_dwPressedLink = 0;
    POINT pt = { x, y };
    if ( IsPointInViewport(pt) )
    {
        if ( m_bDestinationMode == 1 )
        {
            m_pDestinationPopup->SetVisible(0);
            for ( LList<SMapMarker*>::Type::iterator it = m_listDestinationMarkers.begin();
                  it != m_listDestinationMarkers.end(); ++it )
                (*it)->bBlink = 0;
        }
        if ( m_nMapMode == MAP_MODE_WORLD )
        {
            for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
            {
                SMapOverlay* pOverlay = *it;
                if ( pOverlay->nType == SMapOverlay::TYPE_ICON && IsPointInQuad(pOverlay->quad, x, y) )
                {
                    if ( pOverlay->nDirection )
                        m_dwPressedLink = (DWORD)pOverlay->nDirection;
                    break;
                }
            }
        }
        else if ( m_nMapMode == MAP_MODE_LOCAL )
        {
            // The last list with a marker under the cursor wins.
            if ( SMapMarker* pMarker = FindMarkerAt(&m_listStructureMarkers, x, y) )
            {
                if ( pMarker->dwID )
                    m_dwPressedMarkerId = pMarker->dwID;
            }
            if ( m_bShowMarkers9840 )
            {
                if ( SMapMarker* pMarker = FindMarkerAt(&m_listMarkers9840, x, y) )
                {
                    if ( pMarker->dwID )
                        m_dwPressedMarkerId = pMarker->dwID;
                }
            }
            if ( m_bShowAnimatedMarkers )
            {
                if ( SMapMarker* pMarker = FindMarkerAt(&m_listAnimatedMarkers, x, y) )
                {
                    if ( pMarker->dwID )
                        m_dwPressedMarkerId = pMarker->dwID;
                }
            }
        }
        SetFlag1F4(1);
        m_ptPrevCursor = pt;
        m_ptCursor = pt;
    }
    if ( m_bAutoMovePending )
    {
        m_bAutoMoveSuspended = 1;
        m_bAutoMovePending = 0;
    }
    return 1;
}

// 0x623220 (WM_LBUTTONUP): the end of a press: in the destination mode a pressed destination opens
// the popup of its teleports; on the world overview a released link opens its local or dungeon map;
// on a local map the released structure marker becomes the selected one.
char CNIFWorldMap::OnMapButtonUp(int x, int y)
{
    if ( !GetFlag1F4() )
        return 1;
    if ( m_bDestinationMode == 1 )
    {
        for ( LList<SMapMarker*>::Type::iterator it = m_listDestinationMarkers.begin();
              it != m_listDestinationMarkers.end(); ++it )
        {
            SMapMarker* pMarker = *it;
            if ( !IsPointInQuad(pMarker->quad, x, y) )
            {
                m_pDestinationPopup->SetVisible(0);
                continue;
            }
            pMarker->pTexture = pMarker->apTexAlt[1];
            pMarker->bBlink = 1;
            SOptionalTeleport* pTeleport = g_GlobalDataManager.FindOptionalTeleport((BYTE)pMarker->dwID);
            if ( pTeleport )
            {
                // One button per teleport of the destination's region (the hidden ones left out), or
                // the destination itself without a region.
                LVector<DWORD>::Type vecIds;
                m_pDestinationPopup->ResetPopupButtons();
                if ( pTeleport->dwRegion == (DWORD)-1 )
                {
                    m_pDestinationPopup->AddPopupButton(kPopupButtonWidth, kPopupButtonHeight, pTeleport->strName,
                                                        pTeleport->dwID);
                }
                else
                {
                    g_GlobalDataManager.GetOptionalTeleportsByRegion(pTeleport->dwRegion, &vecIds);
                    for ( unsigned int i = 0; i < vecIds.size(); ++i )
                    {
                        SOptionalTeleport* pEntry = g_GlobalDataManager.FindOptionalTeleport((BYTE)vecIds[i]);
                        if ( pEntry->byValue54 != 1 )
                            m_pDestinationPopup->AddPopupButton(kPopupButtonWidth, kPopupButtonHeight,
                                                                pEntry->strName, pEntry->dwID);
                    }
                }
                m_pDestinationPopup->SetVisible(1);
                m_pDestinationPopup->MoveTo((int)pMarker->quad.aVertices[3].x, (int)pMarker->quad.aVertices[3].y + 4);
            }
            break;
        }
        SetFlag1F4(0);
        return 1;
    }

    if ( m_nMapMode == MAP_MODE_WORLD )
    {
        // The released link must be the pressed one; a fortress link (1001 .. 1999) is passed over.
        for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        {
            SMapOverlay* pOverlay = *it;
            if ( pOverlay->nType != SMapOverlay::TYPE_ICON || !IsPointInQuad(pOverlay->quad, x, y) )
                continue;
            const DWORD dwLink = (DWORD)pOverlay->nDirection;
            if ( !dwLink || m_dwPressedLink != dwLink )
                break;
            if ( dwLink > kLocalMapIdLast && dwLink < (DWORD)DUNGEON_MAP_ID_FIRST )
                continue;
            if ( dwLink <= (DWORD)DUNGEON_MAP_ID_FIRST )
                SelectMap(1, dwLink);
            else
                SelectDungeonMap(dwLink);
            CenterOnPlayer();
            break;
        }
    }
    else if ( m_nMapMode == MAP_MODE_LOCAL )
    {
        bool bSelected = false;
        for ( LList<SMapMarker*>::Type::iterator it = m_listStructureMarkers.begin(); it != m_listStructureMarkers.end(); ++it )
        {
            SMapMarker* pMarker = *it;
            if ( IsPointInQuad(pMarker->quad, x, y) && pMarker->strName != s_szHeadquartersZone
                 && m_dwPressedMarkerId == pMarker->dwID )
            {
                bSelected = true;
                m_pSelectedMarker = pMarker;
                break;
            }
        }
        if ( m_bShowMarkers9840 )
        {
            if ( SMapMarker* pMarker = FindPressedMarkerAt(&m_listMarkers9840, x, y) )
            {
                bSelected = true;
                m_pSelectedMarker = pMarker;
            }
        }
        if ( m_bShowAnimatedMarkers )
        {
            if ( SMapMarker* pMarker = FindPressedMarkerAt(&m_listAnimatedMarkers, x, y) )
            {
                bSelected = true;
                m_pSelectedMarker = pMarker;
            }
        }
        if ( !bSelected )
            m_pSelectedMarker = NULL;
        m_dwPressedMarkerId = 0;
    }
    m_dwPressedLink = 0;
    SetFlag1F4(0);
    m_ptPrevCursor.x = x;
    m_ptPrevCursor.y = y;
    m_ptCursor.x = x;
    m_ptCursor.y = y;
    return 1;
}

// 0x623220 (part): the overlay pOverlay belongs to the shown map (the current local map - with bWorldModes
// also the world overview -, or the current dungeon map).
bool CNIFWorldMap::IsOverlayOfCurrentMap(const SMapOverlay* pOverlay, bool bWorldModes) const
{
    if ( m_pMapInfo && (bWorldModes ? (DWORD)m_nMapMode <= MAP_MODE_LOCAL : m_nMapMode == MAP_MODE_LOCAL) )
        return pOverlay->dwMapId == (DWORD)m_pMapInfo->m_Data.nID;   // GetData 0x96F4E0
    if ( m_nMapMode == MAP_MODE_DUNGEON && m_pDungeonInfo )
        return pOverlay->dwMapId == (DWORD)m_pDungeonInfo->GetData()->nID;
    return false;
}

// 0x623220 (part): the first marker of pList under (x, y); NULL when none.
SMapMarker* CNIFWorldMap::FindMarkerAt(LList<SMapMarker*>::Type* pList, int x, int y)
{
    for ( LList<SMapMarker*>::Type::iterator it = pList->begin(); it != pList->end(); ++it )
    {
        if ( IsPointInQuad((*it)->quad, x, y) )
            return *it;
    }
    return NULL;
}

// 0x623220 (part): the first marker of pList under (x, y) that is the pressed one; NULL when none.
SMapMarker* CNIFWorldMap::FindPressedMarkerAt(LList<SMapMarker*>::Type* pList, int x, int y)
{
    for ( LList<SMapMarker*>::Type::iterator it = pList->begin(); it != pList->end(); ++it )
    {
        if ( IsPointInQuad((*it)->quad, x, y) && m_dwPressedMarkerId == (*it)->dwID )
            return *it;
    }
    return NULL;
}

// slot 23 (0x624550)
int CNIFWorldMap::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        // The map at the player's position; a different map or mode initialises the map again.
        const DWORD dwMapId = FindPlayerMapId();
        const int nMapMode = ( dwMapId <= DUNGEON_MAP_ID_FIRST ) ? ( dwMapId != 0 ) : MAP_MODE_DUNGEON;
        if ( m_dwMapId != dwMapId )
            m_bMapInitialized = 0;
        if ( m_nMapMode != nMapMode )
            m_bMapInitialized = 0;
        if ( !m_bMapInitialized )
        {
            if ( g_pLocalPlayer )
                InitializeCurrentMap();
            if ( m_bAutoMovePending )
                CenterOnPlayer();
        }
        if ( !m_bCenteredOnce )
        {
            m_bCenteredOnce = 1;
            CenterOnPlayer();
        }
        const BYTE bFortressMap = ( m_dwMapId > kLocalMapIdLast && m_dwMapId < DUNGEON_MAP_ID_FIRST );
        m_bShowAnimatedMarkers = bFortressMap;
        m_bShowMarkers9840 = bFortressMap;

        // The player's guild or one of its union occupies the fortress of the player's area.
        m_bUnionHoldsFortress = 0;
        const LWString strFortressCode = g_GlobalDataManager.GetGameWorldConfigString(
            (BYTE)g_pLocalPlayer->GetAreaId(), LWString(L"REF_SIEGE_FORTRESS"));
        const LWString strOccupyGuild = g_GlobalDataManager.GetFortressGuildName(
            (BYTE)g_GlobalDataManager.FindMapCategoryIdByName(strFortressCode));
        SGuildInfo* pGuild = g_charDependentData.GetGuild();
        const LWString strOwnGuild = pGuild->strName;
        if ( !strOccupyGuild.empty() )
        {
            if ( strOwnGuild.compare(strOccupyGuild) == 0 )
            {
                m_bUnionHoldsFortress = 1;
            }
            else
            {
                for ( LMap<DWORD, SAllianceGuild*>::Type::iterator it = pGuild->mapAllianceGuilds.begin();
                      it != pGuild->mapAllianceGuilds.end(); ++it )
                {
                    if ( it->second->strName.compare(strOccupyGuild) == 0 )
                    {
                        m_bUnionHoldsFortress = 1;
                        break;
                    }
                }
            }
        }
        RefreshTitle();
        m_pGuide->ResetCategory();
        SetGuidePanelVisible(0);
    }
    else if ( m_bDestinationMode == 1 )
    {
        // A pending destination box closes.
        if ( g_pCGInterface )
        {
            CMessageBoxManager* pBoxes = g_pCGInterface->GetMessageBoxManager();
            if ( pBoxes->FindMessageBox(m_nDestinationBoxType) )
                pBoxes->CloseMessageBoxByWnd(pBoxes->FindMessageBox(m_nDestinationBoxType));
        }
        SetDestinationMode(0, 0);
    }
    if ( g_pCGInterface->GetHelperBubble() )
        g_pCGInterface->GetHelperBubble()->SetVisible(0);
    return CNIFWnd::SetVisible(bVisible);
}

// slot 38 (0x620550)
void CNIFWorldMap::MoveTo(int x, int y)
{
    POINT ptOld;
    GetPosition(&ptOld);
    CNIFWnd::MoveTo(x, y);
    UpdateViewport();
    ScrollMap(x - ptOld.x, y - ptOld.y);
    UpdateBorderVertices();
    UpdatePlayerMapPosition(0);
}

// slot 39 (0x621090)
void CNIFWorldMap::MoveToAlias(int x, int y)
{
    CNIFWorldMap::MoveTo(x, y);
}

// slot 40 (0x6160D0): LoadMapTextures.
void CNIFWorldMap::VirtualHook40()
{
    m_ptPrevCursor.x = 0;
    m_ptPrevCursor.y = 0;
    m_ptCursor.x = 0;
    m_ptCursor.y = 0;
    for ( int i = 0; i < BORDER_QUAD_COUNT; ++i )
    {
        m_aBorderQuads[i].SetDepth(1.0f, 0.1f);
        m_aBorderQuads[i].SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    }
    // The edge corners (top left, top right, bottom right, bottom left) and the signs.
    m_apEdgeTex[0] = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_window_edge_1.ddj"));
    m_apEdgeTex[1] = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_window_edge_2.ddj"));
    m_apEdgeTex[2] = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_window_edge_4.ddj"));
    m_apEdgeTex[3] = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_window_edge_3.ddj"));
    m_pCharacterSignTex = AcquireCachedTextureByName(LString("interface\\minimap\\mm_sign_character.ddj"));
    m_pPartySignTex = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_sign_party.ddj"));
    m_pApprenticeSignTex = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_sign_apprenticeship.ddj"));
    m_pQuestNpcSignTex = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_sign_questnpc.ddj"));
    m_pHuntingPointSignTex = AcquireCachedTextureByName(LString("interface\\worldmap\\wmap_sign_huntingpoint.ddj"));
    m_pStrutEffectTex = AcquireCachedTextureByName(LString("icon\\strut_effect.ddj"));
    UpdateBorderVertices();

    // The world overview tiles, column by column.
    m_dwMapId = 0;
    char szName[256];
    int nColumn = 0;
    for ( int x = kWorldTileFirstX; x < kWorldTileEndX; x += kWorldTileStep, ++nColumn )
    {
        int nRow = 0;
        for ( int z = kWorldTileFirstZ; z > kWorldTileEndZ; z -= kWorldTileStep, ++nRow )
        {
            _snprintf_s(szName, sizeof(szName), _TRUNCATE, "interface\\worldmap\\map\\map_world_%dx%d.ddj", x, z);
            m_aapWorldTileTex[nColumn][nRow] = AcquireCachedTextureByName(LString(szName));
            m_aaWorldTileQuads[nColumn][nRow].SetDepth(1.0f, 1.0f);
            m_aaWorldTileQuads[nColumn][nRow].SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
        }
    }
    m_fullMapQuad.SetDepth(1.0f, 0.1f);

    // The tiles of every dungeon map (2001 on; m_dwMapId counts them).
    m_dwMapId = kDungeonMapIdFirst;
    m_pDungeonInfo = g_GlobalDataManager.FindDungeonMapInfo(kDungeonMapIdFirst);
    while ( m_pDungeonInfo )
    {
        const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
        for ( int nTileColumn = 0; nTileColumn < pDungeon->anArea[1]; ++nTileColumn )
        {
            for ( int nTileRow = 0; nTileRow < pDungeon->anArea[2]; ++nTileRow )
            {
                _snprintf_s(szName, sizeof(szName), _TRUNCATE, "%s%dx%d.ddj", pDungeon->strTexture.c_str(),
                            pDungeon->anArea[5] + nTileColumn, pDungeon->anArea[6] - nTileRow);
                m_aapDungeonTileTex[nTileColumn][nTileRow] = AcquireCachedTextureByName(LString(szName));
            }
        }
        m_pDungeonInfo = g_GlobalDataManager.FindDungeonMapInfo(++m_dwMapId);
    }
    UpdatePlayerMapPosition(1);
}

// slot 51 (0x60F4D0)
void CNIFWorldMap::UpdateViewport()
{
    GetRect(&m_rcViewport);
    if ( m_nSizeMode == SIZE_LARGE )
    {
        m_rcViewport.left += kViewportLeft;
        m_rcViewport.top += kViewportTop;
        m_rcViewport.right = 640;
        m_rcViewport.bottom = 384;
    }
    else if ( m_nSizeMode == SIZE_SMALL )
    {
        m_rcViewport.left += kViewportLeft;
        m_rcViewport.top += kViewportTop;
        m_rcViewport.right = 256;
        m_rcViewport.bottom = 256;
    }
}

// 0x620F70
int CNIFWorldMap::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pWnd9814 = static_cast<CNIFWnd*>(FindChildById(CONTROL_7));
    m_pWorldButton = static_cast<CNIFWnd*>(FindChildById(CONTROL_WORLD_BUTTON));
    m_pAutoMoveButton = static_cast<CNIFWnd*>(FindChildById(CONTROL_AUTO_MOVE));
    m_pAutoMoveButton->SetVisible(1);
    m_bAutoMovePending = 1;
    RefreshMapMarkers();
    AddTimer(TIMER_MARKER_FRAME, kMarkerFrameIntervalMs);
    LoadDestinationMarkers();
    m_pFloorSelector = static_cast<CNIFVerticalSpinButtonCtrl*>(FindChildById(CONTROL_FLOOR_SELECTOR));
    m_pFloorSelector->BindControls();
    m_pFloorSelector->SetVisible(0);
    m_pGuide = static_cast<CNIFWorldMapGuide*>(FindChildById(CONTROL_GUIDE));
    m_pMonsterAreaCheck = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_MONSTER_AREA));
    m_pMonsterAreaCheck->SetChecked(0);
    m_pGuide->SetVisible(0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_SIZE_BUTTON))->m_bConsumeMouse = 1;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUIDE_SIDE))->m_bConsumeMouse = 1;
    VirtualHook40();
    m_pWorldButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_PAG_WORLDMAP"));
    m_pWorldButton->AddStyle(STYLE_TOOLTIP);
    return 0;
}

// 0x61EE80
void CNIFWorldMap::OnToggleSize()
{
    ToggleMapSize();
    CenterOnPlayer();
    POINT pt;
    GetPosition(&pt);
    if ( pt.x < 0 )
        MoveTo(0, pt.y);
}

// 0x6231E0
void CNIFWorldMap::OnShowWorldOverview()
{
    if ( m_bAutoMovePending )
    {
        m_bAutoMoveSuspended = 1;
        m_bAutoMovePending = 0;
    }
    SelectMap(MAP_MODE_WORLD, 0);
    CenterOnPlayer();
    m_pFloorSelector->SetVisible(0);
}

// 0x6255C0
void CNIFWorldMap::OnMonsterAreaToggle()
{
    // The tints of the monster areas near the player's level: 0 .. 3 levels above / 4 .. 6 above.
    const DWORD kNearLevelColor = 0x80D9D2C6;
    const DWORD kFarLevelColor  = 0x80B63143;
    ClearCustomMapOverlays();
    m_pGuide->ResetCategory();
    if ( IsAutoMovePending() )   // 0x60FC00 / 0x60FC30 / 0x60FC10 (inline)
    {
        SetAutoMoveSuspended(1);
        SetAutoMovePending(0);
    }
    if ( !m_pMonsterAreaCheck->IsChecked() )   // 0x482CF0 (inline)
        return;
    // The hunting guides, last to first.
    for ( CNIFWorldMapGuide::GuideByKey::reverse_iterator it = m_pGuide->m_mapHunting.rbegin();
          it != m_pGuide->m_mapHunting.rend(); ++it )
    {
        CWorldMapGuideData* pGuideData = it->second;
        const int nLevelAbove = (int)pGuideData->m_monster.dwObjectParam - g_pLocalPlayer->m_byLevel;
        if ( nLevelAbove <= 3 )
        {
            if ( nLevelAbove >= 0 )
                AddMonsterAreaOverlay(pGuideData, 1, kNearLevelColor);
        }
        else if ( nLevelAbove <= 6 )
        {
            AddMonsterAreaOverlay(pGuideData, 1, kFarLevelColor);
        }
    }
    m_bCustomMapActive = 1;
}

// 0x60F5F0
int CNIFWorldMap::OnDestinationConfirmed(DWORD dwDestination, int /*nArg*/)
{
    const int nBoxType = m_nDestinationBoxType;
    m_dwDestinationSelection = dwDestination;
    m_pDestinationBox = g_pCGInterface->GetMessageBoxManager()->FindMessageBox(nBoxType);
    if ( m_pDestinationBox )
        g_pCGInterface->ExecuteActionAndClose(m_pDestinationBox, 1, NULL);
    m_pDestinationBox = NULL;
    SetVisible(0);
    return 0;
}

// 0x60F350
void CNIFWorldMap::UpdateBorderVertices()
{
    // m_rcViewport is {x, y, cx, cy}.
    const int left = m_rcViewport.left;
    const int top = m_rcViewport.top;
    const int right = left + m_rcViewport.right;
    const int bottom = top + m_rcViewport.bottom;
    SetQuadRect(&m_aBorderQuads[0], left, top, left + kBorderSize, top + kBorderSize);
    SetQuadRect(&m_aBorderQuads[1], right - kBorderSize, top, right, top + kBorderSize);
    SetQuadRect(&m_aBorderQuads[2], right - kBorderSize, bottom - kBorderSize, right, bottom);
    SetQuadRect(&m_aBorderQuads[3], left, bottom - kBorderSize, left + kBorderSize, bottom);
}

// 0x60F530
bool CNIFWorldMap::IsPointInViewport(POINT point) const
{
    return IsPointInRect(&point, &m_rcViewport);
}

// 0x60F5B0
void CNIFWorldMap::SetRefreshTimerEnabled(BYTE bEnabled)
{
    if ( bEnabled )
        AddTimer(TIMER_REFRESH, 60);
    else
        KillTimer(TIMER_REFRESH);
}

// 0x60F660
void CNIFWorldMap::UpdateDungeonPlayerPosition(int /*nUnused*/)
{
    if ( !m_pDungeonInfo )
        return;
    const WORD wRegion = g_pLocalPlayer->m_wRegionId;
    m_vPlayerPos = g_pLocalPlayer->m_vLocalPos;
    m_fPlayerAngle = g_pLocalPlayer->m_fYaw - kHalfPi;

    // The dungeon picture counts X from the middle of its tile columns and Z from its region row.
    const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
    float fX = m_vPlayerPos.x / 10.0f + (float)(kRegionCellSize * (pDungeon->anArea[1] / 2));
    fX -= (float)(m_nMapRight - m_nMapLeft);
    m_fPlayerX = fX / m_fScaleX;
    float fZ = m_vPlayerPos.z / 10.0f + (float)(kRegionCellSize * (HIBYTE(wRegion) - kRegionOriginZ));
    fZ -= (float)m_nMapBottom;
    m_fPlayerY = fZ / m_fScaleY;
    m_fPlayerX = (float)pDungeon->anArea[3] + m_fPlayerX;
    m_fPlayerY = (float)pDungeon->anArea[4] - m_fPlayerY;
    m_fPlayerX += m_aaDungeonTileQuads[0][0].aVertices[0].x;
    m_fPlayerY += m_aaDungeonTileQuads[0][0].aVertices[0].y;
}

// 0x60F7D0
void CNIFWorldMap::ClampAndScrollDungeonTiles(POINT* pDelta)
{
    if ( m_dwMapId <= DUNGEON_MAP_ID_FIRST )
        return;
    const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
    const int nColumns = pDungeon->anArea[1];
    const int nRows = pDungeon->anArea[2];
    const SIFVertex& first = m_aaDungeonTileQuads[0][0].aVertices[0];
    const SMapQuad& last = m_aaDungeonTileQuads[nColumns - 1][nRows - 1];

    // The tiles keep covering the view: the first tile's top left not inside it, the last tile's
    // bottom right not inside it.
    if ( pDelta->x > 0 )
    {
        const float fLeft = (float)m_rcViewport.left;
        if ( fLeft < (float)pDelta->x + first.x )
            pDelta->x = (int)(fLeft - first.x);
    }
    else if ( pDelta->x < 0 )
    {
        const float fRight = (float)(m_rcViewport.left + m_rcViewport.right);
        if ( fRight > last.aVertices[1].x + (float)pDelta->x )
            pDelta->x = (int)(fRight - last.aVertices[1].x);
    }
    if ( pDelta->y > 0 )
    {
        const float fTop = (float)m_rcViewport.top;
        if ( fTop < (float)pDelta->y + first.y )
            pDelta->y = (int)(fTop - first.y);
    }
    else if ( pDelta->y < 0 )
    {
        const float fBottom = (float)(m_rcViewport.top + m_rcViewport.bottom);
        if ( fBottom > last.aVertices[3].y + (float)pDelta->y )
            pDelta->y = (int)(fBottom - last.aVertices[3].y);
    }

    for ( int nColumn = 0; nColumn < m_pDungeonInfo->GetData()->anArea[1]; ++nColumn )
    {
        for ( int nRow = 0; nRow < m_pDungeonInfo->GetData()->anArea[2]; ++nRow )
            m_aaDungeonTileQuads[nColumn][nRow].Offset((float)pDelta->x, (float)pDelta->y);
    }
}

// 0x60FA90
void CNIFWorldMap::ProjectDungeonEntrance(WORD wRegion, float* pX, float* pY)
{
    if ( g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )   // 0x8D83E0 (inline)
        return;
    CWorldMap_InstanceInfo* pInfo = g_GlobalDataManager.FindInstanceInfo(wRegion);
    if ( !pInfo || !m_pMapInfo )
        return;
    const SWorldMapInstanceData* pInstance = pInfo->GetData();
    const WORD wWorldRegion = (WORD)pInstance->dwInstanceRegion;
    ProjectToMapPicture(wWorldRegion, pInstance->vPos.x, pInstance->vPos.z, pX, pY);
}

// 0x610980
void CNIFWorldMap::UpdatePlayerMapPosition(int /*nUnused*/)
{
    if ( !g_pLocalPlayer )
        return;
    if ( m_nMapMode == MAP_MODE_DUNGEON )
    {
        UpdateDungeonPlayerPosition(0);
        return;
    }
    m_pFloorSelector = static_cast<CNIFVerticalSpinButtonCtrl*>(FindChildById(CONTROL_FLOOR_SELECTOR));
    m_pFloorSelector->BindControls();
    m_pFloorSelector->SetVisible(0);
    if ( !m_pMapInfo )
        return;

    const WORD wRegion = g_pLocalPlayer->m_wRegionId;
    m_vPlayerPos = g_pLocalPlayer->m_vLocalPos;
    m_fPlayerAngle = g_pLocalPlayer->m_fYaw - kHalfPi;
    ProjectToMapPicture(wRegion, m_vPlayerPos.x, m_vPlayerPos.z, &m_fPlayerX, &m_fPlayerY);

    // In an instance region: the entrance of the instance on this map.
    if ( !g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )   // 0x8D83E0 (inline)
    {
        CWorldMap_InstanceInfo* pInfo = g_GlobalDataManager.FindInstanceInfo(g_pLocalPlayer->m_wRegionId);
        if ( pInfo )
        {
            const SWorldMapInstanceData* pInstance = pInfo->GetData();
            ProjectToMapPicture((WORD)pInstance->dwInstanceRegion, pInstance->vPos.x, pInstance->vPos.z,
                                &m_fInstancePlayerX, &m_fInstancePlayerY);
        }
        return;
    }
    // Without instance infos the old instance regions have fixed entrances (in world units / 10).
    const WORD wPlayerRegion = g_pLocalPlayer->m_wRegionId;
    if ( !(wPlayerRegion & kInstanceRegionBit) )
        return;
    const int nInstance = wPlayerRegion & ~kInstanceRegionBit;
    if ( nInstance == 1 )
    {
        m_fInstancePlayerX = 2465.0f;
        m_fInstancePlayerY = 2693.0f;
    }
    else if ( nInstance >= 2 && nInstance <= 7 )
    {
        m_fInstancePlayerX = 7200.0f;
        m_fInstancePlayerY = 2102.0f;
    }
    // (Other instances convert the previous values again.)
    m_fInstancePlayerX = (m_fInstancePlayerX - (float)m_nMapLeft) / m_fScaleX;
    m_fInstancePlayerY = (m_fInstancePlayerY - (float)m_nMapBottom) / m_fScaleY;
    m_fInstancePlayerY = (float)m_pMapInfo->m_Data.nDrawY - m_fInstancePlayerY;
    m_fInstancePlayerX = m_fullMapQuad.aVertices[0].x + m_fInstancePlayerX;
    m_fInstancePlayerY = m_fInstancePlayerY + m_fullMapQuad.aVertices[0].y;
}

// 0x610D30
DWORD CNIFWorldMap::FindMapIdAtPosition(WORD wRegion, D3DXVECTOR3 vPos)
{
    const int nX = LOBYTE(wRegion);
    const int nZ = HIBYTE(wRegion);
    for ( int nMapId = 1; nMapId < m_nLocalMapCount; ++nMapId )
    {
        CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(nMapId);
        if ( !pInfo )
            break;
        const SWorldMapMapData& map = pInfo->m_Data;   // GetData 0x96F4E0
        if ( map.nRegionLeft > nX || map.nRegionRight < nX || map.nRegionTop < nZ || map.nRegionBottom > nZ )
            continue;
        // The map's area in world units {x, y, width, height} from its bottom left region.
        Vector4 rcArea;
        rcArea.x = (float)(10 * map.nLeftTopX);
        rcArea.y = (float)(10 * map.nLeftTopY);
        rcArea.z = (float)(10 * (map.nRightBottomX + kRegionCellSize * (map.nRegionRight - map.nRegionLeft))) - rcArea.x;
        rcArea.w = (float)(10 * (map.nRightBottomY + kRegionCellSize * (map.nRegionTop - map.nRegionBottom))) - rcArea.y;
        Vector2 point;
        point.x = (float)(1920 * (nX - map.nRegionLeft)) + vPos.x;
        point.y = (float)(1920 * (nZ - map.nRegionBottom)) + vPos.z;
        if ( ::IsPointInRect(&rcArea, &point) )
            return map.nID;
    }
    return 0;
}

// 0x610ED0
bool CNIFWorldMap::IsOnDungeonFloor(int /*nUnused*/, int nFloor, short wRegion, const D3DXVECTOR3* pPos)
{
    if ( wRegion >= 0 || !m_pDungeonInfo )
        return false;
    int nBand;
    if ( pPos->y < 70.0f )
        nBand = 0;
    else if ( pPos->y < 210.0f )
        nBand = 1;
    else if ( pPos->y < 350.0f )
        nBand = 2;
    else
        nBand = 3;
    return nFloor - 1 == nBand;
}

// 0x612920
int CNIFWorldMap::CompareDungeonInstance(BYTE byFloor, LWString strName)
{
    const LString* pFloorKey = g_pLocalPlayer->GetInteriorFloorKey();
    if ( !pFloorKey )
        return 1;
    const LWString& strPlayerFloor = *g_TextStringManager.GetText(MultiToLWString(*pFloorKey).c_str());
    // The first character of the dungeon name as a byte ("%s" of the wide name into 2 chars).
    const char chFirst = strName.empty() ? '\0' : (char)(strName[0] & 0xFF);
    const wchar_t* pszFloor = ( chFirst == 'F' ) ? FormatToStaticWString(L"%d%c", byFloor, chFirst)
                                                 : FormatToStaticWString(L"%c%d", chFirst, byFloor);
    return lstrcmpW(pszFloor, strPlayerFloor.c_str());
}

// 0x612E60
bool CNIFWorldMap::ValidateMapDestination(DWORD dwQuestId)
{
    // CGlobalDataManager 0x9381A0 (FindQuest + CQuestData::GetData; the code name follows the id).
    const CQuestData* pQuestData = g_GlobalDataManager.FindQuest(dwQuestId);
    SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(dwQuestId);
    bool bHasPlace;
    if ( pQuest->m_byte10 == kQuestKindTargetList )
        bHasPlace = !pQuest->m_ids.empty();
    else
        bHasPlace = g_GlobalDataManager.FindQuestGuides(pQuestData->m_strCodeName) != NULL;
    if ( bHasPlace )
        return true;
    g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_MAP_ERR")->c_str());
    return false;
}

// 0x612FD0
void CNIFWorldMap::UpdateMapTitle(int bLocal, DWORD dwMapId)
{
    CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(dwMapId);
    if ( !pInfo )
        return;
    const SWorldMapMapData& map = pInfo->m_Data;   // GetData 0x96F4E0
    if ( bLocal == MAP_MODE_WORLD )
    {
        m_pWorldButton->SetVisible(0);
        SetText(g_TextStringManager.GetText(map.strOption2)->c_str());
        return;
    }
    if ( bLocal != MAP_MODE_LOCAL )
        return;
    LWString strTitle(Text(L"UIIT_PAG_LOCALMAP"));
    strTitle.append(L" - ");
    strTitle.append(*g_TextStringManager.GetText(map.strOption2));
    if ( dwMapId < kFortressMapIdFirst || dwMapId >= (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        m_pWorldButton->SetVisible(1);
    }
    else
    {
        // A fortress map: its occupying guild.
        strTitle.append(L"    ");
        strTitle.append(Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD"));
        strTitle.append(L" - ");
        LWString strGuild = g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress());
        if ( strGuild.empty() )
            strGuild.assign(Text(L"UIIT_STT_NONE"));
        strTitle.append(strGuild);
        m_pWorldButton->SetVisible(0);
    }
    m_pFloorSelector->SetVisible(0);
    SetText(strTitle.c_str());
}

// 0x613260
void CNIFWorldMap::ShowFortressTooltip(DWORD dwId, RECT rcTarget, SMapMarker* pMarker)
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();   // 0x798DB0
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(kTooltipWidth, 1);
    pBubble->ResetBubble();
    pBubble->SetMarksVisible(0, 0, 0);
    LWString strLine;
    LWString strText;
    const LWString strBlank(L"");
    wchar_t szBuffer[256];

    if ( m_nMapMode == MAP_MODE_WORLD && !m_dwMapId )
    {
        // A fortress link of the world overview (dwId the fortress map): the fortress's name and
        // scale, its occupying guild with its master and its notice.
        CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(dwId);
        if ( !pInfo )
            return;   // (the original logs "EventZoneID" through a disabled debug output)
        strText.assign(g_GlobalDataManager.FindGameWorldConfigValue(LWString(pInfo->m_Data.strOption1),
                                                                    LWString(L"REF_SIEGE_FORTRESS")),
                       0, LWString::npos);
        const DWORD dwFortressId = g_GlobalDataManager.FindMapCategoryIdByName(LWString(strText));
        strLine.assign(g_GlobalDataManager.GetSiegeFortressName(dwFortressId), 0, LWString::npos);
        const SSiegeFortressRecord* pFortress = g_GlobalDataManager.FindSiegeFortress(dwFortressId);
        strText.assign(Text(pFortress->byValue90 ? L"UIIT_STT_FORT_SCALE_SMALL" : L"UIIT_STT_FORT_SCALE_BIG"),
                       0, LWString::npos);
        swprintf_s(szBuffer, 256, L"(%s)", strText.c_str());
        strText.assign(szBuffer, wcslen(szBuffer));
        strLine.append(strText, 0, LWString::npos);
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);

        strText.assign(g_GlobalDataManager.GetFortressGuildName(dwFortressId), 0, LWString::npos);
        if ( !strText.empty() )
        {
            swprintf_s(szBuffer, 256, L"%s : %s", Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD").c_str(), strText.c_str());
            strLine = szBuffer;
            pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
            const LWString strMaster = g_GlobalDataManager.GetStringB70(dwFortressId);
            LWString strFormatted;
            FormatWString(&strFormatted, Text(L"UIIT_STT_MAP_FORTRESS_GUILD_MASTER").c_str(), strMaster.c_str());
            strLine.assign(strFormatted, 0, LWString::npos);
            pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
            strLine.assign(g_GlobalDataManager.GetStringById(dwFortressId), 0, LWString::npos);
            if ( !strLine.empty() )
                pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
        }
        else
        {
            swprintf_s(szBuffer, 256, L"%s : %s", Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD").c_str(),
                       Text(L"UIIT_STT_NONE").c_str());
            strLine = szBuffer;
            pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
        }
        FinishTooltip(pBubble, &rcTarget);
        return;
    }

    // A structure of a fortress map (dwId its event zone).
    const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)dwId);
    if ( !pStruct )
        return;
    const int nCurrent = (int)pStruct->adwValue00[3];   // the structure's state value
    const int nMaximum = (int)pStruct->adwValue00[2];
    if ( !m_bUnionHoldsFortress )
    {
        // Another union's fortress: the name; on the headquarters of the player's guild the
        // guild, the defence and the state.
        if ( !pMarker )
        {
            pBubble->SetVisible(0);
            return;
        }
        strLine.assign(*g_TextStringManager.GetText(pStruct->strNameKey), 0, LWString::npos);
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
        if ( pMarker->strName == s_szHeadquartersZone )
        {
            const LWString* pGuildName = g_pLocalPlayer->GetGuildName();   // 0x9DB100
            if ( pStruct->strText78 == *pGuildName && pGuildName->size() )
            {
                pBubble->AddTextLine(strBlank, 0, 0xFFFFFFFF, 0, 1);
                swprintf_s(szBuffer, 256, L"%s : %s", Text(L"UIIT_STT_FORT_HEADQUARTERS_GUILD").c_str(),
                           pStruct->strText78.c_str());
                strLine = szBuffer;
                pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
                swprintf_s(szBuffer, 256, L"%s : %d", Text(L"UIIT_STT_FORT_BATTLEAIDE_DEFENSE").c_str(),
                           pStruct->adwValue00[5]);
                strLine = szBuffer;
                pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
                swprintf_s(szBuffer, 256, L"%s : %d/%d", Text(L"PARAM_DUR").c_str(), nCurrent, nMaximum);
                strLine = szBuffer;
                pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
            }
        }
        FinishTooltip(pBubble, &rcTarget);
        return;
    }

    // The player's union's fortress: the name (at the top upgrade with its "max" mark), then for
    // a structure other than the headquarters its state, rank, durability, defence, feature and the
    // next upgrade's conditions.
    strLine.assign(*g_TextStringManager.GetText(pStruct->strNameKey), 0, LWString::npos);
    if ( !g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[0], -1) )
    {
        const LWString strMax(Text(L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_MAX"));
        strLine.append(strMax, 0, LWString::npos);
    }
    pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    if ( pMarker && pMarker->strName == s_szHeadquartersZone )
    {
        FinishTooltip(pBubble, &rcTarget);
        return;
    }
    pBubble->AddTextLine(strBlank, 0, 0xFFFFFFFF, 0, 1);
    const wchar_t* pszStatusKey = NULL;
    if ( nCurrent > 0 && nMaximum == nCurrent )
        pszStatusKey = L"UIIT_STT_FORT_BATTLEAIDE_STRUCTSTATUS_01";
    else if ( pStruct->byValue18 && pStruct->adwValue00[5] )
        pszStatusKey = nCurrent > 0 ? L"UIIT_STT_FORT_BATTLEAIDE_STRUCTSTATUS_02"
                                    : L"UIIT_STT_FORT_BATTLEAIDE_STRUCTSTATUS_03";
    if ( pszStatusKey )
        strText.assign(Text(pszStatusKey), 0, LWString::npos);
    else
        strText = L"";
    swprintf_s(szBuffer, 256, L"%s : %s", Text(L"UIIT_MSG_GUILD_CONDITION").c_str(), strText.c_str());
    strLine.assign(szBuffer, wcslen(szBuffer));
    pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    wchar_t szRank[256];
    swprintf_s(szRank, 256, Text(L"UIIT_STT_RANK").c_str(), pStruct->byValue18);
    swprintf_s(szBuffer, 256, L"%s : %s", Text(L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE").c_str(), szRank);
    strLine.assign(szBuffer, wcslen(szBuffer));
    pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    swprintf_s(szBuffer, 256, L"%s : %d/%d", Text(L"PARAM_DUR").c_str(), nCurrent, nMaximum);
    strLine.assign(szBuffer, wcslen(szBuffer));
    pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    swprintf_s(szBuffer, 256, L"%s : %d", Text(L"UIIT_STT_FORT_BATTLEAIDE_DEFENSE").c_str(), pStruct->adwValue00[5]);
    strLine.assign(szBuffer, wcslen(szBuffer));
    pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    pBubble->AddTextLine(strBlank, 0, 0xFFFFFFFF, 0, 1);
    if ( pStruct->strText40.size() && pStruct->strText5C.size() )
    {
        strLine.assign(Text(L"UIIT_STT_FORT_BATTLEAIDE_FEATURE"), 0, LWString::npos);
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
        pBubble->AddTextLine(*g_TextStringManager.GetText(pStruct->strText40), 0, 0xFFFFFFFF, 0, 1);
        pBubble->AddTextLine(strBlank, 0, 0xFFFFFFFF, 0, 1);
        pBubble->AddTextLine(pStruct->strText5C, 0, 0xFFFFFFFF, 0, 1);
    }
    if ( !m_bShowSelectedMarker )
    {
        FinishTooltip(pBubble, &rcTarget);
        return;
    }
    const DWORD dwNextId = g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[0], -1);
    if ( !dwNextId )
    {
        FinishTooltip(pBubble, &rcTarget);
        return;
    }
    // The next upgrade: its required level, gold, guild points and time.
    const SCharacterRecord* pCurrent = g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[0]);
    const SCharacterRecord* pNext = g_GlobalDataManager.GetCharacterData(dwNextId);
    swprintf_s(szBuffer, 256, L"%s", Text(L"PARAM_CONDITION_OF_NEXT_LEVEL").c_str());
    strLine = szBuffer;
    pBubble->AddDiamondTextLine(strLine, 0, 0xFFFFFFFF, 1, 1);
    swprintf_s(szBuffer, 256, L"%s %d", Text(L"PARAM_REQ_LV").c_str(), pNext->adwReqLevel[0]);
    strLine = szBuffer;
    pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    const DWORD dwUpgradeGold = pCurrent->adwExt264[0];
    if ( dwUpgradeGold )
    {
        swprintf_s(szBuffer, 256, L"%s %d %s", Text(L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_GOLD").c_str(), dwUpgradeGold,
                   Text(L"UIIT_STT_GOLD").c_str());
        strLine = szBuffer;
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    }
    const DWORD dwUpgradeGP = pCurrent->adwExt264[1];
    if ( dwUpgradeGP )
    {
        swprintf_s(szBuffer, 256, L"%s %d %s", Text(L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_GP").c_str(), dwUpgradeGP,
                   Text(L"UIIT_STT_GUILD_POINT_GP").c_str());
        strLine = szBuffer;
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    }
    if ( pStruct->dwValue1C )
    {
        // The upgrade time in minutes and seconds.
        swprintf_s(szBuffer, 256, Text(L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_TIME").c_str(), pStruct->dwValue1C / 60,
                   pStruct->dwValue1C % 60);
        strLine = szBuffer;
        pBubble->AddTextLine(strBlank, 0, 0xFFFFFFFF, 0, 1);
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
    }
    FinishTooltip(pBubble, &rcTarget);
}

// 0x613260 (part): the bubble sized to its text, placed next to *pTarget and brought to the top.
void CNIFWorldMap::FinishTooltip(CIFHelperBubbleWindow* pBubble, const RECT* pTarget)
{
    pBubble->ResizeToText();
    pBubble->PositionNear(pTarget, 0);
    pBubble->RequestTailReorder();
}

// 0x6145E0
void CNIFWorldMap::UpdateDungeonMapTitle(DWORD dwMapId)
{
    CWorldMap_DungeonMapInfo* pInfo = g_GlobalDataManager.FindDungeonMapInfo(dwMapId);
    if ( !pInfo )
        return;
    const SWorldMapDungeonData* pDungeon = pInfo->GetData();
    // The region's name: the text of the text of the region id, then the region's text again.
    wchar_t szBuffer[256];
    swprintf_s(szBuffer, 256, L"%d", pDungeon->anArea[0]);
    swprintf_s(szBuffer, 256, L"%s", g_TextStringManager.GetText(szBuffer)->c_str());
    LWString strTitle(*g_TextStringManager.GetText(szBuffer));
    strTitle.append(szBuffer);

    // In an instance region (when its floor is the shown one): the instance's name.
    if ( m_dwMapId > DUNGEON_MAP_ID_FIRST && (g_pLocalPlayer->m_wRegionId & kInstanceRegionBit) )
    {
        if ( m_bAutoMovePending || !CompareDungeonInstance(pDungeon->byType, LWString(pDungeon->strName.c_str())) )
        {
            const LString* pInstanceKey = g_pLocalPlayer->GetInteriorNameKey();
            if ( pInstanceKey )
            {
                strTitle.append(L" - ");
                strTitle.append(*g_TextStringManager.GetText(MultiToLWString(*pInstanceKey).c_str()));
            }
        }
    }
    SetText(strTitle.c_str());
    m_pWorldButton->SetVisible(1);
}

// 0x614890
BYTE CNIFWorldMap::ShouldDrawPlayerMarker(BYTE bAutoMove)
{
    if ( bAutoMove )
        return bAutoMove;
    if ( m_nMapMode == MAP_MODE_DUNGEON )
    {
        const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
        if ( CompareDungeonInstance(pDungeon->byType, LWString(pDungeon->strName.c_str())) )
            return bAutoMove;
    }
    return 1;
}

// 0x614950
void CNIFWorldMap::ShowOverlayTooltip(LWString strTextKey, RECT rcTarget)
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();   // 0x798DB0
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(kTooltipWidth, 1);
    pBubble->ResetBubble();
    pBubble->SetMarksVisible(0, 0, 0);
    if ( m_nMapMode != MAP_MODE_LOCAL && m_nMapMode != MAP_MODE_DUNGEON && m_listCustomOverlays.empty() )
    {
        pBubble->SetVisible(0);
        return;
    }
    LWString strText;
    strText.assign(*g_TextStringManager.GetText(strTextKey), 0, LWString::npos);
    if ( !strText.empty() )
    {
        pBubble->AddTextLine(strText, 0, 0xFFFFFFFF, 0, 1);
        pBubble->ResizeToText();
        pBubble->PositionNear(&rcTarget, 0);
        pBubble->RequestTailReorder();
    }
    else
    {
        pBubble->SetVisible(0);
    }
}

// 0x616870
void CNIFWorldMap::UpdateAutoMoveControls()
{
    m_pFloorSelector->SetVisible(0);
    if ( !m_bDestinationMode && m_bAutoMoveSuspended && m_bAutoMovePending )
    {
        m_bAutoMovePending = 0;
        m_bAutoMoveSuspended = 0;
    }
    const char* pszPicture;
    if ( m_bAutoMovePending )
    {
        m_pAutoMoveButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_WORLDMAP_AUTO_MOVE"));
        m_pAutoMoveButton->AddStyle(STYLE_TOOLTIP);
        if ( m_nMapMode == MAP_MODE_DUNGEON && m_pDungeonInfo )
            m_pFloorSelector->SetVisible(m_pDungeonInfo->GetData()->byFloor > 1);
        pszPicture = "interface\\worldmap\\wmap_button_automatic.ddj";
    }
    else
    {
        m_pAutoMoveButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_WORLDMAP_MANUAL_MOVE"));
        m_pAutoMoveButton->AddStyle(STYLE_TOOLTIP);
        if ( m_nMapMode == MAP_MODE_LOCAL )
        {
            m_pWorldButton->SetVisible(1);
        }
        else if ( m_nMapMode == MAP_MODE_DUNGEON )
        {
            if ( m_nSizeMode == SIZE_LARGE )
            {
                m_pWorldButton->SetVisible(1);
                if ( m_pDungeonInfo )
                    m_pFloorSelector->SetVisible(m_pDungeonInfo->GetData()->byFloor > 1);
            }
            else
            {
                m_pWorldButton->SetVisible(0);
                m_pFloorSelector->SetVisible(0);
            }
        }
        pszPicture = "interface\\worldmap\\wmap_button_passivity.ddj";
    }
    m_pAutoMoveButton->SetPrimaryTextureName(LString(pszPicture), 0, 0);
    if ( m_dwMapId > kLocalMapIdLast && m_dwMapId < (DWORD)DUNGEON_MAP_ID_FIRST )
        m_pWorldButton->SetVisible(0);
}

// 0x616A20
void CNIFWorldMap::RefreshTitle()
{
    if ( m_nSizeMode == SIZE_LARGE )
    {
        if ( m_nMapMode == MAP_MODE_DUNGEON )
            UpdateDungeonMapTitle(m_dwMapId);
        else
            UpdateMapTitle(m_nMapMode, m_dwMapId);
        return;
    }
    if ( m_nSizeMode != SIZE_SMALL )
        return;
    if ( m_dwMapId > (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        UpdateDungeonMapTitle(m_dwMapId);
    }
    else if ( m_dwMapId > kLocalMapIdLast )
    {
        // The small view of a fortress map: the occupying guild only.
        LWString strTitle(Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD"));
        strTitle.append(L" - ");
        LWString strGuild = g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress());
        if ( strGuild.empty() )
            strGuild.assign(Text(L"UIIT_STT_NONE"));
        strTitle.append(strGuild);
        SetText(strTitle.c_str());
    }
}

// 0x616B80
void CNIFWorldMap::SetAutoMove(BYTE bAutoMove)
{
    m_bAutoMovePending = bAutoMove;
    UpdateAutoMoveControls();
}

// 0x616BA0
void CNIFWorldMap::SetGuidePanelVisible(BYTE bVisible)
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    m_pGuide->SetVisible(bVisible);
    CNIFWnd* pSide = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUIDE_SIDE));
    const char* pszPicture;
    if ( bVisible )
    {
        pSide->MoveTo(rcWindow.left - 317, rcWindow.top);
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUIDE_SIDE_ARROW))->MoveTo(rcWindow.left - 313, rcWindow.top + 96);
        pszPicture = "interface\\ifcommon\\com_side_button.ddj";
    }
    else
    {
        pSide->MoveTo(rcWindow.left - 19, rcWindow.top);
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUIDE_SIDE_ARROW))->MoveTo(rcWindow.left - 15, rcWindow.top + 96);
        pszPicture = "interface\\ifcommon\\com_side02_button.ddj";
    }
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUIDE_SIDE_ARROW))->SetPrimaryTextureName(LString(pszPicture), 0, 0);
}

// 0x617EB0
void CNIFWorldMap::OnToggleAutoMove()
{
    m_bAutoMovePending = !m_bAutoMovePending;
    UpdateAutoMoveControls();
}

// 0x617ED0
void CNIFWorldMap::OnToggleGuidePanel()
{
    SetGuidePanelVisible(!m_pGuide->IsVisible());
}

// 0x6189C0
void CNIFWorldMap::ClearMapMarkers()
{
    for ( LList<SMapMarker*>::Type::iterator it = m_listMarkers9840.begin(); it != m_listMarkers9840.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        if ( pMarker && pMarker->pTexture )
        {
            ReleaseCachedTextureNow(LString(pMarker->strTexture.c_str()));
            delete pMarker;   // 0x6127A0 + free
        }
    }
    m_listMarkers9840.clear();

    for ( LList<SMapMarker*>::Type::iterator it = m_listAnimatedMarkers.begin(); it != m_listAnimatedMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        if ( pMarker && pMarker->pTexture )
        {
            ReleaseCachedTextureNow(LString(pMarker->strTexture.c_str()));
            delete pMarker;
        }
    }
    m_listAnimatedMarkers.clear();

    // The structures also release their blink pictures "<name>_d.ddj" / "<name>_r.ddj".
    for ( LList<SMapMarker*>::Type::iterator it = m_listStructureMarkers.begin(); it != m_listStructureMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        if ( !pMarker )
            continue;
        if ( pMarker->pTexNormal )
            ReleaseCachedTextureNow(LString(pMarker->strTexture.c_str()));
        if ( pMarker->apTexAlt[0] )
            ReleaseCachedTextureNow(MakeVariantName(pMarker->strTexture, "_d"));
        if ( pMarker->apTexAlt[1] )
            ReleaseCachedTextureNow(MakeVariantName(pMarker->strTexture, "_r"));
        delete pMarker;
    }
    m_listStructureMarkers.clear();
    KillTimer(TIMER_BLINK);
}

// 0x619070
void CNIFWorldMap::ClearMapOverlays()
{
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( !pOverlay )
            continue;
        if ( pOverlay->nType == SMapOverlay::TYPE_ICON && !pOverlay->strName.empty() && pOverlay->pTexture )
            ReleaseCachedTextureNow(WideToLString(pOverlay->strName));
        delete pOverlay;   // 0x612800 + free
    }
    m_listOverlays.clear();
    ClearMapMarkers();
}

// 0x6192F0
void CNIFWorldMap::LoadDestinationMarkers()
{
    // Not in the original (fix): 0x6192F0 rebuilds the list without releasing the old markers.
    ClearMapDestinationMarkers(m_listDestinationMarkers);
    g_GlobalDataManager.BuildMapDisplayRecords(&m_listDestinationMarkers);
    for ( LList<SMapMarker*>::Type::iterator it = m_listDestinationMarkers.begin(); it != m_listDestinationMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        // 0x619389..0x619395: initialize the shared reverse-return icon before loading its variants.
        pMarker->strTexture.assign("interface\\worldmap\\map\\xy_returnicon.ddj");
        pMarker->pTexNormal = AcquireCachedTextureByName(LString(pMarker->strTexture.c_str()));
        pMarker->apTexAlt[0] = AcquireCachedTextureByName(MakeVariantName(pMarker->strTexture, "_focus"));
        pMarker->apTexAlt[1] = AcquireCachedTextureByName(MakeVariantName(pMarker->strTexture, "_press"));
        pMarker->pTexture = pMarker->pTexNormal;
    }
    // The two halves of the destination picture (the hovered marker alternates them, timer 13).
    m_aDestinationFrames[0].SetTexRect(0.0f, 0.0f, 0.5f, 1.0f);
    m_aDestinationFrames[1].SetTexRect(0.5f, 0.0f, 1.0f, 1.0f);

    const RECT rcEmpty = { 0, 0, 0, 0 };
    m_pDestinationPopup = static_cast<CIFButtonPopup*>(
        CGWnd::CreateWnd(this, &g_CIFButtonPopupRuntimeClass, &rcEmpty, CONTROL_30, 0));
    m_pDestinationPopup->SetVisible(0);
}

// 0x6196D0
void CNIFWorldMap::UpdateDungeonGeometry()
{
    if ( m_dwMapId > (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        UpdateViewport();
        const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
        const float fTileSize = pDungeon->fScale * 256.0f;
        for ( int nColumn = 0; nColumn < m_pDungeonInfo->GetData()->anArea[1]; ++nColumn )
        {
            const float fX = (float)nColumn * fTileSize;
            for ( int nRow = 0; nRow < m_pDungeonInfo->GetData()->anArea[2]; ++nRow )
            {
                const float fY = (float)nRow * fTileSize;
                m_aaDungeonTileQuads[nColumn][nRow].SetRect(
                    (float)m_rcViewport.left + fX - kTexelOffset,
                    (float)m_rcViewport.top + fY - kTexelOffset,
                    (float)m_rcViewport.left + fTileSize + fX - kTexelOffset,
                    (float)m_rcViewport.top + fTileSize + fY - kTexelOffset);
            }
        }
    }
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        LayoutOverlay(*it);
    for ( LList<SMapOverlay*>::Type::iterator it = m_listCustomOverlays.begin(); it != m_listCustomOverlays.end(); ++it )
        SetOverlayQuad(*it, (*it)->ptMap.x + m_rcViewport.left, (*it)->ptMap.y + m_rcViewport.top, (*it)->nWidth, (*it)->nHeight);
}

// 0x619AE0
void CNIFWorldMap::AddCustomMapOverlay(LWString strMapName, int nRegionX, int nRegionZ, int nX, int nY,
                                       LWString strTooltip, LWString strTexture)
{
    const int nMapId = g_GlobalDataManager.FindMapIdByGuideName(strMapName);
    if ( nMapId == -1 )
        return;
    CWorldMap_MapInfo* pMapInfo = g_GlobalDataManager.FindWorldMapInfo(nMapId);
    if ( !pMapInfo && !g_GlobalDataManager.FindDungeonMapInfo(nMapId) )
        return;

    SMapOverlay* pOverlay = new SMapOverlay;
    pOverlay->nType = SMapOverlay::TYPE_ICON;
    pOverlay->nRegionX = nRegionX;
    pOverlay->nRegionZ = nRegionZ;
    pOverlay->dwMapId = nMapId;
    pOverlay->strName = strTexture;
    pOverlay->pTexture = AcquireCachedTextureByName(WideToLString(pOverlay->strName));
    pOverlay->nWidth = 32;
    pOverlay->nHeight = 32;
    pOverlay->nDirection = 0;
    pOverlay->quad.SetDepth(1.0f, 0.1f);
    pOverlay->fTexScale = 1.0f;
    pOverlay->quad.SetTexRect(0.0f, 0.0f, pOverlay->fTexScale, pOverlay->fTexScale);
    if ( pOverlay->dwMapId )
    {
        pOverlay->ptMap.x = nX;
        pOverlay->ptMap.y = nY;
    }
    else if ( pMapInfo )
    {
        // The world overview: 32 pixels per region from the map's top left region.
        const SWorldMapMapData& map = pMapInfo->m_Data;   // GetData 0x96F4E0
        pOverlay->ptMap.x = nX + kRegionPixels * (pOverlay->nRegionX - map.nRegionLeft);
        pOverlay->ptMap.y = nY + kRegionPixels * (map.nRegionTop - pOverlay->nRegionZ);
    }
    pOverlay->ptScreen.x = pOverlay->ptMap.x + m_rcViewport.left;
    pOverlay->ptScreen.y = pOverlay->ptMap.y + m_rcViewport.top;
    SetOverlayQuad(pOverlay, pOverlay->ptScreen.x, pOverlay->ptScreen.y, 32, 32);
    pOverlay->strTooltip = strTooltip;
    m_listCustomOverlays.push_back(pOverlay);
}

// 0x61A620
void CNIFWorldMap::ClearCustomMapOverlays()
{
    if ( !m_bCustomMapActive )
        return;
    m_bCustomMapActive = 0;
    for ( LVector<SCustomMapTile*>::Type::iterator it = m_vecCustomTiles.begin(); it != m_vecCustomTiles.end(); ++it )
        (*it)->pTexture->Release();
    for ( LVector<SCustomMapTile*>::Type::iterator it = m_vecCustomTiles.begin(); it != m_vecCustomTiles.end(); ++it )
        delete *it;
    m_vecCustomTiles.clear();
    m_setCustom.clear();
    for ( LList<SMapOverlay*>::Type::iterator it = m_listCustomOverlays.begin(); it != m_listCustomOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( !pOverlay )
            continue;
        if ( !pOverlay->strName.empty() && pOverlay->pTexture )
            ReleaseCachedTextureNow(WideToLString(pOverlay->strName));
        delete pOverlay;
    }
    m_listCustomOverlays.clear();
}

// 0x61B510
void CNIFWorldMap::UpdateMapGeometry()
{
    const SWorldMapMapData& map = m_pMapInfo->m_Data;   // GetData 0x96F4E0
    if ( map.nID )
    {
        // One picture: the used part of its texture.
        const float fU = (float)map.nPicWidth / (float)map.nTextureWidth;
        const float fV = (float)map.nPicHeight / (float)map.nTextureHeight;
        m_fullMapQuad.SetTexRect(0.0f, 0.0f, fU, fV);
        UpdateViewport();
    }
    else
    {
        // The world overview: 33 x 11 tiles of 128 pixels.
        UpdateViewport();
        for ( int nColumn = 0; nColumn < WORLD_TILE_COLUMNS; ++nColumn )
        {
            const int nX = nColumn * kWorldTileSize;
            for ( int nRow = 0; nRow < WORLD_TILE_ROWS; ++nRow )
            {
                const int nY = nRow * kWorldTileSize;
                m_aaWorldTileQuads[nColumn][nRow].SetRect(
                    (float)(nX + m_rcViewport.left) - kTexelOffset,
                    (float)(nY + m_rcViewport.top) - kTexelOffset,
                    (float)(m_rcViewport.left + nX + map.nPicWidth) - kTexelOffset,
                    (float)(m_rcViewport.top + nY + map.nPicHeight) - kTexelOffset);
            }
        }
    }
    m_fullMapQuad.SetRect((float)m_rcViewport.left - kTexelOffset, (float)m_rcViewport.top - kTexelOffset,
                          (float)(m_rcViewport.left + map.nDrawX) - kTexelOffset,
                          (float)(m_rcViewport.top + map.nDrawY) - kTexelOffset);

    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        LayoutOverlay(*it);
    for ( LList<SMapOverlay*>::Type::iterator it = m_listCustomOverlays.begin(); it != m_listCustomOverlays.end(); ++it )
        SetOverlayQuad(*it, (*it)->ptMap.x + m_rcViewport.left, (*it)->ptMap.y + m_rcViewport.top, (*it)->nWidth, (*it)->nHeight);
    for ( LVector<SGuildMarkGroup*>::Type::iterator it = m_vecGuildMarks.begin(); it != m_vecGuildMarks.end(); ++it )
    {
        if ( *it )
            (*it)->UpdateFramePosition(&m_rcViewport);
    }
}

// 0x61BAC0
void CNIFWorldMap::DrawQuestNpcMarkers()
{
    if ( !CNIFQuest::s_dwSelectedQuestId )
        return;
    SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(CNIFQuest::s_dwSelectedQuestId);
    if ( !pQuest )
        return;
    for ( SQuestInfo::IdVector::iterator it = pQuest->m_ids.begin(); it != pQuest->m_ids.end(); ++it )
    {
        NavPlace* pPlace = g_GlobalDataManager.GetNpcPosData(*it);
        if ( !pPlace )
            continue;
        float fX, fY;
        ProjectToMapPicture(pPlace->wRegionID, pPlace->x, pPlace->z, &fX, &fY);
        // (The original also constructs an unused CLinearAlgebraAX here.)
        SMapQuad quad;
        quad.SetDepth(1.0f, 0.1f);
        quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
        quad.SetRect(fX - 8.0f, fY - 8.0f, fX + 8.0f, fY + 8.0f);
        ApplyTexelOffset(&quad);
        g_RStateMgr.SetFVF(kMapFVF);
        DrawQuad(m_pQuestNpcSignTex, &quad);
    }
}

// 0x61BE40
void CNIFWorldMap::DrawHuntingPointMarkers()
{
    CSkillRunTimeManager* pRunTime = g_pCGInterface->m_pSkillRunTime;   // getter 0x778BD0
    if ( !pRunTime->HasEntries() )
        return;
    CSkillRunTimeManager::EntryMap& entries = pRunTime->GetEntries();
    for ( CSkillRunTimeManager::EntryMap::iterator it = entries.begin(); it != entries.end(); ++it )
    {
        SSkillRunTimeEntry& entry = it->second;
        // The object's place relative to the player: its world position while it exists, else the
        // last place of the entry.
        D3DXVECTOR3 vDelta;
        if ( CIGIDObject* pObject = CIGIDObject::GetGidObject(entry.dwGID) )
            vDelta = pObject->m_vWorldPos;
        else
            ComputeRegionPositionDelta(&entry.wRegionId, &entry.vPos, &vDelta);
        vDelta -= m_vPlayerPos;
        const float dx = (vDelta.x - 0.5f) / (m_fScaleX * 10.0f);
        const float dz = (vDelta.z - 0.5f) / (10.0f * m_fScaleY);

        // The 16 x 16 sign turned by the object's yaw (the texture laid transposed on it).
        static const float s_afCorner[4][2] = { { -8.0f, -8.0f }, { 8.0f, -8.0f }, { 8.0f, 8.0f }, { -8.0f, 8.0f } };
        static const float s_afTexCoord[4][2] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } };
        CLinearAlgebraAX rotation;
        SMapQuad quad;
        quad.SetDepth(1.0f, 0.1f);
        for ( int i = 0; i < 4; ++i )
        {
            const SDoublePoint corner = rotation.Rotate(s_afCorner[i][0], s_afCorner[i][1], entry.fAngle * -1.0);
            quad.aVertices[i].x = (float)(corner.x + m_fPlayerX + dx);
            quad.aVertices[i].y = (float)(corner.y + m_fPlayerY - dz);
            quad.aVertices[i].u = s_afTexCoord[i][0];
            quad.aVertices[i].v = s_afTexCoord[i][1];
        }
        ApplyTexelOffset(&quad);
        g_RStateMgr.SetFVF(kMapFVF);
        DrawQuad(m_pHuntingPointSignTex, &quad);
    }
}

// 0x61C360
void CNIFWorldMap::DrawMapOverlays()
{
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( pOverlay->nType == SMapOverlay::TYPE_ICON && pOverlay->pTexture )
        {
            g_RStateMgr.SetFVF(kMapFVF);
            DrawQuad(pOverlay->pTexture, &pOverlay->quad);
        }
    }
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( pOverlay->nType == SMapOverlay::TYPE_TEXT && !pOverlay->font.m_listGlyphs.empty() )
        {
            ApplyTextRenderState(0);
            pOverlay->font.DrawTextAt(pOverlay->ptScreen.x, pOverlay->ptScreen.y, 255);
            RestoreTextRenderState();
        }
    }
}

// 0x61C4E0
void CNIFWorldMap::DrawWindowBorder()
{
    UpdateBorderVertices();
    g_RStateMgr.SetFVF(kMapFVF);
    for ( int i = 0; i < BORDER_QUAD_COUNT; ++i )
        DrawQuad(m_apEdgeTex[i], &m_aBorderQuads[i]);
}

// 0x61C5A0
void CNIFWorldMap::ScrollMap(int dx, int dy)
{
    POINT delta;
    delta.x = dx;
    delta.y = dy;
    ClampAndScrollDungeonTiles(&delta);
    if ( m_dwMapId < (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        // The picture keeps covering the view.
        if ( delta.x > 0 )
        {
            const float fLeft = (float)m_rcViewport.left;
            if ( fLeft < (float)delta.x + m_fullMapQuad.aVertices[0].x )
                delta.x = (int)(fLeft - m_fullMapQuad.aVertices[0].x);
        }
        else if ( delta.x < 0 )
        {
            const float fRight = (float)(m_rcViewport.left + m_rcViewport.right);
            if ( fRight > (float)delta.x + m_fullMapQuad.aVertices[1].x )
                delta.x = (int)(fRight - m_fullMapQuad.aVertices[1].x);
        }
        if ( delta.y > 0 )
        {
            const float fTop = (float)m_rcViewport.top;
            if ( fTop < (float)delta.y + m_fullMapQuad.aVertices[0].y )
                delta.y = (int)(fTop - m_fullMapQuad.aVertices[0].y);
        }
        else if ( delta.y < 0 )
        {
            const float fBottom = (float)(m_rcViewport.top + m_rcViewport.bottom);
            if ( fBottom > (float)delta.y + m_fullMapQuad.aVertices[3].y )
                delta.y = (int)(fBottom - m_fullMapQuad.aVertices[3].y);
        }
        if ( !m_pMapInfo )
            return;
        if ( !m_pMapInfo->m_Data.nID )
        {
            for ( int nColumn = 0; nColumn < WORLD_TILE_COLUMNS; ++nColumn )
            {
                for ( int nRow = 0; nRow < WORLD_TILE_ROWS; ++nRow )
                    m_aaWorldTileQuads[nColumn][nRow].Offset((float)delta.x, (float)delta.y);
            }
        }
        m_fullMapQuad.Offset((float)delta.x, (float)delta.y);
    }

    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( pOverlay->nType == SMapOverlay::TYPE_TEXT )
        {
            pOverlay->ptScreen.x += delta.x;
            pOverlay->ptScreen.y += delta.y;
        }
        else if ( pOverlay->nType == SMapOverlay::TYPE_ICON )
        {
            pOverlay->quad.Offset((float)delta.x, (float)delta.y);
        }
    }
    for ( LList<SMapOverlay*>::Type::iterator it = m_listCustomOverlays.begin(); it != m_listCustomOverlays.end(); ++it )
        (*it)->quad.Offset((float)delta.x, (float)delta.y);
    for ( LVector<SGuildMarkGroup*>::Type::iterator it = m_vecGuildMarks.begin(); it != m_vecGuildMarks.end(); ++it )
    {
        if ( *it )
            (*it)->OffsetPosition(&delta);
    }
}

// 0x61CA20
void CNIFWorldMap::ToggleMapSize()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int x = rcWindow.left;
    const int y = rcWindow.top;
    if ( m_nSizeMode == SIZE_LARGE || m_nSizeMode == SIZE_SMALL )
    {
        BYTE bLarge;
        if ( m_nSizeMode == SIZE_LARGE )
        {
            m_nSizeMode = SIZE_SMALL;
            SetExtentAlias(268, 296);
            m_pWnd9814->MoveTo(x + 224, y + 10);
            m_pWorldButton->MoveTo(x + 185, y + 39);
            m_pAutoMoveButton->MoveTo(x + 224, y + 39);
            m_pFloorSelector->MoveTo(x + 229, y + 89);
            bLarge = 0;
        }
        else
        {
            m_nSizeMode = SIZE_LARGE;
            SetExtentAlias(650, 422);
            m_pWnd9814->MoveTo(x + 606, y + 10);
            m_pWorldButton->MoveTo(x + 567, y + 39);
            m_pAutoMoveButton->MoveTo(x + 605, y + 39);
            m_pFloorSelector->MoveTo(x + 611, y + 89);
            bLarge = 1;
        }
        m_pMonsterAreaCheck->SetVisible(bLarge);
        static_cast<CNIFWnd*>(FindChildById(CONTROL_30))->SetVisible(bLarge);
        static_cast<CNIFWnd*>(FindChildById(CONTROL_SIZE_BUTTON))->SetVisible(bLarge);
    }
    RefreshTitle();
    if ( m_pMapInfo )
        UpdateMapGeometry();
    if ( m_pDungeonInfo )
        UpdateDungeonGeometry();
}

// 0x61CC30
void CNIFWorldMap::CenterOnPlayer()
{
    if ( !g_pLocalPlayer )
        return;
    if ( m_pMapInfo )
        UpdateMapGeometry();
    if ( m_pDungeonInfo )
        UpdateDungeonGeometry();
    UpdatePlayerMapPosition(0);

    // The scroll that puts the player marker at the centre: the top left of the picture minus the
    // player's position on it, plus half the view.
    const WORD wRegion = g_pLocalPlayer->m_wRegionId;
    const SIFVertex* pOrigin = &m_fullMapQuad.aVertices[0];
    bool bInstancePosition;
    if ( !g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )
    {
        // 0x8D83E0 (inline): the instance infos exist; an instance region on a dungeon map counts from
        // the dungeon tiles, on other maps from the instance position.
        const bool bInstance = g_GlobalDataManager.FindInstanceInfo(wRegion) != NULL;
        if ( bInstance && m_nMapMode == MAP_MODE_DUNGEON )
            pOrigin = &m_aaDungeonTileQuads[0][0].aVertices[0];
        bInstancePosition = bInstance && m_nMapMode != MAP_MODE_DUNGEON;
    }
    else
    {
        bInstancePosition = (wRegion & kInstanceRegionBit) != 0;
    }
    const double dHalfWidth = (double)(m_rcViewport.right / 2);
    const double dHalfHeight = (double)(m_rcViewport.bottom / 2);
    const float fPlayerX = bInstancePosition ? m_fInstancePlayerX : m_fPlayerX;
    const float fPlayerY = bInstancePosition ? m_fInstancePlayerY : m_fPlayerY;
    const int x = (int)(pOrigin->x - fPlayerX + dHalfWidth);
    const float y = (float)(pOrigin->y - fPlayerY + dHalfHeight);
    ScrollMap(x, (int)y);
    UpdatePlayerMapPosition(0);
}

// 0x61CE40
void CNIFWorldMap::DrawStructureMarkers()
{
    if ( m_dwMapId <= kLocalMapIdLast )
        return;
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

    // The structures at their own size (not the barricades).
    for ( LList<SMapMarker*>::Type::iterator it = m_listStructureMarkers.begin(); it != m_listStructureMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        float dx, dz;
        GetMarkerOffset(pMarker->wRegion, &pMarker->vPos, &dx, &dz);
        if ( pMarker->strName.compare(L"BARRICADE") == 0 )
            continue;
        const float fHalfWidth = (float)pMarker->wWidth * 0.5f;
        const float fHalfHeight = (float)pMarker->wHeight * 0.5f;
        const float fCenterX = m_fPlayerX + dx;
        const float fCenterY = m_fPlayerY - dz;
        pMarker->quad.SetRect((float)(int)(fCenterX - fHalfWidth), (float)(int)(fCenterY - fHalfHeight),
                              (float)(int)(fCenterX + fHalfWidth), (float)(int)(fCenterY + fHalfHeight));
        pMarker->quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
        ApplyTexelOffset(&pMarker->quad);
        DrawQuad(pMarker->pTexture, &pMarker->quad);
    }

    // The markers +0x9840: 16 x 16, the left 80 % of their picture (whole pixels across only).
    if ( m_bShowMarkers9840 )
    {
        for ( LList<SMapMarker*>::Type::iterator it = m_listMarkers9840.begin(); it != m_listMarkers9840.end(); ++it )
        {
            SMapMarker* pMarker = *it;
            float dx, dz;
            GetMarkerOffset(pMarker->wRegion, &pMarker->vPos, &dx, &dz);
            const float fCenterX = m_fPlayerX + dx;
            const float fCenterY = m_fPlayerY - dz;
            pMarker->quad.SetRect((float)(int)(fCenterX - 8.0f), fCenterY - 8.0f,
                                  (float)(int)(fCenterX + 8.0f), fCenterY + 8.0f);
            pMarker->quad.SetTexRect(0.0f, 0.0f, 0.8f, 1.0f);
            ApplyTexelOffset(&pMarker->quad);
            DrawQuad(pMarker->pTexture, &pMarker->quad);
        }
    }

    // The animated markers: two frames side by side in the top half of their picture.
    if ( m_bShowAnimatedMarkers )
    {
        const float fFrameWidth = 0.265625f;
        for ( LList<SMapMarker*>::Type::iterator it = m_listAnimatedMarkers.begin(); it != m_listAnimatedMarkers.end(); ++it )
        {
            SMapMarker* pMarker = *it;
            float dx, dz;
            GetMarkerOffset(pMarker->wRegion, &pMarker->vPos, &dx, &dz);
            const float fCenterX = m_fPlayerX + dx;
            const float fCenterY = m_fPlayerY - dz;
            pMarker->quad.SetRect((float)(int)(fCenterX - 8.5f), (float)(int)(fCenterY - 8.0f),
                                  (float)(int)(fCenterX + 8.5f), (float)(int)(fCenterY + 8.0f));
            const float fU = (float)m_byMarkerFrame * fFrameWidth;
            pMarker->quad.SetTexRect(fU, 0.0f, fU + fFrameWidth, 0.5f);
            ApplyTexelOffset(&pMarker->quad);
            DrawQuad(pMarker->pTexture, &pMarker->quad);
        }
    }
}

// 0x61D700
void CNIFWorldMap::DrawSelectedMarker()
{
    SMapMarker* pMarker = m_pSelectedMarker;
    if ( !pMarker )
        return;
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    const D3DXVECTOR3 vPos = pMarker->vPos;
    float dx, dz;
    GetMarkerOffset(pMarker->wRegion, &vPos, &dx, &dz);
    const float fCenterX = dx + m_fPlayerX;
    const float fCenterY = m_fPlayerY - dz;

    // The marker at 24 x 24.
    SMapQuad quad;
    quad.SetDepth(1.0f, 0.1f);
    quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    quad.SetRect((float)(int)(fCenterX - 12.0f), (float)(int)(fCenterY - 12.0f),
                 (float)(int)(fCenterX + 12.0f), (float)(int)(fCenterY + 12.0f));
    ApplyTexelOffset(&quad);
    DrawQuad(pMarker->pTexture, &quad);

    // The strut effect over it at 32 x 32, added (modulated with the current colour).
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    SMapQuad effect;
    effect.SetDepth(1.0f, 0.1f);
    const float fU = (float)m_byEffectFrameU;
    const float fV = (float)m_byEffectFrameV;
    effect.SetTexRect(fU, fV, fU + 1.0f, fV + 1.0f);
    effect.SetRect((float)(int)(fCenterX - 16.0f), (float)(int)(fCenterY - 16.0f),
                   (float)(int)(fCenterX + 16.0f), (float)(int)(fCenterY + 16.0f));
    ApplyTexelOffset(&effect);
    DrawQuad(m_pStrutEffectTex, &effect);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}

// 0x61E270
void CNIFWorldMap::DrawDestinationMarkers()
{
    for ( LList<SMapMarker*>::Type::iterator it = m_listDestinationMarkers.begin(); it != m_listDestinationMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        float fX, fY;
        ProjectToMapPicture(pMarker->wRegion, pMarker->vPos.x, pMarker->vPos.z, &fX, &fY);
        pMarker->quad.SetDepth(1.0f, 0.1f);
        pMarker->quad.SetRect(fX - 16.0f, fY - 16.0f, fX + 16.0f, fY + 16.0f);
        if ( pMarker->pTexture == pMarker->pTexNormal )
        {
            // Not hovered: the animated half of the picture (timer 13).
            for ( int i = 0; i < 4; ++i )
            {
                pMarker->quad.aVertices[i].u = m_destinationQuad.aVertices[i].u;
                pMarker->quad.aVertices[i].v = m_destinationQuad.aVertices[i].v;
            }
        }
        else
        {
            pMarker->quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
        }
        ApplyTexelOffset(&pMarker->quad);
        g_RStateMgr.SetFVF(kMapFVF);
        DrawQuad(pMarker->pTexture, &pMarker->quad);
    }
}

// 0x61E5E0
void CNIFWorldMap::DrawDungeonTiles()
{
    for ( int nColumn = 0; nColumn < m_pDungeonInfo->GetData()->anArea[1]; ++nColumn )
    {
        for ( int nRow = 0; nRow < m_pDungeonInfo->GetData()->anArea[2]; ++nRow )
            DrawQuad(m_aapDungeonTileTex[nColumn][nRow], &m_aaDungeonTileQuads[nColumn][nRow]);
    }
}

// 0x61E700
void CNIFWorldMap::DrawCustomMapTiles()
{
    if ( !m_bCustomMapActive )
        return;
    for ( LVector<SCustomMapTile*>::Type::iterator it = m_vecCustomTiles.begin(); it != m_vecCustomTiles.end(); ++it )
    {
        SCustomMapTile* pTile = *it;
        if ( m_nMapMode == MAP_MODE_WORLD && m_pMapInfo )
        {
            if ( pTile->dwMapId == (DWORD)m_pMapInfo->m_Data.nID )
                DrawQuad(pTile->pTexture, &m_aaWorldTileQuads[pTile->nColumn][pTile->nRow]);
        }
        else if ( m_nMapMode == MAP_MODE_DUNGEON && m_pDungeonInfo )
        {
            if ( pTile->dwMapId == (DWORD)m_pDungeonInfo->GetData()->nID )
                DrawQuad(pTile->pTexture, &m_aaDungeonTileQuads[pTile->nColumn][pTile->nRow]);
        }
    }
}

// 0x61E890
void CNIFWorldMap::DrawCustomMapOverlays()
{
    for ( LList<SMapOverlay*>::Type::iterator it = m_listCustomOverlays.begin(); it != m_listCustomOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        bool bOnMap;
        if ( m_nMapMode == MAP_MODE_WORLD && m_pMapInfo )
            bOnMap = pOverlay->dwMapId == (DWORD)m_pMapInfo->m_Data.nID;
        else if ( m_nMapMode == MAP_MODE_DUNGEON && m_pDungeonInfo )
            bOnMap = pOverlay->dwMapId == (DWORD)m_pDungeonInfo->GetData()->nID;
        else
            continue;
        if ( bOnMap && pOverlay->pTexture )
        {
            g_RStateMgr.SetFVF(kMapFVF);
            DrawQuad(pOverlay->pTexture, &pOverlay->quad);
        }
    }
}

// 0x61EEC0
void CNIFWorldMap::DrawPlayerAndPartyMarkers()
{
    // --- the training camp members of the player's area (not the player, not the absent ones) ---
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();   // 0x987130 (inline)
    if ( pCamp->byValue20 )   // 0x987140 (inline)
    {
        g_RStateMgr.SetFVF(kMapFVF);
        g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        bool bLabelShown = false;
        for ( LMap<DWORD, STrainingCampMember*>::Type::iterator it = pCamp->mapMembers.begin();
              it != pCamp->mapMembers.end(); ++it )
        {
            STrainingCampMember* pMember = it->second;
            if ( pMember->byValue74 == 1 )
                continue;
            if ( pMember->strName == g_pLocalPlayer->GetCharName() )
                continue;
            if ( pMember->dwValue78 != g_pLocalPlayer->GetAreaId() )
                continue;
            // The member's place in whole units (signed words).
            const D3DXVECTOR3 vPlace((float)(short)pMember->wValue7E, (float)(short)pMember->wValue80,
                                     (float)(short)pMember->wValue82);
            float fCenterX, fCenterY;
            if ( !LocateMemberMarker(pMember->wValue7C, vPlace, CIGIDObject::GetGidObjectByName(pMember->strText),
                                     &fCenterX, &fCenterY) )
                continue;
            g_RStateMgr.SetTexture(0, m_pApprenticeSignTex);
            SMapQuad quad;
            const float fTop = SetMemberMarkerQuad(&quad, fCenterX, fCenterY);
            g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad.aVertices, sizeof(SIFVertex));
            // The name of the first marker under the cursor.
            if ( !bLabelShown && IsCursorOnMarker(quad) )
            {
                bLabelShown = true;
                CGFontTexture* pLabel = pMember->pNameLabel;
                pLabel->DrawTextAt((int)(fCenterX - pLabel->GetTextWidth() / 2), (int)(fTop - pLabel->GetTextHeight()),
                                   255);
            }
        }
    }

    // --- the party members (not the player) ---
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    SPartyInfo* pParty = g_charDependentData.GetParty();   // 0x986F50 (inline)
    bool bLabelShown = false;
    for ( LList<SPartyMember>::Type::iterator it = pParty->listMembers.begin(); it != pParty->listMembers.end(); ++it )
    {
        SPartyMember& member = *it;
        if ( member.dwPlayerId == pParty->dw18 )
            continue;
        const D3DXVECTOR3 vPlace(member.fPosX, member.fPosY, member.fPosZ);
        float fCenterX, fCenterY;
        if ( !LocateMemberMarker(member.wRegionId, vPlace, CIGIDObject::GetGidObjectByName(member.strName),
                                 &fCenterX, &fCenterY) )
            continue;
        g_RStateMgr.SetTexture(0, m_pPartySignTex);
        SMapQuad quad;
        const float fTop = SetMemberMarkerQuad(&quad, fCenterX, fCenterY);
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad.aVertices, sizeof(SIFVertex));
        if ( !bLabelShown && IsCursorOnMarker(quad) )
        {
            bLabelShown = true;
            // (The original asserts on a member without a name label.)
            LHashMap<LWString, CGFontTexture*>::Type::iterator itLabel = pParty->hashNameLabels.find(member.strName);
            if ( itLabel != pParty->hashNameLabels.end() )
            {
                CGFontTexture* pLabel = itLabel->second;
                pLabel->DrawTextAt((int)(fCenterX - pLabel->GetTextWidth() / 2),
                                   (int)(fTop - pLabel->GetTextHeight()), 255);
            }
        }
    }

    // --- the player: the character sign turned by its yaw (on a field map in an instance region: at
    // the instance's entrance) ---
    CLinearAlgebraAX rotation;
    float fBaseX = m_fPlayerX;
    float fBaseY = m_fPlayerY;
    const WORD wPlayerRegion = g_pLocalPlayer->m_wRegionId;
    if ( (wPlayerRegion & kInstanceRegionBit) && m_nMapMode != MAP_MODE_DUNGEON )
        ProjectDungeonEntrance(wPlayerRegion, &fBaseX, &fBaseY);
    static const float s_afCorner[4][2] = { { -8.0f, -8.0f }, { 8.0f, -8.0f }, { 8.0f, 8.0f }, { -8.0f, 8.0f } };
    SMapQuad quad;
    quad.SetDepth(1.0f, 0.1f);
    quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    for ( int i = 0; i < 4; ++i )
    {
        const SDoublePoint corner = rotation.Rotate(s_afCorner[i][0], s_afCorner[i][1], m_fPlayerAngle * -1.0);
        quad.aVertices[i].x = (float)(corner.x + fBaseX);
        quad.aVertices[i].y = (float)(corner.y + fBaseY);
    }
    ApplyTexelOffset(&quad);
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetTexture(0, m_pCharacterSignTex);
    if ( ShouldDrawPlayerMarker(m_bAutoMovePending) )
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad.aVertices, sizeof(SIFVertex));
}

// 0x61EEC0 (part): the map position of a training camp / party member marker at vPlace of region
// wRegionId, or of the object pObject (when it exists). false: not shown (on a dungeon map: not in
// the shown dungeon or floor).
bool CNIFWorldMap::LocateMemberMarker(WORD wRegionId, const D3DXVECTOR3& vPlace, CIGIDObject* pObject,
                                      float* pfCenterX, float* pfCenterY)
{
    D3DXVECTOR3 vDelta;
    if ( pObject )
    {
        vDelta = pObject->m_vWorldPos;
    }
    else
    {
        const D3DXVECTOR3 vPos(vPlace.x, 0.0f, vPlace.z);
        ComputeRegionPositionDelta(&wRegionId, &vPos, &vDelta);
    }
    vDelta -= m_vPlayerPos;
    float dx = (vDelta.x - 0.5f) / (m_fScaleX * 10.0f);
    float dz = (vDelta.z - 0.5f) / (10.0f * m_fScaleY);
    float fBaseX = m_fPlayerX;
    float fBaseY = m_fPlayerY;
    const WORD wPlayerRegion = g_pLocalPlayer->m_wRegionId;

    if ( m_nMapMode != MAP_MODE_DUNGEON )
    {
        if ( wRegionId & kInstanceRegionBit )
        {
            // In an instance: at the instance's entrance.
            ProjectDungeonEntrance(wRegionId, &fBaseX, &fBaseY);
            dx = 0.0f;
            dz = 0.0f;
        }
        else if ( wPlayerRegion & kInstanceRegionBit )
        {
            // The player is in an instance: the field place relative to the instance's region and
            // entrance.
            const SWorldMapInstanceData* pInstance = FindDungeonRegion(wPlayerRegion)->GetData();
            const WORD wInstanceRegion = pInstance->wInstanceRegion;
            float fX = vPlace.x - (float)(LOBYTE(wInstanceRegion) - LOBYTE(wRegionId)) * kRegionUnits;
            float fZ = vPlace.z - (float)(HIBYTE(wInstanceRegion) - HIBYTE(wRegionId)) * kRegionUnits;
            ProjectDungeonEntrance(wPlayerRegion, &fBaseX, &fBaseY);
            if ( !g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )   // 0x8D83E0 (inline)
            {
                CWorldMap_InstanceInfo* pInfo = g_GlobalDataManager.FindInstanceInfo(wPlayerRegion);
                if ( pInfo )
                {
                    fX -= pInfo->GetData()->vPos.x;
                    fZ -= pInfo->GetData()->vPos.z;
                }
            }
            dx = (fX - 0.5f) / (m_fScaleX * 10.0f);
            dz = (fZ - 0.5f) / (10.0f * m_fScaleY);
        }
    }
    else
    {
        // A dungeon map: only members in the shown dungeon (on its floor for dungeon 1).
        if ( !(wRegionId & kInstanceRegionBit) )
            return false;
        const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
        if ( !(wPlayerRegion & kInstanceRegionBit) )
        {
            // The row base: the bottom of the tile quad [124 - anArea[5]][anArea[6]] (the original's
            // folded address this + 0x679F0 + 0x60 * (anArea[6] - 32 * anArea[5])).
            fBaseY = m_aaDungeonTileQuads[kDungeonQuadColumnBase - pDungeon->anArea[5]][pDungeon->anArea[6]].aVertices[3].y;
            const float fZ = vPlace.z - (float)(128 - HIBYTE(wRegionId)) * kRegionUnits;
            dz = (fZ - 0.5f) / (m_fScaleY * 10.0f);
        }
        if ( pDungeon->nLinkID != (wRegionId & ~kInstanceRegionBit) )
            return false;
        if ( pDungeon->nLinkID == 1 )
        {
            if ( !IsOnDungeonFloor(1, pDungeon->byType, (short)wRegionId, &vPlace) )
                return false;
        }
    }
    *pfCenterX = fBaseX + dx;
    *pfCenterY = fBaseY - dz;
    return true;
}

// 0x61EEC0 (part): the 16 x 16 member marker at (fCenterX, fCenterY) on whole pixels, the texture
// laid transposed on it; returns the unrounded top (the name label goes above it).
float CNIFWorldMap::SetMemberMarkerQuad(SMapQuad* pQuad, float fCenterX, float fCenterY)
{
    const float fTop = fCenterY - 8.0f;
    pQuad->SetDepth(1.0f, 0.1f);
    pQuad->SetRect((float)(int)(fCenterX - 8.0f), (float)(int)fTop, (float)(int)(fCenterX + 8.0f),
                   (float)(int)(fCenterY + 8.0f));
    pQuad->aVertices[0].u = 0.0f; pQuad->aVertices[0].v = 0.0f;
    pQuad->aVertices[1].u = 0.0f; pQuad->aVertices[1].v = 1.0f;
    pQuad->aVertices[2].u = 1.0f; pQuad->aVertices[2].v = 1.0f;
    pQuad->aVertices[3].u = 1.0f; pQuad->aVertices[3].v = 0.0f;
    ApplyTexelOffset(pQuad);
    return fTop;
}

// 0x61EEC0 (part): the cursor lies inside quad, two pixels in from its edges.
bool CNIFWorldMap::IsCursorOnMarker(const SMapQuad& quad) const
{
    const float fCursorX = (float)m_ptCursor.x;
    const float fCursorY = (float)m_ptCursor.y;
    return quad.aVertices[0].x + 2.0f <= fCursorX && quad.aVertices[0].y + 2.0f <= fCursorY
        && quad.aVertices[2].x - 2.0f >= fCursorX && quad.aVertices[2].y - 2.0f >= fCursorY;
}

// 0x620400
void CNIFWorldMap::DrawMapTiles()
{
    g_RStateMgr.SetFVF(kMapFVF);
    if ( m_dwMapId > (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        DrawDungeonTiles();
        return;
    }
    if ( m_pMapInfo->m_Data.nID )
    {
        DrawQuad(m_pMapTexture, &m_fullMapQuad);
        return;
    }
    for ( int nColumn = 0; nColumn < WORLD_TILE_COLUMNS; ++nColumn )
    {
        for ( int nRow = 0; nRow < WORLD_TILE_ROWS; ++nRow )
            DrawQuad(m_aapWorldTileTex[nColumn][nRow], &m_aaWorldTileQuads[nColumn][nRow]);
    }
}

// 0x61DD30
void CNIFWorldMap::RefreshFortressMap()
{
    CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(m_dwMapId);
    if ( !pInfo )
        return;
    LVector<SEventZoneRecord*>::Type vecZones;
    CollectFortressZones(pInfo, &vecZones);
    for ( LVector<SEventZoneRecord*>::Type::iterator it = vecZones.begin(); it != vecZones.end(); ++it )
    {
        const SEventZoneRecord* pZone = *it;   // 0x750040 (identity)
        if ( pZone->strZoneType == s_szHeadquartersZone || pZone->strZoneType == s_szBarricadeZone )
            continue;
        // (No NULL check of the structure record in the original.)
        const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)pZone->dwID);
        if ( !pStruct->adwValue00[0] )
            continue;
        const SCharacterRecord* pCharacter = g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[0]);
        if ( !pCharacter )
            continue;
        SMapMarker* pMarker = FindMarkerById(&m_listStructureMarkers, pZone->dwID);
        if ( !pMarker )
            continue;

        // The structure's pictures again (its icon and the "_d" / "_r" damaged frames).
        if ( pMarker->pTexNormal )
            ReleaseCachedTextureByName(pMarker->strTexture);
        if ( pMarker->strTexture.size() > 4 )
        {
            const LString strDamaged = MakeVariantName(pMarker->strTexture, "_d");
            if ( pMarker->apTexAlt[0] )
                ReleaseCachedTextureByName(strDamaged);
            const LString strRuined = MakeVariantName(pMarker->strTexture, "_r");
            if ( pMarker->apTexAlt[1] )
                ReleaseCachedTextureByName(strRuined);
        }
        const LString& strIcon = pCharacter->strAssocFileIcon;
        pMarker->strTexture.assign(strIcon, 0, LString::npos);
        pMarker->pTexNormal = AcquireCachedTextureByName(pMarker->strTexture);
        if ( strIcon.size() > 4 )
            pMarker->apTexAlt[0] = AcquireCachedTextureByName(MakeVariantName(strIcon, "_d"));
        if ( strIcon.size() > 4 )
            pMarker->apTexAlt[1] = AcquireCachedTextureByName(MakeVariantName(strIcon, "_r"));
        SelectStructurePicture(pMarker, pStruct, &strIcon);
        if ( m_pSelectedMarker && m_pSelectedMarker->dwID == pMarker->dwID )
            m_pSelectedMarker = pMarker;
    }
}

// 0x6205B0
void CNIFWorldMap::RefreshMapMarkers()
{
    if ( m_dwMapId < kLocalMapIdLast || m_dwMapId > (DWORD)DUNGEON_MAP_ID_FIRST )
        return;
    ClearMapMarkers();
    CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(m_dwMapId);
    if ( !pInfo )
        return;
    LVector<SEventZoneRecord*>::Type vecZones;
    CollectFortressZones(pInfo, &vecZones);
    for ( LVector<SEventZoneRecord*>::Type::iterator it = vecZones.begin(); it != vecZones.end(); ++it )
    {
        const SEventZoneRecord* pZone = *it;   // 0x750040 (identity)
        if ( pZone->strZoneType == s_szBarricadeZone )
        {
            // A barricade: a gate marker at its zone.
            SMapMarker* pMarker = new SMapMarker;
            pMarker->dwID = pZone->dwID;
            pMarker->strName.assign(pZone->strZoneType, 0, LWString::npos);
            SetMarkerPlace(pMarker, pZone);
            pMarker->strTexture.assign(s_szGateTexture);
            pMarker->pTexture = AcquireCachedTextureByName(pMarker->strTexture);
            m_listMarkers9840.push_back(pMarker);
            continue;
        }
        // (No NULL check of the structure record in the original.)
        const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)pZone->dwID);
        if ( !pStruct->adwValue00[0] )
            continue;   // (the original prints "EventZoneID <id>" through a disabled debug output)
        const SCharacterRecord* pCharacter = g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[0]);
        if ( !pCharacter )
            continue;
        // A structure: its icon and the "_d" / "_r" damaged frames, 24 x 24.
        SMapMarker* pMarker = new SMapMarker;
        pMarker->strName.assign(pZone->strZoneType, 0, LWString::npos);
        pMarker->dwID = pZone->dwID;
        SetMarkerPlace(pMarker, pZone);
        pMarker->wWidth = kStructureMarkerSize;
        pMarker->wHeight = kStructureMarkerSize;
        const LString& strIcon = pCharacter->strAssocFileIcon;
        if ( !pMarker->pTexNormal )
        {
            pMarker->strTexture.assign(strIcon, 0, LString::npos);
            pMarker->pTexNormal = AcquireCachedTextureByName(pMarker->strTexture);
        }
        if ( !pMarker->apTexAlt[0] && strIcon.size() > 4 )
            pMarker->apTexAlt[0] = AcquireCachedTextureByName(MakeVariantName(strIcon, "_d"));
        if ( !pMarker->apTexAlt[1] && strIcon.size() > 4 )
            pMarker->apTexAlt[1] = AcquireCachedTextureByName(MakeVariantName(strIcon, "_r"));
        SelectStructurePicture(pMarker, pStruct, &strIcon);
        if ( m_pSelectedMarker && m_pSelectedMarker->dwID == pMarker->dwID )
            m_pSelectedMarker = pMarker;
        m_listStructureMarkers.push_back(pMarker);
    }
}

// 0x624A50
void CNIFWorldMap::OnRegionChanged()
{
    if ( !m_bMapInitialized && g_pLocalPlayer )
        InitializeCurrentMap();
    if ( m_dwMapId < kLocalMapIdLast || m_dwMapId > (DWORD)DUNGEON_MAP_ID_FIRST )
        return;
    RefreshFortressMap();
    if ( !g_GlobalDataManager.FindWorldMapInfo(m_dwMapId) )
        return;
    CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(m_dwMapId);
    LVector<SEventZoneRecord*>::Type vecZones;
    CollectFortressZones(pInfo, &vecZones);
    for ( LVector<SEventZoneRecord*>::Type::iterator it = vecZones.begin(); it != vecZones.end(); ++it )
    {
        const SEventZoneRecord* pZone = *it;   // 0x750040 (identity)
        const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)pZone->dwID);
        if ( !pStruct )
            continue;
        if ( pZone->strZoneType == s_szBarricadeZone )
        {
            // A barricade of the player's union's fortress: an intact one shows the animated gate
            // (moved to the animated markers), a broken one the plain gate.
            if ( !m_bUnionHoldsFortress )
                continue;
            const bool bIntact = (int)pStruct->adwValue00[3] > 0;
            LList<SMapMarker*>::Type* pFrom = bIntact ? &m_listMarkers9840 : &m_listAnimatedMarkers;
            LList<SMapMarker*>::Type* pTo   = bIntact ? &m_listAnimatedMarkers : &m_listMarkers9840;
            for ( LList<SMapMarker*>::Type::iterator itMarker = pFrom->begin(); itMarker != pFrom->end(); ++itMarker )
            {
                SMapMarker* pMarker = *itMarker;
                if ( pMarker->dwID != pZone->dwID )
                    continue;
                pFrom->erase(itMarker);
                pMarker->strTexture.assign(bIntact ? s_szAnimatedGateTexture : s_szGateTexture);
                pMarker->pTexture = AcquireCachedTextureByName(LString(pMarker->strTexture.c_str()));
                pTo->push_back(pMarker);
                break;
            }
            continue;
        }
        // A structure: its picture by its state; it blinks while damaged but not destroyed.
        SMapMarker* pMarker = FindMarkerById(&m_listStructureMarkers, pZone->dwID);
        if ( !pMarker )
            continue;
        if ( g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[0]) )
            SelectStructurePicture(pMarker, pStruct, NULL);
        const int nCurrent = (int)pStruct->adwValue00[3];
        pMarker->bBlink = ( nCurrent > 0 && (int)pStruct->adwValue00[4] > nCurrent
                            && (int)pStruct->adwValue00[2] > nCurrent ) ? 1 : 0;
    }
    AddTimer(TIMER_BLINK, kMarkerFrameIntervalMs);
}

// 0x61DD30 / 0x6205B0 / 0x624A50 (part): the event zones named by the fortress map's Option1 column.
void CNIFWorldMap::CollectFortressZones(CWorldMap_MapInfo* pInfo, LVector<SEventZoneRecord*>::Type* pZones)
{
    LWString strZoneName;
    strZoneName.assign(pInfo->m_Data.strOption1, 0, LWString::npos);
    if ( strZoneName.empty() )
        return;
    *pZones = g_GlobalDataManager.CollectEventZonesByName(strZoneName);
}

// 0x61DD30 / 0x624A50 (part): the marker of pList whose id is dwID; NULL when none.
SMapMarker* CNIFWorldMap::FindMarkerById(LList<SMapMarker*>::Type* pList, DWORD dwID)
{
    for ( LList<SMapMarker*>::Type::iterator it = pList->begin(); it != pList->end(); ++it )
    {
        if ( (*it)->dwID == dwID )
            return *it;
    }
    return NULL;
}

// 0x6205B0 (part): the marker at the place of the zone pZone's object.
void CNIFWorldMap::SetMarkerPlace(SMapMarker* pMarker, const SEventZoneRecord* pZone)
{
    const SNavCallBack* pZoneObject = pZone->pZoneObject;
    pMarker->wRegion = pZoneObject->m_wRegionID;
    pMarker->vPos = D3DXVECTOR3(pZoneObject->m_fX, pZoneObject->m_fY, pZoneObject->m_fZ);
}

// 0x61DD30 / 0x6205B0 / 0x624A50 (part): the picture of a structure marker by the structure's
// state: intact (current == maximum) the icon (pstrIcon, when given, is set as the picture name
// again), destroyed (current <= 0) the "_d" frame, otherwise the "_r" frame.
void CNIFWorldMap::SelectStructurePicture(SMapMarker* pMarker, const SStructNameRecord* pStruct, const LString* pstrIcon)
{
    const int nCurrent = (int)pStruct->adwValue00[3];
    if ( pStruct->adwValue00[2] == pStruct->adwValue00[3] )
    {
        if ( pstrIcon )
            pMarker->strTexture.assign(*pstrIcon, 0, LString::npos);
        pMarker->pTexture = pMarker->pTexNormal;
    }
    else if ( nCurrent <= 0 )
    {
        pMarker->pTexture = pMarker->apTexAlt[0];
    }
    else
    {
        pMarker->pTexture = pMarker->apTexAlt[1];
    }
}

// 0x620C10
void CNIFWorldMap::DrawGuildMarks()
{
    if ( m_nMapMode != MAP_MODE_WORLD )
        return;
    for ( LVector<SGuildMarkGroup*>::Type::iterator it = m_vecGuildMarks.begin(); it != m_vecGuildMarks.end(); ++it )
    {
        if ( *it )
            (*it)->Draw();
    }
}

// 0x6210B0
void CNIFWorldMap::LoadMapOverlays(DWORD dwMapId)
{
    ClearMapOverlays();
    for ( LMap<DWORD, CWorldMap_LocalInfo*>::Type::iterator it = g_GlobalDataManager.m_mapWorldMapLocalInfo.begin();
          it != g_GlobalDataManager.m_mapWorldMapLocalInfo.end(); ++it )
    {
        const SWorldMapLocalData* pLocal = it->second->GetData();   // 0x96F0B0
        // anPlacement: [0] the arrow / direction, [1] the map, [2] / [3] the region, [4] / [5] the
        // position, [6] the icon width, [7] the font (labels) or the icon size.
        if ( (DWORD)pLocal->anPlacement[1] != dwMapId )
            continue;
        SMapOverlay* pOverlay = new SMapOverlay;
        pOverlay->nType = pLocal->byType;
        pOverlay->nRegionX = pLocal->anPlacement[2];
        pOverlay->nRegionZ = pLocal->anPlacement[3];
        pOverlay->dwMapId = pLocal->anPlacement[1];
        if ( pLocal->byType == SMapOverlay::TYPE_TEXT )
        {
            pOverlay->font.SetFontHandle(g_pMainFrame->GetFontHandle(pLocal->anPlacement[7]));
            pOverlay->font.SetAllColorSlots(pLocal->dwColor);
            // worldmap_localinfo marks the third flag as Blur. Map fonts only have regular and bold faces.
            if ( pLocal->abyFlag[0] || pLocal->abyFlag[2] )
                pOverlay->font.AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
            else
                pOverlay->font.ClearMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
            if ( pLocal->abyFlag[1] )
                pOverlay->font.AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
            else
                pOverlay->font.ClearMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
            pOverlay->strName = pLocal->strNameCode;

            // The label, with an arrow before (1) or after (2) it.
            LWString strText(L"");
            if ( pLocal->anPlacement[0] == 1 )
                strText = L"<-" + *g_TextStringManager.GetText(pOverlay->strName);
            else if ( pLocal->anPlacement[0] == 2 )
                strText = *g_TextStringManager.GetText(pOverlay->strName) + L"->";
            else
                strText = *g_TextStringManager.GetText(pOverlay->strName);
            pOverlay->font.SetText(&strText);

            PlaceOverlay(pOverlay, pLocal->anPlacement[4], pLocal->anPlacement[5]);
            pOverlay->nFontId = pLocal->anPlacement[7];
            pOverlay->nWidth = pOverlay->font.GetTextWidth();
            pOverlay->nHeight = pOverlay->font.GetTextHeight();
            pOverlay->ptScreen.x = pOverlay->ptMap.x + m_rcViewport.left - pOverlay->nWidth / 2;
            pOverlay->ptScreen.y = pOverlay->ptMap.y + m_rcViewport.top;
        }
        else if ( pLocal->byType == SMapOverlay::TYPE_ICON )
        {
            pOverlay->strName = pLocal->strNameCode;
            pOverlay->pTexture = AcquireCachedTextureByName(WideToLString(pOverlay->strName));
            pOverlay->nWidth = pLocal->anPlacement[6];
            pOverlay->nHeight = pLocal->anPlacement[7];
            pOverlay->nDirection = pLocal->anPlacement[0];
            pOverlay->quad.SetDepth(1.0f, 0.1f);
            pOverlay->fTexScale = pLocal->fScale;
            pOverlay->quad.SetTexRect(0.0f, 0.0f, pOverlay->fTexScale, pOverlay->fTexScale);
            PlaceOverlay(pOverlay, pLocal->anPlacement[4], pLocal->anPlacement[5]);
            pOverlay->ptScreen.x = pOverlay->ptMap.x + m_rcViewport.left;
            pOverlay->ptScreen.y = pOverlay->ptMap.y + m_rcViewport.top;
            // (A square of the size column.)
            SetOverlayQuad(pOverlay, pOverlay->ptScreen.x, pOverlay->ptScreen.y, pLocal->anPlacement[7], pLocal->anPlacement[7]);
            pOverlay->strTooltip = pLocal->strLast;
        }
        m_listOverlays.push_back(pOverlay);
    }
    RefreshMapMarkers();
}

// 0x6217E0
void CNIFWorldMap::SelectDungeonMap(DWORD dwMapId)
{
    m_pDungeonInfo = g_GlobalDataManager.FindDungeonMapInfo(dwMapId);
    if ( !m_pDungeonInfo && !BSAssertDialog(4392, s_szSourceFile, "Illigal Dungeon Map Index") )
        __debugbreak();
    m_nMapMode = MAP_MODE_DUNGEON;
    m_dwMapId = dwMapId;
    UpdateDungeonMapTitle(dwMapId);

    // The tiles: <prefix><x>x<z>.ddj, x from anArea[5] up, z from anArea[6] down.
    char szName[256];
    for ( int nColumn = 0; nColumn < m_pDungeonInfo->GetData()->anArea[1]; ++nColumn )
    {
        for ( int nRow = 0; nRow < m_pDungeonInfo->GetData()->anArea[2]; ++nRow )
        {
            const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
            _snprintf_s(szName, sizeof(szName), _TRUNCATE, "%s%dx%d.ddj", pDungeon->strTexture.c_str(),
                        pDungeon->anArea[5] + nColumn, pDungeon->anArea[6] - nRow);
            m_aapDungeonTileTex[nColumn][nRow] = AcquireCachedTextureByName(LString(szName));
            m_aaDungeonTileQuads[nColumn][nRow].SetDepth(1.0f, 1.0f);
            m_aaDungeonTileQuads[nColumn][nRow].SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
        }
    }

    // The world rectangle of the tiles (anArea[5] .. [8]: the left, top, right, bottom regions) and
    // the world units per pixel (anArea[3] / [4]: the picture size).
    const SWorldMapDungeonData* pDungeon = m_pDungeonInfo->GetData();
    const int nLeft = pDungeon->anArea[5] - kRegionOriginX;
    const int nTop = pDungeon->anArea[6] - kRegionOriginZ;
    const int nRight = pDungeon->anArea[7] - kRegionOriginX;
    m_nMapRight = kRegionCellSize * (nRight + 1);
    m_nMapBottom = kRegionCellSize * (pDungeon->anArea[8] - kRegionOriginZ);
    m_nMapLeft = kRegionCellSize * nLeft;
    m_nMapTop = kRegionCellSize * (nTop + 1);
    m_fScaleX = (float)fabs((float)(m_nMapRight - m_nMapLeft) / (double)pDungeon->anArea[3]);
    m_fScaleY = (float)fabs((float)((double)(m_nMapTop - m_nMapBottom) / (double)pDungeon->anArea[4]));

    // The floor selector: floors 1 .. byFloor, labelled "<n>F" or "<c><n>" by the dungeon name's
    // first character; it steps to the floor of this map.
    m_pFloorSelector->m_nMax = pDungeon->byFloor - 1;
    const char chFirst = pDungeon->strName.empty() ? '\0' : (char)(pDungeon->strName[0] & 0xFF);
    m_pFloorSelector->m_chUnit = chFirst;
    m_pFloorSelector->m_nFormat = ( chFirst == 'F' ) ? CNIFVerticalSpinButtonCtrl::FORMAT_UNIT_AFTER
                                                     : CNIFVerticalSpinButtonCtrl::FORMAT_UNIT_BEFORE;
    m_pFloorSelector->m_nValue = 0;
    m_pFloorSelector->OnUpButton();
    m_pFloorSelector->OnDownButton();
    for ( int nFloor = m_pFloorSelector->m_nValue + 1; nFloor < m_pDungeonInfo->GetData()->byType; ++nFloor )
        m_pFloorSelector->OnUpButton();

    UpdateDungeonGeometry();
    LoadMapOverlays(dwMapId);
    if ( m_pDungeonInfo )
        m_pFloorSelector->SetVisible(m_pDungeonInfo->GetData()->byFloor > 1);
}

// 0x621C60
void CNIFWorldMap::SelectDungeonFloor(int /*nUnused*/, int nFloor)
{
    m_dwMapId = FindDungeonFloorMap(m_dwMapId, nFloor);
    SelectDungeonMap(m_dwMapId);
    UpdatePlayerMapPosition(0);
}

// 0x621DD0
void CNIFWorldMap::ClearGuildMarks()
{
    for ( LVector<SGuildMarkGroup*>::Type::iterator it = m_vecGuildMarks.begin(); it != m_vecGuildMarks.end(); ++it )
    {
        if ( *it )
            delete *it;   // 0x61E9E0 + free
    }
    m_vecGuildMarks.clear();
}

// 0x622750
void CNIFWorldMap::LoadGuildMarks()
{
    int nRegionLeft = 0;
    int nRegionTop = 0;
    if ( m_pMapInfo )
    {
        nRegionLeft = m_pMapInfo->m_Data.nRegionLeft;
        nRegionTop = m_pMapInfo->m_Data.nRegionTop;
    }
    ClearGuildMarks();
    for ( LMap<DWORD, SSiegeFortressReward*>::Type::iterator it = g_GlobalDataManager.m_mapSiegeFortressReward.begin();
          it != g_GlobalDataManager.m_mapSiegeFortressReward.end(); ++it )
    {
        CFTPRuntimeTexture* const pGuildEmblem = g_pCGInterface->GetGuildEmblem(0, it->first);
        CFTPRuntimeTexture* const pUnionEmblem = g_pCGInterface->GetGuildEmblem(1, it->first);
        if ( !pGuildEmblem && !pUnionEmblem )
            continue;
        SGuildMarkGroup* pGroup = new SGuildMarkGroup;
        const SSiegeFortressReward* pFortress = it->second;
        // anValue1C: the region x / z and the position on the 32-pixel region cell.
        const DWORD dwRegionX = pFortress->anValue1C[0];
        const DWORD dwRegionZ = pFortress->anValue1C[1];
        const DWORD dwX = pFortress->anValue1C[2];
        const DWORD dwY = pFortress->anValue1C[3];
        pGroup->SetRegionId(MAKEWORD((BYTE)dwRegionX, (BYTE)dwRegionZ));
        // Not in the original (fix): the world z is the position column (the original passed the region z column).
        pGroup->SetWorldPosition((float)dwX, 0.0f, (float)dwY);
        POINT ptMap;
        ptMap.x = dwX + kRegionPixels * (dwRegionX - nRegionLeft);
        ptMap.y = dwY + kRegionPixels * (nRegionTop - dwRegionZ);
        pGroup->SetMapPosition(&ptMap);
        POINT ptScreen;
        ptScreen.x = pGroup->GetMapPosition()->x + m_rcViewport.left;
        ptScreen.y = pGroup->GetMapPosition()->y + m_rcViewport.top;
        pGroup->SetScreenPosition(&ptScreen);
        if ( pUnionEmblem )
        {
            if ( IDirect3DTexture9* pTexture = pUnionEmblem->GetTexture() )
                pGroup->AddGuildMark(pTexture);
        }
        if ( pGuildEmblem )
        {
            if ( IDirect3DTexture9* pTexture = pGuildEmblem->GetTexture() )
                pGroup->AddGuildMark(pTexture);
        }
        m_vecGuildMarks.push_back(pGroup);
    }
}

// 0x622B60
void CNIFWorldMap::SelectMap(int bLocal, DWORD dwMapId)
{
    m_pMapInfo = g_GlobalDataManager.FindWorldMapInfo(dwMapId);
    if ( !m_pMapInfo && !BSAssertDialog(2339, s_szSourceFile, "Illigal Map Index") )
        __debugbreak();
    m_nMapMode = bLocal;
    m_dwMapId = dwMapId;
    UpdateMapTitle(bLocal, dwMapId);

    // The picture of the map (the previous one released at once).
    if ( !m_strMapTexture.empty() )
    {
        ReleaseCachedTextureNow(m_strMapTexture);
        m_strMapTexture.assign("");
        m_pMapTexture = NULL;
    }
    SWorldMapMapData* pMap = &m_pMapInfo->m_Data;   // GetData 0x96F4E0
    m_pMapTexture = AcquireCachedTextureByName(pMap->strTexture);
    if ( m_pMapTexture )
        m_strMapTexture = pMap->strTexture;

    // The world rectangle of the picture and the world units per pixel.
    m_nMapLeft = pMap->nLeftTopX + kRegionCellSize * (pMap->nRegionLeft - kRegionOriginX);
    m_nMapTop = pMap->nLeftTopY + kRegionCellSize * (pMap->nRegionTop - kRegionOriginZ);
    m_nMapRight = pMap->nRightBottomX + kRegionCellSize * (pMap->nRegionRight - kRegionOriginX);
    m_nMapBottom = pMap->nRightBottomY + kRegionCellSize * (pMap->nRegionBottom - kRegionOriginZ);
    m_fScaleX = (float)fabs((double)(m_nMapRight - m_nMapLeft) / (double)pMap->nDrawX);
    m_fScaleY = (float)fabs((double)(m_nMapTop - m_nMapBottom) / (double)pMap->nDrawY);

    UpdateMapGeometry();
    LoadMapOverlays(dwMapId);
    LoadGuildMarks();
    if ( m_dwMapId > kLocalMapIdLast && m_dwMapId < (DWORD)DUNGEON_MAP_ID_FIRST )
        m_pWorldButton->SetVisible(0);
    m_pFloorSelector->SetVisible(0);
}

// 0x622A90
void CNIFWorldMap::RefreshGuildMarks()
{
    if ( !m_pMapInfo )
        return;
    POINT delta = { 0, 0 };
    GetOverlayScroll(&delta);
    LoadGuildMarks();
    for ( LVector<SGuildMarkGroup*>::Type::iterator it = m_vecGuildMarks.begin(); it != m_vecGuildMarks.end(); ++it )
    {
        if ( *it )
        {
            (*it)->UpdateFramePosition(&m_rcViewport);
            (*it)->OffsetPosition(&delta);
        }
    }
}

// 0x619EE0
void CNIFWorldMap::GetOverlayScroll(POINT* pDelta)
{
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        const SMapOverlay* pOverlay = *it;
        if ( pOverlay->nType == SMapOverlay::TYPE_ICON && pOverlay->pTexture )
        {
            pDelta->x = (int)(pOverlay->quad.aVertices[0].x - (float)(pOverlay->ptMap.x + m_rcViewport.left));
            pDelta->y = (int)(pOverlay->quad.aVertices[0].y - (float)(pOverlay->ptMap.y + m_rcViewport.top));
            return;
        }
    }
}

// 0x622DD0
void CNIFWorldMap::SetDestinationMode(int nMode, int nBoxType)
{
    m_bDestinationMode = (BYTE)nMode;
    m_nDestinationBoxType = nBoxType;
    if ( (BYTE)nMode == 1 )
    {
        // The world overview centred on the player; the controls hide; the destination frame runs.
        SetAutoMove(0);
        SelectMap(MAP_MODE_WORLD, 0);
        if ( m_nSizeMode == SIZE_SMALL )
            ToggleMapSize();
        m_pWnd9814->SetVisible(0);
        m_pWorldButton->SetVisible(0);
        m_pFloorSelector->SetVisible(0);
        m_pAutoMoveButton->SetVisible(0);
        CenterOnPlayer();
        AddTimer(TIMER_DESTINATION, kMarkerFrameIntervalMs);
        ClearCustomMapOverlays();
        m_pGuide->ResetCategory();
        m_pMonsterAreaCheck->SetChecked(0);
        return;
    }
    m_pAutoMoveButton->SetVisible(1);
    m_pWnd9814->SetVisible(1);
    m_pWorldButton->SetVisible(1);
    m_pDestinationPopup->SetVisible(0);
    if ( !m_bDestinationMode && m_bAutoMoveSuspended && !m_bAutoMovePending )
        m_bAutoMoveSuspended = 0;
    KillTimer(TIMER_DESTINATION);
}

// 0x622F00
void CNIFWorldMap::CenterOnMapLocation(LWString strMapName, int nRegionX, int nRegionZ, int nX, int nY)
{
    const int nMapId = g_GlobalDataManager.FindMapIdByGuideName(strMapName);
    if ( nMapId == -1 )
        return;
    int x = nX;
    int y = nY;
    if ( (DWORD)nMapId <= (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        if ( nMapId == 0 )
        {
            // The world overview: 32 pixels per region.
            SelectMap(MAP_MODE_WORLD, 0);
            if ( m_pMapInfo )
                UpdateMapGeometry();
            x = nX + kRegionPixels * (nRegionX - m_pMapInfo->m_Data.nRegionLeft);
            y = nY + kRegionPixels * (m_pMapInfo->m_Data.nRegionTop - nRegionZ);
        }
    }
    else
    {
        SelectDungeonMap(nMapId);
        if ( m_pDungeonInfo )
            UpdateDungeonGeometry();
    }
    // The scroll that puts the point at the centre of the view.
    if ( m_nSizeMode == SIZE_LARGE )
    {
        x = 304 - x;
        y = 176 - y;
    }
    else if ( m_nSizeMode == SIZE_SMALL )
    {
        x = 104 - x;
        y = 104 - y;
    }
    ScrollMap(x, y);
    UpdatePlayerMapPosition(0);
}

// 0x623060
void CNIFWorldMap::InitializeCurrentMap()
{
    m_bMapInitialized = 1;
    m_nLocalMapCount = (int)g_GlobalDataManager.m_mapWorldMapInfo.size()
                     - (int)g_GlobalDataManager.GetSiegeFortressMap()->size();

    DWORD dwMapId;
    if ( m_bAutoMovePending )
        dwMapId = FindMapIdAtPosition(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos);
    else
        dwMapId = m_dwMapId;
    if ( !dwMapId )
    {
        FindMapContainingRegion(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos, &dwMapId);
        if ( !dwMapId )
            dwMapId = FindDungeonMapForRegion(g_pLocalPlayer->m_wRegionId);
    }
    if ( !m_bAutoMovePending )
        return;

    if ( dwMapId && dwMapId < (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        SelectMap(MAP_MODE_LOCAL, dwMapId);
    }
    else if ( dwMapId > (DWORD)DUNGEON_MAP_ID_FIRST )
    {
        m_nMapMode = MAP_MODE_DUNGEON;
        SelectDungeonMap(dwMapId);
        if ( m_pDungeonInfo )
            UpdateDungeonGeometry();
    }
    else
    {
        // No map (0) or the map 2000: the world overview.
        SelectMap(MAP_MODE_WORLD, dwMapId);
    }
    if ( m_pMapInfo )
        UpdateMapGeometry();
}

// 0x624F40
void CNIFWorldMap::AddMonsterAreaOverlay(CWorldMapGuideData* pGuideData, BYTE bKeepOthers, DWORD dwColor)
{
    if ( !bKeepOthers )
    {
        m_pMonsterAreaCheck->SetChecked(0);
        ClearCustomMapOverlays();
    }
    const SMonsterGuide& monster = pGuideData->m_monster;   // 0x96F8C0 (inline)
    const CWorldMapGuideDataManager* pMap = monster.pGuide;  // 0x96F8B0 (inline)
    const int nOriginX   = pMap->field04;
    const int nOriginY   = pMap->field08;
    const int nTileWidth  = pMap->field14;   // texels per tile row
    const int nTileHeight = pMap->field18;   // rows per tile
    const int nTileSize  = pMap->field1C;    // map units per tile (both axes)
    LWString strMapName;
    strMapName.assign(pMap->guideName, 0, LWString::npos);

    // The area's icon (its monster's name as the tooltip), and the map centred on it.
    const SObjectDefinition* pMonster = g_GlobalDataManager.FindObjectRecordByCodeName(monster.strName);
    AddCustomMapOverlay(strMapName, monster.nD, monster.nE, monster.nF, monster.nG, pMonster->strNameStrID,
                        LWString(s_szMonsterAreaIcon));
    CenterOnMapLocation(strMapName, monster.nD, monster.nE, monster.nF, monster.nG);

    if ( !monster.vecPairs.empty() )
    {
        const LVector<SIntPair>::Type vecTiles(monster.vecPairs);
        for ( LVector<SIntPair>::Type::const_iterator it = vecTiles.begin(); it != vecTiles.end(); ++it )
        {
            const int nTileX = it->first;
            const int nTileY = it->second;
            char szPath[260];
            _snprintf_s(szPath, 0x100, _TRUNCATE, "interface\\worldmap\\monster\\%s_%dx%d.ddj",
                        WideToLString(strMapName).c_str(), nTileX, nTileY);
            IDirect3DTexture9* pTexture = LoadJmxDdjTextureFromFileSystem(g_pd3dDevice, g_Game.m_pMediaFM,
                                                                          LString(szPath), TRUE);
            if ( !pTexture )
                continue;

            // Tint the texels of the area's cells not tinted by an earlier area; every other cell
            // becomes 0xFFFFFF (transparent). A row whose first texel is 0 is left as it is.
            D3DLOCKED_RECT locked;
            if ( pTexture->LockRect(0, &locked, NULL, 0) == D3D_OK )
            {
                for ( int nRow = 0; nRow < nTileHeight; ++nRow )
                {
                    DWORD* pTexel = reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + nRow * locked.Pitch);
                    if ( !*pTexel )
                        continue;
                    for ( int nColumn = 0; nColumn < nTileWidth; ++nColumn, ++pTexel )
                    {
                        if ( !*pTexel || *pTexel == kUntintedTexel )
                            continue;
                        if ( monster.setIds.find(*pTexel) != monster.setIds.end()
                             && m_setCustom.find(*pTexel) == m_setCustom.end() )
                            *pTexel = dwColor;
                        else
                            *pTexel = kUntintedTexel;
                    }
                }
            }
            pTexture->UnlockRect(0);

            SCustomMapTile* pTile = new SCustomMapTile;
            pTile->pTexture = pTexture;
            pTile->nColumn = (nTileX - nOriginX) / nTileSize;
            pTile->nRow = (nOriginY - nTileY) / nTileSize;
            pTile->strName.assign(szPath);
            pTile->dwMapId = g_GlobalDataManager.FindMapIdByGuideName(strMapName);
            m_vecCustomTiles.push_back(pTile);
        }
        // The area's cells are tinted now; a later area leaves them.
        for ( LSet<DWORD>::Type::const_iterator it = monster.setIds.begin(); it != monster.setIds.end(); ++it )
            m_setCustom.insert(*it);
    }
    if ( !bKeepOthers )
        m_bCustomMapActive = 1;
}

// 0x6256E0
void CNIFWorldMap::ShowTargetLocations(DWORD dwQuestId)
{
    if ( IsAutoMovePending() )   // 0x60FC00 / 0x60FC30 / 0x60FC10 (inline)
    {
        SetAutoMoveSuspended(1);
        SetAutoMovePending(0);
    }
    ClearCustomMapOverlays();
    // CGlobalDataManager 0x9381A0 (FindQuest + CQuestData::GetData; the code name follows the id).
    const CQuestData* pQuestData = g_GlobalDataManager.FindQuest(dwQuestId);
    SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(dwQuestId);
    if ( !pQuest )
    {
        m_bCustomMapActive = 1;
        return;
    }

    if ( pQuest->m_byte10 == kQuestKindTargetList )
    {
        // Every target NPC with a known place: its local map at it, or the field map at it.
        for ( SQuestInfo::IdVector::iterator it = pQuest->m_ids.begin(); it != pQuest->m_ids.end(); ++it )
        {
            const NavPlace* pPlace = g_GlobalDataManager.GetNpcPosData(*it);
            if ( !pPlace )
                continue;
            const WORD wRegion = pPlace->wRegionID;
            const DWORD dwMapId = FindMapIdAtPosition(wRegion, D3DXVECTOR3(pPlace->x, pPlace->y, pPlace->z));
            if ( !dwMapId || dwMapId >= (DWORD)m_nLocalMapCount )
            {
                CenterOnMapLocation(LWString(s_szFieldMapName), LOBYTE(wRegion), HIBYTE(wRegion),
                                    (int)(pPlace->x / 10.0f), (int)(pPlace->z / 10.0f));
                continue;
            }
            SelectMap(1, dwMapId);
            UpdateMapGeometry();
            // The place on the local map picture, then the scroll that puts it at the view's centre.
            const float fWorldX = (float)(kRegionCellSize * (LOBYTE(wRegion) - kRegionOriginX)) + pPlace->x / 10.0f;
            const float fWorldZ = (float)(kRegionCellSize * (HIBYTE(wRegion) - kRegionOriginZ)) + pPlace->z / 10.0f;
            int x = (int)((fWorldX - (float)m_nMapLeft) / m_fScaleX);
            int y = (int)((float)m_pMapInfo->m_Data.nDrawY - (fWorldZ - (float)m_nMapBottom) / m_fScaleY);
            if ( m_nSizeMode == SIZE_LARGE )
            {
                x = 304 - x;
                y = 176 - y;
            }
            else if ( m_nSizeMode == SIZE_SMALL )
            {
                x = 104 - x;
                y = 104 - y;
            }
            ScrollMap(x, y);
            UpdatePlayerMapPosition(0);
        }
        m_bCustomMapActive = 1;
        return;
    }

    // The QUEST guides of the quest: a MONSTER guide's area per name (bFlag 0), else a quest icon
    // per name at the guide's place.
    LVector<CWorldMapGuideData*>::Type* pGuides =
        g_GlobalDataManager.FindQuestGuides(pQuestData->m_strCodeName);
    if ( !pGuides )
        return;
    for ( LVector<CWorldMapGuideData*>::Type::iterator itGuide = pGuides->begin(); itGuide != pGuides->end(); ++itGuide )
    {
        const SQuestGuide& quest = (*itGuide)->m_quest;   // 0x96F8E0 (inline)
        for ( LVector<LWString>::Type::const_iterator itName = quest.vecNames.begin();
              itName != quest.vecNames.end(); ++itName )
        {
            const LWString strName(*itName);
            if ( !quest.bFlag )
            {
                CWorldMapGuideData* pMonsterGuide = g_GlobalDataManager.FindMonsterGuideByName(strName);
                if ( pMonsterGuide )
                    AddMonsterAreaOverlay(pMonsterGuide, 1, kQuestMonsterAreaColor);
            }
            else
            {
                const LWString& strMapName = quest.pGuide->guideName;   // 0x96F8B0 (inline)
                AddCustomMapOverlay(strMapName, quest.nA, quest.nB, quest.nC, quest.nD, strName,
                                    LWString(s_szQuestIcon));
                CenterOnMapLocation(strMapName, quest.nA, quest.nB, quest.nC, quest.nD);
            }
        }
    }
    m_bCustomMapActive = 1;
}

// 0x60FBD0
CWorldMap_InstanceInfo* CNIFWorldMap::FindDungeonRegion(WORD wRegion)
{
    // 0x8D83E0 (inline): the instance infos exist.
    if ( g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )
        return NULL;
    return g_GlobalDataManager.FindInstanceInfo(wRegion);
}

// 0x614170
LWString CNIFWorldMap::FindMapContainingRegion(WORD wRegion, D3DXVECTOR3 /*vPos*/, DWORD* pMapId)
{
    // The fortress maps 1001 .. 1000 + their count: the first one whose region rectangle holds wRegion
    // (low byte X, high byte Z).
    const int nX = wRegion & 0xFF;
    const int nZ = wRegion >> 8;
    const DWORD dwEnd = kFortressMapIdFirst + (BYTE)g_GlobalDataManager.GetSiegeFortressMap()->size();
    for ( DWORD dwMapId = kFortressMapIdFirst; dwMapId < dwEnd; ++dwMapId )
    {
        CWorldMap_MapInfo* pInfo = g_GlobalDataManager.FindWorldMapInfo(dwMapId);
        if ( !pInfo )
            break;
        const SWorldMapMapData& map = pInfo->m_Data;   // GetData 0x96F4E0
        if ( map.nRegionLeft <= nX && map.nRegionRight >= nX && map.nRegionTop >= nZ && map.nRegionBottom <= nZ )
        {
            if ( pMapId )
                *pMapId = map.nID;
            return LWString(map.strOption1);
        }
    }
    return LWString(L"");
}

// 0x614280
DWORD CNIFWorldMap::FindDungeonMapForRegion(WORD wRegion)
{
    const int nEnd = g_GlobalDataManager.GetDungeonMapCount() + kDungeonMapIdFirst;
    for ( int nMapId = kDungeonMapIdFirst; nMapId < nEnd; ++nMapId )
    {
        CWorldMap_DungeonMapInfo* pInfo = g_GlobalDataManager.FindDungeonMapInfo(nMapId);
        if ( !pInfo )
            break;
        const SWorldMapDungeonData* pDungeon = pInfo->GetData();
        if ( wRegion != (DWORD)pDungeon->anArea[0] )
            continue;
        // byType: the floor of this dungeon map.
        if ( !CompareDungeonInstance(pDungeon->byType, LWString(pDungeon->strName.c_str())) )
            return pInfo->GetData()->nID;
    }
    return 0;
}

// 0x6143B0
DWORD CNIFWorldMap::FindDungeonFloorMap(DWORD dwMapId, int nFloor)
{
    // The code name of the dungeon map dwMapId (the last match) ...
    LWString strCodeName;
    const int nEnd = g_GlobalDataManager.GetDungeonMapCount() + kDungeonMapIdFirst;
    for ( int nMapId = kDungeonMapIdFirst; nMapId < nEnd; ++nMapId )
    {
        CWorldMap_DungeonMapInfo* pInfo = g_GlobalDataManager.FindDungeonMapInfo(nMapId);
        if ( !pInfo )
            return 0;
        if ( (DWORD)pInfo->GetData()->nID == dwMapId )
            strCodeName = pInfo->GetData()->strNameCode;
    }
    // ... then the map of the same code name on floor nFloor (byType: the floor of a dungeon map).
    for ( int nMapId = kDungeonMapIdFirst;
          nMapId < g_GlobalDataManager.GetDungeonMapCount() + kDungeonMapIdFirst; ++nMapId )
    {
        CWorldMap_DungeonMapInfo* pInfo = g_GlobalDataManager.FindDungeonMapInfo(nMapId);
        if ( !pInfo )
            return 0;
        const SWorldMapDungeonData* pDungeon = pInfo->GetData();
        if ( strCodeName == pDungeon->strNameCode && nFloor == pDungeon->byType )
            return pDungeon->nID;
    }
    return 0;
}

// --- inlined helpers ---

DWORD CNIFWorldMap::FindPlayerMapId()
{
    DWORD dwMapId = FindMapIdAtPosition(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos);
    if ( !dwMapId )
    {
        FindMapContainingRegion(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos, &dwMapId);
        if ( !dwMapId )
            dwMapId = FindDungeonMapForRegion(g_pLocalPlayer->m_wRegionId);
    }
    return dwMapId;
}

void CNIFWorldMap::ProjectToMapPicture(WORD wRegion, float fX, float fZ, float* pX, float* pY)
{
    const float fWorldX = fX / 10.0f + (float)(kRegionCellSize * (LOBYTE(wRegion) - kRegionOriginX));
    const float fWorldZ = fZ / 10.0f + (float)(kRegionCellSize * (HIBYTE(wRegion) - kRegionOriginZ));
    const float fPictureX = (fWorldX - (float)m_nMapLeft) / m_fScaleX;
    const float fPictureY = (float)m_pMapInfo->m_Data.nDrawY - (fWorldZ - (float)m_nMapBottom) / m_fScaleY;
    *pX = m_fullMapQuad.aVertices[0].x + fPictureX;
    *pY = m_fullMapQuad.aVertices[0].y + fPictureY;
}

void CNIFWorldMap::GetMarkerOffset(WORD wRegion, const D3DXVECTOR3* pPos, float* pdx, float* pdz)
{
    D3DXVECTOR3 vDelta;
    ComputeRegionPositionDelta(&wRegion, pPos, &vDelta);
    vDelta -= m_vPlayerPos;
    *pdx = (vDelta.x - 0.5f) / (m_fScaleX * 10.0f);
    *pdz = (vDelta.z - 0.5f) / (10.0f * m_fScaleY);
}

void CNIFWorldMap::PlaceOverlay(SMapOverlay* pOverlay, int nX, int nY)
{
    if ( pOverlay->dwMapId )
    {
        pOverlay->ptMap.x = nX;
        pOverlay->ptMap.y = nY;
        return;
    }
    // The world overview: 32 pixels per region from the map's top left region.
    pOverlay->ptMap.x = nX + kRegionPixels * (pOverlay->nRegionX - m_pMapInfo->m_Data.nRegionLeft);
    pOverlay->ptMap.y = nY + kRegionPixels * (m_pMapInfo->m_Data.nRegionTop - pOverlay->nRegionZ);
}

void CNIFWorldMap::SetOverlayQuad(SMapOverlay* pOverlay, int nScreenX, int nScreenY, int nWidth, int nHeight)
{
    // (The far edges take the texel offset twice.)
    const float fLeft = (float)nScreenX - kTexelOffset;
    const float fTop = (float)nScreenY - kTexelOffset;
    pOverlay->quad.SetRect(fLeft, fTop, fLeft + (float)nWidth - kTexelOffset, fTop + (float)nHeight - kTexelOffset);
}

void CNIFWorldMap::LayoutOverlay(SMapOverlay* pOverlay)
{
    if ( pOverlay->nType == SMapOverlay::TYPE_TEXT )
    {
        pOverlay->ptScreen.x = pOverlay->ptMap.x + m_rcViewport.left - pOverlay->nWidth / 2;
        pOverlay->ptScreen.y = pOverlay->ptMap.y + m_rcViewport.top;
    }
    else if ( pOverlay->nType == SMapOverlay::TYPE_ICON )
    {
        SetOverlayQuad(pOverlay, pOverlay->ptMap.x + m_rcViewport.left, pOverlay->ptMap.y + m_rcViewport.top,
                       pOverlay->nWidth, pOverlay->nHeight);
    }
}
