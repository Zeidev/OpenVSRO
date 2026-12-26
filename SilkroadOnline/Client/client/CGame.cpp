#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager (winsock2.h before windows.h)
#include "XTrapClient.h"   // XTrap_CS_Step2 (0xB78FD0, the anti-cheat challenge)
#include "AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CGame.h"
#include "NumberFormat.h"   // FormatUnsignedNumber (0xBAA2A0)
#include "AsyncTextureList.h"                    // ShutdownAsyncObjects
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "client.h"                             // TopLevelExceptionFilter, g_bDebugMode
#include "BSNet/security/BlowFish.h"            // CBlowFish (sv.t)
#include "BSNet/Msg.h"                          // CMsg (the network interface's outgoing message)
#include "GFXFileManager/JArchiveFm.h"          // CJArchiveFm (divisioninfo.txt)
#include "CRuntimeClassRegistry.h"              // g_RuntimeClassRegistry (the first process)
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CDataManager.h"                       // g_charVisualChangeData (0xEE73C0)
#include "DistanceIndexes.h"
#include "CGWorld.h"                            // g_pGWorld (the world loader), g_CGWorldRuntimeClass
#include "CEntityManagerClient.h"               // g_CEntityManagerClientRuntimeClass
#include "BSLib/BSDebug.h"                      // BSAssertDialog (0x49E490)
#include "CGFontCharManager.h"                  // g_GFontCharManager (0x00EEDD28)
#include "CTextureMgr.h"                        // DestroyAllTexturePages (the texture page manager)
#include "BSLib/Util/StringCheck.h"             // CStringCheck (m_pStringCheck), CStringLineReader, STRING_SEPARATORS
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime, g_dwFrameTime
#include "SGWndRuntimeClass.h"
#include "CD3DApplication.h"                    // g_nBackBuffer* / g_fBackBuffer* / g_fScreenScale*, g_d3dCaps
#include "CGFXVideo3d.h"                        // g_pCamera, g_pd3dDevice
#include "D3DAdapterInfo.h"                     // the adapters' display modes / driver name
#include "CControler.h"                         // g_pControler (the mouse position)
#include "CICPlayer.h"                          // g_pLocalPlayer, CICUser::s_nRenderCount
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "SSentOpcode.h"
#include "IFDrawHelpers.h"                      // ISNGDynVB (g_pFontDynVB_EECD74)
#include "CProcess.h"
#include "CPSilkroad.h"                         // ShowQuitDialog (slot 40)
#include "CPSMission.h"                         // UiRenderStateCallback (0x84C700): the world render-phase hook
#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
#include "CPSCharacterSelect.h"                 // not in the original: the double click start
#endif
#include "CGWnd.h"
#include "CGEffSoundBody.h"
#include "CGFontTexture.h"
#include "CEntityManager.h"
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "CNGFontCharManager.h"                 // g_NGFontCharManager, CreateEngineDC / ReleaseEngineDC
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "GlobalEffectManager.h"                // g_GlobalEffectManager (0x0110AF80): the effect / item option tables
#include "ClientOptions.h"                      // LoadClientOptions / SaveClientOptions / FillDefaultHotkeyVKs
#include "ISNGDynVB.h"
#include "CGlobalObj.h"                        // g_GlobalObj (0x01112FB0): the render context
#include "EasyFx.h"                            // InitializeEasyFx / ShutdownEasyFx
#include "DDJTexture.h"                        // LoadJmxDdjTextureFromFileSystem
#include "IResourceMgr.h"                      // g_GlobalObj.m_pResourceMgr
#include "IDxSound.h"                         // m_pAudioDevice (the CDxSound of the resource manager)
#include "CStreamingMusicPlayer.h"            // CreateGlobalAudioStream / DestroyGlobalAudioStream
#include "Landscape/MapEngine/SWorld.h"
#include "client/ClientNet.h"               // g_pClientNet (CClientNet)
#include "CCharacterDependentData.h"
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "CIntro.h"                             // g_Intro (the intro camera script and its regions)
#include "SEventZoneRecord.h"                   // the siege fortress structures' event zones
#include "SSiegeFortressRecord.h"
#include "StringConvert.h"                      // WideToLString, MultiToLWString
#include "SBoundControl.h"                      // the control binder's list (BindControl)
#include "SStructureVisual.h"                   // PlayModelAnimation (ICATStruct.cpp)
#include "SStructNameRecord.h"                  // FindStructure's record (BindControl)
#include "ICompoundObj.h"                       // the bound models (BindControl)
#include "CIFWnd.h"                             // RenderModelPreview: the owner's clipped viewport
#include "SGFXCamera.h"                         // RenderModelPreview: the preview camera
#include "IObjRenderer.h"                       // RenderModelPreview: the model draw
#include <d3dx9math.h>                          // D3DXVec3Normalize
#include <imm.h>                                // ImmAssociateContext
#include <stdio.h>                              // sprintf_s, swprintf_s
#include <stdlib.h>                             // atol, abs, exit, free
#include <string.h>                             // strlen, strcat_s, memset, memcpy
#include <time.h>                               // _mktime32
#include <new>                                  // placement new
#include "CGInterface.h"                       // g_pCGInterface
#include "CIDecoMoveObj.h"                     // CClassLink<CIDecoMoveObj>::ms_nCount (the overlay's Ref count)
#include <intrin.h>                             // __debugbreak
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- the request / acknowledge opcode table (0x00EC2474) and its three maps -------------------------
// Every request opcode the client may send only once until the server acknowledges it: the request
// opcode maps to its key, the key to its pending flag, and the acknowledge opcode back to the key.
// The constructor fills the maps; BeginNetRequest (0x841780) and EndNetRequest (0x841840) read and
// update them.
struct SRequestAckEntry
{
    DWORD dwRequestOpcode;   // +0x00 0 ends the table
    DWORD dwRequestKey;      // +0x04
    DWORD dwFlag;            // +0x08 1 (not read by the constructor)
    DWORD dwAckOpcode;       // +0x0C
};
C_ASSERT(sizeof(SRequestAckEntry) == 0x10);

static const SRequestAckEntry s_aRequestAckTable[] =
{
    { 0x7046, 0x7046, 1, 0xB046 },
    { 0x70B5, 0x70B5, 1, 0xB0B5 },
    { 0, 0, 0, 0 }
};

LHashMap<DWORD, DWORD>::Type g_mapRequestOpcodes;   // 0x00EECDEC request opcode -> key
LHashMap<DWORD, DWORD>::Type g_mapRequestPending;   // 0x00EECE14 key -> 1 while the request is pending
LHashMap<DWORD, DWORD>::Type g_mapAckOpcodes;       // 0x00EECE3C acknowledge opcode -> key

// --- other globals of Game.cpp ------------------------------------------------------------------------
HIMC        g_hSavedImc = NULL;              // 0x00EED800 the window's input context before Initialize detached it
ISNGDynVB*  g_pFontDynVB_EECD74 = NULL;      // 0x00EECD74 the interface vertex ring (device restore / invalidate)

// The outgoing network messages (SendNetMessage / SendNetMessageNow / FlushNetMessageQueue).
BYTE                              g_bQueueNetMessages = 0;     // 0x00EECD50
static LList<CMsgStreamBuffer*>::Type s_listQueuedNetMessages; // 0x00EECE64 copies waiting for the flush
static LList<SSentOpcode>::Type   s_listSentOpcodes;           // 0x00EECD78 the last 500 sent opcodes
int                               g_bShowSentOpcodes = 0;      // 0x00EECD68 print each sent opcode (the console's "MsgShow")
static DWORD                      s_dwSentOpcodeLine = 0;      // 0x00EECD6C line number of that print (0..999)

// The per-second message statistics of the debug mode (g_bDebugMode; SendNetMessageNow 0x841590 counts
// the messages of the current second).
static int   s_nStatElapsed = 0;             // 0x00EECD58 ms into the current second
static DWORD s_dwStatMessages = 0;           // 0x00EECD54 messages this second
static DWORD s_dwStatMessageTotal = 0;       // 0x00EECD5C
static DWORD s_dwStatSeconds = 0;            // 0x00EECD60 seconds with messages
static DWORD s_dwStatMessagePeak = 0;        // 0x00EECD64

// --- runtime-class record and the game object -------------------------------------------------------
// 0x00EED7E0 (registered at 0xD74570): "CGame", sizeof 0x960, base CGFXMainFrame.
SGWndRuntimeClass g_CGameRuntimeClass("CGame", CGame::CreateObject, CGame::DestroyObject,
                                      &g_CGFXMainFrameRuntimeClass, sizeof(CGame), 0);

// 0x00EECE80: constructed by the static initializer 0xD74530, destroyed at exit (0xD7C9A0).
CGame g_Game;

// 0x00EED310: g_Game.m_bPumpMessages, written by the processes through the setter 0x849C50
// (CPSilkroad.h).
DWORD& g_nOuterScreenFlag = g_Game.m_bPumpMessages;

// --- foreign objects and functions (unported; typed externs) -------------------------------------
extern SGWndRuntimeClass   g_CIFConsoleRuntimeClass;     // 0x00EE78A8 CIFConsole
// 0x01113310: the animation type version the resource objects are written with / must carry (inlined
// setter 0xBBDB70; CGame sets 4096; defined in CResObject.cpp).
extern DWORD               g_dwAnimationTypeVersion;

// Text tables.

// Audio.

// Shut-down of the data managers.

// The game data (LoadGameData).
// LoadGameData's helpers (Game.cpp; defined before CGame::LoadGameData).
static void LoadRegionResources(LString* pstrIntroName, IFileManager* pFM, BYTE byOption);            // 0x840670
static void InitializeSiegeFortressObjects();                                                         // 0x840A80
// 0x531460: the model of stage nStage (0..2) of the structure dwRefObjId; NULL when it has none.
LString* FindStageModel(DWORD dwRefObjId, int nStage);                                                // 0x531460

// Pack files and text tables.

// The game interface (CGInterface) and the world / player objects.
DWORD g_dwAutoMobItemRefObjId = 0;             // 0x00EEEB7C the ITEM_ETC_AUTOMOB reference object id

// The debug overlay (RenderOverlay).
extern char g_szRenderStats[256];              // 0x01101820 "USER:..,PRIM:..,POLYS:.." of the last overlay


namespace
{
    const char kGameSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\Game.cpp";

    // The text tables Startup loads (path format, last LoadTextStrings argument).
    struct STextTableFile
    {
        const char* pszFormat;
        int         bFlag;
    };
    const STextTableFile kTextTables[] =
    {
        { "%stextdata\\textdataname.txt", 1 },
        { "%stextdata\\textuisystem.txt", 0 },
        { "%stextdata\\textzonename.txt", 0 },
        { "%stextdata\\textquest.txt",    1 },
        { "%stextdata\\texthelp.txt",     0 },
        { "%stextdata\\textevent.txt",    0 },
    };

    // The interface fonts Startup creates (face height argument, point size), all with the face name
    // of the text key UIC_STT_FONTNAME.
    struct SFontFace
    {
        int   nHeight;
        short nPointSize;
    };
    const SFontFace kFontFaces[] =
    {
        { 0, 9 }, { 1, 8 }, { 2, 12 }, { 3, 11 }, { 4, 15 },
    };

    // Texture-cache sampler / render states the device messages restore (D3DSAMP_MINFILTER /
    // D3DSAMP_MAGFILTER linear on stages 0..2).
    void RestoreSamplerStates()
    {
        for ( int nStage = 0; nStage < 3; ++nStage )
        {
            g_RStateMgr.SetSamplerState(nStage, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            g_RStateMgr.SetSamplerState(nStage, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        }
    }

    // 0x837220 (Game.cpp): the trace line of one cache entry ("==>%s(%d)", name and reference count).
    // The debug print it calls is compiled out (an empty function) in this client.
    void TraceCacheEntry(const LString& /*strName*/, const STextureCacheEntry& /*entry*/)
    {
    }

    // 0x841090 (std::for_each over the cache map, inlined): trace every entry of a texture cache.
    void TraceCacheEntries(CTextureCache& cache)
    {
        for ( LMap<LString, STextureCacheEntry>::Type::iterator it = cache.m_map.begin(); it != cache.m_map.end(); ++it )
            TraceCacheEntry(it->first, it->second);
    }
}

// 0x835380
int __stdcall ConvertVolumeToAttenuation(int nVolume)
{
    return 4 * (5 * nVolume - 500);
}

// 0x4F9CD0
SDisplayConfig* GetCurrentDisplayConfig()
{
    return &g_Game.m_displaySettings.GetSelectedConfig();
}

// 0x848BE0
CGame::CGame()
    : m_dw530(1)
    , m_nRequestedWidth(1024)
    , m_nRequestedHeight(768)
{
    // Base CGFXMainFrame (0xBA5A50); m_clientMsg (0x8336E0), m_mapOpcodeCounts, m_gameOptions
    // (0x7776C0), m_displaySettings (0x5F7620), m_textureLoading (0xB8BBC0), m_mapRegionNames,
    // m_mapDefineValues, the two texture caches (0x848AB0), m_settings (0x503360) and m_timer (0x62BE20)
    // are constructed in declaration order. The pointers the constructor does not write
    // (m_pFontTexture, the pack-file managers, m_pConsole, m_pStringCheck) rely on the static storage
    // of g_Game being zero.
    m_abSilkCfgOption[SILKCFG_APPLY_TO_OPTIONS] = 0;
    m_abSilkCfgOption[SILKCFG_QUALITY_PRESET] = 2;
    m_abSilkCfgOption[SILKCFG_OPTION21] = 2;
    m_abSilkCfgOption[SILKCFG_SOUND_ON] = 1;
    m_abSilkCfgOption[SILKCFG_OPTION_4] = 0;
    m_abSilkCfgOption[SILKCFG_QUALITY_PRESET2] = 2;
    m_abSilkCfgOption[SILKCFG_DISPLAY_CONFIG] = 1;
    m_audioOptions.anVolume[SAudioOptions::CHANNEL_MUSIC] = 30;
    m_audioOptions.anVolume[SAudioOptions::CHANNEL_EFFECT] = 50;
    m_audioOptions.anVolume[SAudioOptions::CHANNEL_ENVIRONMENT] = 50;
    m_audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC] = 0;
    m_audioOptions.abMute[SAudioOptions::CHANNEL_EFFECT] = 0;
    m_audioOptions.abMute[SAudioOptions::CHANNEL_ENVIRONMENT] = 0;

    m_mediaTextures.m_pfnLoad = &CGame::LoadMediaTexture;
    m_mediaTextures.m_pfnRelease = &CGame::ReleaseMediaTexture;
    m_mediaTextures.m_pOwner = this;
    m_particleTextures.m_pfnLoad = &CGame::LoadParticleTexture;
    m_particleTextures.m_pfnRelease = &CGame::ReleaseParticleTexture;
    m_particleTextures.m_pOwner = this;

    DeleteFileA("c:\\log.txt");
    m_pSoundBody = NULL;

    for ( const SRequestAckEntry* pEntry = s_aRequestAckTable; pEntry->dwRequestOpcode; ++pEntry )
    {
        g_mapRequestOpcodes[pEntry->dwRequestOpcode] = pEntry->dwRequestKey;
        g_mapRequestPending[pEntry->dwRequestKey] = 0;
        g_mapAckOpcodes[pEntry->dwAckOpcode] = pEntry->dwRequestKey;
    }

    for ( int i = 0; i < LOADER_PACK_COUNT; ++i )
        m_apLoaderPackFM[i] = NULL;
    m_settings.dwStartCharacter = 1;
    m_settings.dwStartWeapon = 62;
    m_settings.dwValue118 = 0;
    m_pAudioDevice = NULL;
    m_bShowDebugInfo = 0;
    for ( int i = 0; i < EVENT_REF_COUNT; ++i )
        m_adwEventRefObjId[i] = 0;
    m_fServerTime = 0.0f;
    m_dwServerWeekTime = (DWORD)-1;
    m_bServerTimeValid = 0;
    m_by931 = 0;
    m_bCorrectionBackward = 0;
    m_nCorrection = 0;
    m_dwCorrectionPending = 0;
    m_dwServerTime = 0;
    m_dwCorrectionStep = 0;
    memset(&m_tmServerBase, 0, sizeof(m_tmServerBase));
}

// slot 2 real destructor body (0x848F20). Then the member destructors in reverse order (m_timer,
// m_settings, the caches, the hash maps, the texture loader, m_clientMsg) and ~CGFXMainFrame.
CGame::~CGame()
{
    if ( m_pStringCheck )
        delete m_pStringCheck;   // scalar deleting destructor (slot 0), flags 1
    // The original reads the window of the static object (g_Game; this is that object).
    ShowWindow(GetHWnd(), SW_HIDE);
    ShutdownAsyncObjects();
}

// 0x8495E0
CGame* CGame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGame();
}

