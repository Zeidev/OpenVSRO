#include "Landscape/MapEngine/SWorld.h"          // g_World (accessor 0x9EDD60 inlined), ComputeRegionPositionDelta (first: winsock2.h)
#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager, NavPlace
#include "CIFMinimap.h"
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface (ToggleWorldMapGuide, m_pSkillRunTime)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICharactor.h"
#include "CICMonster.h"
#include "CICCos.h"
#include "CICNPC.h"
#include "CICUser.h"
#include "CIGIDObject.h"                        // GetGidObject / GetGidObjectByName
#include "CNIFQuest.h"                          // CNIFQuest::s_dwSelectedQuestId
#include "CQuestManager.h"
#include "SQuest.h"
#include "CSkillRunTimeManager.h"
#include "CCharacterDependentData.h"            // g_charDependentData (party, training camp)
#include "SPartyInfo.h"
#include "SPartyMember.h"
#include "STrainingCampInfo.h"
#include "STrainingCampMember.h"
#include "CEntityManager.h"                     // g_pEntityManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CRStateMgr.h"                         // g_RStateMgr
#include "CGFontTexture.h"
#include "LinearAlgebraAX.h"                    // CLinearAlgebraAX
#include "StringConvert.h"                      // MultiToLWString
#include "SMapQuad.h"
#include "SMinimapTileVertex.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SGWndRuntimeClass.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>
#include <stdio.h>                              // sprintf_s / swprintf_s / _snprintf_s
#include <string.h>                             // strlen / _strlwr_s
#include <math.h>                               // sqrt / acos / floor
#include <limits>                               // quiet_NaN
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9AC8 (registered at 0xD6BC10): "CIFMinimap", sizeof 0x43C, base CIFWnd.
SGWndRuntimeClass g_CIFMinimapRuntimeClass("CIFMinimap", CIFMinimap::CreateObject, CIFMinimap::DestroyObject,
                                           &g_CIFWndRuntimeClass, sizeof(CIFMinimap), 0);

// 0xDA0B54: the CIFMinimap message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFMinimap, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFMinimap::OnZoomIn)           // 0x660620
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFMinimap::OnZoomOut)          // 0x660660
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CIFMinimap::OnToggleWorldMap)   // 0x6606A0
END_MSGMAP()

namespace
{
    const char s_szLayout[] = "resinfo\\ifminimap.txt";

    // The sign textures OnCreate loads by name; OnDestroy releases them in this order.
    const char s_szPartyArrowSign[]      = "interface\\minimap\\mm_sign_partyarrow.ddj";
    const char s_szCharacterSign[]       = "interface\\minimap\\mm_sign_character.ddj";
    const char s_szMonsterSign[]         = "interface\\minimap\\mm_sign_monster.ddj";
    const char s_szUniqueSign[]          = "interface\\minimap\\mm_sign_unique.ddj";
    const char s_szNpcSign[]             = "interface\\minimap\\mm_sign_npc.ddj";
    const char s_szOtherPlayerSign[]     = "interface\\minimap\\mm_sign_otherplayer.ddj";
    const char s_szPartySign[]           = "interface\\minimap\\mm_sign_party.ddj";
    const char s_szApprenticeArrowSign[] = "interface\\minimap\\mm_sign_apprenticeshiparrow.ddj";
    const char s_szApprenticeSign[]      = "interface\\minimap\\mm_sign_apprenticeship.ddj";
    const char s_szQuestNpcSign[]        = "interface\\minimap\\mm_sign_questnpc.ddj";
    const char s_szQuestArrowSign[]      = "interface\\minimap\\mm_sign_questarrow.ddj";
    const char s_szAnimalSign[]          = "interface\\minimap\\mm_sign_animal.ddj";
    const char s_szHuntingPointSign[]    = "interface\\worldmap\\wmap_sign_huntingpoint.ddj";

    const char* const s_apszReleasedSigns[] =
    {
        s_szCharacterSign, s_szMonsterSign, s_szNpcSign, s_szPartySign, s_szOtherPlayerSign,
        s_szPartyArrowSign, s_szQuestNpcSign, s_szQuestArrowSign, s_szAnimalSign, s_szUniqueSign,
        s_szHuntingPointSign, s_szApprenticeSign, s_szApprenticeArrowSign,
    };

