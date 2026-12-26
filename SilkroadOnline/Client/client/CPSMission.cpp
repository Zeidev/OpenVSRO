#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "CPSMission.h"
#include "ProcessCheckList.h"                  // ClearProcessCheckList (0xB3FAF0)
#include <new>                                  // placement new
#include <stdio.h>                              // sprintf_s
#include <stdlib.h>                             // rand
#include <string.h>                             // strcpy_s
#include <d3d9.h>                               // D3DRS_* / D3DTSS_* / D3DTS_WORLD
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CIFWnd.h"
#include "CIFStatic.h"                          // the loading form / "now loading" windows
#include "CIFGauge.h"                           // the loading gauge
#include "CGInterface.h"                        // g_pCGInterface: the in-game interface
#include "CGFXMainFrame.h"                      // g_pMainFrame: the frame update request / progress
#include "CGFXVideo3d.h"                        // g_pCamera, g_matIdentity
#include "CRStateMgr.h"                         // g_RStateMgr
#include "CGame.h"                              // g_Game, SendNetMessage / BeginNetRequest
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CEntityManager.h"                     // g_pEntityManager
#include "CGWorld.h"                            // g_pGWorld
#include "CGWeatherManager.h"                   // the weather manager (g_CGWeatherManagerRuntimeClass)
#include "CIGIDObject.h"                        // CIGIDObject::ReleaseAllGidObjects
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CNetProcessIn.h"
#include "CNetProcessSecond.h"
#include "CNetProcessThird.h"
#include "CCharacterDependentData.h"            // g_charDependentData
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the object records
#include "CDropItemManager.h"                   // g_DropItemManager
#include "CDataManager.h"                       // g_charVisualChangeData
#include "CPSRestart.h"                         // g_CPSRestartRuntimeClass
#include "EventZoneCallback.h"                  // OnEventZoneObject
#include "DistanceIndexes.h"
#include "SStructureVisual.h"                   // ClearRegisteredStructures
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "SLocalClock.h"
#include "STimeCheck.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World
#include "Landscape/MapEngine/SEnvironmentInfo.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_fElapsedTime
#include "AsyncTextureList.h"                  // UpdateAsyncObjects
#include "CGlobalObj.h"                        // g_GlobalObj.AdvanceFrameClock (thunk 0xBBDA80)

// 0x00EED874 (registered at 0xD745E0): "CPSMission", sizeof 0x13C, base CPSilkroad.
SGWndRuntimeClass g_CPSMissionRuntimeClass("CPSMission", CPSMission::CreateObject, CPSMission::DestroyObject,
                                           &g_CPSilkroadRuntimeClass, sizeof(CPSMission), 0);

CPSMission*        g_pGameProcess = NULL;               // 0x00EED870
SObjectDefinition* g_pSubstituteMonsterRecord = NULL;   // 0x00EF1A7C
int                g_nRegionLoadCount = 0;              // 0x0110A7D4

// 0x00EF1A80: the object record of EVENT_REF_AUTOMOB_ITEM (the constructor looks it up; nothing reads it).
static SObjectDefinition* s_pAutoMobItemRecord = NULL;
// 0x00EECEC9 is g_Game.m_bFrameUpdateAlways (CGFXMainFrame+0x49): 1 while a game process exists, so
// frames keep updating without a child process (the constructor sets it, the destructor clears it).
static BYTE& s_bGameProcessAlive = g_Game.m_bFrameUpdateAlways;



namespace
{
    // The game server's messages the process looks at itself.
    const WORD OPCODE_MY_CHARACTER_DATA   = 0x34A5;     // "SR_MYCHARACTER_DATA"
    const WORD OPCODE_RESET_CLIENT        = 0x34B5;     // "SR_RESET_CLIENT"
    const WORD OPCODE_TELEPORT_ACK        = 0xB05A;     // "SR_TELEPORT_ACK"
    // The empty game-ready messages sent when the loading screen closes.
    const WORD OPCODE_GAME_READY          = 0x3012;
    const WORD OPCODE_GAME_READY_LANG4    = 0x3014;     // instead of 0x3012 for language 4
    const WORD OPCODE_GAME_READY_2        = 0x750E;
    const DWORD LANGUAGE_4                = 4;