// 0x834B80
void CGame::DestroyObject(CGame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CGame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x848F00)
void* CGame::GetClassMetadataAddress()
{
    return &g_CGameRuntimeClass;
}

// slot 1 (0x848F10): the dword at record+0x0C (0x00EED7EC).
INT_PTR CGame::GetClassMetadataValue()
{
    return (INT_PTR)g_CGameRuntimeClass.pParent;
}

// slot 5 (0x836760)
void CGame::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_CONNECTION )
        return;
    KillTimer(TIMER_CONNECTION);
    if ( !g_pClientNet->IsConnected() )
        static_cast<CPSilkroad*>(m_pProcess)->ShowQuitDialog();   // slot 40
}

// slot 7 (0x841A60)
char CGame::Initialize(int /*nParam*/)
{
    m_bPumpMessages = 1;
    g_hSavedImc = ImmAssociateContext(g_pMainFrame->GetHWnd(), NULL);
    if ( m_settings.bForceWindowed )
        ApplyWindowMode();

    // Make every file of <program dir>Setting\ writable. (The original builds the path from
    // g_pMainFrame, the same object as this.)
    const size_t nProgramDirLength = strlen(g_pMainFrame->m_szProgramDir);
    LString strPath(g_pMainFrame->m_szProgramDir, nProgramDirLength);
    strPath.append("Setting\\*.*", 11);
    WIN32_FIND_DATAA findData;
    BOOL bFound = TRUE;
    HANDLE hFind = FindFirstFileA(strPath.c_str(), &findData);
    if ( hFind != INVALID_HANDLE_VALUE )
    {
        while ( bFound )
        {
            if ( !(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) )
            {
                strPath.assign(g_pMainFrame->m_szProgramDir, strlen(g_pMainFrame->m_szProgramDir));
                strPath.append("Setting\\", 8);
                strPath.append(findData.cFileName, strlen(findData.cFileName));
                SetFileAttributesA(strPath.c_str(), FILE_ATTRIBUTE_NORMAL);
            }
            bFound = FindNextFileA(hFind, &findData);
        }
    }
    FindClose(hFind);   // also on INVALID_HANDLE_VALUE, as in the original

    // Audio: the device of the resource manager (published in the render context when it opened),
    // the global music stream, the music volume.
    IResourceMgr* pResourceManager = g_GlobalObj.m_pResourceMgr;   // 0xBBDA50
    m_pAudioDevice = static_cast<IDxSound*>(pResourceManager->CreateDxSound());   // slot 11
    if ( m_pAudioDevice->Create(GetHWnd(), DSSCL_PRIORITY, 22, 16, 1, 10.0f) )
        g_GlobalObj.m_pAudioDevice = m_pAudioDevice;                              // 0xBBDB40
    m_pAudioDevice->SetDistanceRange(100.0f, 300.0f);
    CreateGlobalAudioStream(GetHWnd(), m_pAudioDevice->GetDirectSound(), m_pMusicFM, PostMusicFinishedMessage);
    // Not in the original (fix): the original sets it through g_pSoundBody (slot 18), which keeps the volume
    // LoadStartupOptions already gave it and so never reaches the new stream; the stream is set itself.
    SetStreamingMusicVolume(m_audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC]
        ? DSBVOLUME_MIN : ConvertVolumeToAttenuation(m_audioOptions.anVolume[SAudioOptions::CHANNEL_MUSIC]));

    // The video object.
    g_pCamera = new CGFXVideo3d;
    g_pCamera->m_d3dEnumeration.m_dwMinDepthBits = 24;
    g_pCamera->m_bManageDisplayMode = 1;
    g_pCamera->InitializeDisplay(GetHWnd(), static_cast<CMsgHandler*>(this), 0);   // slot 17
    ReadGraphicDriverDate();

    // Warn about a graphics driver older than 2004.
    if ( m_settings.bCheckGraphicDriver )
    {
        WORD wYear = m_settings.stGraphicDriverDate.wYear;
        if ( wYear && wYear < 2004 )
            DialogBoxParamA(GetInstance(), MAKEINTRESOURCEA(0xA4), GetHWnd(), DriverDateDialogProc, 0);
    }

    m_pFontTexture = new CGFontTexture;
    SetNextProcess(m_settings.pStartProcessClass);   // slot 10 (virtual: this class's override)

    // The debug console: 600 x 112, hidden, parked above the top edge.
    RECT rcConsole = { 0, 0, 600, 112 };
    m_pConsole = CGWnd::CreateWnd(reinterpret_cast<CGWnd*>(-1), &g_CIFConsoleRuntimeClass, &rcConsole, 1, 0);
    m_pConsole->SetVisible(0);   // slot 23
    m_pConsole->TranslateSubtree(0, -112);

    if ( g_pMsgHooker )
        g_pMsgHooker->Slot1();
    return 1;
}

// slot 8 (0x844180)
char CGame::Shutdown()
{
    ClearRegionNames();
    g_GlobalDataManager.ReleaseAllData();
    g_GlobalEffectManager.ClearItemOptionTables();
    g_GlobalEffectManager.ClearItemOptionVariantTables();
    DestroyAudioSingleton();
    CGWnd::DestroyWnd(m_pConsole);
    m_pConsole = NULL;
    DestroyGlobalAudioStream();
    m_pAudioDevice->Release();

    ReleaseGraphicsObject(m_pMediaFM);
    ReleaseGraphicsObject(m_pMapFM);
    ReleaseGraphicsObject(m_pDataFM);
    ReleaseGraphicsObject(m_pDataExtFM);
    ReleaseGraphicsObject(m_pMusicFM);
    ReleaseGraphicsObject(m_pParticlesFM);
    for ( int i = 0; i < LOADER_PACK_COUNT; ++i )
    {
        if ( m_apLoaderPackFM[i] )
        {
            ReleaseGraphicsObject(m_apLoaderPackFM[i]);
            m_apLoaderPackFM[i] = NULL;
        }
    }

    // The pointers are cleared after the deletes (the original leaves them dangling).
    if ( g_pEntityManager )
        g_pEntityManager->ClearAll();   // slot 8
    if ( g_pGWorld )
    {
        delete g_pGWorld;                                  // scalar deleting destructor (slot 2), flags 1
        g_pGWorld = NULL;
    }
    if ( g_pEntityManager )
    {
        delete g_pEntityManager;
        g_pEntityManager = NULL;
    }
    if ( m_pFontTexture )
    {
        delete m_pFontTexture;                             // slot 0, flags 1
        m_pFontTexture = NULL;
    }

    ReleaseEngineDC();
    CGFXMainFrame::Shutdown();
    g_GlobalEffectManager.ClearSkillEffectTables();
    g_charDependentData.ClearTrainingCampMembers();
    // Not in the original (fix): the party and mentor match pages go back to their pools here. The
    // destructors of the two stores leave them (they run at exit, after the pools may be gone).
    g_charDependentData.m_partyReg.ClearRegistrations();
    g_charDependentData.m_mentorReg.Clear();
    g_GFontCharManager.ClearGlyphCache();
    g_NGFontCharManager.m_cache.DrainAll();   // 0x468C40
    DestroyAllTexturePages();                 // 0xBBDD00
    if ( g_pCamera )
        delete g_pCamera;                     // slot 16, flags 1
    g_pCamera = NULL;
    return 1;
}

// slot 10 (0x834FA0)
void CGame::SetNextProcess(SGWndRuntimeClass* pClass)
{
    m_bPumpMessages = 0;
    CGFXMainFrame::SetNextProcess(pClass);
}

// slot 11 (0x8432D0)
char CGame::UpdateProcess()
{
    FlushNetMessageQueue();
    PumpClientMessages();
    if ( m_pConsole->IsVisible() )
        m_pConsole->CGWndBase::UpdateChildrenAndOrder();
    CGFXMainFrame::UpdateProcess();

    if ( g_bDebugMode )
    {
        s_nStatElapsed += g_dwElapsedTime;
        if ( s_nStatElapsed >= 1000 )
        {
            s_nStatElapsed = 0;
            if ( s_dwStatMessages )
            {
                s_dwStatMessageTotal += s_dwStatMessages;
                ++s_dwStatSeconds;
                if ( s_dwStatMessagePeak < s_dwStatMessages )
                    s_dwStatMessagePeak = s_dwStatMessages;
                s_dwStatMessages = 0;
            }
        }
    }

    if ( g_pMsgHooker )
        g_pMsgHooker->Slot7();

    if ( m_bServerTimeValid == 1 )
    {
        m_timer.Update();
        ConsumeTimeCorrection();
        m_dwServerTime = m_dwServerWeekTime + m_nCorrection + m_timer.m_dwTotalTime;
        // The factor is the double of the float 0.001 (dbl_DD3020).
        m_fServerTime = (float)((double)m_dwServerTime * (double)0.001f);
    }
    return 1;
}

// slot 15 (0x842B60)
char CGame::OnGraphicsMessage(SGFXMessage* pMsg)
{
    switch ( pMsg->nMsg )
    {
    case 0x800:   // device created
    {
        g_GlobalObj.m_apFileManager[0] = m_pDataFM;
        g_GlobalObj.m_apFileManager[1] = m_pParticlesFM;
        g_GlobalObj.m_apFileManager[2] = m_pDataExtFM ? m_pDataExtFM : m_pDataFM;
        g_dwAnimationTypeVersion = 4096;
        m_textureLoading.SetDevice(g_pd3dDevice);
        if ( !g_pd3dDevice && !BSAssertDialog(3814, kGameSourceFile, "CObjChild::m_pGfxDevice") )
            __debugbreak();
        int nVertexProcessing = g_pCamera->m_d3dSettings.GetVertexProcessingType() ? -1 : 1;
        g_GlobalObj.InitDeviceCaps(g_pCamera->m_pD3D, g_pd3dDevice, nVertexProcessing);   // 0xBBDB80
        g_World.OnDeviceCreated();

        // The texture path of the particle pack is built but not used.
        char szRoot[200];
        char szTexturePath[200];
        IFileManager* pParticlesFM = g_GlobalObj.m_apFileManager[1];
        pParticlesFM->GetCurrentDirectory(200, szRoot);
        sprintf_s(szTexturePath, 200, "%sTextures\\", szRoot);

        IEasyFxSystem* pEffectManager = NULL;
        InitializeEasyFx(&pEffectManager, m_pParticlesFM, 0);
        g_GlobalObj.m_pEffectManager = pEffectManager;
        RestoreSamplerStates();
        g_RStateMgr.SetRenderState(D3DRS_DITHERENABLE, 1);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
        g_RStateMgr.SetRenderState(D3DRS_DITHERENABLE, 1);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
        break;
    }
    case 0x801:   // device lost: drop the device objects
    {
        IResourceMgr* pResourceManager = g_GlobalObj.m_pResourceMgr;
        pResourceManager->DestroyDynamicVertexBuffer(g_pFontDynVB_EECD74);   // slot 16
        g_pFontDynVB_EECD74 = NULL;
        g_World.OnDeviceInvalidated();
        IObjRenderer* pRenderer = g_GlobalObj.m_pRenderer;   // 0xBBDA90
        pRenderer->InvalidateDeviceObjects();
        m_textureLoading.ClearQueuedTextures();
        break;
    }
    case 0x802:   // device reset (wParam x lParam): rebuild the device objects, publish the size
    {
        IResourceMgr* pResourceManager = g_GlobalObj.m_pResourceMgr;
        g_pFontDynVB_EECD74 = static_cast<ISNGDynVB*>(pResourceManager->CreateDynamicVertexBuffer(   // slot 15
                                  D3DFVF_XYZRHW | D3DFVF_TEX1, 24, 1000));
        int nWidth = pMsg->wParam;
        int nHeight = pMsg->lParam;
        g_nBackBufferWidth = nWidth;
        g_nBackBufferHeight = nHeight;
        g_fBackBufferWidth = (float)nWidth;
        g_fBackBufferHeight = (float)nHeight;
        g_fScreenScaleX = g_fBackBufferWidth / g_fReferenceWidth;
        g_fScreenScaleY = g_fBackBufferHeight / g_fReferenceHeight;
        g_World.OnDeviceRestored();
        IObjRenderer* pRenderer = g_GlobalObj.m_pRenderer;
        pRenderer->RestoreDeviceObjects();
        RestoreSamplerStates();
        g_RStateMgr.SetRenderState(D3DRS_DITHERENABLE, 1);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
        ResetSelectedVideoFlag();
        break;
    }
    case 0x803:   // device deleted
        g_World.OnDeviceDeleted();
        if ( g_GlobalObj.m_pEffectManager )
            ShutdownEasyFx();
        g_GlobalObj.m_pEffectManager = NULL;
        m_mediaTextures.DrainParked();
        m_particleTextures.DrainParked();
        TraceCacheEntries(m_mediaTextures);
        TraceCacheEntries(m_particleTextures);
        break;
    case GFXMSG_RENDER_3D:
        PrepareSceneRendering();
        break;
    case GFXMSG_RENDER_2D:
        PrepareOverlayRenderState();
        break;
    case GFXMSG_POST_RENDER:
        RenderOverlay();
        break;
    default:
        break;
    }

    if ( m_pProcess )
    {
        // The process gets the graphics message through its input hook (slot 17); the 16-byte
        // message record has the layout of the MSG fields the hooks read (message, wParam, lParam).
        m_pProcess->DispatchInputTree(reinterpret_cast<MSG*>(pMsg));
        if ( pMsg->nMsg == 0x803 )
        {
            g_GlobalObj.ReleaseRendererResources();   // 0xBBDB90
            m_textureLoading.ClearQueuedTextures();
        }
    }
    return 1;
}

// slot 16 (0x835480)
int CGame::OnInputEvent(MSG* pMsg)
{
    if ( pMsg->message == CMD_ADVANCE_MUSIC )
    {
        pMsg->message = 0;
        m_pSoundBody->AdvanceMusic((int)pMsg->lParam);   // slot 25
    }
#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
    // Not in the original: the character select screen is disabled while its camera moves, so its
    // double click is passed on from here, where every message comes first.
    else if ( pMsg->message == WM_LBUTTONDBLCLK && m_pProcess
              && m_pProcess->IsExactKindOf(&g_CPSCharacterSelectRuntimeClass) )
    {
        static_cast<CPSCharacterSelect*>(m_pProcess)->OnLeftDoubleClick();
    }
#endif
    return 1;
}

// slot 17 (0x840730)
char CGame::ReapplyDisplayOptions(int /*nParam*/)
{
    SelectSupportedDisplayMode();
    g_pCamera->ToggleFullscreen();   // slot 0
    ApplyVideoOptions(&m_displaySettings);
    return 1;
}