    const float kRegionSize       = 1920.0f;   // world units per region
    const float kZoomStep         = 19.2f;
    const float kZoomMax          = 256.0f;
    const float kZoomMin          = 64.0f;
    const float kZoomDefault      = 160.0f;
    const float kZoomSpeed        = 0.05f;     // pixels per elapsed ms
    const float kEdgeRadius       = 47.0f;     // signs farther than this become arrows at the edge
    const float kPi               = 3.1415927f;
    const float kHalfPi           = 1.5707964f;
    const float kTexelOffset      = 0.5f;
    const WORD  kDungeonRegionBit = 0x8000;
    const int   kRegionOriginX    = 135;       // the coordinates count from region (135, 92)
    const int   kRegionOriginY    = 92;
    const int   kDungeonRegionBase = 128;      // a dungeon cell's region numbers count from 128
    const DWORD kMarkerFVF        = D3DFVF_XYZRHW | D3DFVF_TEX1;     // 0x104
    const DWORD kColorFVF         = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;  // 0x44

    // The text style bits of the floor name (CGFontTexture mask slots).
    const DWORD kFloorNameMaskAdd    = 2;
    const DWORD kFloorNameMaskRemove = 1;

    // The single-texture states (stage 0 the texture, stage 1 off).
    void SetSingleTextureStates()
    {
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    }

    // The textures unbound through the colour FVF, then the marker FVF.
    void UnbindTextures()
    {
        g_RStateMgr.SetFVF(kColorFVF);
        g_RStateMgr.SetTexture(0, NULL);
        g_RStateMgr.SetTexture(1, NULL);
    }

    // The quad's texture laid transposed on it (the minimap's sign orientation).
    void SetTransposedTexCoords(SMapQuad* pQuad)
    {
        pQuad->aVertices[0].u = 0.0f; pQuad->aVertices[0].v = 0.0f;
        pQuad->aVertices[1].u = 0.0f; pQuad->aVertices[1].v = 1.0f;
        pQuad->aVertices[2].u = 1.0f; pQuad->aVertices[2].v = 1.0f;
        pQuad->aVertices[3].u = 1.0f; pQuad->aVertices[3].v = 0.0f;
    }

    // The quad around (fCenterX, fCenterY), corners at +-fHalf turned by dAngle.
    void SetRotatedQuad(SMapQuad* pQuad, float fCenterX, float fCenterY, float fHalf, double dAngle)
    {
        static const float s_afCorner[4][2] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
        CLinearAlgebraAX rotation;
        for ( int i = 0; i < 4; ++i )
        {
            const SDoublePoint corner = rotation.Rotate(s_afCorner[i][0] * fHalf, s_afCorner[i][1] * fHalf, dAngle);
            pQuad->aVertices[i].x = (float)(corner.x + fCenterX);
            pQuad->aVertices[i].y = (float)(corner.y + fCenterY);
        }
    }

    // The quad drawn as a fan through the marker FVF (the texture is set by the caller).
    void DrawMarkerQuad(const SMapQuad& quad)
    {
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, quad.aVertices, sizeof(SIFVertex));
    }

    // The text pszKey of the text table.
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }

    // The local player's navigation place.
    NavPlace GetPlayerPlace()
    {
        NavPlace place;
        place.dw00      = g_pLocalPlayer->m_dwUnknown74;
        place.dw04      = g_pLocalPlayer->m_dwUnknown78;
        place.wRegionID = g_pLocalPlayer->m_wRegionId;
        place.w0A       = g_pLocalPlayer->m_wPad7E;
        place.pos.x     = g_pLocalPlayer->m_vLocalPos.x;
        place.pos.y     = g_pLocalPlayer->m_vLocalPos.y;
        place.pos.z     = g_pLocalPlayer->m_vLocalPos.z;
        return place;
    }

    // The place of an object relative to the player: its world position while pObject exists, else
    // the place vPlace of region wRegionId.
    D3DXVECTOR3 GetPlayerRelative(CIGIDObject* pObject, WORD wRegionId, const D3DXVECTOR3& vPlace)
    {
        D3DXVECTOR3 vDelta;
        if ( pObject )
            vDelta = pObject->m_vWorldPos;
        else
            ComputeRegionPositionDelta(&wRegionId, &vPlace, &vDelta);
        vDelta -= g_pLocalPlayer->m_vLocalPos;
        return vDelta;
    }
}

// 0x660BF0
CIFMinimap::CIFMinimap()   // : CIFWnd() (0x654520)
    : m_bInitialized(0),
      m_fHeading(0.0f),
      m_f3F0(std::numeric_limits<float>::quiet_NaN()),
      m_f3F4(std::numeric_limits<float>::quiet_NaN()),
      m_fZoom(kZoomDefault),
      m_fTargetZoom(kZoomDefault),
      m_bInDungeon(0),
      m_wLoadedRegionId(0),
      m_pFloorKey(NULL)
{
    for ( int i = 0; i < TILE_COLUMNS * TILE_ROWS; ++i )
        m_apTileTex[i] = NULL;
}

// 0x661C10: every loaded tile released by name; the name list frees itself; then ~CIFWnd (0x653720).
CIFMinimap::~CIFMinimap()
{
    for ( LList<LString>::Type::iterator it = m_listTileNames.begin(); it != m_listTileNames.end(); ++it )
        ReleaseCachedTextureByName(*it);
    m_listTileNames.clear();
}