    const UINT  MSG_SHADOW_TARGETS        = 0x805;      // DispatchInputTree
    const BYTE  LOGOUT_COUNTDOWN_LEAVE    = 2;          // CGInterface::m_bCountdownActive
    const UINT  WORLD_OPTION_8            = 8;          // SWorld::SetOption (CPSTitle sets 2 for it)
    const int   DISPLAY_LEVEL_WORLD_OPTION_8 = 2;       // SDisplayQuality::abLevel index

    const DWORD PLAYER_TIMER_13           = 13;         // started on the local character when loaded
    const DWORD PLAYER_TIMER_13_MS        = 1000;
    const int   PROGRESS_SCALE            = 1000;       // the main frame's progress, 0 .. 1000

    const char  kszLayoutFile[]           = "resinfo\\psmission.txt";
    const char  kszSectionFirst[]         = "First";
    const char  kszSectionCharSelect[]    = "CharSelect";
    // 0xDD4498: the group name of the first environment block, CP949 "Dunhuang dungeon" (8 bytes).
    const char  kszFirstEnvironmentGroup[] = "\xB5\xB7\xC8\xB2\xB4\xF8\xC1\xAF";
    const size_t kFirstEnvironmentGroupLength = 8;

    const char  kszEuropePictureFormat[]  = "interface\\loading\\loading_europe_%d.ddj";
    const char  kszRebirthPicture[]       = "interface\\loading\\loading_rebirth.ddj";
    const char  kszThiefPicture[]         = "interface\\loading\\loading_thief2.ddj";
    const char  kszCharSelectPicture[]    = "interface\\loading\\custumize_china_loading.ddj";
    const char  kszDefaultRegionPicture[] = "interface\\loading\\loading_china_1.ddj";
    const char  kszFormPicture[]          = "interface\\loading\\loading_form.ddj";
    const char  kszGaugePicture[]         = "interface\\loading\\gauge_loading.ddj";
    const char  kszNowLoadingPicture[]    = "interface\\loading\\nowloading.ddj";

    // The loading picture of a region (STATE_IN_WORLD / STATE_3), the region id range inclusive. Any
    // other region shows kszDefaultRegionPicture. (The original is a compiled switch.)
    struct SRegionPicture
    {
        WORD        wFirst;
        WORD        wLast;
        const char* pszPicture;
    };
    const SRegionPicture kRegionPictures[] =
    {
        { 19001, 19001, "interface\\loading\\loading_valley.ddj" },
        { 19019, 19019, "interface\\loading\\loading_pharaoh.ddj" },
        { 21067, 21067, "interface\\loading\\loading_desert.ddj" },
        { 21569, 21569, "interface\\loading\\loading_desert.ddj" },
        { 22347, 22347, "interface\\loading\\loading_desert.ddj" },
        { 23088, 23088, "interface\\loading\\loading_alex.ddj" },
        { 23180, 23180, "interface\\loading\\loading_river.ddj" },
        { 23183, 23183, "interface\\loading\\loading_river.ddj" },
        { 23406, 23406, "interface\\loading\\loading_loksan.ddj" },
        { 23436, 23436, "interface\\loading\\loading_river.ddj" },
        { 23439, 23439, "interface\\loading\\loading_river.ddj" },
        { 23603, 23603, "interface\\loading\\loading_thiefzone.ddj" },
        { 23687, 23687, "interface\\loading\\loading_hotan.ddj" },
        { 23856, 23856, "interface\\loading\\loading_pharos.ddj" },
        { 24734, 24734, "interface\\loading\\loading_river.ddj" },
        { 24758, 24758, "interface\\loading\\loading_thief.ddj" },
        { 24993, 24993, "interface\\loading\\loading_river.ddj" },
        { 25000, 25000, "interface\\loading\\loading_zangan.ddj" },
        { 25163, 25163, "interface\\loading\\loading_port2.ddj" },
        { 25244, 25244, "interface\\loading\\loading_river.ddj" },
        { 25532, 25533, "interface\\loading\\loading_loksan.ddj" },
        { 25761, 25761, "interface\\loading\\loading_river.ddj" },
        { 25788, 25789, "interface\\loading\\loading_loksan.ddj" },
        { 25792, 25792, "interface\\loading\\loading_loksan.ddj" },
        { 25945, 25945, "interface\\loading\\loading_port2.ddj" },
        { 26044, 26046, "interface\\loading\\loading_loksan.ddj" },
        { 26265, 26265, "interface\\loading\\loading_dunwhang.ddj" },
        { 26300, 26302, "interface\\loading\\loading_loksan.ddj" },
        { 26457, 26457, "interface\\loading\\loading_port2.ddj" },
        { 26790, 26790, "interface\\loading\\loading_loksan.ddj" },
        { 26959, 26959, "interface\\loading\\loading_constantinople.ddj" },
        { 27244, 27244, "interface\\loading\\loading_samarkand.ddj" },
        { 32769, 32769, "interface\\loading\\loading_dungeons_donwhang.ddj" },
        { 32770, 32775, "interface\\loading\\loading_royalmausoleum.ddj" },
    };