// 0x849110
char CGame::Startup()
{
    m_pSoundBody = new CGEffSoundBody;   // 0xA76AE0: operator new(0x170) + the constructor 0xA76540
    m_settings.timeCheck.Start(30);
    ParseExecutablePath();
    LoadGfxFileManagerDll();
    SetUnhandledExceptionFilter(TopLevelExceptionFilter);
    OpenPackFiles();

    g_World.SetFileManagers(m_pMapFM, m_pDataFM);
    g_World.SetTextureCacheCallbacks(AcquireCachedTextureByName, ReleaseCachedTextureByName);
    g_World.SetControlBinder(BindControl);
    CreateEngineDC();
    LoadStartupOptions();

    // Not in the original: CLIENT_UI_LANGUAGE_OVERRIDE (Makefile CLIENT_UI_LANGUAGE, 4 = English
    // by default) picks the text column of the text tables. Only the texts change;
    // m_settings.dwLanguage, which the rest of the client and the network code use, stays as the
    // original sets it.
    DWORD dwTextLanguage = m_settings.dwLanguage;
#if defined(CLIENT_UI_LANGUAGE_OVERRIDE)
    dwTextLanguage = CLIENT_UI_LANGUAGE_OVERRIDE;
#endif

    char szPath[512];
    for ( size_t i = 0; i < sizeof(kTextTables) / sizeof(kTextTables[0]); ++i )
    {
        sprintf_s(szPath, sizeof(szPath), kTextTables[i].pszFormat, m_settings.strMediaPath.c_str());
        g_TextStringManager.LoadTextStrings(szPath, dwTextLanguage, m_pMediaFM, -1,
                                  kTextTables[i].bFlag);
    }

    for ( size_t i = 0; i < sizeof(kFontFaces) / sizeof(kFontFaces[0]); ++i )
    {
        LString strFaceName = WideToLString(*g_TextStringManager.GetText(L"UIC_STT_FONTNAME"));
        CreateFontFace(kFontFaces[i].nHeight, kFontFaces[i].nPointSize, strFaceName.c_str(), 0, 1, 0);
    }
    return 1;
}

// 0x840E90
void CGame::ApplyWindowMode()
{
    // (The original reads the window of the static object g_Game; this is that object.)
    HWND hWnd = GetHWnd();
    if ( m_settings.bForceWindowed || g_Game.m_gameOptions.bWindowed )   // 0x4F9D00
    {
        const SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
        int nWidth = config.nScreenWidth;
        int nHeight = config.nScreenHeight;
        RECT rcDesktop;
        GetClientRect(GetDesktopWindow(), &rcDesktop);   // read but not used
        SetWindowLongA(hWnd, GWL_STYLE, GetWindowLongA(hWnd, GWL_STYLE) | WS_CAPTION | WS_SYSMENU);
        RECT rcWindow = { 0, 0, nWidth, nHeight };
        AdjustWindowRect(&rcWindow, GetWindowLongA(hWnd, GWL_STYLE), FALSE);
        int cx = rcWindow.right - rcWindow.left;
        int cy = rcWindow.bottom - rcWindow.top;
        MoveWindow(hWnd, (GetSystemMetrics(SM_CXSCREEN) - cx) / 2, (GetSystemMetrics(SM_CYSCREEN) - cy) / 2, cx, cy,
                   TRUE);
        if ( g_pCamera )
            g_pCamera->SetResolution(nWidth, nHeight);   // slot 20
    }
    else
    {
        CGame::ReapplyDisplayOptions(1);
        SetWindowLongA(hWnd, GWL_STYLE, GetWindowLongA(hWnd, GWL_STYLE) & ~(WS_CAPTION | WS_SYSMENU));
    }
}

// 0x842AF0
char CGame::ClearRegionNames()
{
    m_mapRegionNames.clear();
    return 1;
}

// 0x834FB0
void CGame::ResetSelectedVideoFlag()
{
    if ( !g_pCamera || g_d3dCaps.MaxSimultaneousTextures > 2 )
        return;
    SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
    config.current.abLevel[6] = 0;
    g_GlobalObj.SetDetailLevel(config.current.abLevel[6]);   // 0xBBDAB0
}

// 0x834EF0: the pending offset shrinks by 0.8 of the last game-clock step per frame; m_nCorrection
// is the signed offset that is still applied (0 once the step overtakes it).
void CGame::ConsumeTimeCorrection()
{
    int nPending = (int)m_dwCorrectionPending;
    m_nCorrection = 0;
    if ( !nPending )
        return;
    // The factor is the double of the float 0.8 (dbl_D99A88).
    int nStep = (int)((double)m_timer.m_dwStep * (double)0.8f);
    m_dwCorrectionStep = nStep;
    if ( nPending >= nStep )
    {
        int nRemaining = nPending - nStep;
        m_dwCorrectionPending = nRemaining;
        m_nCorrection = m_bCorrectionBackward == 1 ? -nRemaining : nRemaining;
    }
    else
    {
        m_dwCorrectionStep = nPending;
        m_dwCorrectionPending = 0;
    }
}

// 0x8353E0. (The original reads the media pack of the static object, 0x00EED344.)
bool CGame::LoadMediaTexture(const LString& strName, IDirect3DTexture9** ppTexture)
{
    *ppTexture = LoadJmxDdjTextureFromFileSystem(g_pd3dDevice, m_pMediaFM, strName, FALSE);
    return *ppTexture != NULL;
}

// 0x835430. (The original reads the particle pack of the static object, 0x00EED358.)
bool CGame::LoadParticleTexture(const LString& strName, IDirect3DTexture9** ppTexture)
{
    *ppTexture = LoadJmxDdjTextureFromFileSystem(g_pd3dDevice, m_pParticlesFM, strName, FALSE);
    return *ppTexture != NULL;
}

// 0x835410
void CGame::ReleaseMediaTexture(IDirect3DTexture9* pTexture)
{
    if ( pTexture )
        pTexture->Release();
}

// 0x835460
void CGame::ReleaseParticleTexture(IDirect3DTexture9* pTexture)
{
    if ( pTexture )
        pTexture->Release();
}

// =====================================================================================================
// CGame part B1: pack files, network pump and send queue, display / audio options, server clock,
// region names, rendering hooks
// =====================================================================================================

namespace
{
    // OpenPackFiles: a pack file that does not open ends the client.
    void ExitOnPackFileError()
    {
        MessageBoxA(NULL, "Pack File Open Faile ...", "Error", MB_OK);
        exit(1);
    }

    const char kPackKey[] = "169841";

    // RenderOverlay: the frame of the hover window cycles its colour by 10 per channel and frame.
    BYTE s_byHoverRed   = 0x00;   // 0x00EED804
    BYTE s_byHoverGreen = 0x80;   // 0x00EC25D8
    BYTE s_byHoverBlue  = 0xFF;   // 0x00EC25D7
}

// 0x83A7A0
void CGame::OpenPackFiles()
{
    const LString strProgramDir(m_szProgramDir, strlen(m_szProgramDir));
    const LString strKey(kPackKey);
    m_pMediaFM     = CreatePackFileManager(strProgramDir + "Media.pk2", strKey, 1);
    m_pMapFM       = CreatePackFileManager(strProgramDir + "Map.pk2", strKey, 1);
    m_pDataFM      = CreatePackFileManager(strProgramDir + "Data.pk2", strKey, 1);
    m_pMusicFM     = CreatePackFileManager(strProgramDir + "Music.pk2", strKey, 1);
    m_pParticlesFM = CreatePackFileManager(strProgramDir + "Particles.pk2", strKey, 1);
    m_pDataExtFM   = NULL;
    if ( !m_pMediaFM->IsOpen() || !m_pMapFM->IsOpen() || !m_pDataFM->IsOpen() || !m_pMusicFM->IsOpen()
      || !m_pParticlesFM->IsOpen() )
        ExitOnPackFileError();

    g_TextStringManager.LoadDefineStrings("resinfo\\stringtext.txt", m_pMediaFM);
    m_pMapFM->SetConfig(1, 500);
    m_pDataFM->SetConfig(1, 500);
    m_pMapFM->SetConfig(2, 1);
    m_pDataFM->SetConfig(2, 1);
    m_pParticlesFM->SetConfig(2, 1);
    m_pMediaFM->SetConfig(2, 1);
    m_pMusicFM->SetConfig(2, 1);

    m_pMediaFM->SetRootDirectory((strProgramDir + "Media\\").c_str());
    m_pMapFM->SetRootDirectory((strProgramDir + "Map\\").c_str());
    m_pDataFM->SetRootDirectory((strProgramDir + "Data\\").c_str());
    m_pMusicFM->SetRootDirectory((strProgramDir + "Music\\").c_str());
    m_pParticlesFM->SetRootDirectory((strProgramDir + "Particles\\").c_str());
    if ( m_pDataExtFM )   // never: cleared above
        m_pDataExtFM->SetRootDirectory((strProgramDir + "Data\\").c_str());

    m_pMapFM->LockDirectory(2);
    m_pDataFM->LockDirectory(2);
    m_pParticlesFM->LockDirectory(2);
    m_pMediaFM->LockDirectory(2);
    m_pMusicFM->LockDirectory(2);

    // The background texture loader reads through its own pack objects (by loader slot; slot 3 has
    // no pack).
    const LString astrLoaderPack[LOADER_PACK_COUNT] =
    {
        LString("Data"), LString("Map"), LString("Media"), LString(""), LString("Particles")
    };
    for ( int i = 0; i < LOADER_PACK_COUNT; ++i )
    {
        if ( astrLoaderPack[i].empty() )
            continue;
        IFileManager* pFileManager = CreatePackFileManager(strProgramDir + astrLoaderPack[i] + ".pk2", strKey, 1);
        if ( !pFileManager->IsOpen() )
            ExitOnPackFileError();
        pFileManager->SetConfig(1, 500);
        pFileManager->SetConfig(2, 1);
        pFileManager->SetRootDirectory((strProgramDir + astrLoaderPack[i] + "\\").c_str());
        pFileManager->LockDirectory(2);
        m_textureLoading.SetFileManagerByIndex(i, pFileManager);
        m_apLoaderPackFM[i] = pFileManager;
    }
}

// 0x842FF0
char CGame::PumpClientMessages()
{
    m_clientMsg.PollNetworkStreams();
    while ( m_bPumpMessages )
    {
        CMsgStreamBuffer* pMsg = m_clientMsg.PopFrontStream();
        if ( !pMsg )
            break;

        WORD wMsgId = pMsg->m_wMsgID;
        EndNetRequest(wMsgId);
        switch ( wMsgId )
        {
        case 0x0FFB:   // the connection is going down: check it again in 5 s (OnTimer) and stop here
            AddTimer(TIMER_CONNECTION, 5000);
            pMsg->m_nRead = pMsg->m_nWritten;
            ReleaseMessageStream(pMsg);
            return 1;

        case 0x2113:   // the anti-cheat challenge: answer it with the module's response
        {
            BYTE byKind = 0;
            BYTE abBlock[1 + 0x400];   // [0] the block kind, then 1024 bytes
            BYTE abResponse[0x80];
            memset(abBlock, 0, sizeof(abBlock));
            memset(abResponse, 0, sizeof(abResponse));
            pMsg->ReadBytes(&byKind, 1);
            if ( byKind != 1 )
                break;
            pMsg->ReadBytes(&abBlock[0], 1);
            pMsg->ReadBytes(&abBlock[1], 0x400);
            if ( abBlock[0] != 1 )
                break;
            XTrap_CS_Step2(&abBlock[1], abResponse, 19);   // 0xB78FD0
            abBlock[0] = 2;
            memset(&abBlock[1], 0, 0x400);
            memcpy(&abBlock[1], abResponse, sizeof(abResponse));
            if ( BeginNetRequest(0x2113, FALSE) )
            {
                CMsgStreamBuffer reply(0x2113);
                reply.BeginWrite();
                byKind = 2;
                reply.WriteBytes(&byKind, 1);
                reply.WriteBytes(&abBlock[0], 1);
                reply.WriteBytes(&abBlock[1], 0x400);
                reply.BeginRead();
                SendNetMessage(&reply);
            }
            break;
        }

        case 0x2110:   // ignored
            pMsg->m_nRead = pMsg->m_nWritten;
            break;

        default:
            m_pProcess->DispatchToHandlers(pMsg);
            break;
        }

        if ( pMsg->m_nRead != pMsg->m_nWritten )
        {
            // A handler did not read the whole message ("(not fully read)" in the original's text).
            pMsg->DumpContents();
            const SGWndRuntimeClass* pClass =
                static_cast<const SGWndRuntimeClass*>(g_pMainFrame->m_pProcess->GetClassMetadataAddress());
            if ( !BSAssertDialog(186, "d:\\vss-od\\silkroad\\client\\client\\MsgStreamBuffer.h",
                                 "(%s) MSGID:0x%X,R(%d),W(%d),(\xb4\xfa\xbb\xaf\xc0\xbd)", pClass->pszName,
                                 pMsg->m_wMsgID, pMsg->m_nRead, pMsg->m_nWritten) )
                __debugbreak();
            pMsg->m_nRead = pMsg->m_nWritten;
        }
        ReleaseMessageStream(pMsg);
    }
    return 1;
}

// 0x840760
void CGame::PrepareSceneRendering()
{
    g_RStateMgr.m_nPrimitiveCount = 0;
    g_RStateMgr.m_nDrawCallCount = 0;
    m_Camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&m_Camera);   // slot 23

    D3DXVECTOR3 vDirection = m_Camera.vLookAt - m_Camera.vEye;
    D3DXVec3Normalize(&vDirection, &vDirection);   // 0x410CD0
    g_GlobalObj.m_vViewDirection = vDirection;

    g_RStateMgr.SetRenderState(D3DRS_DITHERENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}