// 0x660F00
CIFMinimap* CIFMinimap::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMinimap));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMinimap();
}

// 0x6605E0
void CIFMinimap::DestroyObject(CIFMinimap* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMinimap();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x660CE0)
void* CIFMinimap::GetClassMetadataAddress()
{
    return &g_CIFMinimapRuntimeClass;
}

// slot 1 (0x660D00): the dword at record+0x0C (0xEE9AD4).
INT_PTR CIFMinimap::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMinimapRuntimeClass.pParent;
}

// slot 3 (0x660610)
void* CIFMinimap::GetSharedDispatchMetadata()
{
    return &g_CIFMinimapMessageMap;
}

// 0x660620
void CIFMinimap::OnZoomIn()
{
    m_fTargetZoom = m_fTargetZoom + kZoomStep;
    if ( m_fTargetZoom > kZoomMax )
        m_fTargetZoom = kZoomMax;
}

// 0x660660
void CIFMinimap::OnZoomOut()
{
    m_fTargetZoom = m_fTargetZoom - kZoomStep;
    if ( m_fTargetZoom < kZoomMin )
        m_fTargetZoom = kZoomMin;
}

// 0x6606A0
void CIFMinimap::OnToggleWorldMap()
{
    g_pCGInterface->ToggleWorldMapGuide();
}

// slot 23 (0x6606B0)
int CIFMinimap::SetVisible(unsigned char bVisible)
{
    m_pWorldMapButton->SetVisible(bVisible);
    return CIFWnd::SetVisible(bVisible);
}

// slot 10 (0x660F70)
char CIFMinimap::OnCreate(int /*nParam*/)
{
    m_pPartyArrowTex      = AcquireCachedTextureByName(LString(s_szPartyArrowSign));
    m_pCharacterTex       = AcquireCachedTextureByName(LString(s_szCharacterSign));
    m_pMonsterTex         = AcquireCachedTextureByName(LString(s_szMonsterSign));
    m_pUniqueTex          = AcquireCachedTextureByName(LString(s_szUniqueSign));
    m_pNpcTex             = AcquireCachedTextureByName(LString(s_szNpcSign));
    m_pOtherPlayerTex     = AcquireCachedTextureByName(LString(s_szOtherPlayerSign));
    m_pPartyTex           = AcquireCachedTextureByName(LString(s_szPartySign));
    m_pApprenticeArrowTex = AcquireCachedTextureByName(LString(s_szApprenticeArrowSign));
    m_pApprenticeTex      = AcquireCachedTextureByName(LString(s_szApprenticeSign));
    m_pQuestNpcTex        = AcquireCachedTextureByName(LString(s_szQuestNpcSign));
    m_pQuestArrowTex      = AcquireCachedTextureByName(LString(s_szQuestArrowSign));
    m_pAnimalTex          = AcquireCachedTextureByName(LString(s_szAnimalSign));
    m_pHuntingPointTex    = AcquireCachedTextureByName(LString(s_szHuntingPointSign));

    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The mask picture is only a texture source.
    CIFWnd* pMask = m_resource.FindValueByKey(CONTROL_MASK, true);
    m_pMaskTex = static_cast<IDirect3DTexture9*>(pMask->m_currentPrimaryTexture);
    m_resource.FindValueByKey(CONTROL_MASK, true)->SetVisible(0);

    m_pWorldMapButton = m_resource.FindValueByKey(CONTROL_WORLD_MAP, true);
    m_pAreaName = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_AREA_NAME, true));
    m_pCoordX = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_X, true));
    m_pCoordY = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_Y, true));
    m_pAreaName->m_dw1EC = (DWORD_PTR)this;
    m_pCoordX->m_dw1EC = (DWORD_PTR)this;
    m_pCoordY->m_dw1EC = (DWORD_PTR)this;
    m_pAreaName->SetVisible(1);
    m_pCoordX->SetVisible(1);
    m_pCoordY->SetVisible(1);
    m_pZoomInButton = m_resource.FindValueByKey(CONTROL_ZOOM_IN, true);
    m_pZoomOutButton = m_resource.FindValueByKey(CONTROL_ZOOM_OUT, true);

    m_bInitialized = 0;
    m_nRegionY = -1;
    m_nRegionX = -1;

    const LWString strTooltip(Text(L"UIIT_STT_TOGGLE_WORLD_MAP"));
    m_pWorldMapButton->SetTooltipText(&strTooltip);
    m_pWorldMapButton->AddStyle(CIFWnd::STYLE_TOOLTIP);

    m_resource.FindValueByKey(CONTROL_FLOOR_NAME, true)->m_fontTexture.AddMaskSlot(CGFontTexture::SLOT_ALL,
                                                                                    kFloorNameMaskAdd);
    m_resource.FindValueByKey(CONTROL_FLOOR_NAME, true)->m_fontTexture.ClearMaskSlot(CGFontTexture::SLOT_ALL,
                                                                                      kFloorNameMaskRemove);
    return 1;
}

