#include "Landscape/MapEngine/SWorld.h"          // ComputeRegionPositionDelta (first: winsock2.h)
#include "CIFTextBox.h"                         // the helper bubble's text box
#include "IFTText.h"                            // IsPointInRect (0xB35290)
#include "NavMesh_new/RegionManagerBody.h"      // SNavCallBack (the event zones' objects)
#include "CIFWorldMap.h"
#include "CNIFWorldMap.h"                       // the shared marker helpers (FindMarkerById, SetMarkerPlace, SelectStructurePicture)
#include "CIFButtonPopup.h"
#include "CIFMessageBox.h"
#include "CIFHelperBubbleWindow.h"
#include "CIFMainPopup.h"                       // GetQuestWnd
#include "CIFQuest.h"
#include "CGInterface.h"                        // g_pCGInterface, GetMessageBoxManager, GetHelperBubble, GetMainPopup
#include "CMessageBoxManager.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICUser.h"
#include "CQuestManager.h"
#include "SQuest.h"
#include "CQuestData.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName / ReleaseCachedTextureNow
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CRStateMgr.h"                         // g_RStateMgr
#include "IFDrawHelpers.h"                      // RestoreTextureAlphaModes
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildInfo.h"
#include "SAllianceGuild.h"
#include "SMapMarker.h"
#include "SMapOverlay.h"
#include "SSiegeFortressRecord.h"
#include "SOptionalTeleport.h"
#include "WorldMapMapData.h"
#include "WorldMapLocalData.h"
#include "WorldMapInstanceData.h"
#include "Data/CCharacterData.h"
#include "SStructNameRecord.h"
#include "SEventZoneRecord.h"
#include "CGFontTexture.h"
#include "SPartyMember.h"
#include "SPartyInfo.h"
#include "STrainingCampMember.h"
#include "STrainingCampInfo.h"
#include "LinearAlgebraAX.h"                    // CLinearAlgebraAX
#include "CIGIDObject.h"                        // GetGidObject / GetGidObjectByName
#include "CSkillRunTimeManager.h"               // g_pCGInterface->m_pSkillRunTime (hunting points)
#include "StringConvert.h"                      // WideToLString
#include "WorldMap_InstanceInfo.h"
#include "WorldMap_LocalInfo.h"
#include "WorldMap_MapInfo.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>
#include <stdio.h>                              // _snprintf_s / swprintf_s
#include <string.h>                             // memset
#include <wchar.h>                              // wcslen
#include <math.h>                               // fabs
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA55C (registered at 0xD6BF40): "CIFWorldMap", sizeof 0x99C0, base CIFMainFrame.
SGWndRuntimeClass g_CIFWorldMapRuntimeClass("CIFWorldMap", CIFWorldMap::CreateObject, CIFWorldMap::DestroyObject,
                                            &g_CIFMainFrameRuntimeClass, sizeof(CIFWorldMap), 0);

// 0xDA4EE0: the CIFWorldMap message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFWorldMap, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CIFWorldMap::OnToggleSize)                              // 0x692BB0
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFWorldMap::OnShowWorldOverview)                       // 0x697120
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFWorldMap::OnToggleAutoMove)                        // 0x68EC00
    MSGMAP_ENTRY(0x807A, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFWorldMap::OnDestinationConfirmed)   // 0x68E3A0
END_MSGMAP()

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

    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\IFWorldMap.cpp";
    const char s_szLayout[] = "resinfo\\ifworldmap.txt";

    const DWORD kMapFVF        = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104
    const int kBorderSize      = 4;     // the window edge corner quads
    const int kRegionCellSize  = 192;   // world units / 10 per region
    const int kRegionOriginX   = 135;   // the region the world X / Z coordinates count from
    const int kRegionOriginZ   = 92;
    const int kRegionPixels    = 32;    // map pixels per region on the world overview
    const WORD kInstanceRegionBit = 0x8000;
    const DWORD kFortressMapIdFirst = 1001;   // the fortress maps 1001 ..
    const DWORD kLocalMapIdLast     = 1000;
    const float kHalfPi        = 1.5707964f;
    const float kTexelOffset   = 0.5f;
    const int kViewportLeft    = 6;
    const int kViewportTop     = 34;
    const int kMarkerFrameIntervalMs = 500;
    const int kTooltipWidth    = 200;
    const BYTE kQuestKindTargetList = 8;
    const WORD kStructureMarkerSize = 24;
    const unsigned short kPopupButtonWidth  = 155;
    const unsigned short kPopupButtonHeight = 22;
    const wchar_t s_szBarricadeZone[] = L"BARRICADE";         // 0xD99A90
    const wchar_t s_szHeadquartersZone[] = L"HEADQUARTERS";   // 0xD9954C
    const char s_szGateTexture[] = "interface\\worldmap\\map\\gate.ddj";
    const char s_szAnimatedGateTexture[] = "interface\\worldmap\\map\\gate_ani.ddj";
    enum
    {
        CONTROL_WORLD_BUTTON = 6,
        CONTROL_7            = 7,
        CONTROL_AUTO_MOVE    = 20,
        CONTROL_30           = 30,
    };

    // 0x00EEA558: which destination frame timer 13 showed last.
    BYTE s_bDestinationFrame = 0;

    // The positions of quad pQuad: the rectangle (left, top) .. (right, bottom), clockwise from the top left.
    void SetQuadRect(SMapQuad* pQuad, int left, int top, int right, int bottom)
    {
        pQuad->SetRect((float)left, (float)top, (float)right, (float)bottom);
    }

    // (x, y) lies inside quad (strictly).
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

    // The occupying guild of the player's fortress, or "none".
    LWString GetOccupyingGuildText()
    {
        LWString strGuild = g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress());
        if ( strGuild.empty() )
            strGuild.assign(Text(L"UIIT_STT_NONE"));
        return strGuild;
    }
}