// 0x8423D0
void CGame::RenderOverlay()
{
    // The debug console is not in the process tree: draw it here (slot 16).
    if ( m_pConsole->IsVisible() )
        m_pConsole->DispatchEnabledPhasesAlias();

    // The dragged window follows the cursor (centred on it).
    if ( CGWnd* pDragWindow = CGWnd::s_pDragWindow )
    {
        SIZE size;
        pDragWindow->GetSize(&size);
        pDragWindow->RedrawAtReferenceOffset(g_pControler->m_nMouseX - size.cx / 2,
                                             g_pControler->m_nMouseY - size.cy / 2);
    }

    D3DMATERIAL9 material;
    memset(&material, 0, sizeof(material));
    material.Emissive.r = 1.0f;
    material.Emissive.g = 1.0f;
    material.Emissive.b = 1.0f;
    g_RStateMgr.m_pDevice->SetMaterial(&material);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

    if ( m_bShowDebugInfo )
    {
        // [S:] a statistic that is always 0 in this client (0x8353D0), [V:] the free texture memory.
        char szStatistic[256];
        char szTextureMemory[256];
        FormatUnsignedNumber(0, szStatistic, 10, 20, 0, 1);
        FormatUnsignedNumber(g_pd3dDevice->GetAvailableTextureMem(), szTextureMemory, 10, 20, 0, 1);

        int nEntities = g_pEntityManager ? (int)g_pEntityManager->m_mapActive.size() : 0;
        sprintf_s(g_szRenderStats, sizeof(g_szRenderStats), "USER:%d(%d),PRIM:%d,POLYS:%d", CICUser::s_nRenderCount,
                  nEntities, g_RStateMgr.m_nDrawCallCount, g_RStateMgr.m_nPrimitiveCount);
        if ( g_World.IsOptionEnabled(23) )   // the model LOD switch
            strcat_s(g_szRenderStats, sizeof(g_szRenderStats), "<LOD>");
        g_pd3dDevice->AddRef();
        g_pd3dDevice->Release();

        // The window under the cursor: a colour-cycling frame and "<class>,<control id>".
        char szHover[128];
        if ( CGWnd* pHoverWindow = CGWnd::GetHoverWindow() )
        {
            RECT rcWindow;   // {x, y, cx, cy}
            pHoverWindow->GetRect(&rcWindow);
            int x = rcWindow.left;
            int y = rcWindow.top;
            int cx = rcWindow.right - 1;
            int cy = rcWindow.bottom - 1;
            s_byHoverRed += 10;
            s_byHoverGreen += 10;
            s_byHoverBlue += 10;
            DWORD dwColor = D3DCOLOR_ARGB(0xFF, s_byHoverRed, s_byHoverGreen, s_byHoverBlue);
            DrawScreenLine(x, y, x + cx, y, dwColor, 1.0f);
            DrawScreenLine(x + cx, y, x + cx, y + cy, dwColor, 1.0f);
            DrawScreenLine(x + cx, y + cy, x, y + cy, dwColor, 1.0f);
            DrawScreenLine(x, y + cy, x, y, dwColor, 1.0f);
            const SGWndRuntimeClass* pClass =
                static_cast<const SGWndRuntimeClass*>(pHoverWindow->GetClassMetadataAddress());
            sprintf_s(szHover, sizeof(szHover), "%s,%d", pClass->pszName, pHoverWindow->GetControlId());
        }
        else
        {
            szHover[0] = 0;
        }

        // The original's format ends with one more " %d" than it has arguments.
        const SGWndRuntimeClass* pProcessClass =
            static_cast<const SGWndRuntimeClass*>(m_pProcess->GetClassMetadataAddress());
        char szLine[256];
        sprintf_s(szLine, sizeof(szLine), "<%s> [%s] [%s], D:%d, WH:%d [S:%s][V:%s],[Ref:%d]",
                  pProcessClass->pszName, g_szRenderStats, szHover, m_RenderTimer.m_nFps,
                  (int)CGWnd::s_windowMap.size(), szStatistic, szTextureMemory,
                  CClassLink<CIDecoMoveObj>::ms_nCount);   // 0x00EC5DC8: the live moving decorations
        LString strLine(szLine, strlen(szLine));
        m_pFontTexture->SetFontHandle(GetFontHandle(0));
        m_pFontTexture->SetTextAnsi(strLine);
        int y = 5;
        m_pFontTexture->DrawTextAt(200, y, 0xFF);

        if ( g_pLocalPlayer )
        {
            // [area][world]: "\xc0\xcf\xb9\xdd" (normal) for area 0x10001 else "\xc0\xce\xbd\xba" (instance);
            // "\xb4\xf8\xc1\xaf" (dungeon) for a dungeon region else "\xbf\xf9\xb5\xe5" (world) (CP949).
            const char* pszArea = g_pLocalPlayer->GetAreaId() == 0x10001 ? "\xc0\xcf\xb9\xdd" : "\xc0\xce\xbd\xba";
            const char* pszWorld = (g_pLocalPlayer->m_wRegionId & 0x8000) ? "\xb4\xf8\xc1\xaf" : "\xbf\xf9\xb5\xe5";
            const D3DXVECTOR3& vPos = g_pLocalPlayer->m_vLocalPos;
            StringCchPrintfA(szLine, sizeof(szLine), "Position : (%d, %d) - (%.3f, %.3f, %.3f)[%s%s]",
                             LOBYTE(g_pLocalPlayer->m_wRegionId), HIBYTE(g_pLocalPlayer->m_wRegionId),
                             vPos.x, vPos.y, vPos.z, pszArea, pszWorld);
            strLine.assign(szLine, strlen(szLine));
            y = 20;
            m_pFontTexture->SetTextAnsi(strLine);
            m_pFontTexture->DrawTextAt(200, y, 0xFF);
        }

        if ( m_settings.bLodDebug && m_settings.bLodDebugTarget )
        {
            y += 15;
            m_pFontTexture->SetTextAnsi(m_settings.strDebugText);
            m_pFontTexture->DrawTextAt(200, y, 0xFF);
        }
    }

    m_Camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&m_Camera);   // slot 23
}

// 0x83F4A0
void CGame::SelectSupportedDisplayMode()
{
    // The candidate modes of every adapter. (The original also walks each adapter's device list
    // without using it.)
    LList<D3DDISPLAYMODE>::Type listModes;
    CArrayList* pAdapterList = g_pCamera->m_d3dEnumeration.m_pAdapterInfoList;
    UINT nAdapterCount = pAdapterList->Count();
    for ( UINT nAdapter = 0; nAdapter < nAdapterCount; ++nAdapter )
    {
        D3DAdapterInfo* pAdapter = static_cast<D3DAdapterInfo*>(pAdapterList->GetPtr(nAdapter));
        for ( UINT nMode = 0; nMode < pAdapter->pDisplayModeList->Count(); ++nMode )
        {
            const D3DDISPLAYMODE& mode = *static_cast<D3DDISPLAYMODE*>(pAdapter->pDisplayModeList->GetPtr(nMode));
            bool bFormat = mode.Format == D3DFMT_X8R8G8B8 || mode.Format == D3DFMT_R8G8B8
                        || mode.Format == D3DFMT_A8R8G8B8;
            if ( bFormat && (!mode.RefreshRate || mode.RefreshRate >= 60) && mode.Width >= 800 && mode.Height >= 600 )
                listModes.push_back(mode);
        }
    }

    // The configuration's resolution when supported, else the nearest supported one.
    SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
    D3DDISPLAYMODE bestMode;
    memset(&bestMode, 0, sizeof(bestMode));
    int nBestDistance = 0x7FFFFFFF;
    for ( LList<D3DDISPLAYMODE>::Type::iterator it = listModes.begin(); it != listModes.end(); ++it )
    {
        D3DDISPLAYMODE mode = *it;
        int nDistance = abs(config.nScreenHeight - (int)mode.Height) + abs(config.nScreenWidth - (int)mode.Width);
        if ( nDistance < nBestDistance )
        {
            bestMode = mode;
            nBestDistance = nDistance;
        }
        if ( (int)mode.Width == config.nScreenWidth && (int)mode.Height == config.nScreenHeight )
        {
            SetViewportAndNotifyGlobalWindows(&mode);
            return;
        }
    }
    if ( bestMode.Width && bestMode.Height )
    {
        config.nScreenWidth = bestMode.Width;
        config.nScreenHeight = bestMode.Height;
        SetViewportAndNotifyGlobalWindows(&bestMode);
    }
}

// 0x835000
void CGame::ApplyVideoOptions(const SDisplaySettings* pSettings)
{
    BYTE byNewUnknown0F = pSettings->GetSelectedConfig().current.byUnknown0F;
    SDisplayQuality& currentQuality = m_displaySettings.GetSelectedConfig().current;
    if ( currentQuality.byUnknown0F != byNewUnknown0F )
    {
        currentQuality.byUnknown0F = byNewUnknown0F;
        if ( g_pLocalPlayer )
            g_pLocalPlayer->RefreshAllUserObjects(1);
    }
    m_displaySettings = *pSettings;

    // The world options (slot 43) of the selected quality levels.
    const SDisplayConfig& config = m_displaySettings.GetSelectedConfig();
    const SDisplayQuality& quality = config.current;
    SWorld* pWorld = &g_World;
    pWorld->SetOption(10, quality.abLevel[9] > 1 ? 1 : 0);
    pWorld->SetOption(11, quality.abLevel[7]);
    pWorld->SetOption(12, quality.abLevel[6]);
    pWorld->SetOption(5, quality.abLevel[9]);
    pWorld->SetOption(0, config.byOption21);
    pWorld->SetOption(6, quality.abLevel[4]);
    pWorld->SetOption(7, quality.abLevel[5]);
    pWorld->SetOption(8, quality.abLevel[2]);
    pWorld->SetOption(9, quality.abLevel[3]);
    pWorld->SetOption(2, quality.abLevel[1]);
    pWorld->SetOption(1, quality.abLevel[11]);
    pWorld->SetOption(13, quality.abLevel[10]);
    pWorld->SetOption(14, quality.abLevel[12]);
    pWorld->SetOption(15, quality.byEffectDetail);
    pWorld->SetOption(16, quality.byLevel0E);
    ResetSelectedVideoFlag();
}

// 0x835280
void CGame::ApplyAudioOptions(const SAudioOptions* pOptions)
{
    m_audioOptions = *pOptions;
    if ( !g_pSoundBody )
        return;
    const SAudioOptions& options = m_audioOptions;
    g_pSoundBody->SetMusicVolume(options.abMute[SAudioOptions::CHANNEL_MUSIC]
        ? -10000 : ConvertVolumeToAttenuation(options.anVolume[SAudioOptions::CHANNEL_MUSIC]));
    g_pSoundBody->SetMasterVolume(options.abMute[SAudioOptions::CHANNEL_EFFECT]
        ? -10000 : ConvertVolumeToAttenuation(options.anVolume[SAudioOptions::CHANNEL_EFFECT]));
    g_pSoundBody->SetEnvironmentVolume(options.abMute[SAudioOptions::CHANNEL_ENVIRONMENT]
        ? -10000 : ConvertVolumeToAttenuation(options.anVolume[SAudioOptions::CHANNEL_ENVIRONMENT]));
}

// 0x83B070
void CGame::InitializeEventRefObjIds()
{
    const LWString astrCodeName[EVENT_REF_COUNT] =
    {
        LWString(L"MOB_CH_MANGNYANG"), LWString(L"NPC_CH_EVENT_KISAENG1"), LWString(L"ITEM_ETC_AUTOMOB"),
        LWString(L"MOB_AUTOMOB")
    };
    for ( int i = 0; i < EVENT_REF_COUNT; ++i )
    {
        SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordByCodeName(astrCodeName[i]);
        if ( pRecord )
            m_adwEventRefObjId[i] = pRecord->dwID;
    }
    g_dwAutoMobItemRefObjId = m_adwEventRefObjId[EVENT_REF_AUTOMOB_ITEM];
}

// 0x844310
void CGame::LoadRegionCodes()
{
    // (The original reads the settings through the accessor of g_Game 0x4F9CA0; this is that object.)
    LString strPath(m_settings.strMediaPath, 0, LString::npos);
    strPath.append("textdata\\regioncode.txt", 23);
    HANDLE hFile = m_pMediaFM->Open(strPath.c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE && !BSAssertDialog(2918, kGameSourceFile, "hf != INVALID_HANDLE_VALUE") )
        __debugbreak();
    DWORD dwSize = m_pMediaFM->GetFileSize(hFile, NULL);
    char* pszText = static_cast<char*>(::operator new(dwSize + 1));
    pszText[dwSize] = 0;
    DWORD dwRead;
    m_pMediaFM->Read(hFile, pszText, dwSize, &dwRead);
    m_pMediaFM->Close(hFile);

    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, dwSize);
    STRING_SEPARATORS separators;
    separators.Add('=', 1);
    separators.Add('\t', 0);
    LString strToken;
    LString strName;
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( !atol(strToken.c_str()) )
            continue;
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken.empty() )
            continue;
        WORD wCode = (WORD)atol(strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        strName.assign(strToken, 0, LString::npos);
        if ( strName == "xxx" )
            continue;
        m_mapRegionNames.insert(LHashMap<WORD, LWString>::Type::value_type(wCode, MultiToLWString(strName)));
    }
    free(pszText);   // operator new is malloc in this CRT
}

// 0x842A00
const LWString& CGame::GetRegionName(WORD wCode)
{
    LHashMap<WORD, LWString>::Type::const_iterator it = m_mapRegionNames.find(wCode);
    if ( it == m_mapRegionNames.end() )
    {
        static const LWString s_strNoName;   // 0x00EED808 (built on first use, destroyed at exit)
        return s_strNoName;
    }
    return it->second;
}

// 0x834BF0
void CGame::SetServerTimeBase(const struct tm* pTime)
{
    memset(&m_tmServerBase, 0, sizeof(m_tmServerBase));
    m_tmServerBase.tm_wday = pTime->tm_wday;
    m_tmServerBase.tm_year = pTime->tm_year;
    m_tmServerBase.tm_mon = pTime->tm_mon;
    m_tmServerBase.tm_mday = pTime->tm_mday;
    m_tmServerBase.tm_hour = pTime->tm_hour;
    m_tmServerBase.tm_min = pTime->tm_min;
    m_tmServerBase.tm_sec = pTime->tm_sec;
}

// 0x834C70
__time32_t CGame::GetCurrentServerTime(struct tm* pOut)
{
    DWORD dwSeconds = m_timer.m_dwTotalTime / 1000;
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    tmNow.tm_year = m_tmServerBase.tm_year;
    tmNow.tm_mon = m_tmServerBase.tm_mon;
    tmNow.tm_mday = m_tmServerBase.tm_mday + dwSeconds / 86400;
    tmNow.tm_hour = m_tmServerBase.tm_hour + dwSeconds % 86400 / 3600;
    tmNow.tm_min = m_tmServerBase.tm_min + dwSeconds % 86400 % 3600 / 60;
    tmNow.tm_sec = m_tmServerBase.tm_sec + dwSeconds % 86400 % 3600 % 60;
    __time32_t tNow = _mktime32(&tmNow);
    *pOut = tmNow;
    return tNow;
}

// 0x834D40
__time32_t CGame::GetCurrentServerTimeT()
{
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    GetCurrentServerTime(&tmNow);
    return _mktime32(&tmNow);
}

// 0x834DF0
void CGame::ResetServerTimeBase()
{
    int nMinuteOfWeek = m_tmServerBase.tm_min + 60 * (m_tmServerBase.tm_hour + 24 * m_tmServerBase.tm_wday);
    DWORD dwWeekTime = 1000 * (m_tmServerBase.tm_sec + 60 * nMinuteOfWeek);
    m_dwServerWeekTime = dwWeekTime;
    m_dwServerTime = dwWeekTime;
    m_tServerBase = _mktime32(&m_tmServerBase);
    m_timer.Reset();
}

// 0x834E60
void CGame::UpdateServerTimeDrift()
{
    __time32_t tBase = _mktime32(&m_tmServerBase);
    if ( tBase < m_tServerBase )
        ResetServerTimeBase();
    int nElapsedSeconds = tBase - m_tServerBase;
    m_tServerBase = tBase;
    DWORD dwWeekTime = m_dwServerWeekTime + 1000 * nElapsedSeconds;
    int nDrift = (int)(dwWeekTime - m_dwServerTime);
    m_bCorrectionBackward = nDrift > 0;
    int nPending = abs(nDrift);
    m_dwCorrectionPending = nPending;
    if ( nPending > 2000 )
    {
        m_dwCorrectionPending = 0;
        m_nCorrection = 0;
    }
    m_dwServerWeekTime = dwWeekTime;
    m_timer.Reset();
}

// --- free functions of Game.cpp ----------------------------------------------------------------------

// 0x83B1E0
void ReadGraphicDriverDate()
{
    if ( !g_pCamera )
        return;
    char szPath[512];
    GetSystemDirectoryA(szPath, MAX_PATH);
    strcat_s(szPath, sizeof(szPath), "\\");
    strcat_s(szPath, sizeof(szPath), g_pCamera->m_d3dSettings.pFullscreen_AdapterInfo->AdapterIdentifier.Driver);
    HANDLE hFile = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return;
    FILETIME ftCreation;
    FILETIME ftLastAccess;
    FILETIME ftLastWrite;
    FILETIME ftLocal;
    GetFileTime(hFile, &ftCreation, &ftLastAccess, &ftLastWrite);
    CloseHandle(hFile);
    FileTimeToLocalFileTime(&ftLastWrite, &ftLocal);
    SYSTEMTIME stDate;
    FileTimeToSystemTime(&ftLocal, &stDate);
    char szDate[256];
    sprintf_s(szDate, sizeof(szDate), "%4d-%2d-%2d %02d:%02d", stDate.wYear, stDate.wMonth, stDate.wDay,
              stDate.wHour, stDate.wMinute);
    g_Game.m_settings.stGraphicDriverDate = stDate;
    g_Game.m_settings.strGraphicDriverDate.assign(szDate, strlen(szDate));
}