// slot 11 (0x661600): (this is not read).
char CIFMinimap::OnDestroy()
{
    const int nSigns = sizeof(s_apszReleasedSigns) / sizeof(s_apszReleasedSigns[0]);
    for ( int i = 0; i < nSigns; ++i )
        ReleaseCachedTextureByName(LString(s_apszReleasedSigns[i]));
    return 1;
}

// slot 12 (0x662510): CIFWnd::UpdateChildrenAndOrder is not called.
void CIFMinimap::UpdateChildrenAndOrder()
{
    if ( !g_pLocalPlayer )
        return;
    if ( !m_bInitialized )
    {
        m_bInitialized = 1;
        m_nLoadedRegionX = LOBYTE(g_pLocalPlayer->m_wRegionId);
        m_nLoadedRegionY = HIBYTE(g_pLocalPlayer->m_wRegionId);
        m_nRegionX = m_nLoadedRegionX;
        m_nRegionY = m_nLoadedRegionY;
    }
    const float fStep = (float)((double)g_dwElapsedTime * kZoomSpeed);
    if ( m_fTargetZoom < m_fZoom )
    {
        m_fZoom = m_fZoom - fStep;
        if ( m_fTargetZoom >= m_fZoom )
            m_fZoom = m_fTargetZoom;
    }
    else
    {
        if ( m_fTargetZoom <= m_fZoom )
            return;
        m_fZoom = m_fZoom + fStep;
        if ( m_fTargetZoom <= m_fZoom )
            m_fZoom = m_fTargetZoom;
    }
    UpdateMapRegion(true);
}