// 0x690400
CIFWorldMap::CIFWorldMap()   // : CIFMainFrame() (0x816F20)
    : m_bMapInitialized(0),
      m_dwMapId(0),
      m_bCenteredOnce(0),
      m_bAutoMovePending(0),
      m_b7D6(1),
      m_bShowMarkers9860(0),
      m_bShowAnimatedMarkers(0),
      m_bShowSelectedMarker(0),
      m_bUnionHoldsFortress(0),
      m_pMapTexture(NULL),
      m_fInstancePlayerX(0.0f),
      m_fInstancePlayerY(0.0f),
      m_nSizeMode(SIZE_LARGE),
      m_nMapMode(MAP_MODE_WORLD),
      m_dw97F8(0),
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
      m_nLocalMapCount(0)
{
    m_strMapTexture.assign("");
    for ( int i = 0; i < BORDER_QUAD_COUNT; ++i )
        m_apEdgeTex[i] = NULL;
    memset(&m_destinationQuad, 0, sizeof(m_destinationQuad));
    memset(m_aDestinationFrames, 0, sizeof(m_aDestinationFrames));
}

// 0x692560: the map picture, the overlays, every texture the window loaded by name and the
// destination popup; the containers free themselves; then ~CIFMainFrame (0x816F60).
CIFWorldMap::~CIFWorldMap()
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
    ClearMapDestinationMarkers(m_listDestinationMarkers);   // Not in the original (fix): 0x692560 frees the nodes only
    CGWnd::ScheduleWindowDelete(m_pDestinationPopup);
}

// 0x690CE0
CIFWorldMap* CIFWorldMap::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWorldMap));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWorldMap();
}

// 0x68E0D0
void CIFWorldMap::DestroyObject(CIFWorldMap* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWorldMap();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6905E0)
void* CIFWorldMap::GetClassMetadataAddress()
{
    return &g_CIFWorldMapRuntimeClass;
}

// slot 1 (0x690600): the dword at record+0x0C (0xEEA568).
INT_PTR CIFWorldMap::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWorldMapRuntimeClass.pParent;
}

// slot 3 (0x68E0F0)
void* CIFWorldMap::GetSharedDispatchMetadata()
{
    return &g_CIFWorldMapMessageMap;
}

// slot 5 (0x692060)
void CIFWorldMap::OnTimer(DWORD dwTimerId)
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

// slot 10 (0x6964E0)
char CIFWorldMap::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pWnd7 = m_resource.FindValueByKey(CONTROL_7, true);
    m_pWorldButton = m_resource.FindValueByKey(CONTROL_WORLD_BUTTON, true);
    m_resource.FindValueByKey(CONTROL_AUTO_MOVE, true)->SetVisible(1);
    m_bAutoMovePending = 1;
    RefreshMapMarkers();
    AddTimer(TIMER_MARKER_FRAME, kMarkerFrameIntervalMs);
    LoadDestinationMarkers();
    return 1;
}

// slot 12 (0x697E70)
void CIFWorldMap::UpdateChildrenAndOrder()
{
    if ( !m_bMapInitialized && g_pLocalPlayer )
        InitializeCurrentMap();
}

// slot 13 (0x697E90)
int CIFWorldMap::DispatchEnabledPhases()
{
    CIFFrame::DispatchEnabledPhases();
    SetClippedViewport(&m_rcViewport);
    DrawMapTiles();
    DrawMapOverlays();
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
        // The auto move follows the player to the map at its position (the world overview outside a
        // local map, unless the player is in a fortress).
        const DWORD dwMapId = FindPlayerMapId();
        if ( m_dwMapId != dwMapId )
        {
            if ( dwMapId )
                SelectMap(MAP_MODE_LOCAL, dwMapId);
            else if ( !g_pLocalPlayer->QuerySiegeFortress() )
                SelectMap(MAP_MODE_WORLD, 0);
        }
        CenterOnPlayer();
    }
    DrawWindowBorder();
    RestoreFullViewport();
    return 0;
}

// slot 23 (0x698000)
int CIFWorldMap::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        // The map at the player's position; a different map or mode initialises the map again.
        const DWORD dwMapId = FindPlayerMapId();
        const int nMapMode = dwMapId ? MAP_MODE_LOCAL : MAP_MODE_WORLD;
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
        const BYTE bFortressMap = ( m_dwMapId > kLocalMapIdLast );
        m_bShowAnimatedMarkers = bFortressMap;
        m_bShowMarkers9860 = bFortressMap;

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
    return CIFWnd::SetVisible(bVisible);
}

// slot 38 (0x692BF0)
void CIFWorldMap::MoveTo(int x, int y)
{
    POINT ptOld;
    GetPosition(&ptOld);
    CIFWnd::MoveTo(x, y);
    UpdateViewport();
    ScrollMap(x - ptOld.x, y - ptOld.y);
    UpdateBorderVertices();
    UpdatePlayerMapPosition(0);
}

// slot 39 (0x6938A0)
void CIFWorldMap::MoveToAlias(int x, int y)
{
    CIFWorldMap::MoveTo(x, y);
}

// slot 40 (0x690610): LoadMapTextures.
void CIFWorldMap::VirtualHook40()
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
    UpdatePlayerMapPosition(1);
}

// slot 50 (0x68E280)
void CIFWorldMap::UpdateViewport()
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

// 0x692BB0
void CIFWorldMap::OnToggleSize()
{
    ToggleMapSize();
    CenterOnPlayer();
    POINT pt;
    GetPosition(&pt);
    if ( pt.x < 0 )
        MoveTo(0, pt.y);
}