    const char* GetRegionPicture(WORD wRegionId)
    {
        for ( size_t i = 0; i < sizeof(kRegionPictures) / sizeof(kRegionPictures[0]); ++i )
        {
            if ( wRegionId >= kRegionPictures[i].wFirst && wRegionId <= kRegionPictures[i].wLast )
                return kRegionPictures[i].pszPicture;
        }
        return kszDefaultRegionPicture;
    }

    // Send the empty message wOpcode (when the request is allowed).
    void SendEmptyMessage(WORD wOpcode)
    {
        if ( BeginNetRequest(wOpcode, FALSE) )
        {
            CMsgStreamBuffer msg(wOpcode);
            SendNetMessage(&msg);
        }
    }

    // The local character's navigation place (CIObject +0x74 .. +0x8C).
    NavPlace GetLocalPlayerPlace()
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
}

// 0x84B5B0
CPSMission::CPSMission()   // : CPSilkroad(), m_loadingLayout (0x8B5BA0)
{
    m_pWeather = NULL;
    g_pCGInterface = NULL;
    g_pGameProcess = this;
    m_bWaitMyCharData = TRUE;
    // new[] of 10 blocks (0x554 bytes: the count, then the blocks; the constructor 0x84B0A0 each).
    m_pEnvironments = new SEnvironmentInfo[ENVIRONMENT_COUNT];
    m_pEnvironments[0].strGroup.assign(kszFirstEnvironmentGroup, kFirstEnvironmentGroupLength);
    g_pSubstituteMonsterRecord = g_GlobalDataManager.FindObjectRecordById(
        g_Game.GetEventRefObjId(CGame::EVENT_REF_AUTOMOB));
    s_pAutoMobItemRecord = g_GlobalDataManager.FindObjectRecordById(
        g_Game.GetEventRefObjId(CGame::EVENT_REF_AUTOMOB_ITEM));
    s_bGameProcessAlive = 1;
    AddTimer(TIMER_MISSION, MISSION_TIMER_MS);
}

// 0x84C4B0
CPSMission* CPSMission::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSMission));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSMission();
}

// 0x84AAE0
void CPSMission::DestroyObject(CPSMission* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSMission();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x84B190): the environment blocks (delete[]: 0x84B0D0 each), the
// globals, then m_loadingLayout (0x8B5AE0) and ~CPSilkroad.
CPSMission::~CPSMission()
{
    delete[] m_pEnvironments;
    g_pGameProcess = NULL;
    s_bGameProcessAlive = 0;
}

// slot 0 (0x84B240)
void* CPSMission::GetClassMetadataAddress()
{
    return &g_CPSMissionRuntimeClass;
}

// slot 1 (0x84B250): the dword at record+0x0C (0x00EED880).
INT_PTR CPSMission::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSMissionRuntimeClass.pParent;
}