// 0x661CE0
void CIFMinimap::UpdateMapRegion(bool bForce)
{
    if ( !g_pLocalPlayer || !g_pEntityManager || !g_pCGInterface )
        return;
    // (The original also reads the mask control's rectangle here and never uses it.)
    const WORD wRegionId = g_pLocalPlayer->m_wRegionId;
    m_nRegionX = LOBYTE(wRegionId);
    m_nRegionY = HIBYTE(wRegionId);
    m_vPlayerPos = g_pLocalPlayer->m_vLocalPos;
    m_fHeading = g_pLocalPlayer->m_fYaw - kHalfPi;
    const LString* pFloorKey = g_pLocalPlayer->GetInteriorFloorKey();
    const bool bInDungeon = (wRegionId & kDungeonRegionBit) != 0;

    wchar_t szText[256];
    if ( !bInDungeon )
    {
        swprintf_s(szText, 256, L"X:%3d", ((3 * LOBYTE(wRegionId) - 405) << 6) - (int)(m_vPlayerPos.x / -10.0));
        m_pCoordX->SetTextAlias(szText);
        swprintf_s(szText, 256, L"Y:%3d", ((3 * HIBYTE(wRegionId) - 276) << 6) - (int)(m_vPlayerPos.z / -10.0));
        m_pCoordY->SetTextAlias(szText);
        // The area name: the text of the region id.
        swprintf_s(szText, 256, L"%d", wRegionId);
        const wchar_t* pszArea = g_TextStringManager.GetText(szText)->c_str();
        swprintf_s(szText, 256, L"%s", pszArea);
        m_pAreaName->SetTextAlias(szText);
    }
    else
    {
        // A dungeon is cut into 1920 cells counted from region 128.
        const int nCellX = (int)floor(m_vPlayerPos.x / kRegionSize);
        const int nCellY = (int)floor(m_vPlayerPos.z / kRegionSize);
        m_nRegionX = nCellX + kDungeonRegionBase;
        m_nRegionY = nCellY + kDungeonRegionBase;
        m_vPlayerPos.x = (float)(m_vPlayerPos.x - (double)nCellX * kRegionSize);
        m_vPlayerPos.z = (float)(m_vPlayerPos.z - kRegionSize * (double)nCellY);
        const LString* pNameKey = g_pLocalPlayer->GetInteriorNameKey();
        m_pCoordX->SetTextAlias(L"");
        m_pCoordY->SetTextAlias(L"");
        if ( pNameKey )
            m_pAreaName->SetText(g_TextStringManager.GetText(MultiToLWString(*pNameKey))->c_str());
        if ( m_pFloorKey != pFloorKey )
        {
            if ( pFloorKey )
            {
                CIFWnd* pFloorName = m_resource.FindValueByKey(CONTROL_FLOOR_NAME, true);
                pFloorName->SetText(g_TextStringManager.GetText(MultiToLWString(*pFloorKey))->c_str());
            }
            bForce = true;
        }
        m_pFloorKey = pFloorKey;
    }
    m_resource.FindValueByKey(CONTROL_FLOOR_NAME, true)->SetVisible(bInDungeon);

    const bool bChanged = (m_bInDungeon == (BYTE)bInDungeon) ? bForce : true;
    m_fTileOffsetX = m_vPlayerPos.x / kRegionSize * m_fZoom;
    m_fTileOffsetY = (kRegionSize - m_vPlayerPos.z) / kRegionSize * m_fZoom;

    if ( wRegionId != m_wLoadedRegionId || m_nRegionX != m_nLoadedRegionX || m_nRegionY != m_nLoadedRegionY
         || bChanged )
    {
        // The tile name prefix: the field tiles, or the dungeon's region info and floor.
        char szPrefix[128];
        memset(szPrefix, 0, sizeof(szPrefix));
        if ( !bInDungeon )
        {
            sprintf_s(szPrefix, sizeof(szPrefix), "minimap\\");
        }
        else
        {
            char szFloor[256];
            if ( pFloorKey )
            {
                _snprintf_s(szFloor, sizeof(szFloor), _TRUNCATE, "%s", pFloorKey->c_str());   // StringCchPrintfA
                _strlwr_s(szFloor, sizeof(szFloor));
            }
            else
            {
                szFloor[0] = 0;
            }
            const NavPlace place = GetPlayerPlace();
            sprintf_s(szPrefix, sizeof(szPrefix), "minimap_d\\%s\\%s_", g_pRegionManager->GetRegionInfoName(&place),
                      szFloor);
        }

        // The 3 x 3 tiles around the region (columns west to east, rows north to south).
        LList<LString>::Type listLoaded;
        for ( int nColumn = 0; nColumn < TILE_COLUMNS; ++nColumn )
        {
            for ( int nRow = 0; nRow < TILE_ROWS; ++nRow )
            {
                char szName[256];
                sprintf_s(szName, sizeof(szName), "%s%dx%d.ddj", szPrefix, m_nRegionX + nColumn - 1,
                          m_nRegionY - nRow + 1);
                IDirect3DTexture9*& pTile = m_apTileTex[nColumn * TILE_ROWS + nRow];
                pTile = AcquireCachedTextureByName(LString(szName, strlen(szName)));
                if ( pTile )
                    listLoaded.push_back(LString(szName, strlen(szName)));
            }
        }
        // The previous tiles are released after the new ones were acquired.
        for ( LList<LString>::Type::iterator it = m_listTileNames.begin(); it != m_listTileNames.end(); ++it )
            ReleaseCachedTextureByName(*it);
        m_listTileNames.clear();
        for ( LList<LString>::Type::iterator it = listLoaded.begin(); it != listLoaded.end(); ++it )
            m_listTileNames.push_back(*it);

        m_nLoadedRegionY = m_nRegionY;
        m_nLoadedRegionX = m_nRegionX;
        m_wLoadedRegionId = wRegionId;
    }
    m_bInDungeon = bInDungeon;
}

// 0x662600 (ecx = this; the decompiler's two stack arguments are not real).
void CIFMinimap::DrawHuntingPoints()
{
    RECT rcView;
    m_resource.FindValueByKey(CONTROL_MASK, true)->GetRect(&rcView);   // {x, y, cx, cy}
    const float fCenterX = (float)rcView.right * 0.5f + (float)rcView.left;
    const float fCenterY = 0.5f * (float)rcView.bottom + (float)rcView.top;

    CSkillRunTimeManager* pRunTime = g_pCGInterface->m_pSkillRunTime;   // getter 0x778BD0
    if ( !pRunTime->HasEntries() )
        return;
    CSkillRunTimeManager::EntryMap& entries = pRunTime->GetEntries();
    for ( CSkillRunTimeManager::EntryMap::iterator it = entries.begin(); it != entries.end(); ++it )
    {
        SSkillRunTimeEntry& entry = it->second;
        const D3DXVECTOR3 vDelta = GetPlayerRelative(CIGIDObject::GetGidObject(entry.dwGID), entry.wRegionId, entry.vPos);
        const double dx = vDelta.x / kRegionSize;
        const double dz = vDelta.z / kRegionSize;
        const float fDistance = (float)sqrt(dx * m_fZoom * (dx * m_fZoom) + dz * m_fZoom * (dz * m_fZoom));
        float fOffsetX, fOffsetZ;
        if ( fDistance >= kEdgeRadius )
        {
            const float fScale = kEdgeRadius / fDistance;
            fOffsetX = (float)(fScale * vDelta.x / kRegionSize * m_fZoom);
            fOffsetZ = (float)(fScale * vDelta.z / kRegionSize * m_fZoom);
        }
        else
        {
            fOffsetX = (float)(m_fZoom * dx);
            fOffsetZ = (float)(m_fZoom * dz);
        }

        // The 16 x 16 sign turned by the object's yaw.
        SMapQuad quad;
        quad.SetDepth(1.0f, 0.1f);
        SetTransposedTexCoords(&quad);
        SetRotatedQuad(&quad, fCenterX + fOffsetX, fCenterY - fOffsetZ, 8.0f, entry.fAngle * -1.0);
        quad.Offset(-kTexelOffset, -kTexelOffset);
        g_RStateMgr.SetFVF(kMarkerFVF);
        g_RStateMgr.SetTexture(0, m_pHuntingPointTex);
        DrawMarkerQuad(quad);
    }
}