// 0x697120
void CIFWorldMap::OnShowWorldOverview()
{
    SelectMap(MAP_MODE_WORLD, 0);
    CenterOnPlayer();
}

// 0x68EC00
void CIFWorldMap::OnToggleAutoMove()
{
    m_bAutoMovePending = !m_bAutoMovePending;
    UpdateAutoMoveControls();
}

// 0x68E3A0
int CIFWorldMap::OnDestinationConfirmed(DWORD dwDestination, int /*nArg*/)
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

// 0x68E100
void CIFWorldMap::UpdateBorderVertices()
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

// 0x68E2E0: the inlined 0x652790 (the rect {x, y, cx, cy}, edges included).
bool CIFWorldMap::IsPointInViewport(POINT point) const
{
    return point.x >= m_rcViewport.left && point.y >= m_rcViewport.top
        && point.x <= m_rcViewport.left + m_rcViewport.right && point.y <= m_rcViewport.top + m_rcViewport.bottom;
}

// 0x68E360
void CIFWorldMap::EnableRefreshTimer(bool bEnable)
{
    if ( bEnable )
        AddTimer(TIMER_REFRESH, 60);
    else
        KillTimer(TIMER_REFRESH);
}

// 0x68E510
void CIFWorldMap::UpdatePlayerMapPosition(int /*nUnused*/)
{
    if ( !g_pLocalPlayer || !m_pMapInfo )
        return;
    const WORD wRegion = g_pLocalPlayer->m_wRegionId;
    m_vPlayerPos = g_pLocalPlayer->m_vLocalPos;
    m_fPlayerAngle = g_pLocalPlayer->m_fYaw - kHalfPi;
    const SWorldMapMapData& map = m_pMapInfo->m_Data;   // GetData 0x96F4E0
    const float fWorldZ = m_vPlayerPos.z / 10.0f + (float)(kRegionCellSize * (HIBYTE(wRegion) - kRegionOriginZ));
    const float fWorldX = m_vPlayerPos.x / 10.0f + (float)(kRegionCellSize * (LOBYTE(wRegion) - kRegionOriginX));
    m_fPlayerX = (fWorldX - (float)m_nMapLeft) / m_fScaleX;
    m_fPlayerY = (float)map.nDrawY - (fWorldZ - (float)m_nMapBottom) / m_fScaleY;
    m_fPlayerX = m_fPlayerX + m_fullMapQuad.aVertices[0].x;
    m_fPlayerY = m_fullMapQuad.aVertices[0].y + m_fPlayerY;

    // In an instance region: the entrance of the instance on this map.
    if ( !g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )   // 0x8D83E0 (inline)
    {
        CWorldMap_InstanceInfo* pInfo = g_GlobalDataManager.FindInstanceInfo(g_pLocalPlayer->m_wRegionId);
        if ( pInfo )
        {
            const SWorldMapInstanceData* pInstance = pInfo->GetData();
            const int nRegionX = (BYTE)pInstance->dwInstanceRegion - kRegionOriginX;
            const int nRegionZ = (int)(pInstance->dwInstanceRegion >> 8) - kRegionOriginZ;
            m_fInstancePlayerX = pInstance->vPos.x / 10.0f + (float)(kRegionCellSize * nRegionX);
            m_fInstancePlayerY = pInstance->vPos.z / 10.0f + (float)(kRegionCellSize * nRegionZ);
            m_fInstancePlayerX = (m_fInstancePlayerX - (float)m_nMapLeft) / m_fScaleX;
            m_fInstancePlayerY = (m_fInstancePlayerY - (float)m_nMapBottom) / m_fScaleY;
            m_fInstancePlayerY = (float)m_pMapInfo->m_Data.nDrawY - m_fInstancePlayerY;
            m_fInstancePlayerX = m_fInstancePlayerX + m_fullMapQuad.aVertices[0].x;
            m_fInstancePlayerY = m_fInstancePlayerY + m_fullMapQuad.aVertices[0].y;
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

// 0x68EAE0
void CIFWorldMap::UpdateAutoMoveControls()
{
    CIFWnd* pButton = m_resource.FindValueByKey(CONTROL_AUTO_MOVE, true);
    if ( m_bAutoMovePending )
    {
        pButton->SetText(Text(L"UIIT_STT_WORLDMAP_AUTO_MOVE").c_str());
        if ( m_nMapMode == MAP_MODE_LOCAL )
            m_pWorldButton->SetVisible(0);
    }
    else
    {
        pButton->SetText(Text(L"UIIT_STT_WORLDMAP_MANUAL_MOVE").c_str());
        if ( m_nMapMode == MAP_MODE_LOCAL )
            m_pWorldButton->SetVisible(1);
    }
    if ( m_dwMapId > kLocalMapIdLast )
        m_pWorldButton->SetVisible(0);
}

// 0x68EBA0
void CIFWorldMap::SetAutoMove(BYTE bAutoMove)
{
    m_bAutoMovePending = bAutoMove;
    UpdateAutoMoveControls();
}

// 0x68EF80
void CIFWorldMap::UpdateMapTitle(int bLocal, DWORD dwMapId)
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
    // (The original formats the map id through a disabled debug output.)
    LWString strTitle(Text(L"UIIT_PAG_LOCALMAP"));
    strTitle.append(L" - ");
    strTitle.append(*g_TextStringManager.GetText(map.strOption2));
    if ( dwMapId <= kLocalMapIdLast )
    {
        m_pWorldButton->SetVisible(1);
    }
    else
    {
        // A fortress map: its occupying guild.
        strTitle.append(L"    ");
        strTitle.append(Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD"));
        strTitle.append(L" - ");
        strTitle.append(GetOccupyingGuildText());
        m_pWorldButton->SetVisible(0);
    }
    SetText(strTitle.c_str());
}

// 0x6900B0
void CIFWorldMap::RefreshTitle()
{
    if ( m_nSizeMode == SIZE_LARGE )
    {
        UpdateMapTitle(m_nMapMode, m_dwMapId);
        return;
    }
    if ( m_nSizeMode == SIZE_SMALL && m_dwMapId > kLocalMapIdLast )
    {
        // The small view of a fortress map: the occupying guild only.
        LWString strTitle(Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD"));
        strTitle.append(L" - ");
        strTitle.append(GetOccupyingGuildText());
        SetText(strTitle.c_str());
    }
}

// 0x690E40
void CIFWorldMap::UpdateMapGeometry()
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
}

// 0x691290
void CIFWorldMap::ScrollMap(int dx, int dy)
{
    // The picture keeps covering the view.
    if ( dx > 0 )
    {
        const float fLeft = (float)m_rcViewport.left;
        if ( fLeft < (float)dx + m_fullMapQuad.aVertices[0].x )
            dx = (int)(fLeft - m_fullMapQuad.aVertices[0].x);
    }
    else if ( dx < 0 )
    {
        const float fRight = (float)(m_rcViewport.left + m_rcViewport.right);
        if ( fRight > (float)dx + m_fullMapQuad.aVertices[1].x )
            dx = (int)(fRight - m_fullMapQuad.aVertices[1].x);
    }
    if ( dy > 0 )
    {
        const float fTop = (float)m_rcViewport.top;
        if ( fTop < (float)dy + m_fullMapQuad.aVertices[0].y )
            dy = (int)(fTop - m_fullMapQuad.aVertices[0].y);
    }
    else if ( dy < 0 )
    {
        const float fBottom = (float)(m_rcViewport.top + m_rcViewport.bottom);
        if ( fBottom > (float)dy + m_fullMapQuad.aVertices[3].y )
            dy = (int)(fBottom - m_fullMapQuad.aVertices[3].y);
    }
    if ( !m_pMapInfo )
        return;
    if ( !m_pMapInfo->m_Data.nID )
    {
        for ( int nColumn = 0; nColumn < WORLD_TILE_COLUMNS; ++nColumn )
        {
            for ( int nRow = 0; nRow < WORLD_TILE_ROWS; ++nRow )
                m_aaWorldTileQuads[nColumn][nRow].Offset((float)dx, (float)dy);
        }
    }
    m_fullMapQuad.Offset((float)dx, (float)dy);
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( pOverlay->nType == SMapOverlay::TYPE_TEXT )
        {
            pOverlay->ptScreen.x += dx;
            pOverlay->ptScreen.y += dy;
        }
        else if ( pOverlay->nType == SMapOverlay::TYPE_ICON )
        {
            pOverlay->quad.Offset((float)dx, (float)dy);
        }
    }
}

// 0x6915B0
void CIFWorldMap::ToggleMapSize()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int x = rcWindow.left;
    const int y = rcWindow.top;
    if ( m_nSizeMode == SIZE_LARGE )
    {
        m_nSizeMode = SIZE_SMALL;
        SetExtentAlias(268, 296);
        m_pWnd7->MoveTo(x + 224, y + 10);
        m_pWorldButton->MoveTo(x + 206, y + 10);
        m_resource.FindValueByKey(CONTROL_AUTO_MOVE, true)->SetVisible(0);
    }
    else if ( m_nSizeMode == SIZE_SMALL )
    {
        m_nSizeMode = SIZE_LARGE;
        SetExtentAlias(652, 424);
        m_pWnd7->MoveTo(x + 608, y + 10);
        m_pWorldButton->MoveTo(x + 590, y + 10);
        m_resource.FindValueByKey(CONTROL_AUTO_MOVE, true)->SetVisible(1);
    }
    RefreshTitle();
    UpdateMapGeometry();
}

// 0x6916E0
void CIFWorldMap::ClearMapMarkers()
{
    for ( LList<SMapMarker*>::Type::iterator it = m_listMarkers9860.begin(); it != m_listMarkers9860.end(); ++it )
    {
        SMapMarker* pMarker = *it;
        if ( pMarker && pMarker->pTexture )
        {
            ReleaseCachedTextureNow(LString(pMarker->strTexture.c_str()));
            delete pMarker;   // 0x6127A0 + free
        }
    }
    m_listMarkers9860.clear();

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

// 0x691D90
void CIFWorldMap::ClearMapOverlays()
{
    for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
    {
        SMapOverlay* pOverlay = *it;
        if ( !pOverlay )
            continue;
        if ( pOverlay->nType == SMapOverlay::TYPE_ICON && !pOverlay->strName.empty() && pOverlay->pTexture )
            ReleaseCachedTextureNow(WideToLString(pOverlay->strName));
        delete pOverlay;   // 0x68EE10 + free
    }
    m_listOverlays.clear();
    ClearMapMarkers();
}

// 0x691EE0
void CIFWorldMap::CenterOnPlayer()
{
    if ( !g_pLocalPlayer )
        return;
    UpdateMapGeometry();
    UpdatePlayerMapPosition(0);

    // The scroll that puts the player marker at the centre: the top left of the picture minus the
    // player's position on it (the instance entrance in an instance region), plus half the view.
    const WORD wRegion = g_pLocalPlayer->m_wRegionId;
    bool bInstancePosition;
    if ( !g_GlobalDataManager.m_mapWorldMapInstanceInfo.empty() )   // 0x8D83E0 (inline)
        bInstancePosition = g_GlobalDataManager.FindInstanceInfo(wRegion) != NULL;
    else
        bInstancePosition = (wRegion & kInstanceRegionBit) != 0;
    const double dHalfWidth = (double)(m_rcViewport.right / 2);
    const double dHalfHeight = (double)(m_rcViewport.bottom / 2);
    const float fPlayerX = bInstancePosition ? m_fInstancePlayerX : m_fPlayerX;
    const float fPlayerY = bInstancePosition ? m_fInstancePlayerY : m_fPlayerY;
    const int x = (int)(m_fullMapQuad.aVertices[0].x - fPlayerX + dHalfWidth);
    const float y = (float)(m_fullMapQuad.aVertices[0].y - fPlayerY + dHalfHeight);
    ScrollMap(x, (int)y);
    UpdatePlayerMapPosition(0);
}

// 0x692180
void CIFWorldMap::LoadDestinationMarkers()
{
    ClearMapDestinationMarkers(m_listDestinationMarkers);   // Not in the original (fix): as CNIFWorldMap (0x692180)
    g_GlobalDataManager.BuildMapDisplayRecords(&m_listDestinationMarkers);
    for ( LList<SMapMarker*>::Type::iterator it = m_listDestinationMarkers.begin(); it != m_listDestinationMarkers.end(); ++it )
    {
        SMapMarker* pMarker = *it;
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

// 0x692C70
void CIFWorldMap::DrawQuestNpcMarkers()
{
    // The quest selected in the quest window (main popup panel 76).
    const CIFQuest* pQuestWnd = static_cast<CIFQuest*>(
        g_pCGInterface->GetMainPopup()->GetQuestWnd());   // 0x798D00 / 0x6A1E40
    const DWORD dwQuestId = pQuestWnd->GetSelectedQuestId();   // 0x6DBF10 (inline)
    if ( !dwQuestId )
        return;
    SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(dwQuestId);
    if ( !pQuest )
        return;
    for ( SQuestInfo::IdVector::iterator it = pQuest->m_ids.begin(); it != pQuest->m_ids.end(); ++it )
    {
        NavPlace* pPlace = g_GlobalDataManager.GetNpcPosData(*it);
        if ( !pPlace )
            continue;
        const WORD wRegion = pPlace->wRegionID;
        const float fWorldX = pPlace->x / 10.0f + (float)(kRegionCellSize * (LOBYTE(wRegion) - kRegionOriginX));
        const float fWorldZ = pPlace->z / 10.0f + (float)(kRegionCellSize * (HIBYTE(wRegion) - kRegionOriginZ));
        const float fX = m_fullMapQuad.aVertices[0].x + (fWorldX - (float)m_nMapLeft) / m_fScaleX;
        const float fY = m_fullMapQuad.aVertices[0].y
                       + ((float)m_pMapInfo->m_Data.nDrawY - (fWorldZ - (float)m_nMapBottom) / m_fScaleY);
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

// 0x693520
void CIFWorldMap::DrawMapTiles()
{
    g_RStateMgr.SetFVF(kMapFVF);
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

// 0x693660
void CIFWorldMap::DrawMapOverlays()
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
            ApplyTextureFactor(0);
            pOverlay->font.DrawTextAt(pOverlay->ptScreen.x, pOverlay->ptScreen.y, 255);
            RestoreTextureAlphaModes();
        }
    }
}

// 0x6937E0
void CIFWorldMap::DrawWindowBorder()
{
    UpdateBorderVertices();
    g_RStateMgr.SetFVF(kMapFVF);
    for ( int i = 0; i < BORDER_QUAD_COUNT; ++i )
        DrawQuad(m_apEdgeTex[i], &m_aBorderQuads[i]);
}

// 0x68E8B0
DWORD CIFWorldMap::FindMapIdAtPosition(WORD wRegion, D3DXVECTOR3 vPos)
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

void CIFWorldMap::GetMarkerOffset(WORD wRegion, const D3DXVECTOR3* pPos, float* pdx, float* pdz)
{
    D3DXVECTOR3 vDelta;
    ComputeRegionPositionDelta(&wRegion, pPos, &vDelta);
    vDelta -= m_vPlayerPos;
    *pdx = (vDelta.x - 0.5f) / (m_fScaleX * 10.0f);
    *pdz = (vDelta.z - 0.5f) / (10.0f * m_fScaleY);
}

void CIFWorldMap::ProjectToMapPicture(WORD wRegion, float fX, float fZ, float* pX, float* pY)
{
    const float fWorldX = fX / 10.0f + (float)(kRegionCellSize * (LOBYTE(wRegion) - kRegionOriginX));
    const float fWorldZ = fZ / 10.0f + (float)(kRegionCellSize * (HIBYTE(wRegion) - kRegionOriginZ));
    const float fPictureX = (fWorldX - (float)m_nMapLeft) / m_fScaleX;
    const float fPictureY = (float)m_pMapInfo->m_Data.nDrawY - (fWorldZ - (float)m_nMapBottom) / m_fScaleY;
    *pX = m_fullMapQuad.aVertices[0].x + fPictureX;
    *pY = m_fullMapQuad.aVertices[0].y + fPictureY;
}

// 0x693000
void CIFWorldMap::DrawHuntingPointMarkers()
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

// 0x6938C0
void CIFWorldMap::DrawStructureMarkers()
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
    if ( m_bShowMarkers9860 )
    {
        for ( LList<SMapMarker*>::Type::iterator it = m_listMarkers9860.begin(); it != m_listMarkers9860.end(); ++it )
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

// 0x694180
void CIFWorldMap::DrawSelectedMarker()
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

// 0x6947B0
void CIFWorldMap::DrawDestinationMarkers()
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

// 0x695940
void CIFWorldMap::RefreshFortressMap()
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
        SMapMarker* pMarker = CNIFWorldMap::FindMarkerById(&m_listStructureMarkers, pZone->dwID);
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
        CNIFWorldMap::SelectStructurePicture(pMarker, pStruct, &strIcon);
        if ( m_pSelectedMarker && m_pSelectedMarker->dwID == pMarker->dwID )
            m_pSelectedMarker = pMarker;
    }
}

// 0x695E80
void CIFWorldMap::RefreshMapMarkers()
{
    if ( m_dwMapId < kLocalMapIdLast )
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
            CNIFWorldMap::SetMarkerPlace(pMarker, pZone);
            pMarker->strTexture.assign(s_szGateTexture);
            pMarker->pTexture = AcquireCachedTextureByName(pMarker->strTexture);
            m_listMarkers9860.push_back(pMarker);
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
        CNIFWorldMap::SetMarkerPlace(pMarker, pZone);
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
        CNIFWorldMap::SelectStructurePicture(pMarker, pStruct, &strIcon);
        if ( m_pSelectedMarker && m_pSelectedMarker->dwID == pMarker->dwID )
            m_pSelectedMarker = pMarker;
        m_listStructureMarkers.push_back(pMarker);
    }
}

// 0x696590
void CIFWorldMap::LoadMapOverlays(DWORD dwMapId)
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

void CIFWorldMap::LayoutOverlay(SMapOverlay* pOverlay)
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

void CIFWorldMap::PlaceOverlay(SMapOverlay* pOverlay, int nX, int nY)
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

void CIFWorldMap::SetOverlayQuad(SMapOverlay* pOverlay, int nScreenX, int nScreenY, int nWidth, int nHeight)
{
    // (The far edges take the texel offset twice.)
    const float fLeft = (float)nScreenX - kTexelOffset;
    const float fTop = (float)nScreenY - kTexelOffset;
    pOverlay->quad.SetRect(fLeft, fTop, fLeft + (float)nWidth - kTexelOffset, fTop + (float)nHeight - kTexelOffset);
}

// 0x696CA0
void CIFWorldMap::SelectMap(int bLocal, DWORD dwMapId)
{
    m_pMapInfo = g_GlobalDataManager.FindWorldMapInfo(dwMapId);
    if ( !m_pMapInfo && !BSAssertDialog(1739, s_szSourceFile, "Illigal Map Index") )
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
    if ( m_bAutoMovePending )
        m_pWorldButton->SetVisible(0);
    if ( m_dwMapId > kLocalMapIdLast )
        m_pWorldButton->SetVisible(0);
}

// 0x696F10
void CIFWorldMap::SetDestinationMode(int nMode, int nBoxType)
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
        m_pWnd7->SetVisible(0);
        m_pWorldButton->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_AUTO_MOVE, true)->SetVisible(0);
        CenterOnPlayer();
        AddTimer(TIMER_DESTINATION, kMarkerFrameIntervalMs);
        return;
    }
    m_resource.FindValueByKey(CONTROL_AUTO_MOVE, true)->SetVisible(1);
    m_pWnd7->SetVisible(1);
    m_pWorldButton->SetVisible(1);
    m_pDestinationPopup->SetVisible(0);
    KillTimer(TIMER_DESTINATION);
}