// 0x83B360
INT_PTR CALLBACK DriverDateDialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM /*lParam*/)
{
    if ( uMsg == WM_INITDIALOG )
    {
        RECT rcDesktop;
        GetClientRect(GetDesktopWindow(), &rcDesktop);   // read but not used
        RECT rcDialog;
        GetClientRect(hDlg, &rcDialog);
        AdjustWindowRect(&rcDialog, GetWindowLongA(hDlg, GWL_STYLE), FALSE);
        int cx = rcDialog.right - rcDialog.left;
        int cy = rcDialog.bottom - rcDialog.top;
        MoveWindow(hDlg, (GetSystemMetrics(SM_CXSCREEN) - cx) / 2, (GetSystemMetrics(SM_CYSCREEN) - cy) / 2, cx, cy,
                   TRUE);

        // The message: its first "\n" (backslash, n) becomes a line break. Without one the result is
        // the text, a line break and the text from its second character (npos + 2 wraps to 1).
        LWString strText(g_TextStringManager.GetText(L"UILM_MSG_DRIVER_UPDATE")->c_str());
        size_t nBreak = strText.find(L"\\n", 0, 2);
        LWString strMessage(strText, 0, nBreak);
        strMessage.append(L"\n", 1);
        strMessage.append(LWString(strText, nBreak + 2, strText.size()), 0, LWString::npos);
        SetWindowTextW(GetDlgItem(hDlg, 1002), strMessage.c_str());

        strText.assign(g_TextStringManager.GetText(L"UILM_MSG_DRIVER_UPDATE_2")->c_str());
        SetWindowTextW(GetDlgItem(hDlg, 1000), strText.c_str());
        return TRUE;
    }
    if ( uMsg != WM_COMMAND )
        return FALSE;

    WORD wCommand = LOWORD(wParam);
    if ( wCommand == IDOK )
    {
        // Setting\Exception.dat: version 0x10000, then the check flag.
        char szPath[512];
        sprintf_s(szPath, sizeof(szPath), "%s\\Setting\\Exception.dat", g_Game.m_szProgramDir);
        HANDLE hFile = CreateFileA(szPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if ( hFile != INVALID_HANDLE_VALUE )
        {
            DWORD dwVersion = 0x10000;
            DWORD dwWritten;
            g_Game.m_settings.bCheckGraphicDriver = IsDlgButtonChecked(hDlg, 1000) == BST_UNCHECKED;
            WriteFile(hFile, &dwVersion, sizeof(dwVersion), &dwWritten, NULL);
            WriteFile(hFile, &g_Game.m_settings.bCheckGraphicDriver, 1, &dwWritten, NULL);
            CloseHandle(hFile);
        }
    }
    else if ( wCommand != IDCANCEL )
    {
        return FALSE;
    }
    EndDialog(hDlg, wCommand);
    return TRUE;
}

// 0x8418D0
void SendNetMessage(CMsgStreamBuffer* pMsg)
{
    BeginNetRequest(pMsg->m_wMsgID, TRUE);
    if ( !g_bQueueNetMessages )
    {
        FlushNetMessageQueue();
        SendNetMessageNow(pMsg);
        return;
    }

    // Queue a copy of the message's bytes.
    BYTE abData[0x1000];
    pMsg->ReadBytes(abData, pMsg->m_nWritten);
    CMsgStreamBuffer* pCopy = new CMsgStreamBuffer();
    pCopy->m_wMsgID = pMsg->m_wMsgID;
    pCopy->BeginWrite();
    pCopy->WriteBytes(abData, pMsg->m_nWritten);
    pCopy->BeginRead();
    s_listQueuedNetMessages.push_back(pCopy);
}

// (no address: the static list read by CNetProcessIn::OnDumpSentOpcodes 0x888DA0)
const LList<SSentOpcode>::Type& GetSentOpcodeHistory()
{
    return s_listSentOpcodes;
}

// 0x841590
void SendNetMessageNow(CMsgStreamBuffer* pMsg)
{
    SSentOpcode sent;
    sent.wOpcode = pMsg->m_wMsgID;
    sent.wTime = (WORD)(g_dwFrameTime / 100);
    s_listSentOpcodes.push_back(sent);
    if ( s_listSentOpcodes.size() > 500 )
        s_listSentOpcodes.pop_front();

    WORD wOpcode = pMsg->m_wMsgID;
    CMsg* pNetMsg = g_pClientNet->AllocMsg(wOpcode, wOpcode == 0x704C);
    if ( g_bShowSentOpcodes )
    {
        if ( g_pCGInterface )
        {
            wchar_t szLine[100];
            swprintf_s(szLine, 100, L"(%03d) Message : 0x%04x", s_dwSentOpcodeLine, pMsg->m_wMsgID);
            g_pCGInterface->ShowSystemMessageByType(0, szLine);
        }
        if ( ++s_dwSentOpcodeLine > 999 )
            s_dwSentOpcodeLine = 0;
    }

    BYTE abData[0x1000];
    pMsg->ReadBytes(abData, pMsg->m_nWritten);
    pNetMsg->WriteBytes(abData, (WORD)pMsg->m_nWritten);
    g_pClientNet->SendMsg(pNetMsg);
    if ( g_bDebugMode )
        ++s_dwStatMessages;
}

// 0x841700
void FlushNetMessageQueue()
{
    if ( g_bQueueNetMessages )
        return;
    for ( LList<CMsgStreamBuffer*>::Type::iterator it = s_listQueuedNetMessages.begin();
          it != s_listQueuedNetMessages.end(); ++it )
    {
        CMsgStreamBuffer* pMsg = *it;
        SendNetMessageNow(pMsg);
        if ( pMsg )
            delete pMsg;   // scalar deleting destructor (slot 0), flags 1
    }
    s_listQueuedNetMessages.clear();
}

// 0x841780
BOOL BeginNetRequest(WORD wOpcode, BOOL bMarkPending)
{
    LHashMap<DWORD, DWORD>::Type::iterator itRequest = g_mapRequestOpcodes.find(wOpcode);
    if ( itRequest == g_mapRequestOpcodes.end() )
        return TRUE;
    LHashMap<DWORD, DWORD>::Type::iterator itPending = g_mapRequestPending.find(itRequest->second);
    if ( itPending == g_mapRequestPending.end() )
        return TRUE;
    if ( itPending->second == 1 )
        return FALSE;
    if ( bMarkPending )
        itPending->second = 1;
    return TRUE;
}

// 0x841840
void EndNetRequest(WORD wAckOpcode)
{
    LHashMap<DWORD, DWORD>::Type::iterator itAck = g_mapAckOpcodes.find(wAckOpcode);
    if ( itAck == g_mapAckOpcodes.end() )
        return;
    LHashMap<DWORD, DWORD>::Type::iterator itPending = g_mapRequestPending.find(itAck->second);
    if ( itPending == g_mapRequestPending.end() )
        return;
    itPending->second = 0;
}

// =====================================================================================================
// CGame part B2: start-up options, game data, display mode, screen lines, 2D render states
// =====================================================================================================

namespace
{
    // sv.t of Media.pk2: the length of the version text and the Blowfish-encrypted text.
    struct SVersionFile
    {
        DWORD dwLength;          // +0x000
        char  abData[1020];      // +0x004
    };
    C_ASSERT(sizeof(SVersionFile) == 1024);

    // One gateway of a division of divisioninfo.txt (an element of SDivisionInfo::vecGateway).
    struct SGatewayInfo
    {
        BYTE    byIndex;         // +0x00 its position in the division (0xFF for the resize default)
        LString strAddress;      // +0x04
    };
    C_ASSERT(sizeof(SGatewayInfo) == 0x20);
    C_ASSERT(offsetof(SGatewayInfo, strAddress) == 0x04);

    // One division of divisioninfo.txt (operator new(0x2C); destructor 0x840E20).
    struct SDivisionInfo
    {
        LString                       strName;       // +0x00
        LVector<SGatewayInfo>::Type   vecGateway;    // +0x1C
    };
    C_ASSERT(sizeof(SDivisionInfo) == 0x2C);
    C_ASSERT(offsetof(SDivisionInfo, vecGateway) == 0x1C);

    // type.txt Language: the language number and the login options the language turns off.
    struct SLanguageName
    {
        const char* pszName;
        DWORD       dwLanguage;
        bool        bClearOption12C;     // SClientSettings::by12C
        bool        bClearOption12E;     // SClientSettings::byLoginOption12E
        bool        bClearOption129;     // SClientSettings::byLoginOption129
    };
    // "Vietnam" is compared too, without any effect.
    const SLanguageName kLanguageNames[] =
    {
        { "Korean",    0, false, false, false },
        { "Chinese",   1, false, true,  true  },
        { "Taiwan",    2, false, false, true  },
        { "Japan",     3, false, false, true  },
        { "English",   4, true,  false, true  },
        { "Thailand",  8, true,  false, true  },
        { "Russia",    9, true,  false, true  },
        { "Turkey",    7, true,  false, true  },
        { "Spain",    10, true,  false, true  },
        { "Arabic",   11, true,  false, true  },
    };

    // The assignments of a matched Language name; the flags are only cleared, never set.
    void ApplyLanguage(SClientSettings& settings, const SLanguageName& language)
    {
        settings.dwLanguage = language.dwLanguage;
        if ( language.bClearOption12C )
            settings.by12C = 0;
        if ( language.bClearOption12E )
            settings.byLoginOption12E = 0;
        if ( language.bClearOption129 )
            settings.byLoginOption129 = 0;
    }

    // The data tables of LoadGameData: path format (after the media path), data type and the
    // file-list flag of CGlobalDataManager::LoadData.
    struct SDataTableFile
    {
        const char* pszFormat;
        int         nDataType;
        BOOL        bFileList;
    };
    const SDataTableFile kSkillTables[] =
    {
        { "%stextdata\\refabilitybyitemoptleveldata.txt",   74, FALSE },
        { "%stextdata\\refskillbyitemoptleveldata.txt",     75, FALSE },
        { "%stextdata\\refmagicoptbyitemoptleveldata.txt",  76, FALSE },
        { "%stextdata\\skillmasterydata.txt",                0, FALSE },
        { "%stextdata\\skilldataenc.txt",                    1, TRUE  },
        { "%stextdata\\skilldata_virtual.txt",               1, FALSE },
    };
    const SDataTableFile kObjectTables[] =
    {
        { "%stextdata\\siegefortress.txt",                  54, FALSE },
        { "%stextdata\\characterdata.txt",                   5, TRUE  },
        { "%stextdata\\refsetitemgroup.txt",                81, FALSE },
        { "%stextdata\\itemdata.txt",                        2, TRUE  },
    };
    const SDataTableFile kTeleportTables[] =
    {
        { "%stextdata\\teleportdata.txt",                   18, FALSE },
        { "%stextdata\\teleportlink.txt",                   19, FALSE },
        { "%stextdata\\teleportbuilding.txt",               20, FALSE },
        { "%stextdata\\worldmap_mapinfo.txt",                3, FALSE },
        { "%stextdata\\worldmap_localinfo.txt",              4, FALSE },
    };
    const SDataTableFile kShopTables[] =
    {
        { "%stextdata\\gameguidedata.txt",                   6, FALSE },
        { "%stextdata\\usableresobjiddata.txt",              7, FALSE },
        { "%stextdata\\leveldata.txt",                       8, FALSE },
        { "%stextdata\\actionwnddata.txt",                   9, FALSE },
        { "%stextdata\\erasableskill.txt",                  12, FALSE },
        { "%stextdata\\erasablemastery.txt",                13, FALSE },
        { "%stextdata\\skillgroup.txt",                     23, FALSE },
        { "%stextdata\\refshop.txt",                        35, FALSE },
        { "%stextdata\\refshopgroup.txt",                   52, FALSE },
        { "%stextdata\\refmappingshopgroup.txt",            53, FALSE },
        { "%stextdata\\refshoptabgroup.txt",                36, FALSE },
        { "%stextdata\\refshoptab.txt",                     37, FALSE },
        { "%stextdata\\refmappingshopwithtab.txt",          38, FALSE },
        { "%stextdata\\refpackageitem.txt",                 39, FALSE },
        { "%stextdata\\refscrapofpackageitem.txt",          41, FALSE },
        { "%stextdata\\refshopgoods.txt",                   40, FALSE },
        { "%stextdata\\refpricepolicyofitem.txt",           42, FALSE },
        { "%stextdata\\refaccesspermissionofshop.txt",      43, FALSE },
        { "%stextdata\\reftreatitemofshop.txt",             44, FALSE },
        { "%stextdata\\refrewardpolicytosellpackageitem.txt", 46, FALSE },
        { "%stextdata\\refrewardpolicytobuyscrapitem.txt",  45, FALSE },
        { "%stextdata\\refrewardpolicytosellscrapitem.txt", 47, FALSE },
        { "%stextdata\\refconditiontosellpackageitem.txt",  48, FALSE },
        { "%stextdata\\refconditiontobuyscrapitem.txt",     49, FALSE },
        { "%stextdata\\refconditiontosellscrapitem.txt",    50, FALSE },
        { "%stextdata\\shopitemstockquantity.txt",          51, FALSE },
        { "%stextdata\\refshopitemstockperiod.txt",         86, FALSE },
        { "%stextdata\\mallitemmenulistdata.txt",           85, FALSE },
        { "%stextdata\\npcchat.txt",                        21, FALSE },
    };
    const SDataTableFile kQuestTables[] =
    {
        { "%stextdata\\magicoption.txt",                    24, FALSE },
        { "%stextdata\\magicoptionassign.txt",              66, FALSE },
        { "%stextdata\\questdata.txt",                      25, FALSE },
        { "%stextdata\\questcontentsdata.txt",              26, FALSE },
        { "%stextdata\\refqusetreward.txt",                 95, FALSE },
        { "%stextdata\\refquestrewarditems.txt",            94, FALSE },
        { "%stextdata\\refeventreward.txt",                101, FALSE },
        { "%stextdata\\refeventrewarditems.txt",           100, FALSE },
        { "%stextdata\\npcpos.txt",                         29, FALSE },
        { "%stextdata\\dg.txt",                             28, FALSE },
        { "%stextdata\\gachaitemset.txt",                   30, FALSE },
        { "%stextdata\\gachanpcmap.txt",                    31, FALSE },
        { "%stextdata\\refgachatreeforclientuidata.txt",    67, FALSE },
        { "%stextdata\\fmncategorytreedata.txt",            33, FALSE },
        { "%stextdata\\fmntidgroupmapdata.txt",             34, FALSE },
        { "%stextdata\\levelgold.txt",                      32, FALSE },
    };
    const SDataTableFile kWorldTables[] =
    {
        { "%stextdata\\eventzonedata.txt",                  55, FALSE },
        { "%stextdata\\gameworlddata.txt",                  56, FALSE },
        { "%stextdata\\gameworldconfigdata.txt",            87, FALSE },
        { "%stextdata\\siegefortressitemforge.txt",         58, FALSE },
        { "%stextdata\\siegefortressbattlerank.txt",        59, FALSE },
        { "%stextdata\\atstructeffect.txt",                 57, FALSE },
        { "%stextdata\\siegestructupgradedata.txt",         60, FALSE },
        { "%stextdata\\refsiegeblessbuff.txt",             103, FALSE },
        { "%stextdata\\siegefortressreward.txt",           102, FALSE },
        { "%stextdata\\refsiegedungeon.txt",               104, FALSE },
        { "%stextdata\\hwanleveldata.txt",                  68, FALSE },
        { "%stextdata\\eventdata.txt",                      69, FALSE },
        { "%sevent\\event_npc_look.txt",                    72, FALSE },
        { "%stextdata\\itemeffect.txt",                     77, FALSE },
        { "%stextdata\\refoptionalteleport.txt",            78, FALSE },
        { "%stextdata\\eventguidedata.txt",                 79, FALSE },
        { "%stextdata\\item_grouping.txt",                  80, FALSE },
        { "%stextdata\\refmagicoptgroup.txt",               91, FALSE },
        { "%stextdata\\specialnpcdata.txt",                 82, FALSE },
        { "%stextdata\\maxtradescaledata.txt",              83, FALSE },
        { "%stextdata\\worldmapguidedata.txt",              89, FALSE },
        { "%stextdata\\worldmapguidedata_region.txt",       93, FALSE },
        { "%stextdata\\eventword.txt",                      90, FALSE },
        { "%stextdata\\collectionbook_theme.txt",           97, FALSE },
        { "%stextdata\\collectionbook_item.txt",            98, FALSE },
        { "%stextdata\\groupworld_config_forclient.txt",   106, FALSE },
        { "%stextdata\\refrentitem.txt",                    99, FALSE },
    };

    // The distance indexes get one node arena each (LoadGameData).
    const DWORD kDistanceIndexNodes = 10000;
    C_ASSERT(sizeof(fast_multi_map<DWORD, DWORD>::SNode) == 0x1C);

    // The pre-transformed vertex of DrawScreenLine (D3DFVF_XYZRHW).
    struct SScreenLineVertex
    {
        float x;
        float y;
        float z;
        float rhw;
    };
    C_ASSERT(sizeof(SScreenLineVertex) == 16);

    // The data tables aTables of pFM (each path formatted with the media path).
    template <size_t N>
    void LoadDataTables(IFileManager* pFM, const LString& strMediaPath, const SDataTableFile (&aTables)[N])
    {
        char szPath[512];
        for ( size_t i = 0; i < N; ++i )
        {
            sprintf_s(szPath, sizeof(szPath), aTables[i].pszFormat, strMediaPath.c_str());
            g_GlobalDataManager.LoadData(pFM, szPath, aTables[i].nDataType, aTables[i].bFileList);
        }
    }

    // A text file of pFM read whole into a new buffer with a terminator (operator new: release it
    // with free); NULL when the file does not open.
    char* ReadPackTextFile(IFileManager* pFM, const char* pszName, DWORD* pdwSize)
    {
        HANDLE hFile = pFM->Open(pszName, GENERIC_READ, 0);
        if ( hFile == INVALID_HANDLE_VALUE )
            return NULL;
        DWORD dwSize = pFM->GetFileSize(hFile, NULL);
        char* pszText = static_cast<char*>(operator new(dwSize + 1));
        pszText[dwSize] = 0;
        DWORD dwRead;
        pFM->Read(hFile, pszText, dwSize, &dwRead);
        pFM->Close(hFile);
        *pdwSize = dwSize;
        return pszText;
    }

    // The separators of option.txt and type.txt: '=' (ends the token and belongs to it), '"', ',', ' '.
    void AddOptionSeparators(STRING_SEPARATORS& separators)
    {
        separators.Add('=', 1);
        separators.Add('"', 0);
        separators.Add(',', 0);
        separators.Add(' ', 0);
    }

    // type.txt keys are compared ignoring case and kana type.
    bool IsTypeFileKey(const LString& strToken, const char* pszKey)
    {
        return CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, pszKey, lstrlenA(pszKey),
                              strToken.c_str(), lstrlenA(strToken.c_str())) == CSTR_EQUAL;
    }
}