// 0x662BD0 (part): a sign at vDelta (relative to the player) around the view centre: pNearTex (half
// size fNearHalf) inside the edge radius, else pArrowTex (half size fArrowHalf) at the edge, turned
// to point at it.
void CIFMinimap::DrawTrackedSign(const D3DXVECTOR3& vDelta, float fCenterX, float fCenterY, IDirect3DTexture9* pNearTex,
                                 float fNearHalf, IDirect3DTexture9* pArrowTex, float fArrowHalf)
{
    const float fRelX = (float)(vDelta.x / kRegionSize * m_fZoom);
    const float fRelZ = (float)(vDelta.z / kRegionSize * m_fZoom);
    const float fDistance = (float)sqrt(fRelX * fRelX + fRelZ * fRelZ);
    SMapQuad sign;
    sign.SetDepth(1.0f, 0.1f);
    SetTransposedTexCoords(&sign);
    if ( fDistance >= kEdgeRadius )
    {
        g_RStateMgr.SetTexture(0, pArrowTex);
        const float fScale = kEdgeRadius / fDistance;
        double dAngle = acos(fRelX / fDistance);
        if ( vDelta.z < 0.0f )
            dAngle = -dAngle;
        SetRotatedQuad(&sign, fCenterX + fScale * fRelX, fCenterY - fScale * fRelZ, fArrowHalf, (dAngle + kPi) * -1.0);
    }
    else
    {
        g_RStateMgr.SetTexture(0, pNearTex);
        const float fX = fRelX + fCenterX;
        const float fY = fCenterY - fRelZ;
        sign.SetRect(fX - fNearHalf, fY - fNearHalf, fX + fNearHalf, fY + fNearHalf);
    }
    sign.Offset(-kTexelOffset, -kTexelOffset);
    DrawMarkerQuad(sign);
}