// 0x6984B0
void CIFWorldMap::OnRegionChanged()
{
    if ( !m_bMapInitialized && g_pLocalPlayer )
        InitializeCurrentMap();
    if ( m_dwMapId < kLocalMapIdLast )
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
            LList<SMapMarker*>::Type* pFrom = bIntact ? &m_listMarkers9860 : &m_listAnimatedMarkers;
            LList<SMapMarker*>::Type* pTo   = bIntact ? &m_listAnimatedMarkers : &m_listMarkers9860;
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
        SMapMarker* pMarker = CNIFWorldMap::FindMarkerById(&m_listStructureMarkers, pZone->dwID);
        if ( !pMarker )
            continue;
        if ( g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[0]) )
            CNIFWorldMap::SelectStructurePicture(pMarker, pStruct, NULL);
        const int nCurrent = (int)pStruct->adwValue00[3];
        pMarker->bBlink = ( nCurrent > 0 && (int)pStruct->adwValue00[4] > nCurrent
                            && (int)pStruct->adwValue00[2] > nCurrent ) ? 1 : 0;
    }
    AddTimer(TIMER_BLINK, kMarkerFrameIntervalMs);
}

// 0x695940 / 0x695E80 / 0x6984B0 (part): the event zones named by the fortress map's Option1 column.
void CIFWorldMap::CollectFortressZones(CWorldMap_MapInfo* pInfo, LVector<SEventZoneRecord*>::Type* pZones)
{
    LWString strZoneName;
    strZoneName.assign(pInfo->m_Data.strOption1, 0, LWString::npos);
    if ( strZoneName.empty() )
        return;
    *pZones = g_GlobalDataManager.CollectEventZonesByName(strZoneName);
}