// 0x835250
void CGame::ApplyGameOptions(const SGameOptions* pOptions)
{
    m_gameOptions = *pOptions;
}

// 0x8469C0
void CGame::LoadStartupOptions()
{
    // The first process. (option.txt has a StartProcess key, but its value is not read.)
    LString strStartProcess("CPSVersionCheck", 15);

    // The command line: after its first '/' the numbers "<mode> <division> <gateway>" (only while the
    // mode is still 0).
    const char* pszCommandLine = GetCommandLineA();
    LString strCommandLine(pszCommandLine, strlen(pszCommandLine));
    size_t nSlash = strCommandLine.find('/', 0);
    if ( nSlash != LString::npos )
    {
        strCommandLine.assign(strCommandLine.substr(nSlash + 1), 0, LString::npos);
        if ( !strCommandLine.empty() && !m_settings.dwValue118 )
            sscanf_s(strCommandLine.c_str(), "%d %d %d", &m_settings.dwValue118, &m_settings.nDivisionIndex,
                     &m_settings.nGatewayIndex);
    }

    // The client version: sv.t holds the Blowfish-encrypted version number (key "SILKROADVERSION",
    // of which the cipher uses the first 8 bytes).
    HANDLE hVersion = m_pMediaFM->Open("sv.t", GENERIC_READ, 0);
    if ( hVersion == INVALID_HANDLE_VALUE )
    {
        // "Version \xc1\xa4\xba\xb8\xb8\xa6 \xc0\xd0\xc0\xbb\xbc\xf6 \xbe\xf8\xb4\xd9." (CP949: the version cannot be read).
        MessageBoxA(NULL, "Version \xc1\xa4\xba\xb8\xb8\xa6 \xc0\xd0\xc0\xbb\xbc\xf6 \xbe\xf8\xb4\xd9.", "", MB_OK);
    }
    else
    {
        SVersionFile versionFile;
        DWORD dwRead;
        m_pMediaFM->Read(hVersion, &versionFile, sizeof(versionFile), &dwRead);
        m_pMediaFM->Close(hVersion);
        char szKey[16] = { 0 };
        strcpy_s(szKey, sizeof(szKey), "SILKROADVERSION");
        char szVersion[1024];
        memset(szVersion, 0, sizeof(szVersion));
        CBlowFish blowFish;
        blowFish.Initialize(reinterpret_cast<const BYTE*>(szKey), 8);
        blowFish.Decrypt(versionFile.abData, szVersion, versionFile.dwLength);
        m_settings.dwClientVersion = atol(szVersion);
    }

    // divisioninfo.txt: a locale byte, then the divisions (name, gateways (address, one more byte)).
    // The command line's division / gateway gives the gateway address. Without the file nothing else
    // is loaded.
    CJArchiveFm archive;
    if ( !m_pMediaFM->OpenArchive(&archive, "divisioninfo.txt", GENERIC_READ, 0) )
    {
        MessageBoxA(NULL, "divisioninfo.txt open fail", "Error", MB_OK);
        return;
    }
    LVector<SDivisionInfo*>::Type vecDivisions;
    BYTE byLocale;
    archive.ReadValue(byLocale);   // not used
    BYTE byDivisionCount;
    archive.ReadValue(byDivisionCount);
    for ( BYTE byDivision = 0; byDivision < byDivisionCount; ++byDivision )
    {
        SDivisionInfo* pDivision = new SDivisionInfo;
        archive.ReadString(pDivision->strName);
        BYTE byNameEnd;                  // every string of the file is followed by its terminating 0
        archive.ReadValue(byNameEnd);    // (the launcher reads length + 1 bytes, BSClientDlg.cpp)
        BYTE byGatewayCount;
        archive.ReadValue(byGatewayCount);
        SGatewayInfo emptyGateway;
        emptyGateway.byIndex = 0xFF;
        pDivision->vecGateway.resize(byGatewayCount, emptyGateway);
        for ( BYTE byGateway = 0; byGateway < byGatewayCount; ++byGateway )
        {
            SGatewayInfo& gateway = pDivision->vecGateway[byGateway];
            gateway.byIndex = byGateway;
            archive.ReadString(gateway.strAddress);
            BYTE byAddressEnd;           // the address's terminating 0
            archive.ReadValue(byAddressEnd);
        }
        vecDivisions.push_back(pDivision);
    }
    // (Checked indexing: an index out of range ends the client, as in the original.)
    const char* pszGateway =
        vecDivisions[m_settings.nDivisionIndex]->vecGateway[m_settings.nGatewayIndex].strAddress.c_str();
    m_settings.strGatewayAddress.assign(pszGateway, strlen(pszGateway));
    for ( size_t i = 0; i < vecDivisions.size(); ++i )
    {
        if ( vecDivisions[i] )
            delete vecDivisions[i];
    }
    vecDivisions.clear();

    // gateport.txt: the gateway port as text.
    char szGatewayPort[8] = { 0 };
    HANDLE hPort = m_pMediaFM->Open("gateport.txt", GENERIC_READ, 0);
    if ( hPort != INVALID_HANDLE_VALUE )
    {
        // At most seven characters, so the text keeps its terminator (the original reads eight).
        DWORD dwRead;
        m_pMediaFM->Read(hPort, szGatewayPort, sizeof(szGatewayPort) - 1, &dwRead);
        m_pMediaFM->Close(hPort);
        if ( strlen(szGatewayPort) )
            m_settings.wGatewayPort = (WORD)atol(szGatewayPort);
    }

    // config\option.txt: <key> "<value>" lines.
    DWORD dwSize;
    LString strToken;
    if ( char* pszText = ReadPackTextFile(m_pMediaFM, "config\\option.txt", &dwSize) )
    {
        CStringLineReader reader(TRUE, TRUE);
        reader.Attach(pszText, dwSize);
        STRING_SEPARATORS separators;
        AddOptionSeparators(separators);
        while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            const char* pszKey = strToken.c_str();
            if ( !strcmp("StartProcess", pszKey) )
                continue;
            if ( !strcmp("Id", pszKey) )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&strToken, &separators, true, false);
                MultiToWide(strToken.c_str(), &m_settings.strAccountId);
            }
            else if ( !strcmp("Map", pszKey) )
            {
                pLine->SkipTo('"', true);
                pLine->ReadInt(NULL, true);   // read, not used
            }
            else if ( !strcmp("StartCharacter", pszKey) )
            {
                pLine->SkipTo('"', true);
                m_settings.dwStartCharacter = pLine->ReadInt(NULL, true);
            }
            else if ( !strcmp("StartWeapon", pszKey) )
            {
                pLine->SkipTo('"', true);
                m_settings.dwStartWeapon = pLine->ReadInt(NULL, true);
            }
            else if ( !strcmp("IntroName", pszKey) )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&strToken, &separators, true, false);
                m_settings.strIntroName.assign(strToken, 0, LString::npos);
            }
            else if ( !strcmp("IntroBGM", pszKey) )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&strToken, &separators, true, false);
                m_settings.strTitleMusic.assign(strToken, 0, LString::npos);
            }
        }
        free(pszText);   // operator new is malloc in this CRT
    }

    // <program dir>SilkCfg.dat (version < 4): m_dw530, the requested resolution and the option bytes
    // (the two flags stored as bytes, the last two only in version 3).
    LString strSilkCfgPath = m_szProgramDir + LString("SilkCfg.dat", 11);
    HANDLE hSilkCfg = CreateFileA(strSilkCfgPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hSilkCfg != INVALID_HANDLE_VALUE )
    {
        DWORD dwVersion = 0;
        DWORD dwRead;
        ReadFile(hSilkCfg, &dwVersion, sizeof(dwVersion), &dwRead, NULL);
        if ( dwVersion < 4 )
        {
            ReadFile(hSilkCfg, &m_dw530, sizeof(m_dw530), &dwRead, NULL);
            ReadFile(hSilkCfg, &m_nRequestedWidth, sizeof(m_nRequestedWidth), &dwRead, NULL);
            ReadFile(hSilkCfg, &m_nRequestedHeight, sizeof(m_nRequestedHeight), &dwRead, NULL);
            ReadFile(hSilkCfg, &m_abSilkCfgOption[SILKCFG_QUALITY_PRESET], 1, &dwRead, NULL);
            ReadFile(hSilkCfg, &m_abSilkCfgOption[SILKCFG_OPTION21], 1, &dwRead, NULL);
            BYTE byFlag = 0;
            ReadFile(hSilkCfg, &byFlag, 1, &dwRead, NULL);
            m_abSilkCfgOption[SILKCFG_APPLY_TO_OPTIONS] = byFlag != 0;
            ReadFile(hSilkCfg, &byFlag, 1, &dwRead, NULL);
            m_abSilkCfgOption[SILKCFG_SOUND_ON] = byFlag != 0;
            ReadFile(hSilkCfg, &m_abSilkCfgOption[SILKCFG_OPTION_4], 1, &dwRead, NULL);
            if ( dwVersion == 3 )
            {
                ReadFile(hSilkCfg, &m_abSilkCfgOption[SILKCFG_QUALITY_PRESET2], 1, &dwRead, NULL);
                ReadFile(hSilkCfg, &m_abSilkCfgOption[SILKCFG_DISPLAY_CONFIG], 1, &dwRead, NULL);
            }
        }
        CloseHandle(hSilkCfg);
    }
    if ( (DWORD)m_nRequestedWidth < 800 || (DWORD)m_nRequestedHeight < 600 )
    {
        m_dw530 = 1;
        m_nRequestedWidth = 1024;
        m_nRequestedHeight = 768;
        m_abSilkCfgOption[SILKCFG_QUALITY_PRESET] = 2;
        m_abSilkCfgOption[SILKCFG_OPTION21] = 2;
        m_abSilkCfgOption[SILKCFG_APPLY_TO_OPTIONS] = 0;
        m_abSilkCfgOption[SILKCFG_SOUND_ON] = 1;
        m_abSilkCfgOption[SILKCFG_OPTION_4] = 0;
        m_abSilkCfgOption[SILKCFG_QUALITY_PRESET2] = 2;
        m_abSilkCfgOption[SILKCFG_DISPLAY_CONFIG] = 1;
    }

    // type.txt of Media.pk2: Language, GameType, GameGuard, MarkFTPAddr, MarkFTPPath. Each key test
    // reads the current token, which a matched key has replaced by its value.
    bool bLanguageMatched = false;   // Not in the original: for CLIENT_DEFAULT_LANGUAGE below
    if ( char* pszText = ReadPackTextFile(m_pMediaFM, "type.txt", &dwSize) )
    {
        CStringLineReader reader(TRUE, TRUE);
        reader.Attach(pszText, dwSize);
        STRING_SEPARATORS separators;
        AddOptionSeparators(separators);
        while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( IsTypeFileKey(strToken, "Language") )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&strToken, &separators, true, false);
                for ( size_t i = 0; i < sizeof(kLanguageNames) / sizeof(kLanguageNames[0]); ++i )
                {
                    const SLanguageName& language = kLanguageNames[i];
                    if ( strcmp(language.pszName, strToken.c_str()) )
                        continue;
                    ApplyLanguage(m_settings, language);
                    bLanguageMatched = true;
                }
            }
            if ( IsTypeFileKey(strToken, "GameType") )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&strToken, &separators, true, false);
                if ( !strcmp("Silkroad", strToken.c_str()) )
                {
                    m_settings.strGameName.assign("Silkroad", 8);
                    m_settings.nGameType = 0;
                }
                if ( !strcmp("Silkroad_TestIn", strToken.c_str()) )
                {
                    m_settings.strGameName.assign("Silkroad_TestIn", 15);
                    m_settings.nGameType = 1;
                }
                if ( !strcmp("Silkroad_TestExt", strToken.c_str()) )
                {
                    m_settings.strGameName.assign("Silkroad_TestExt", 16);
                    m_settings.nGameType = 2;
                }
            }
            if ( IsTypeFileKey(strToken, "GameGuard") )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&m_settings.strGameGuard, &separators, true, false);
            }
            if ( IsTypeFileKey(strToken, "MarkFTPAddr") )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&m_settings.strMarkFtpAddr, &separators, true, false);
            }
            if ( IsTypeFileKey(strToken, "MarkFTPPath") )
            {
                pLine->SkipTo('"', true);
                pLine->ReadToken(&m_settings.strMarkFtpPath, &separators, true, false);
            }
        }
        free(pszText);   // operator new is malloc in this CRT
    }