// slot 13 (0x662BD0; ecx = this, the decompiler's two stack arguments are not real).
int CIFMinimap::DispatchEnabledPhases()
{
    if ( !g_pLocalPlayer )
        return 0;
    RECT rcView;
    m_resource.FindValueByKey(CONTROL_MASK, true)->GetRect(&rcView);   // {x, y, cx, cy}
    const float fViewX = (float)rcView.left;
    const float fViewY = (float)rcView.top;
    const float fViewWidth = (float)rcView.right;
    const float fViewHeight = (float)rcView.bottom;
    const float fHalfWidth = fViewWidth * 0.5f;
    const float fHalfHeight = fViewHeight * 0.5f;

    // --- the tiles: stage 0 the round mask (its alpha), stage 1 the tile ---
    SMinimapTileVertex aTile[4];
    for ( int i = 0; i < 4; ++i )
    {
        aTile[i].z = 1.0f;
        aTile[i].rhw = 0.1f;
    }
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetFVF(SMinimapTileVertex::FVF);
    g_RStateMgr.SetTexture(0, m_pMaskTex);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    for ( int nColumn = 0; nColumn < TILE_COLUMNS; ++nColumn )
    {
        for ( int nRow = 0; nRow < TILE_ROWS; ++nRow )
        {
            // The tile's rectangle in the view, clipped to it; the clipped part of the tile.
            float fLeft = (float)(nColumn - 1) * m_fZoom - m_fTileOffsetX + fHalfWidth;
            float fTop = (float)((double)(nRow - 1) * m_fZoom - m_fTileOffsetY + fHalfHeight);
            float fRight = fLeft + m_fZoom;
            float fBottom = fTop + m_fZoom;
            float fClipLeft = 0.0f;
            float fClipTop = 0.0f;
            float fClipRight = m_fZoom;
            float fClipBottom = m_fZoom;
            if ( 0.0f > fLeft )
            {
                fClipLeft = 0.0f - fLeft;
                fLeft = 0.0f;
            }
            if ( 0.0f > fTop )
            {
                fClipTop = 0.0f - fTop;
                fTop = 0.0f;
            }
            if ( fRight > fViewWidth )
            {
                fClipRight = fClipRight - (fRight - fViewWidth);
                fRight = fViewWidth;
            }
            if ( fViewHeight < fBottom )
            {
                fClipBottom = fClipBottom - (fBottom - fViewHeight);
                fBottom = fViewHeight;
            }
            aTile[0].x = fLeft + fViewX - kTexelOffset;    aTile[0].y = fTop + fViewY - kTexelOffset;
            aTile[1].x = fRight + fViewX - kTexelOffset;   aTile[1].y = fTop + fViewY - kTexelOffset;
            aTile[2].x = fRight + fViewX - kTexelOffset;   aTile[2].y = fBottom + fViewY - kTexelOffset;
            aTile[3].x = fLeft + fViewX - kTexelOffset;    aTile[3].y = fBottom + fViewY - kTexelOffset;
            aTile[0].fMaskU = fLeft / fViewWidth;   aTile[0].fMaskV = fTop / fViewHeight;
            aTile[1].fMaskU = fRight / fViewWidth;  aTile[1].fMaskV = fTop / fViewHeight;
            aTile[2].fMaskU = fRight / fViewWidth;  aTile[2].fMaskV = fBottom / fViewHeight;
            aTile[3].fMaskU = fLeft / fViewWidth;   aTile[3].fMaskV = fBottom / fViewHeight;
            aTile[0].fTileU = fClipLeft / m_fZoom;  aTile[0].fTileV = fClipTop / m_fZoom;
            aTile[1].fTileU = fClipRight / m_fZoom; aTile[1].fTileV = fClipTop / m_fZoom;
            aTile[2].fTileU = fClipRight / m_fZoom; aTile[2].fTileV = fClipBottom / m_fZoom;
            aTile[3].fTileU = fClipLeft / m_fZoom;  aTile[3].fTileV = fClipBottom / m_fZoom;

            // Not in the original (fix): the original also computed a tint from the world's ambient light
            // here (with a byte wrap) and set it as the texture factor, but stage 1 shows the texture
            // alone, so the tint was never visible.
            g_RStateMgr.SetTexture(1, m_apTileTex[nColumn * TILE_ROWS + nRow]);
            g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aTile, sizeof(SMinimapTileVertex));
        }
    }

    g_RStateMgr.SetFVF(kMarkerFVF);
    SetSingleTextureStates();
    UnbindTextures();
    g_RStateMgr.SetFVF(kMarkerFVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

    // --- the characters inside the view: monsters (uniques), animals, NPCs, other players ---
    SMapQuad quad;
    quad.SetDepth(1.0f, 0.1f);
    SetTransposedTexCoords(&quad);
    typedef CClassLink<CICharactor> CharLink;
    for ( CharLink* pLink = CharLink::IterFirst(); pLink; pLink = CharLink::IterNext() )
    {
        CICharactor* pChar = CONTAINING_RECORD(pLink, CICharactor, m_charLink);
        if ( !pChar->CanDisplay() )
            continue;
        const float fDeltaX = pChar->m_vWorldPos.x - g_pLocalPlayer->m_vLocalPos.x;
        const float fDeltaZ = pChar->m_vWorldPos.z - g_pLocalPlayer->m_vLocalPos.z;
        const float fRelX = fDeltaX / kRegionSize;
        const float fRelZ = fDeltaZ / kRegionSize;
        const float fDistance = (float)sqrt(fRelX * m_fZoom * (fRelX * m_fZoom) + fRelZ * m_fZoom * (fRelZ * m_fZoom));
        if ( fHalfWidth - 8.0f <= fDistance )
            continue;
        if ( pChar->IsKindOf(&g_CICMonsterRuntimeClass) )
        {
            const BYTE byRarity = static_cast<CICMonster*>(pChar)->m_byRarity;
            const bool bUnique = byRarity == CICMonster::RARITY_UNIQUE || byRarity == CICMonster::RARITY_UNIQUE_EVENT;
            g_RStateMgr.SetTexture(0, bUnique ? m_pUniqueTex : m_pMonsterTex);
        }
        else if ( pChar->IsKindOf(&g_CICCosRuntimeClass) )
        {
            g_RStateMgr.SetTexture(0, m_pAnimalTex);
        }
        else if ( pChar->IsKindOf(&g_CICNPCRuntimeClass) )
        {
            g_RStateMgr.SetTexture(0, m_pNpcTex);
        }
        else if ( pChar->IsKindOf(&g_CICUserRuntimeClass) )
        {
            g_RStateMgr.SetTexture(0, m_pOtherPlayerTex);
        }
        else
        {
            continue;
        }
        const float fX = fViewX + fHalfWidth + m_fZoom * fRelX;
        const float fY = fViewY + fHalfHeight - m_fZoom * fRelZ;
        quad.SetRect(fX - 4.0f, fY - 4.0f, fX + 4.0f, fY + 4.0f);
        quad.Offset(-kTexelOffset, -kTexelOffset);
        DrawMarkerQuad(quad);
    }

    const int nResult = CIFWnd::DispatchEnabledPhases();

    g_RStateMgr.SetFVF(kMarkerFVF);
    SetSingleTextureStates();

    const float fCenterX = fViewX + fHalfWidth;
    const float fCenterY = fViewY + fHalfHeight;

    // --- the training camp members in the player's area and interior (not the player, not the
    // absent ones) ---
    if ( g_charDependentData.HasTrainingCamp() )
    {
        STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
        for ( LMap<DWORD, STrainingCampMember*>::Type::iterator it = pCamp->mapMembers.begin();
              it != pCamp->mapMembers.end(); ++it )
        {
            STrainingCampMember* pMember = it->second;
            if ( pMember->strName == g_pLocalPlayer->GetCharName() )
                continue;
            if ( pMember->byValue74 == 1 || pMember->dwValue78 != g_pLocalPlayer->GetAreaId() )
                continue;
            Vector3 vPlace;
            vPlace.x = (float)(short)pMember->wValue7E;
            vPlace.y = (float)(short)pMember->wValue80;
            vPlace.z = (float)(short)pMember->wValue82;
            if ( !g_pLocalPlayer->IsSameInterior((short)pMember->wValue7C, &vPlace) )
                continue;
            const D3DXVECTOR3 vGround((float)(short)pMember->wValue7E, 0.0f, (float)(short)pMember->wValue82);
            const D3DXVECTOR3 vDelta = GetPlayerRelative(CIGIDObject::GetGidObjectByName(pMember->strText),
                                                         pMember->wValue7C, vGround);
            DrawTrackedSign(vDelta, fCenterX, fCenterY, m_pApprenticeTex, 4.0f, m_pApprenticeArrowTex, 16.0f);
        }
    }

    // --- the party members in the player's area and interior (not the player) ---
    SPartyInfo* pParty = g_charDependentData.GetParty();
    for ( LList<SPartyMember>::Type::iterator it = pParty->listMembers.begin(); it != pParty->listMembers.end(); ++it )
    {
        SPartyMember& member = *it;
        if ( member.dwPlayerId == pParty->dw18 || member.dwPositionExtra != g_pLocalPlayer->GetAreaId() )
            continue;
        Vector3 vPlace;
        vPlace.x = member.fPosX;
        vPlace.y = member.fPosY;
        vPlace.z = member.fPosZ;
        if ( !g_pLocalPlayer->IsSameInterior((short)member.wRegionId, &vPlace) )
            continue;
        const D3DXVECTOR3 vGround(member.fPosX, 0.0f, member.fPosZ);
        const D3DXVECTOR3 vDelta = GetPlayerRelative(CIGIDObject::GetGidObjectByName(member.strName),
                                                     member.wRegionId, vGround);
        DrawTrackedSign(vDelta, fCenterX, fCenterY, m_pPartyTex, 4.0f, m_pPartyArrowTex, 8.0f);
    }

    // --- the NPCs of the quest selected last ---
    if ( CNIFQuest::s_dwSelectedQuestId )
    {
        SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(CNIFQuest::s_dwSelectedQuestId);
        if ( pQuest )
        {
            for ( SQuestInfo::IdVector::iterator it = pQuest->m_ids.begin(); it != pQuest->m_ids.end(); ++it )
            {
                NavPlace* pPlace = g_GlobalDataManager.GetNpcPosData(*it);
                if ( !pPlace || !g_pLocalPlayer->IsSameInterior((short)pPlace->wRegionID, &pPlace->pos) )
                    continue;
                const D3DXVECTOR3 vGround(pPlace->pos.x, 0.0f, pPlace->pos.z);
                const D3DXVECTOR3 vDelta = GetPlayerRelative(NULL, pPlace->wRegionID, vGround);
                DrawTrackedSign(vDelta, fCenterX, fCenterY, m_pQuestNpcTex, 8.0f, m_pQuestArrowTex, 16.0f);
            }
        }
    }

    DrawHuntingPoints();
    UnbindTextures();

    // --- the player: the character sign turned by its heading ---
    SMapQuad player;
    player.SetDepth(1.0f, 0.1f);
    SetRotatedQuad(&player, fCenterX, fCenterY, 8.0f, m_fHeading * -1.0);
    player.Offset(-kTexelOffset, -kTexelOffset);
    player.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    g_RStateMgr.SetFVF(kMarkerFVF);
    g_RStateMgr.SetTexture(0, m_pCharacterTex);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    DrawMarkerQuad(player);
    return nResult;
}