// 0x68FFA0
LWString CIFWorldMap::FindMapContainingRegion(WORD wRegion, D3DXVECTOR3 /*vPos*/, DWORD* pMapId)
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

// 0x68F200
void CIFWorldMap::ShowFortressTooltip(DWORD dwId, RECT rcTarget, SMapMarker* pMarker)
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

        // Its occupying guild (or "none").
        strText.assign(g_GlobalDataManager.GetFortressGuildName(dwFortressId), 0, LWString::npos);
        swprintf_s(szBuffer, 256, L"%s : %s", Text(L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD").c_str(),
                   strText.empty() ? Text(L"UIIT_STT_NONE").c_str() : strText.c_str());
        strLine = szBuffer;
        pBubble->AddTextLine(strLine, 0, 0xFFFFFFFF, 0, 1);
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

// 0x68F200 (part): the bubble sized to its text, placed next to *pTarget and brought to the top.
void CIFWorldMap::FinishTooltip(CIFHelperBubbleWindow* pBubble, const RECT* pTarget)
{
    pBubble->ResizeToText();
    pBubble->PositionNear(pTarget, 0);
    pBubble->RequestTailReorder();
}

// 0x694B20 (part): the cursor lies inside quad, two pixels in from its edges.
bool CIFWorldMap::IsCursorOnMarker(const SMapQuad& quad) const
{
    const float fCursorX = (float)m_ptCursor.x;
    const float fCursorY = (float)m_ptCursor.y;
    return quad.aVertices[0].x + 2.0f <= fCursorX && quad.aVertices[0].y + 2.0f <= fCursorY
        && quad.aVertices[2].x - 2.0f >= fCursorX && quad.aVertices[2].y - 2.0f >= fCursorY;
}

// 0x697140 (part): the first marker of pList under (x, y) that is the pressed one; NULL when none.
SMapMarker* CIFWorldMap::FindPressedMarkerAt(LList<SMapMarker*>::Type* pList, int x, int y)
{
    for ( LList<SMapMarker*>::Type::iterator it = pList->begin(); it != pList->end(); ++it )
    {
        if ( IsPointInQuad((*it)->quad, x, y) && m_dwPressedMarkerId == (*it)->dwID )
            return *it;
    }
    return NULL;
}

// 0x697000
void CIFWorldMap::InitializeCurrentMap()
{
    m_bMapInitialized = 1;
    m_nLocalMapCount = (int)g_GlobalDataManager.m_mapWorldMapInfo.size()
                     - (int)g_GlobalDataManager.GetSiegeFortressMap()->size();
    const DWORD dwMapId = FindPlayerMapId();
    if ( dwMapId )
        SelectMap(MAP_MODE_LOCAL, dwMapId);
    else
        SelectMap(MAP_MODE_WORLD, 0);
    UpdateMapGeometry();
}

// 0x697000 / 0x697E90 / 0x698000 (part): the local or fortress map at the player's position; 0 when none.
DWORD CIFWorldMap::FindPlayerMapId()
{
    DWORD dwMapId = FindMapIdAtPosition(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos);
    if ( !dwMapId )
        FindMapContainingRegion(g_pLocalPlayer->m_wRegionId, g_pLocalPlayer->m_vLocalPos, &dwMapId);
    return dwMapId;
}

// slot 17 (0x697140)
char CIFWorldMap::DispatchInputTree(MSG* pMsg)
{
    // While the auto move runs only the hover is handled.
    if ( m_bAutoMovePending && pMsg->message != WM_MOUSEMOVE )
        return 1;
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
    default:
        return 0;
    }
}