// slot 5 (0x84AC30)
void CPSMission::OnTimer(DWORD dwTimerId)
{
    CPSilkroad::OnTimer(dwTimerId);
}

// 0x84AB20
void CPSMission::ResetSound()
{
    g_pSoundBody->StopMusic();                    // slot 19
    g_pSoundBody->ReleaseEnvironmentSounds();     // slot 28
    g_pSoundBody->SelectEnvironmentSoundSet(NULL);   // slot 26
}

// 0x84AB50
void CPSMission::ResetSoundAndMarkLoaded()
{
    ResetSound();
    m_bLoadReady = 1;
}

// slot 11 (0x84AB70)
char CPSMission::OnDestroy()
{
    if ( m_pNetProcessSecond )
        delete m_pNetProcessSecond;   // scalar deleting destructor (slot 2), flags 1
    if ( m_pNetProcessThird )
        delete m_pNetProcessThird;
    ResetSound();
    g_pRegionManager->SetZoneCallback(NULL);
    CIGIDObject::ReleaseAllGidObjects();
    g_pEntityManager->Clear();
    g_pGWorld->UnloadRegions();       // slot 8
    m_pWeather->OnDestroy();          // slot 8
    if ( g_pCGInterface )
        delete g_pCGInterface;
    if ( m_pWeather )
        delete m_pWeather;
    if ( m_pNetProcessIn )
        delete m_pNetProcessIn;
    g_World.SetCameraDistanceIndex(NULL);
    return 1;
}

// slot 17 (0x84AC40)
char CPSMission::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == MSG_SHADOW_TARGETS )
        g_World.RenderObjectShadowTargets(&g_distanceToPlayerIndex);   // slot 25
    return 1;
}

// slot 13 (0x84AC70)
int CPSMission::DispatchEnabledPhases()
{
    if ( !m_bLoading )
        return g_pGWorld->Render();   // slot 10
    return 0;   // the original leaves EAX untouched here
}

// 0x84AC90
void CPSMission::UpdateWorldTimeOfDay(int /*nUnused*/)
{
    g_Game.m_settings.timeCheck.UpdateTickCount();
    SLocalClock clock;
    clock.wDay = 0;
    clock.byHour = 0;
    clock.byMinute = 0;
    g_Game.m_settings.timeCheck.GetCurrentTime(&clock);
    if ( g_pCGInterface->m_by7CD )       // the interface holds the local time
        return;

    const float fDayFraction = (float)((double)(clock.bySecond + 60 * (clock.byMinute + 60 * clock.byHour))
                                       / 86400.0);
    const float fHour = (float)(fDayFraction * 24.0);
    g_charVisualChangeData.SetGameTime((WORD)(int)fHour);

    // The world's clock: 4 .. 20 h of the local time are 6 .. 18 h of the world, the night is stretched.
    float fWorldHour;
    if ( fHour < 4.0 || fHour > 20.0 )
    {
        float fNightHour = fHour;
        if ( fHour <= 4.0 )
            fNightHour = (float)(fHour + 24.0);
        float fOffset = (float)(fNightHour - 20.0);
        fOffset = (float)(fOffset * 12.0 * 0.125);
        fWorldHour = (float)(fOffset + 18.0);
        if ( fWorldHour >= 24.0 )
            fWorldHour = (float)(fWorldHour - 24.0);
        g_pSoundBody->SetEnvironmentVariant(1);   // slot 27: night
    }
    else
    {
        float fOffset = (float)(fHour - 4.0);
        fOffset = (float)(fOffset * 12.0 * 0.0625);
        fWorldHour = (float)(fOffset + 6.0);
        g_pSoundBody->SetEnvironmentVariant(0);   // day
    }

    if ( g_pLocalPlayer )
    {
        NavPlace place = GetLocalPlayerPlace();
        g_pSoundBody->SelectEnvironmentSoundSet(g_pRegionManager->GetAreaName(&place));   // slot 24
    }
    g_World.SetTimeOfDay((float)(fWorldHour / 24.0), 0);
    g_World.SetMoonPhase((short)clock.wDay);
}