#if defined(CLIENT_DEFAULT_LANGUAGE)
    // Not in the original: CLIENT_DEFAULT_LANGUAGE (targets.py, 4 = English by default). When
    // type.txt has no Language line or a name the table does not know (the stock vSRO "Vietnam"),
    // the original keeps the zero-initialised language 0 (Korean) and its flags, so text wraps
    // inside words (by12C). Here the table entry of that language applies instead. A known name
    // still wins, and the runtime language stays 5 (WinMain), so no packet changes.
    // See docs/hotfixes/client-language.md.
    if ( !bLanguageMatched )
    {
        for ( size_t i = 0; i < sizeof(kLanguageNames) / sizeof(kLanguageNames[0]); ++i )
        {
            if ( kLanguageNames[i].dwLanguage == CLIENT_DEFAULT_LANGUAGE )
                ApplyLanguage(m_settings, kLanguageNames[i]);
        }
    }
#endif

    // config\define.txt: <name> <value> lines into m_mapDefineValues; a value of 0 becomes 1 (the
    // original logs "%s Value 0 => 1" through a debug print that is empty in this client).
    if ( char* pszText = ReadPackTextFile(m_pMediaFM, "config\\define.txt", &dwSize) )
    {
        CStringLineReader reader(TRUE, TRUE);
        reader.Attach(pszText, dwSize);
        STRING_SEPARATORS separators;
        separators.Add('=', 1);
        separators.Add('"', 0);
        separators.Add(',', 0);
        separators.Add(' ', 0);
        separators.Add('\t', 0);
        while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            int nValue = pLine->ReadInt(NULL, true);
            if ( !nValue )
                nValue = 1;
            m_mapDefineValues[strToken] = nValue;
        }
        free(pszText);   // operator new is malloc in this CRT
    }

    // The first process; a CPSMission start forces the windowed layout and mode 1.
    m_settings.pStartProcessClass = g_RuntimeClassRegistry.FindClass(strStartProcess);
    if ( strStartProcess.compare(0, strStartProcess.size(), "CPSMission", 10) )
    {
        m_settings.bForceWindowed = 0;
    }
    else
    {
        m_settings.bForceWindowed = 1;
        m_settings.dwValue118 = 1;
    }

    // The registry key and the media path ("server_dep\<game of the mode>\", lower case).
    m_settings.strRegistryKey.assign("Software\\Joymax\\", 16);
    m_settings.strRegistryKey.append(m_settings.strGameName, 0, LString::npos);
    m_settings.strMediaPath.assign("server_dep\\", 11);
    if ( m_settings.dwValue118 == 1 )
        m_settings.strMediaPath.append("Silkroad_TestIn", 15);
    else if ( m_settings.dwValue118 == 6 )
        m_settings.strMediaPath.append("Silkroad_TestExt", 16);
    else
        m_settings.strMediaPath.append("Silkroad", 8);
    m_settings.strMediaPath.append("\\", 1);
    _strlwr_s(&m_settings.strMediaPath[0], m_settings.strMediaPath.size() + 1);

    // The option sets: the defaults, Setting\Exception.dat (the driver check flag), then
    // Setting\SROptionSet.dat (written with the defaults when it cannot be read).
    SDisplaySettings displaySettings;
    SGameOptions gameOptions;
    SAudioOptions audioOptions;
    audioOptions.anVolume[SAudioOptions::CHANNEL_MUSIC] = 30;
    audioOptions.anVolume[SAudioOptions::CHANNEL_EFFECT] = 50;
    audioOptions.anVolume[SAudioOptions::CHANNEL_ENVIRONMENT] = 50;
    audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC] = 0;
    audioOptions.abMute[SAudioOptions::CHANNEL_EFFECT] = 0;
    audioOptions.abMute[SAudioOptions::CHANNEL_ENVIRONMENT] = 0;

    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), "%s\\Setting\\Exception.dat", m_szProgramDir);
    HANDLE hException = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                    NULL);
    if ( hException != INVALID_HANDLE_VALUE )
    {
        DWORD dwVersion = 0;
        DWORD dwRead;
        ReadFile(hException, &dwVersion, sizeof(dwVersion), &dwRead, NULL);
        ReadFile(hException, &m_settings.bCheckGraphicDriver, 1, &dwRead, NULL);
        CloseHandle(hException);
    }

    char szOptionPath[512];
    StringCchPrintfA(szOptionPath, sizeof(szOptionPath), "%s\\Setting\\%s", m_szProgramDir, "SROptionSet.dat");
    DWORD adwHotkey[CLIENT_HOTKEY_COUNT];
    FillDefaultHotkeyVKs(adwHotkey, CLIENT_HOTKEY_COUNT);
    BYTE byOptionFlag = 0;
    if ( !LoadClientOptions(szOptionPath, &displaySettings, &audioOptions, &gameOptions, adwHotkey, &byOptionFlag) )
        SaveClientOptions(szOptionPath, &displaySettings, &audioOptions, &gameOptions, adwHotkey, byOptionFlag);

    // SilkCfg.dat asks once for its settings to replace the option sets: clear the request, write the
    // file back as version 3, then the resolution, presets, display configuration and sound switch go
    // into the option sets, which are applied and saved.
    if ( m_abSilkCfgOption[SILKCFG_APPLY_TO_OPTIONS] )
    {
        m_abSilkCfgOption[SILKCFG_APPLY_TO_OPTIONS] = 0;
        HANDLE hSilkCfgOut = CreateFileA(strSilkCfgPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                                         FILE_ATTRIBUTE_NORMAL, NULL);
        if ( hSilkCfgOut != INVALID_HANDLE_VALUE )
        {
            DWORD dwWritten;
            DWORD dwVersion = 3;
            WriteFile(hSilkCfgOut, &dwVersion, sizeof(dwVersion), &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_dw530, sizeof(m_dw530), &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_nRequestedWidth, sizeof(m_nRequestedWidth), &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_nRequestedHeight, sizeof(m_nRequestedHeight), &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_abSilkCfgOption[SILKCFG_QUALITY_PRESET], 1, &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_abSilkCfgOption[SILKCFG_OPTION21], 1, &dwWritten, NULL);
            BYTE byFlag = m_abSilkCfgOption[SILKCFG_APPLY_TO_OPTIONS] != 0;
            WriteFile(hSilkCfgOut, &byFlag, 1, &dwWritten, NULL);
            byFlag = m_abSilkCfgOption[SILKCFG_SOUND_ON] != 0;
            WriteFile(hSilkCfgOut, &byFlag, 1, &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_abSilkCfgOption[SILKCFG_OPTION_4], 1, &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_abSilkCfgOption[SILKCFG_QUALITY_PRESET2], 1, &dwWritten, NULL);
            WriteFile(hSilkCfgOut, &m_abSilkCfgOption[SILKCFG_DISPLAY_CONFIG], 1, &dwWritten, NULL);
            CloseHandle(hSilkCfgOut);
        }

        if ( m_abSilkCfgOption[SILKCFG_DISPLAY_CONFIG] == 1 )
            displaySettings.nSelected = 0;
        else if ( m_abSilkCfgOption[SILKCFG_DISPLAY_CONFIG] == 2 )
            displaySettings.nSelected = 1;
        for ( int nConfig = 0; nConfig < SDisplaySettings::CONFIG_COUNT; ++nConfig )
        {
            SDisplayConfig& config = displaySettings.aConfig[nConfig];
            config.nScreenHeight = m_nRequestedHeight;
            config.nScreenWidth = m_nRequestedWidth;
            BYTE byPreset = nConfig == 0 ? m_abSilkCfgOption[SILKCFG_QUALITY_PRESET]
                                         : m_abSilkCfgOption[SILKCFG_QUALITY_PRESET2];
            if ( byPreset <= SDisplayConfig::PRESET_3 )
            {
                config.ApplyPreset(byPreset);
                config.byPreset = byPreset;
            }
            config.byOption21 = m_abSilkCfgOption[SILKCFG_OPTION21];
        }
        BYTE bMute = m_abSilkCfgOption[SILKCFG_SOUND_ON] == 0;
        audioOptions.abMute[SAudioOptions::CHANNEL_MUSIC] = bMute;
        audioOptions.abMute[SAudioOptions::CHANNEL_EFFECT] = bMute;
        audioOptions.abMute[SAudioOptions::CHANNEL_ENVIRONMENT] = bMute;
        ApplyVideoOptions(&displaySettings);
        ApplyAudioOptions(&audioOptions);
        ApplyGameOptions(&gameOptions);
        StringCchPrintfA(szOptionPath, sizeof(szOptionPath), "%s\\Setting\\%s", m_szProgramDir, "SROptionSet.dat");
        SaveClientOptions(szOptionPath, &displaySettings, &audioOptions, &gameOptions, adwHotkey, byOptionFlag);
    }

    // A selected resolution below 800 x 600 becomes 1024 x 768; then the option sets are applied.
    SDisplayConfig& selectedConfig = displaySettings.GetSelectedConfig();
    if ( selectedConfig.nScreenWidth < 800 || selectedConfig.nScreenHeight < 600 )
    {
        selectedConfig.nScreenWidth = 1024;
        selectedConfig.nScreenHeight = 768;
    }
    ApplyVideoOptions(&displaySettings);
    ApplyAudioOptions(&audioOptions);
    ApplyGameOptions(&gameOptions);
}

// 0x83A330
int CheckFileExistsOrReportError(const char* pszPath, int nPackKind, IFileManager* pFM)
{
    if ( g_Game.m_settings.nGameType != 1 || g_Game.m_settings.dwValue118 == 1 )
        return 1;
    if ( !pFM )
    {
        switch ( nPackKind )
        {
        case 1:
            pFM = g_Game.m_pDataFM;
            break;
        case 2:
        case 4:
            pFM = g_Game.m_pParticlesFM;
            break;
        case 3:
        case 5:
            return 1;
        default:
            break;
        }
    }
    if ( pFM && pFM->Access(pszPath, 0) == 0 )     // slot 46: 0 when the file is there
        return 1;

    LString strText("File Not Find.\r\n\r\n");
    strText.append(pszPath);
    // (The original also traces "File(%s)" through the empty debug function 0x49D620.)
    MessageBoxA(NULL, strText.c_str(), "Error", MB_ICONERROR);
    return 0;
}

// 0x840670: the intro camera script *pstrIntroName, then every region of the intro's region list is
// loaded (with its neighbours) and the world prepares its area around (960, 0, 960).
static void LoadRegionResources(LString* pstrIntroName, IFileManager* pFM, BYTE byOption)
{
    g_Intro.LoadCameraScript(*pstrIntroName, pFM, (char)byOption);
    LSet<WORD>::Type& regions = g_Intro.GetRegions();
    for ( LSet<WORD>::Type::iterator it = regions.begin(); it != regions.end(); ++it )
    {
        WORD wRegionId = *it;
        g_pGWorld->LoadRegionWithNeighbours(wRegionId, true);
        D3DXVECTOR3 vCenter(960.0f, 0.0f, 960.0f);
        g_World.PrepareRegionArea(wRegionId, &vCenter);
    }
}

// 0x840A80: the structures of every siege fortress (the event zones of its REF_SIEGE_FORTRESS map
// object) are registered with the world: the model of stage 0 (else the object's own model) under
// the key zone id | (fortress id | 0x100) << 16, the stage-2 model under the same key | 0x80000000.
static void InitializeSiegeFortressObjects()
{
    LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
    for ( LMap<DWORD, SSiegeFortressRecord*>::Type::iterator itFortress = pFortresses->begin();
          itFortress != pFortresses->end(); ++itFortress )
    {
        SSiegeFortressRecord* pFortress = itFortress->second;
        DWORD dwFortressId = pFortress->dwID;

        const LWString strZoneName = g_GlobalDataManager.FindGameWorldByConfigValue(pFortress->strCodeName,
                                                                                  LWString(L"REF_SIEGE_FORTRESS"));
        if ( strZoneName.empty() && !BSAssertDialog(2860, kGameSourceFile, "SiegeFortress.txt") )
            __debugbreak();

        const LVector<SEventZoneRecord*>::Type zones = g_GlobalDataManager.CollectEventZonesByName(strZoneName);
        for ( size_t i = 0; i < zones.size(); ++i )
        {
            SEventZoneRecord* pZone = zones[i];
            SObjectDefinition* pObject = g_GlobalDataManager.FindObjectRecordByCodeName(pZone->astrText50[0]);
            if ( !pObject )
                continue;
            // The objects of type 1 / 2 / 5 / 6 are left out.
            if ( pObject->Bionic() && pObject->GetTID1() == 1 && pObject->GetTID2() == 2
                 && pObject->GetTID3() == 5 && pObject->GetTID4() == 6 )
                continue;

            DWORD dwKey = pZone->dwID | ((dwFortressId | 0x100) << 16);
            const SNavCallBack* pPlace = pZone->pZoneObject;
            // The zone object's position (m_fX, m_fY, m_fZ) and its rotation (m_fRadius of an object zone).
            const Vector3* pPosition = reinterpret_cast<const Vector3*>(&pPlace->m_fX);

            LString* pModel = FindStageModel(pObject->dwID, 0);
            LString* pStage2Model = FindStageModel(pObject->dwID, 2);
            if ( !pModel )
                pModel = &pObject->strModelFile;
            if ( !pModel->empty() )
                g_World.RegisterWorldObject(pModel->c_str(), pPlace->m_wRegionID, pPosition,
                                            pPlace->m_fRadius, dwKey);
            if ( pStage2Model && !pStage2Model->empty() )
                g_World.RegisterWorldObject(pStage2Model->c_str(), pPlace->m_wRegionID, pPosition,
                                            pPlace->m_fRadius, dwKey | 0x80000000);
        }
    }
}