// 0x697140 (WM_MOUSEMOVE): a drag scrolls the map; otherwise the tooltips of the fortress links and
// structure markers under the cursor, and the hovered destination.
char CIFWorldMap::OnMapMouseMove(int x, int y)
{
    if ( GetByteProperty() )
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

    // On the world overview the fortress links (a link map id above 1000).
    if ( m_nMapMode == MAP_MODE_WORLD )
    {
        for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        {
            SMapOverlay* pOverlay = *it;
            const DWORD dwLink = (DWORD)pOverlay->nDirection;   // an icon's link map
            if ( dwLink <= kLocalMapIdLast || pOverlay->nType != SMapOverlay::TYPE_ICON )
                continue;
            if ( IsPointInQuad(pOverlay->quad, x, y) )
            {
                ShowFortressTooltip(dwLink, GetTooltipTarget(pOverlay->quad), NULL);
                break;
            }
            pBubble->SetVisible(0);
        }
    }

    // The structure markers of a fortress map.
    for ( LList<SMapMarker*>::Type::iterator it = m_listStructureMarkers.begin(); it != m_listStructureMarkers.end(); ++it )
    {
        if ( m_dwMapId <= kLocalMapIdLast )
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

// 0x697140 (WM_LBUTTONDOWN): in the view: the press of a map icon (world overview) or a structure
// marker (local map) is remembered and a drag starts.
char CIFWorldMap::OnMapButtonDown(int x, int y)
{
    m_dwPressedLink = 0;
    POINT pt = { x, y };
    if ( !IsPointInViewport(pt) )
        return 1;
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
        LList<SMapMarker*>::Type* apLists[3] = { &m_listStructureMarkers, NULL, NULL };
        if ( m_bShowMarkers9860 )
            apLists[1] = &m_listMarkers9860;
        if ( m_bShowAnimatedMarkers )
            apLists[2] = &m_listAnimatedMarkers;
        for ( int i = 0; i < 3; ++i )
        {
            if ( !apLists[i] )
                continue;
            for ( LList<SMapMarker*>::Type::iterator it = apLists[i]->begin(); it != apLists[i]->end(); ++it )
            {
                if ( IsPointInQuad((*it)->quad, x, y) )
                {
                    if ( (*it)->dwID )
                        m_dwPressedMarkerId = (*it)->dwID;
                    break;
                }
            }
        }
    }
    SetByteProperty(1);
    m_ptPrevCursor = pt;
    m_ptCursor = pt;
    return 1;
}

// 0x697140 (WM_LBUTTONUP): the end of a press: on the world overview in the destination mode a
// pressed destination opens the popup of its teleports, otherwise a released map icon opens its
// local map; on a local map the released structure marker becomes the selected one.
char CIFWorldMap::OnMapButtonUp(int x, int y)
{
    if ( !GetByteProperty() )
        return 1;
    if ( m_nMapMode == MAP_MODE_LOCAL )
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
        if ( m_bShowMarkers9860 )
        {
            if ( SMapMarker* pMarker = FindPressedMarkerAt(&m_listMarkers9860, x, y) )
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
        m_dwPressedMarkerId = 0;        m_dwPressedLink = 0;
    }
    else if ( m_nMapMode == MAP_MODE_WORLD )
    {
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
                    // One button per teleport of the destination's region (the hidden ones left out),
                    // or the destination itself without a region.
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
            SetByteProperty(0);
            return 1;
        }
        // The released icon must be the pressed one; a fortress link (above 1000) is passed over.
        for ( LList<SMapOverlay*>::Type::iterator it = m_listOverlays.begin(); it != m_listOverlays.end(); ++it )
        {
            SMapOverlay* pOverlay = *it;
            if ( pOverlay->nType != SMapOverlay::TYPE_ICON || !IsPointInQuad(pOverlay->quad, x, y) )
                continue;
            const DWORD dwLink = (DWORD)pOverlay->nDirection;
            if ( !dwLink || m_dwPressedLink != dwLink )
                break;
            if ( dwLink > kLocalMapIdLast )
                continue;
            SelectMap(MAP_MODE_LOCAL, dwLink);
            CenterOnPlayer();
            break;
        }
        m_dwPressedLink = 0;
    }
    else
    {
        m_dwPressedLink = 0;
    }
    SetByteProperty(0);
    m_ptPrevCursor.x = x;
    m_ptPrevCursor.y = y;
    m_ptCursor.x = x;
    m_ptCursor.y = y;
    return 1;
}