// 0x84B6E0
void CPSMission::ShowRegionLoadingScreen(WORD wRegionId)
{
    if ( g_pCGInterface )
        g_pCGInterface->SetFocusWindow();
    g_distanceToCameraIndex.Clear();
    g_distanceToPlayerIndex.Clear();
    g_charDependentData.ClearTrainingCampValueMap();
    ClearRegisteredStructures();
    ResetSound();
    g_pSoundBody->ClearMusicPriority(TRUE, 0);   // slot 23
    CIGIDObject::ReleaseAllGidObjects();
    g_pEntityManager->Clear();
    ++g_nRegionLoadCount;

    // The layout section of the screen kind; an unknown kind only gets the gauge windows.
    const char* pszSection = NULL;
    switch ( m_nState )
    {
    case STATE_FIRST_ENTRY:
    case STATE_REBIRTH:
    case STATE_IN_WORLD:
    case STATE_3:
    case STATE_THIEF:
        pszSection = kszSectionFirst;
        break;
    case STATE_CHARACTER_SELECT:
        pszSection = kszSectionCharSelect;
        break;
    }

    if ( pszSection )
    {
        m_loadingLayout.CreateControlsFromLayout(LString(pszSection), this);
        ScaleInterfaceToViewport(m_loadingLayout.FindValueByKey(CONTROL_LOADING_PICTURE, true), 1);

        char szPicture[256];
        switch ( m_nState )
        {
        case STATE_FIRST_ENTRY:
            sprintf_s(szPicture, sizeof(szPicture), kszEuropePictureFormat, rand() % 2 + 1);
            break;
        case STATE_REBIRTH:
            strcpy_s(szPicture, sizeof(szPicture), kszRebirthPicture);
            break;
        case STATE_THIEF:
            strcpy_s(szPicture, sizeof(szPicture), kszThiefPicture);
            break;
        case STATE_CHARACTER_SELECT:
            strcpy_s(szPicture, sizeof(szPicture), kszCharSelectPicture);
            break;
        default:   // STATE_IN_WORLD / STATE_3
            strcpy_s(szPicture, sizeof(szPicture), GetRegionPicture(wRegionId));
            break;
        }
        CIFWnd* pPicture = m_loadingLayout.FindValueByKey(CONTROL_LOADING_PICTURE, true);
        pPicture->SetPrimaryTextureName(LString(szPicture), 0, 0);
        pPicture->RequestTailReorder();
    }

    RECT rcForm = { 241, 973, 1121, 64 };   // {x, y, cx, cy} as CGWnd::CreateWnd takes it
    CIFStatic* pForm = static_cast<CIFStatic*>(
        CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcForm, CONTROL_LOADING_FORM, 0));
    pForm->SetPrimaryTextureName(LString(kszFormPicture), 0, 0);
    ScaleInterfaceToViewport(pForm, 0);
    pForm->RequestTailReorder();

    RECT rcGauge = { 268, 985, 1064, 20 };
    CIFGauge* pGauge = static_cast<CIFGauge*>(
        CGWnd::CreateWnd(this, &g_CIFGaugeRuntimeClass, &rcGauge, CONTROL_LOADING_GAUGE, 0));
    pGauge->SetPrimaryTextureName(LString(kszGaugePicture), 0, 0);
    pGauge->m_fCurrent = 0.0f;
    pGauge->m_fTarget = 0.0f;
    ScaleInterfaceToViewport(pGauge, 0);
    pGauge->RequestTailReorder();

    RECT rcNowLoading = { 268, 1025, 252, 35 };
    CIFStatic* pNowLoading = static_cast<CIFStatic*>(
        CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcNowLoading, CONTROL_NOW_LOADING, 0));
    pNowLoading->SetPrimaryTextureName(LString(kszNowLoadingPicture), 0, 0);
    ScaleInterfaceToViewport(pNowLoading, 0);
    pNowLoading->RequestTailReorder();

    g_pMainFrame->RequestFrameUpdate(0, FALSE);
    m_bLoadReady = 0;
    m_bLoading = 1;
}