// 0x844CD0
char CGame::LoadGameData()
{
    // The two distance indexes get their node arenas.
    g_distanceToPlayerIndex.Create(kDistanceIndexNodes);
    g_distanceToCameraIndex.Create(kDistanceIndexNodes);

    // The map information and the navigation data of Data.pk2.
    g_World.LoadMapInfo();                // slot 39
    g_pRegionManager->Load(m_pDataFM, m_szProgramDir, 0, 0);     // slot 1
    g_pRegionManager->ActivateMeshes(0);                         // slot 26

    // The data tables of Media.pk2, with the indexes built after the skills and the objects.
    const LString& strMediaPath = m_settings.strMediaPath;
    char szPath[512];
    LoadDataTables(m_pMediaFM, strMediaPath, kSkillTables);
    g_GlobalDataManager.BuildSkillAndMasteryIndexes();
    LoadDataTables(m_pMediaFM, strMediaPath, kObjectTables);
    g_GlobalDataManager.BuildSpecialItemIndex();
    LoadDataTables(m_pMediaFM, strMediaPath, kTeleportTables);
    sprintf_s(szPath, sizeof(szPath), "%stextdata\\worldmap_instanceinfo.txt", strMediaPath.c_str());
    if ( !m_pMediaFM->Access(szPath, 0) )
        g_GlobalDataManager.LoadData(m_pMediaFM, szPath, 71, FALSE);
    LoadDataTables(m_pMediaFM, strMediaPath, kShopTables);
    sprintf_s(szPath, sizeof(szPath), "%stextdata\\messagetipdata.txt", strMediaPath.c_str());
    g_GlobalDataManager.LoadMessageTipData(m_pMediaFM, szPath, 22);
    LoadDataTables(m_pMediaFM, strMediaPath, kQuestTables);

    // The name filter of the language, and silk.dat.
    m_pStringCheck = new CStringCheck((int)m_settings.dwLanguage);
    sprintf_s(szPath, sizeof(szPath), "%stextdata\\abusefilter.txt", strMediaPath.c_str());
    m_pStringCheck->LoadFromFile(szPath, m_pMediaFM);
    sprintf_s(szPath, sizeof(szPath), "silk.dat");
    g_GlobalDataManager.LoadBinaryData(m_pMediaFM, szPath);

    LoadDataTables(m_pMediaFM, strMediaPath, kWorldTables);

    // The item option tables, the region codes and the sound tables.
    g_GlobalEffectManager.LoadItemOptionAndTypeNumberTables();
    g_GlobalEffectManager.LoadItemOptionVariantTable("resinfo\\itemrare.txt");
    g_GlobalEffectManager.LoadItemOptionVariantTable("resinfo\\itemoptionefp.txt");
    LoadRegionCodes();
    m_pSoundBody->LoadSoundTables();   // slot 8

    sprintf_s(szPath, sizeof(szPath), "%stextdata\\force_addobject.txt", strMediaPath.c_str());
    g_GlobalDataManager.LoadData(m_pMediaFM, szPath, 61, FALSE);

    // The world objects, the skill effects and the character visual changes.
    g_GlobalDataManager.CreateRegisteredWorldObjects();
    InitializeSiegeFortressObjects();
    g_GlobalEffectManager.LoadSkillEffectTables();
    g_charVisualChangeData.LoadData();

    // The entity manager and the world loader are made through their runtime-class factories
    // (call [0xEEF6A8] / call [0x110AFD8]: the pfnCreateObject fields of the two records); the
    // constructors publish g_pEntityManager and g_pGWorld.
    g_CEntityManagerClientRuntimeClass.pfnCreateObject();
    g_pEntityManager->ResetEntityMaps(30000);                                    // slot 7
    g_CGWorldRuntimeClass.pfnCreateObject();
    g_pGWorld->Initialize(0);                                                    // slot 7
    g_World.SetRenderPhaseCallback(UiRenderStateCallback);   // slot 40

    InitializeEventRefObjIds();
    ClearWorldObjects();
    LoadRegionResources(&m_settings.strIntroName, m_pMediaFM, m_gameOptions.byOption0A);

    // The interface resource: the media pack, the language, the screen size of the selected display
    // configuration and the interface font.
    const SDisplayConfig* pConfig = GetCurrentDisplayConfig();
    SIZE screenSize;
    screenSize.cx = pConfig->nScreenWidth;
    screenSize.cy = pConfig->nScreenHeight;
    LString strFontFace = WideToLString(*g_TextStringManager.GetText(L"UIC_STT_FONTNAME"));
    BYTE byLanguage = (BYTE)m_settings.dwLanguage;
    // (The original passes the media pack through the inlined accessor 0x4F9C70.)
    g_NInterfaceResource.Initialize(reinterpret_cast<DWORD_PTR>(m_pMediaFM), byLanguage, byLanguage, 0, &screenSize,
                                    strFontFace.c_str());
    return 1;
}

// 0x8371D0
void CGame::ClearWorldObjects()
{
    if ( g_pEntityManager && g_pEntityManager->m_mapActive.size()
         && !BSAssertDialog(1827, kGameSourceFile, "CObjChild::m_pGfxEttManager->GetUsedIDNum() == 0") )
        __debugbreak();
    g_GlobalDataManager.ClearReferenceObjects();
}

// 0x8354C0
void SetViewportAndNotifyGlobalWindows(const D3DDISPLAYMODE* pMode)
{
    g_pCamera->m_d3dSettings.Fullscreen_DisplayMode = *pMode;
    UINT nWidth = pMode->Width;
    UINT nHeight = pMode->Height;
    g_pCamera->SetResolution(nWidth, nHeight);   // slot 20
    // CGInterface is a CIFWnd: its CGWnd slot 21 takes the new extent.
    if ( g_pCGInterface )
        g_pCGInterface->SetExtentAlias((int)nWidth, (int)nHeight);
}

// 0x841F30
void DrawScreenLine(int x1, int y1, int x2, int y2, DWORD dwColor, float fZ)
{
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    const SScreenLineVertex aVertex[2] =
    {
        { (float)x1, (float)y1, fZ, 0.1f },
        { (float)x2, (float)y2, fZ, 0.1f },
    };
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_LINELIST, 1, aVertex, sizeof(SScreenLineVertex));
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}

// 0x8408C0
void PrepareOverlayRenderState()
{
    IObjRenderer* pRenderer = g_GlobalObj.m_pRenderer;   // 0xBBDA90
    pRenderer->UpdateVisibilityChecks(g_dwElapsedTime);       // slot 19
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);

    D3DMATERIAL9 material;
    memset(&material, 0, sizeof(material));
    material.Emissive.r = 1.0f;
    material.Emissive.g = 1.0f;
    material.Emissive.b = 1.0f;
    g_RStateMgr.m_pDevice->SetMaterial(&material);
}

// 0xB3EB30
int BindInstanceGuardPort()
{
    WSADATA wsaData;
    if ( WSAStartup(MAKEWORD(2, 2), &wsaData) )
        return 0;
    SOCKET hSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if ( hSocket == INVALID_SOCKET )
    {
        WSACleanup();
        return 0;
    }
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(15779);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if ( bind(hSocket, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR )
    {
        closesocket(hSocket);
        WSACleanup();
        return 0;
    }
    return 1;   // the socket stays open for the process lifetime
}

// 0x8449F0
int InitializeGatewayConnection()
{
    ClientNetString strGateway(g_Game.m_settings.strGatewayAddress.c_str());
    BSDebugOutput("GateWay : %s", g_Game.m_settings.strGatewayAddress.c_str());

    GatewayAddrMap mapGateways;
    GatewayAddrMap::mapped_type& gateway = mapGateways[0];
    gateway.first = 0;
    gateway.second.assign(strGateway, 0, ClientNetString::npos);

    // The original tested the result and showed "Silkroad is already running." ("\xbd\xc7\xc5\xa9
    // \xb7\xce\xb5\xe5\xb0\xa1 \xc0\xcc\xb9\xcc \xbd\xc7\xc7\xe0 \xc1\xdf \xc0\xd4\xb4\xcf\xb4\xd9.", CP949)
    // on failure; the shipped exe jumps over that test, so the result is ignored.
    BindInstanceGuardPort();

    BYTE byGatewayId;
    BYTE byResult = g_pClientNet->Start(2, (DWORD)(DWORD_PTR)g_Game.GetHWnd(), (BYTE)g_Game.m_settings.dwValue118,
                                        "SR_Client", g_Game.m_settings.dwClientVersion, &mapGateways,
                                        &byGatewayId, g_Game.m_settings.wGatewayPort, g_Game.m_szProgramDir,
                                        0, 1);
    if ( byResult )
    {
        // "\xc1\xa2\xbc\xd3 \xbd\xc7\xc6\xd0(%d)" (CP949: connection failed (%d)).
        char szText[256];
        sprintf_s(szText, sizeof(szText), "\xc1\xa2\xbc\xd3 \xbd\xc7\xc6\xd0(%d)", byResult);
        MessageBoxA(NULL, szText, "Error", MB_OK);
        return 0;
    }
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot4();
    return 1;
}

// ---------------------------------------------------------------------------------------------------
// The control binder of the world (SWorld::SetControlBinder) and the define.txt lookup

namespace
{
    // 0x00EE75F8: the world objects placed with a binding key (SBoundControl.h).
    typedef LList<SBoundControl>::Type BoundControlList;
    BoundControlList g_listBoundControls;
}

// 0x4FEA50
SBoundModelSlot* FindBoundControl(DWORD dwKey)
{
    for (BoundControlList::iterator it = g_listBoundControls.begin(); it != g_listBoundControls.end(); ++it)
    {
        if (it->dwKey == dwKey)
            return it->pSlot;
    }
    return NULL;
}

// 0x4FF8C0
int BindControl(int nMode, DWORD dwKey, CCompoundObj** ppModel)
{
    // The world passes &object.pResource, which is followed by the object's animation flag.
    SBoundModelSlot* pSlot = reinterpret_cast<SBoundModelSlot*>(ppModel);
    if (nMode == 0)
    {
        SBoundControl entry;
        entry.dwKey = dwKey;
        entry.pSlot = pSlot;
        g_listBoundControls.push_back(entry);

        const bool bSecondSide = (dwKey >> 31) != 0;
        const DWORD dwKind = (dwKey & 0x7FFFFFFF) >> 24;
        if (dwKind == 0)
        {
            // A guild flag: the model shows the guild's emblem (side 0), its union's (side 1), or
            // (side 2) both.
            if (!g_pCGInterface)
                return 0;
            const WORD wGuildId = (WORD)dwKey;
            const BYTE bySide = (BYTE)((dwKey >> 16) & 0xF);
            // The slot takes the emblem texture object as a DWORD argument (value of slot 65, unported semantics).
            if (bySide == 0 || bySide == 1)
            {
                pSlot->pModel->QueryGeometryTransform(1, 0, 0, reinterpret_cast<DWORD_PTR>(g_pCGInterface->GetGuildEmblem(bySide, wGuildId)));
            }
            else if (bySide == 2)
            {
                pSlot->pModel->QueryGeometryTransform(1, 0, 0, reinterpret_cast<DWORD_PTR>(g_pCGInterface->GetGuildEmblem(0, wGuildId)));
                pSlot->pModel->QueryGeometryTransform(1, 0, 1, reinterpret_cast<DWORD_PTR>(g_pCGInterface->GetGuildEmblem(1, wGuildId)));
            }
        }
        else if (dwKind == 1)
        {
            // A fortress structure gate: the side whose state the structure record selects (wValue20
            // bit 0; bit 1: animation 61) starts its open animation.
            // The original pushes the key's low word; FindStructure takes the zone id byte.
            SStructNameRecord* pRecord = g_GlobalDataManager.FindStructure((BYTE)dwKey);
            if (bSecondSide == ((pRecord->wValue20 & 1) != 0))
            {
                pSlot->bAnimating = 1;
                PlayModelAnimation(pSlot->pModel, g_aAnimationSetNames[ANIMSET_DEFAULT], (pRecord->wValue20 & 2) ? 61 : 0, 0, 200, 0,
                                   1.0f, 1.0f);
            }
            else
            {
                pSlot->bAnimating = 0;
            }
        }
        return 0;
    }

    if (nMode == 1)
    {
        for (BoundControlList::iterator it = g_listBoundControls.begin(); it != g_listBoundControls.end(); ++it)
        {
            if (it->pSlot == pSlot)
            {
                g_listBoundControls.erase(it);
                break;
            }
        }
    }
    return 0;
}

// 0x4FEA80
void NotifyBoundControls(DWORD dwGuildId, CFTPRuntimeTexture* pGuildEmblem, CFTPRuntimeTexture* pUnionEmblem)
{
    for (BoundControlList::iterator it = g_listBoundControls.begin(); it != g_listBoundControls.end(); ++it)
    {
        const DWORD dwKey = it->dwKey;
        // Only the guild flags (kind 0, first side) bound to this guild.
        if ((dwKey & 0xFF000000) != 0 || (WORD)dwKey != dwGuildId || !g_pCGInterface)
            continue;

        const BYTE bySide = (BYTE)((dwKey >> 16) & 0xF);
        ICompoundObj* pModel = it->pSlot->pModel;
        if ((dwKey & 0xF0000) != 0)
        {
            if (bySide == 1)
            {
                pModel->QueryGeometryTransform(1, 0, 0, reinterpret_cast<DWORD_PTR>(pUnionEmblem));
            }
            else if (bySide == 2)
            {
                pModel->QueryGeometryTransform(1, 0, 0, reinterpret_cast<DWORD_PTR>(pGuildEmblem));
                pModel->QueryGeometryTransform(1, 0, 1, reinterpret_cast<DWORD_PTR>(pUnionEmblem));
            }
        }
        else
        {
            pModel->QueryGeometryTransform(1, 0, 0, reinterpret_cast<DWORD_PTR>(pGuildEmblem));
        }
    }
}

// 0x4FFC50
int RenderModelPreview(CIFWnd* pOwner, CGWnd* pFrame, ICompoundObj* pModel, const RECT* pInset,
                       BOOL bLookAtOrigin)
{
    if ( !pOwner || !pFrame || !pModel )
        return 0;

    // The frame's rect {x, y, cx, cy} inset by the four margins; drawn only inside the screen.
    RECT rcArea;
    pFrame->GetRect(&rcArea);
    RECT rcPreview;
    rcPreview.left   = rcArea.left + pInset->left;
    rcPreview.top    = rcArea.top + pInset->top;
    rcPreview.right  = rcArea.right - pInset->right;
    rcPreview.bottom = rcArea.bottom - pInset->bottom;
    if ( rcPreview.left < 0 || g_fBackBufferWidth < (float)(rcPreview.left + rcPreview.right)
         || rcPreview.top < 0 || g_fBackBufferHeight < (float)(rcPreview.top + rcPreview.bottom) )
        return 0;

    // A grey directional light along +z.
    D3DLIGHT9 light;
    memset(&light, 0, sizeof(light));
    light.Type       = D3DLIGHT_DIRECTIONAL;
    light.Diffuse.r  = 0.7f;
    light.Diffuse.g  = 0.7f;
    light.Diffuse.b  = 0.7f;
    light.Specular.r = 1.0f;
    light.Specular.g = 1.0f;
    light.Specular.b = 1.0f;
    light.Ambient.r  = 0.3f;
    light.Ambient.g  = 0.3f;
    light.Ambient.b  = 0.3f;
    const D3DXVECTOR3 vLight(0.0f, 0.0f, 1.0f);
    D3DXVECTOR3 vDirection;
    D3DXVec3Normalize(&vDirection, &vLight);   // 0x4FA840
    light.Direction = vDirection;
    light.Range     = 10000.0f;

    pOwner->SetClippedViewport(&rcPreview);
    g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.m_pDevice->SetLight(0, &light);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);

    // A 30 degree camera 40 units in front of the look-at point.
    SGFXCamera camera;
    camera.vLookAt     = D3DXVECTOR3(0.0f, bLookAtOrigin ? 0.0f : 9.0f, 0.0f);
    camera.fPitch      = 0.0f;
    camera.fYaw        = 0.0f;
    camera.fRoll       = 0.0f;
    camera.fDistance   = 40.0f;
    camera.fFovDegrees = 30.0f;
    camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&camera);
    g_GlobalObj.SetViewProjectionMatrices(&camera.matView, &camera.matProj);

    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    g_GlobalObj.GetRenderer()->QueueRenderItem(pModel, NULL);
    g_GlobalObj.GetRenderer()->ResetAlphaTestState();
    g_GlobalObj.GetRenderer()->RenderQueue();
    g_GlobalObj.GetRenderer()->ResetQueue();
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    pOwner->RestoreFullViewport();
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    return 1;
}

// 0x5004A0
int GetDefineValue(const char* pszName)
{
    LHashMap<LString, int>::Type::iterator it = g_Game.m_mapDefineValues.find(LString(pszName));
    if (it == g_Game.m_mapDefineValues.end())
        return 0;
    return it->second;
}