// 0x694B20
void CIFWorldMap::DrawPlayerAndPartyMarkers()
{
    // --- the training camp members of the player's area in the field (not the player, not the
    // absent ones) ---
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
            if ( (g_pLocalPlayer->m_wRegionId & kInstanceRegionBit) || (pMember->wValue7C & kInstanceRegionBit)
                 || pMember->byValue74 == 1 )
                continue;
            if ( pMember->strName == g_pLocalPlayer->GetCharName() )
                continue;
            if ( pMember->dwValue78 != g_pLocalPlayer->GetAreaId() )
                continue;
            // The member's place in whole units (signed words).
            const D3DXVECTOR3 vPlace((float)(short)pMember->wValue7E, 0.0f, (float)(short)pMember->wValue82);
            float fCenterX, fCenterY;
            GetMemberMarkerCenter(pMember->wValue7C, vPlace, CIGIDObject::GetGidObjectByName(pMember->strText),
                                  &fCenterX, &fCenterY);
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

    // --- the party members of the player's area in the field (not the player) ---
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    SPartyInfo* pParty = g_charDependentData.GetParty();   // 0x986F50 (inline)
    bool bLabelShown = false;
    for ( LList<SPartyMember>::Type::iterator it = pParty->listMembers.begin(); it != pParty->listMembers.end(); ++it )
    {
        SPartyMember& member = *it;
        if ( (g_pLocalPlayer->m_wRegionId & kInstanceRegionBit) || (member.wRegionId & kInstanceRegionBit)
             || member.dwPlayerId == pParty->dw18 )
            continue;
        if ( member.dwPositionExtra != g_pLocalPlayer->GetAreaId() )
            continue;
        const D3DXVECTOR3 vPlace(member.fPosX, 0.0f, member.fPosZ);
        float fCenterX, fCenterY;
        GetMemberMarkerCenter(member.wRegionId, vPlace, CIGIDObject::GetGidObjectByName(member.strName),
                              &fCenterX, &fCenterY);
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

    // --- the player: the character sign turned by its yaw ---
    CLinearAlgebraAX rotation;
    static const float s_afCorner[4][2] = { { -8.0f, -8.0f }, { 8.0f, -8.0f }, { 8.0f, 8.0f }, { -8.0f, 8.0f } };
    SMapQuad quad;
    quad.SetDepth(1.0f, 0.1f);
    quad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    for ( int i = 0; i < 4; ++i )
    {
        const SDoublePoint corner = rotation.Rotate(s_afCorner[i][0], s_afCorner[i][1], m_fPlayerAngle * -1.0);
        quad.aVertices[i].x = (float)(corner.x + m_fPlayerX);
        quad.aVertices[i].y = (float)(corner.y + m_fPlayerY);
    }
    ApplyTexelOffset(&quad);
    g_RStateMgr.SetFVF(kMapFVF);
    g_RStateMgr.SetTexture(0, m_pCharacterSignTex);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad.aVertices, sizeof(SIFVertex));
}

// 0x694B20 (part): the map position of a training camp / party member at vPlace of region wRegionId,
// or of the object pObject (when it exists).
void CIFWorldMap::GetMemberMarkerCenter(WORD wRegionId, const D3DXVECTOR3& vPlace, CIGIDObject* pObject,
                                        float* pfCenterX, float* pfCenterY)
{
    D3DXVECTOR3 vDelta;
    if ( pObject )
        vDelta = pObject->m_vWorldPos;
    else
        ComputeRegionPositionDelta(&wRegionId, &vPlace, &vDelta);
    vDelta -= m_vPlayerPos;
    *pfCenterX = m_fPlayerX + (vDelta.x - 0.5f) / (m_fScaleX * 10.0f);
    *pfCenterY = m_fPlayerY - (vDelta.z - 0.5f) / (10.0f * m_fScaleY);
}

// 0x694B20 (part): the 16 x 16 member marker at (fCenterX, fCenterY) on whole pixels, the texture
// laid transposed on it; returns the unrounded top (the name label goes above it).
float CIFWorldMap::SetMemberMarkerQuad(SMapQuad* pQuad, float fCenterX, float fCenterY)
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