// 0x84C060
void CPSMission::UpdateLoadingProgress()
{
    g_pCamera->SetClearColor(0);
    CIFGauge* pGauge = static_cast<CIFGauge*>(GetChildById(CONTROL_LOADING_GAUGE));
    if ( pGauge )
    {
        pGauge->m_fCurrent = (float)((double)(int)g_pMainFrame->m_dwFrameUpdateRequest / PROGRESS_SCALE);
        pGauge->m_fTarget = (float)((double)(int)g_pMainFrame->m_dwFrameUpdateRequest / PROGRESS_SCALE);
    }
    if ( !m_bLoadReady )
        return;

    // The own character entered: remove the loading screen.
    if ( pGauge )
        CGWnd::ScheduleWindowDelete(pGauge);
    CGWnd* pForm = GetChildById(CONTROL_LOADING_FORM);
    if ( pForm )
        CGWnd::ScheduleWindowDelete(pForm);
    CGWnd* pNowLoading = GetChildById(CONTROL_NOW_LOADING);
    if ( pNowLoading )
        CGWnd::ScheduleWindowDelete(pNowLoading);
    switch ( m_nState )
    {
    case STATE_FIRST_ENTRY:
    case STATE_REBIRTH:
    case STATE_IN_WORLD:
    case STATE_3:
    case STATE_THIEF:
        m_loadingLayout.DestroyControlsFromLayout(LString(kszSectionFirst));
        break;
    case STATE_CHARACTER_SELECT:
        m_loadingLayout.DestroyControlsFromLayout(LString(kszSectionCharSelect));
        break;
    }

    SendEmptyMessage(g_Game.m_settings.dwLanguage == LANGUAGE_4 ? OPCODE_GAME_READY_LANG4 : OPCODE_GAME_READY);
    SendEmptyMessage(OPCODE_GAME_READY_2);

    m_bLoading = 0;
    g_pLocalPlayer->AddTimer(PLAYER_TIMER_13, PLAYER_TIMER_13_MS);
    CIFWnd* pPicture = m_loadingLayout.FindValueByKey(CONTROL_LOADING_PICTURE, true);
    if ( pPicture )
        pPicture->SetVisible(0);
    CIFWnd* pPanel = m_loadingLayout.FindValueByKey(CONTROL_LOADING_PANEL, true);
    if ( pPanel )
        pPanel->SetVisible(0);
    g_pCGInterface->InitializeGameWindows();
    m_nState = STATE_IN_WORLD;
}

// slot 12 (0x84C300)
void CPSMission::UpdateChildrenAndOrder()
{
    CPSilkroad::UpdateChildrenAndOrder();
    if ( m_bLoading )
    {
        UpdateLoadingProgress();
        if ( m_bLoading )
            return;
    }
    g_GlobalObj.AdvanceFrameClock(g_dwElapsedTime);   // the thunk 0xBBDA80
    UpdateWorldTimeOfDay(0);
    if ( !g_dwElapsedTime )
    {
        g_dwElapsedTime = 1;
        g_fElapsedTime = 0.001f;
    }
    m_pWeather->Update();                 // slot 9
    g_pEntityManager->UpdateEntities();   // slot 9
    g_pGWorld->UpdateLoadedRegions();     // slot 9
    g_DropItemManager.Update(g_dwElapsedTime);
    UpdateAsyncObjects(g_dwElapsedTime);
}

// 0x84C700 (cdecl; the world's render-phase hook, CGame::InitializeGame installs it): phase 1, the
// weather of the game process and the interface render states; phase 2, the distance indexes to the
// world (the shadow decals, the character draw order).
int __cdecl UiRenderStateCallback(int nPhase)
{
    if ( nPhase == 1 )
    {
        if ( g_Game.m_pProcess->IsKindOf(&g_CPSMissionRuntimeClass) )
            static_cast<CPSMission*>(g_Game.m_pProcess)->m_pWeather->Render();   // slot 10
        g_pCamera->SetTransform(D3DTS_WORLD, &g_matIdentity);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
        // 0x84C700 calls device slot 69 (+0x114): sampler addressing, not texture-stage blending.
        g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    }
    else if ( nPhase == 2 )
    {
        g_World.RenderObjectShadowDecals(&g_distanceToPlayerIndex);   // slot 24
        g_World.SetCameraDistanceIndex(&g_distanceToCameraIndex);     // slot 12
        return 1;
    }
    return 1;
}

// slot 10 (0x84C8D0)
char CPSMission::OnCreate(int nParam)
{
    BSDebugOutput("CPSMission::OnCreate (%d)", nParam);
    g_nOuterScreenFlag = 1;   // setter 0x849C50
    g_pRegionManager->SetZoneCallback(OnEventZoneObject);
    g_Game.m_mediaTextures.DrainParked();
    g_World.RebuildObjectCacheAssociations();
    g_World.SetOption(WORLD_OPTION_8,
                      g_Game.m_displaySettings.GetSelectedConfig().current.abLevel[DISPLAY_LEVEL_WORLD_OPTION_8]);
    g_charDependentData.ResetCharacterData();

    m_pWeather = static_cast<CGWeatherManager*>(g_CGWeatherManagerRuntimeClass.pfnCreateObject());
    m_pWeather->OnCreate(NULL);   // slot 7

    void* pBlock = MemCacheAlloc(sizeof(CNetProcessIn));
    m_pNetProcessIn = pBlock ? new (pBlock) CNetProcessIn() : NULL;
    m_pNetProcessIn->RegisterPacketHandlers();

    m_loadingLayout.SetResourceNameAndHash(kszLayoutFile);
    SetState(STATE_FIRST_ENTRY);
    ShowRegionLoadingScreen(0);
    ClearProcessCheckList();   // 0xB3FAF0 (the original also pushes the unread m_pMediaFM)

    pBlock = MemCacheAlloc(sizeof(CNetProcessSecond));
    m_pNetProcessSecond = pBlock ? new (pBlock) CNetProcessSecond() : NULL;
    pBlock = MemCacheAlloc(sizeof(CNetProcessThird));
    m_pNetProcessThird = pBlock ? new (pBlock) CNetProcessThird() : NULL;

    if ( !g_pCGInterface )
    {
        RECT rcInterface = { 0, 0, 16000, 12000 };   // {x, y, cx, cy}
        CGWnd::CreateWnd(this, &g_CGInterfaceRuntimeClass, &rcInterface, CONTROL_INTERFACE, 0);
    }
    return 1;
}

// slot 6 (0x84CAB0)
int CPSMission::ReturnZeroForArgument(void* pMsgArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pMsgArg);
    if ( pMsg->m_wMsgID == OPCODE_MY_CHARACTER_DATA )
    {
        BSDebugOutput("SR_MYCHARACTER_DATA");
        if ( !m_bWaitMyCharData )
        {
            // The character data without a reset: start over.
            ChangeProcess(&g_CPSRestartRuntimeClass);
            pMsg->m_nRead = pMsg->m_nWritten;
            return 0;
        }
        m_bWaitMyCharData = FALSE;
    }
    else if ( pMsg->m_wMsgID == OPCODE_RESET_CLIENT )
    {
        BSDebugOutput("SR_RESET_CLIENT");
        m_bWaitMyCharData = TRUE;
    }
    else if ( pMsg->m_wMsgID == OPCODE_TELEPORT_ACK )
    {
        BSDebugOutput("SR_TELEPORT_ACK");
    }
    else if ( m_bWaitMyCharData )
    {
        BSDebugOutput("MSGID:0x%04X Wait My Char Data !!!", pMsg->m_wMsgID);
        pMsg->m_nRead = pMsg->m_nWritten;
        return 1;
    }
    return m_pNetProcessIn->Dispatch(pMsg->m_wMsgID, pMsg);
}

// slot 40 (0x84AE90)
void CPSMission::ShowQuitDialog()
{
    if ( g_pCGInterface->m_bCountdownActive == LOGOUT_COUNTDOWN_LEAVE )   // inline getter 0x778DE0
        g_pCGInterface->LeaveGame();
    else
        CNetProcessIn::ShowNetOffMessage();
}
