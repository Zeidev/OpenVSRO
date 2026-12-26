#pragma once

#include <windows.h>
#include <stddef.h>                 // offsetof
#include <time.h>                   // struct tm, __time32_t
#include <d3d9.h>                   // IDirect3DTexture9
#include "BSLib/PoolStl.h"          // LHashMap / LString / LWString
#include "CGFXMainFrame.h"
#include "ClientMsg.h"
#include "CTextureLoadingManager.h"
#include "CTextureCache.h"
#include "SGameOptions.h"
#include "SSentOpcode.h"
#include "SDisplaySettings.h"
#include "SClientSettings.h"
#include "SAudioOptions.h"
#include "SimpleTimer.h"

class IFileManager;
class CGWnd;
class CIFWnd;
class ICompoundObj;
class CGFontTexture;
class CGEffSoundBody;
class CStringCheck;
class CMsgStreamBuffer;
class CCompoundObj;
class CFTPRuntimeTexture;
class IDxSound;

// CGame (RTTI .?AVCGame@@, primary vftable 0xDD3F4C, 18 slots; secondary vftable 0xDD3F44 for the
// CMsgHandler sub-object at +0x20; sizeof 0x960 -- the factory CreateObject 0x8495E0 allocates 2400
// bytes). Base CGFXMainFrame (+0, 0x490). Source Silkroad\Client\client\Game.cpp. The application of
// the client: the one instance is the static object g_Game (0x00EECE80, constructed by a static
// initializer, destroyed at exit); g_pMainFrame points at it. It owns the pack-file managers, the
// options (game, display, client settings), the network message pump (CClientMsg), the two texture
// caches, the background texture loader, the debug console window, the region names and the server
// clock.
//
// Vtable (slot: address name), [inherited CGFXMainFrame / CObjChild]:
//   0 0x848F00 GetClassMetadataAddress   1 0x848F10 GetClassMetadataValue   2 0x849650 ~CGame (body 0x848F20)
//  [3 0xB924F0  4 0x46FDA0]              5 0x836760 OnTimer                [6 0x46FD80]
//   7 0x841A60 Initialize (index InitializeGame)    8 0x844180 Shutdown (index ShutdownGame)
//  [9 0xBA4020 ProcessFrame]            10 0x834FA0 SetNextProcess (index StopGame)
//  11 0x8432D0 UpdateProcess (index UpdateGame)
//  [12 0xBA5690 RenderProcess  13 0xBA4450 ProcessInputEvents  14 0xBA3C10 AssertNotDrawing]
//  15 0x842B60 OnGraphicsMessage (index OnRenderEvent)   16 0x835480 OnInputEvent (index OnQueuedCommand)
//  17 0x840730 ReapplyDisplayOptions
// Secondary (CMsgHandler) slot 0: 0xBA5800 CGFXMainFrame::HandleMessage (inherited).
class CGame : public CGFXMainFrame
{
public:
    enum
    {
        LOADER_PACK_COUNT   = 5,      // m_apLoaderPackFM
        TIMER_CONNECTION    = 1,      // OnTimer: the connection check
        CMD_ADVANCE_MUSIC   = 0x1000  // OnInputEvent: the queued command message
    };

    // m_adwEventRefObjId: the reference object ids InitializeEventRefObjIds looks up by code name.
    enum
    {
        EVENT_REF_MANGNYANG     = 0,  // MOB_CH_MANGNYANG
        EVENT_REF_KISAENG       = 1,  // NPC_CH_EVENT_KISAENG1
        EVENT_REF_AUTOMOB_ITEM  = 2,  // ITEM_ETC_AUTOMOB (also published in g_dwAutoMobItemRefObjId)
        EVENT_REF_AUTOMOB       = 3,  // MOB_AUTOMOB
        EVENT_REF_COUNT         = 4
    };

    // m_abSilkCfgOption: the option bytes of <program dir>SilkCfg.dat (written by the launcher's
    // option dialog; LoadStartupOptions reads them after m_dw530 and the requested resolution).
    enum
    {
        SILKCFG_QUALITY_PRESET      = 0,  // the quality preset of display configuration 0 (0..3)
        SILKCFG_OPTION21            = 1,  // SDisplayConfig::byOption21 of both configurations
        SILKCFG_APPLY_TO_OPTIONS    = 2,  // nonzero: hand the file's settings to SROptionSet.dat once
        SILKCFG_SOUND_ON            = 3,  // 0: every sound channel is muted
        SILKCFG_OPTION_4            = 4,  // read and written back only
        SILKCFG_QUALITY_PRESET2     = 5,  // the quality preset of display configuration 1 (version 3)
        SILKCFG_DISPLAY_CONFIG      = 6,  // 1: select configuration 0, 2: configuration 1 (version 3)
        SILKCFG_OPTION_COUNT        = 7
    };

public:
    // slot 0 (0x848F00): return the CGame runtime-class record (0x00EED7E0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x848F10): return the record's +0x0C dword (0x00EED7EC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x848F20 (scalar deleting thunk 0x849650): delete the string
    // checker, hide the window, shut the async loaders down, then the member destructors.
    virtual ~CGame();
    // slot 5 (0x836760): timer TIMER_CONNECTION fires once: when the network interface reports no
    // connection, the current screen shows its quit dialog.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 7 (0x841A60): start-up after the window exists: IME off, settings files writable, audio,
    // the video object (CGFXVideo3d), the old-driver warning, the font texture, the first process and
    // the console window. 1.
    virtual char Initialize(int nParam);
    // slot 8 (0x844180): release everything the start-up created (data managers, audio, pack files,
    // entity manager, font texture, the video object). 1.
    virtual char Shutdown();
    // slot 10 (0x834FA0): stop the message pump (m_bPumpMessages), then the base switch.
    virtual void SetNextProcess(SGWndRuntimeClass* pClass);
    // slot 11 (0x8432D0): network queue, message pump, console, the base update, the debug statistics,
    // the message hooker, then the server clock. 1.
    virtual char UpdateProcess();
    // slot 15 (0x842B60): the device / render events (0x800..0x808), then forward the message to the
    // current process (slot 17). 1.
    virtual char OnGraphicsMessage(SGFXMessage* pMsg);
    // slot 16 (0x835480): the queued command CMD_ADVANCE_MUSIC (consumed: its message is zeroed) goes
    // to the sound body (slot 25) with the lParam. 1.
    virtual int OnInputEvent(MSG* pMsg);
    // slot 17 (0x840730): re-select the display mode, toggle the video object's mode, apply the video
    // options. 1.
    virtual char ReapplyDisplayOptions(int nParam);

public:
    // 0x848BE0: the members, the request/acknowledge opcode maps from s_aRequestAckTable, and the
    // defaults; deletes "c:\log.txt".
    CGame();
    // 0x8495E0: factory create entry: MemCacheAlloc(0x960) + ctor; NULL when the allocation fails.
    static CGame* CreateObject();
    // 0x834B80: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGame* pObject);

    // 0x849110 (WinMain, before the window exists): sound body, settings time check, program path,
    // GFXFileManager.dll, the crash filter, the pack files, the world's file managers and callbacks,
    // the memory DC, the start-up options, the six text tables and the five interface fonts. 1.
    char Startup();
    // 0x840E90: windowed layout (forced or chosen): caption style, client size of the selected display
    // configuration centred on the screen, video resolution; else the fullscreen path through
    // ReapplyDisplayOptions(1) and a style without caption/border bits.
    void ApplyWindowMode();
    // 0x842AF0 (index ClearMessageNames): empty the region-name table. 1.
    char ClearRegionNames();
    // 0x834FB0: on cards with at most two texture stages clear option 6 of the selected display
    // configuration and pass it to the render context.
    void ResetSelectedVideoFlag();
    // 0x834EF0: take the next slice of the pending server-time correction (0.8 of the last frame step).
    void ConsumeTimeCorrection();

    // Texture-cache callbacks (CTextureCache::m_pfnLoad / m_pfnRelease; the index lists them as free).
    // 0x8353E0 / 0x835430: load strName from the media / particle pack; true when it loaded.
    bool LoadMediaTexture(const LString& strName, IDirect3DTexture9** ppTexture);
    bool LoadParticleTexture(const LString& strName, IDirect3DTexture9** ppTexture);
    // 0x835410 / 0x835460: release a non-null texture.
    void ReleaseMediaTexture(IDirect3DTexture9* pTexture);
    void ReleaseParticleTexture(IDirect3DTexture9* pTexture);

    // 0x83A7A0 (index lib:crt): open Media / Map / Data / Music / Particles.pk2 of the program
    // directory (key "169841"; a failure ends the client with "Pack File Open Faile ..."), load the
    // define strings of Media.pk2, configure the packs and set their root directories, then open a
    // second Data / Map / Media / Particles.pk2 for the background texture loader.
    void OpenPackFiles();
    // 0x842FF0: poll the network, then handle the received messages while the pump runs: 0xFFB arms
    // the connection timer and stops, 0x2113 answers the anti-cheat challenge, 0x2110 is skipped,
    // the rest goes to the current screen's handlers; a message not read to the end is asserted. 1.
    char PumpClientMessages();
    // 0x840760 (GFXMSG_RENDER_3D): clear the draw counters, apply the game camera, publish its view
    // direction to the render context, set the 3D render / texture-stage / sampler states.
    void PrepareSceneRendering();
    // 0x8423D0 (GFXMSG_POST_RENDER): the debug console, the dragged window at the cursor, the overlay
    // render states, the debug information lines (m_bShowDebugInfo), then the game camera again.
    void RenderOverlay();
    // 0x83F4A0: of the adapters' 24 / 32-bit display modes of at least 800 x 600 (refresh 0 or 60 and
    // up) take the one of the selected configuration's resolution, else the nearest one (written back
    // to the configuration), and make it the fullscreen mode.
    void SelectSupportedDisplayMode();
    // 0x835000: copy pSettings (a changed byUnknown0F of the selected configuration refreshes the
    // player models first), pass the selected quality levels to the world options and reset video
    // option 6 on two-stage cards.
    void ApplyVideoOptions(const SDisplaySettings* pSettings);
    // 0x835280: copy pOptions and, with a sound manager, set the three channel volumes.
    void ApplyAudioOptions(const SAudioOptions* pOptions);
    // 0x835250 (index lib:crt): copy pOptions.
    void ApplyGameOptions(const SGameOptions* pOptions);
    // 0x83B070 (index InitializeAutoMobReferenceIds; called by LoadGameData): the reference object ids
    // of the EVENT_REF_* code names (an id stays as it was when its name is not found); publishes the
    // automob item's.
    void InitializeEventRefObjIds();
    // 0x834F80 (inlined accessor): the id of EVENT_REF_* nIndex, 0 out of range.
    DWORD GetEventRefObjId(unsigned int nIndex) const
    {
        return nIndex < EVENT_REF_COUNT ? m_adwEventRefObjId[nIndex] : 0;
    }
    // 0x844310 (called by LoadGameData): fill m_mapRegionNames from <strMediaPath>textdata\regioncode.txt of
    // Media.pk2: tab-separated lines "<enabled> <code> <name>"; enabled lines whose name is not "xxx"
    // are kept (the first entry of a code wins).
    void LoadRegionCodes();
    // 0x842A00 (index FindMessageName): the name of region code wCode; an empty string when unknown.
    const LWString& GetRegionName(WORD wCode);

    // The server clock. The server sends its date (SetServerTimeBase); the clock keeps the time of the
    // week in ms (m_dwServerWeekTime) and advances it with the game clock m_timer (UpdateProcess).
    // 0x834BF0: the date of the clock base (seconds .. weekday of *pTime; day of year and DST 0).
    void SetServerTimeBase(const struct tm* pTime);
    // 0x834C70: the clock base advanced by the game clock's total time, normalized by mktime into
    // *pOut; returns that mktime.
    __time32_t GetCurrentServerTime(struct tm* pOut);
    // 0x834D40: GetCurrentServerTime as a time value.
    __time32_t GetCurrentServerTimeT();
    // 0x834DF0: restart the clock at the base date: the week time of its weekday / hour / minute /
    // second, its time value, and the game clock reset.
    void ResetServerTimeBase();
    // 0x834E60: a new base date of the same clock: advance the week time by the seconds since the old
    // base (a date before it restarts the clock first) and correct the drift against the running clock
    // smoothly (ConsumeTimeCorrection) unless it exceeds 2 s; the game clock is reset.
    void UpdateServerTimeDrift();
    // 0x834D80 (inlined accessor): a base date was set.
    bool HasServerTimeBase() const { return m_tmServerBase.tm_year != 0; }
    // 0x834D90 (inlined accessor): the server time of the week in seconds.
    float GetServerTimeSeconds() const { return m_fServerTime; }

    // 0x8469C0 (index lib:crt; Startup): the start-up options. The command line ("/<mode> <division>
    // <gateway>"), the client version (sv.t of Media.pk2, Blowfish), the gateway address of the chosen
    // division / gateway (divisioninfo.txt; a missing file ends the function), the gateway port
    // (gateport.txt), config\option.txt (account id, start character / weapon, intro, title music),
    // SilkCfg.dat (requested resolution and the m_abSilkCfgOption bytes), type.txt (language, game
    // type, GameGuard, mark FTP), config\define.txt (m_mapDefineValues), the first process, the
    // registry key and media path, Setting\Exception.dat and Setting\SROptionSet.dat; then the
    // display / audio / game options are applied.
    void LoadStartupOptions();
    // 0x844CD0 (CPSVersionCheck, after the version check; CPSQuickStart): the distance indexes, the
    // navigation data, every data table of Media.pk2 (CGlobalDataManager), the name filter, the item
    // and effect tables, the region codes, the sound tables, the world objects, the reference object
    // ids, the intro and the interface resource. 1.
    char LoadGameData();
    // 0x8371D0 (index ClearWorldObjects; thunk 0x837210): assert that no entity id is in use, then
    // clear the data manager's reference objects.
    void ClearWorldObjects();

public:
    DWORD                         m_bPumpMessages;          // +0x490 Initialize sets 1; SetNextProcess clears it
    CGFontTexture*                m_pFontTexture;           // +0x494 owned (Shutdown deletes it)
    CClientMsg                    m_clientMsg;              // +0x498 the received / sent message streams
    IDxSound*                     m_pAudioDevice;           // +0x4C0 from the resource manager (released by Shutdown)
    IFileManager*                 m_pMediaFM;               // +0x4C4 Media.pk2 (global 0x00EED344)
    IFileManager*                 m_pMapFM;                 // +0x4C8 Map.pk2
    IFileManager*                 m_pDataFM;                // +0x4CC Data.pk2 (global 0x00EED34C)
    IFileManager*                 m_pDataExtFM;             // +0x4D0 an optional second data pack (NULL by default)
    IFileManager*                 m_pMusicFM;               // +0x4D4 Music.pk2
    IFileManager*                 m_pParticlesFM;           // +0x4D8 Particles.pk2
    IFileManager*                 m_apLoaderPackFM[LOADER_PACK_COUNT];    // +0x4DC the texture loader's own Data /
                                                                          //        Map / Media / - / Particles.pk2
    CGEffSoundBody*               m_pSoundBody;             // +0x4F0 the sound body (Startup)
    CGWnd*                        m_pConsole;               // +0x4F4 the debug console (CIFConsole, Initialize)
    DWORD                         m_adwEventRefObjId[EVENT_REF_COUNT];    // +0x4F8 InitializeEventRefObjIds
    LHashMap<DWORD, DWORD>::Type  m_mapOpcodeCounts;        // +0x508 (16-byte nodes; no reader in part B1)
    DWORD                         m_dw530;                  // +0x530 1; SilkCfg.dat (read and written back only)
    int                           m_nRequestedWidth;        // +0x534 1024; SilkCfg.dat resolution
    int                           m_nRequestedHeight;       // +0x538 768
    BYTE                          m_abSilkCfgOption[SILKCFG_OPTION_COUNT];  // +0x53C SilkCfg.dat: 2, 2, 0, 1, 0, 2, 1
    SGameOptions                  m_gameOptions;            // +0x543 (global 0x00EED3C3)
    SAudioOptions                 m_audioOptions;           // +0x560 30 / 50 / 50, none muted
    SDisplaySettings              m_displaySettings;        // +0x570
    CTextureLoadingManager        m_textureLoading;         // +0x5CC the background texture loader
    DWORD                         m_dw634;                  // +0x634
    LHashMap<WORD, LWString>::Type  m_mapRegionNames;       // +0x638 region code -> name (LoadRegionCodes)
    LHashMap<LString, int>::Type  m_mapDefineValues;        // +0x660 config\define.txt: name -> value (0 read as 1)
    CTextureCache                 m_mediaTextures;          // +0x688 textures of Media.pk2
    CTextureCache                 m_particleTextures;       // +0x6C0 textures of Particles.pk2
    SClientSettings               m_settings;               // +0x6F8 (global 0x00EED578)
    CStringCheck*                 m_pStringCheck;           // +0x8E8 the abuse filter (part B loads it; the dtor deletes it)
    CSimpleTimer                  m_timer;                  // +0x8EC the smoothed game clock
    DWORD                         m_dwServerWeekTime;       // +0x918 server time of the week in ms (-1: none yet)
    DWORD                         m_dwServerTime;           // +0x91C week time + correction + game clock (ms)
    DWORD                         m_dwCorrectionStep;       // +0x920 the slice ConsumeTimeCorrection took
    DWORD                         m_dwCorrectionPending;    // +0x924 correction still to apply (ms)
    int                           m_nCorrection;            // +0x928 the slice applied this frame (signed)
    float                         m_fServerTime;            // +0x92C m_dwServerTime in seconds
    BYTE                          m_bServerTimeValid;       // +0x930 1: UpdateProcess advances the server clock
    BYTE                          m_by931;                  // +0x931
    BYTE                          m_bCorrectionBackward;    // +0x932 1: the correction is subtracted
    BYTE                          m_byReserved933;          // +0x933
    struct tm                     m_tmServerBase;           // +0x934 server date of the clock base
    __time32_t                    m_tServerBase;            // +0x958 _mktime32 of m_tmServerBase
    DWORD                         m_dwReserved95C;          // +0x95C
};

C_ASSERT(sizeof(CGame) == 0x960);
C_ASSERT(offsetof(CGame, m_bPumpMessages)       == 0x490);
C_ASSERT(offsetof(CGame, m_pFontTexture)        == 0x494);
C_ASSERT(offsetof(CGame, m_clientMsg)           == 0x498);
C_ASSERT(offsetof(CGame, m_pAudioDevice)        == 0x4C0);
C_ASSERT(offsetof(CGame, m_pMediaFM)            == 0x4C4);
C_ASSERT(offsetof(CGame, m_pDataFM)             == 0x4CC);
C_ASSERT(offsetof(CGame, m_pParticlesFM)        == 0x4D8);
C_ASSERT(offsetof(CGame, m_apLoaderPackFM)      == 0x4DC);
C_ASSERT(offsetof(CGame, m_pSoundBody)          == 0x4F0);
C_ASSERT(offsetof(CGame, m_pConsole)            == 0x4F4);
C_ASSERT(offsetof(CGame, m_adwEventRefObjId)    == 0x4F8);
C_ASSERT(offsetof(CGame, m_mapOpcodeCounts)     == 0x508);
C_ASSERT(offsetof(CGame, m_dw530)               == 0x530);
C_ASSERT(offsetof(CGame, m_nRequestedWidth)     == 0x534);
C_ASSERT(offsetof(CGame, m_abSilkCfgOption)     == 0x53C);
C_ASSERT(offsetof(CGame, m_gameOptions)         == 0x543);
C_ASSERT(offsetof(CGame, m_audioOptions)        == 0x560);
C_ASSERT(offsetof(CGame, m_displaySettings)     == 0x570);
C_ASSERT(offsetof(CGame, m_textureLoading)      == 0x5CC);
C_ASSERT(offsetof(CGame, m_dw634)               == 0x634);
C_ASSERT(offsetof(CGame, m_mapRegionNames)      == 0x638);
C_ASSERT(offsetof(CGame, m_mapDefineValues)     == 0x660);
C_ASSERT(offsetof(CGame, m_mediaTextures)       == 0x688);
C_ASSERT(offsetof(CGame, m_particleTextures)    == 0x6C0);
C_ASSERT(offsetof(CGame, m_settings)            == 0x6F8);
C_ASSERT(offsetof(CGame, m_pStringCheck)        == 0x8E8);
C_ASSERT(offsetof(CGame, m_timer)               == 0x8EC);
C_ASSERT(offsetof(CGame, m_dwServerWeekTime)    == 0x918);
C_ASSERT(offsetof(CGame, m_dwServerTime)        == 0x91C);
C_ASSERT(offsetof(CGame, m_nCorrection)         == 0x928);
C_ASSERT(offsetof(CGame, m_fServerTime)         == 0x92C);
C_ASSERT(offsetof(CGame, m_bServerTimeValid)    == 0x930);
C_ASSERT(offsetof(CGame, m_bCorrectionBackward) == 0x932);
C_ASSERT(offsetof(CGame, m_tmServerBase)        == 0x934);
C_ASSERT(offsetof(CGame, m_tServerBase)         == 0x958);

// 0x00EED7E0: the CGame runtime-class record (defined in CGame.cpp).
extern SGWndRuntimeClass g_CGameRuntimeClass;
// 0x00EECE80: the game object (g_pMainFrame points at it).
extern CGame g_Game;

// 0x835380 (stdcall, Game.cpp): a 0..100 volume as a DirectSound attenuation (20 * v - 2000).
int __stdcall ConvertVolumeToAttenuation(int nVolume);
// 0x4F9CD0: the selected display configuration of g_Game.
SDisplayConfig* GetCurrentDisplayConfig();

// --- the other free functions of Game.cpp ----------------------------------------------------------
// 0x83A330 (index CheckFileExistsOrReportError; the skill-effect readers): in the TestIn game type
// (m_settings.nGameType 1, not the command-line media mode dwValue118 1) whether pszPath is in pFM --
// or, without pFM, in the pack of nPackKind (1 Data.pk2, 2 / 4 Particles.pk2; 3 / 5 are not checked);
// a missing file shows "File Not Find." with the path and gives 0. 1 otherwise.
int CheckFileExistsOrReportError(const char* pszPath, int nPackKind, IFileManager* pFM);
// 0x83B1E0 (index RefreshVideoModuleTimestamp; CGame::Initialize): with the video object, the last
// write time of the fullscreen adapter's display driver file (system directory) as local time into
// g_Game.m_settings.stGraphicDriverDate and as "yyyy-mm-dd hh:mm" into strGraphicDriverDate.
void ReadGraphicDriverDate();
// 0x83B360 (index DialogFunc, lib:crt): the old-driver warning dialog (resource 0xA4): centred, the
// texts UILM_MSG_DRIVER_UPDATE (its first "\n" made a line break) and UILM_MSG_DRIVER_UPDATE_2; OK
// stores "do not check again" (check box 1000) in bCheckGraphicDriver and Setting\Exception.dat.
INT_PTR CALLBACK DriverDateDialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
// 0x8354C0 (index SetViewportAndNotifyGlobalWindows; SelectSupportedDisplayMode): *pMode becomes the
// fullscreen display mode of the video object, whose resolution is set to it (slot 20); the game
// interface gets the new extent (slot 21).
void SetViewportAndNotifyGlobalWindows(const D3DDISPLAYMODE* pMode);
// 0x841F30 (index DrawScreenLine; RenderOverlay, interface debug frames): a pre-transformed line from
// (x1, y1) to (x2, y2) at depth fZ in dwColor (texture factor, no texture), through the cached
// device states.
void DrawScreenLine(int x1, int y1, int x2, int y2, DWORD dwColor, float fZ);
// 0x8408C0 (index PrepareOverlayRenderState; GFXMSG_RENDER_2D): advance the renderer's clock, then
// the 2D render states: no lighting / depth / fog, alpha blending, clamped unfiltered stage 0
// texture modulated with the diffuse colour, stage 1 off, a white emissive material.
void PrepareOverlayRenderState();
// 0x8449F0 (index InitializeGatewayConnection; CPSVersionCheck): start the client network object on
// the gateway of the client settings (gateway ID 0): mode 2, the main window, the command-line value
// as the locale, "SR_Client", the client version, the gateway port and the program directory, with
// the message queue. A failed start shows "connection failed (code)" and returns 0; else the message
// hook's slot 4 runs and 1 is returned.
int InitializeGatewayConnection();
// 0xB3EB30 (index BindInstanceGuardPort; only caller InitializeGatewayConnection): Winsock 2.2 and a
// TCP socket bound to port 15779 on any address, kept open (the single-instance guard). 1 when bound,
// else 0 (socket closed, Winsock cleaned up).
int BindInstanceGuardPort();

// The outgoing network messages. A request opcode of the request / acknowledge table is sent once
// until the server acknowledges it. While g_bQueueNetMessages is set the messages are queued as
// copies and sent by the next FlushNetMessageQueue; the last 500 sent opcodes are remembered.
// 0x8418D0 (index QueueOrDispatchNetMessage): send (or queue) pMsg; its request becomes pending.
void SendNetMessage(CMsgStreamBuffer* pMsg);
// 0x841590 (index DispatchNetMessage; pMsg in esi): copy pMsg into a network message of the network
// interface and send it; the debug statistics count it.
void SendNetMessageNow(CMsgStreamBuffer* pMsg);
// The sent-message history SendNetMessageNow keeps (0x00EECD78; the original's debug dump of message
// 0x2000, CNetProcessIn::OnDumpSentOpcodes, walks it directly).
const LList<SSentOpcode>::Type& GetSentOpcodeHistory();
// 0x841700 (UpdateProcess): unless queueing, send and delete the queued messages.
void FlushNetMessageQueue();
// 0x841780 (index CheckPacketOpcodeFirstSeen): FALSE when wOpcode is a request whose acknowledge is
// still pending; else TRUE, and with bMarkPending the request becomes pending.
BOOL BeginNetRequest(WORD wOpcode, BOOL bMarkPending);
// 0x841840 (index ClearRelatedOpcodeState): wAckOpcode acknowledges its request: no longer pending.
void EndNetRequest(WORD wAckOpcode);

// The world's control binder (SWorld::SetControlBinder, IMAP::PFN_BIND_CONTROL). 0x4FF8C0: nMode 0
// registers the object placed with dwKey (its model slot ppModel, SBoundControl.h) and sets its model
// up: an interface action binding (key kind 0) shows the bound value, a fortress gate (kind 1)
// starts its open animation on the side its structure record selects; nMode 1 unregisters the slot.
// Returns 0.
int BindControl(int nMode, DWORD dwKey, CCompoundObj** ppModel);
// 0x4FEA80: the guild flags bound to dwGuildId (BindControl kind 0) show the new emblems: pGuildEmblem on side 0, pUnionEmblem
// on side 1, both on side 2 (either may be NULL to clear).
void NotifyBoundControls(DWORD dwGuildId, CFTPRuntimeTexture* pGuildEmblem, CFTPRuntimeTexture* pUnionEmblem);
// 0x4FFC50 (code the analysis left outside a function; CIFExchange::OnPhaseLast): draw pModel lit by a
// grey directional light, seen by a 30 degree camera 40 units in front of (0, 9, 0) ((0, 0, 0) with
// bLookAtOrigin), into the rect of pFrame inset by *pInset {left, top, right, bottom}, through pOwner's
// clipped viewport. 0 when an argument is NULL or the rect leaves the screen; else 1.
int RenderModelPreview(CIFWnd* pOwner, CGWnd* pFrame, ICompoundObj* pModel, const RECT* pInset,
                       BOOL bLookAtOrigin);
// 0x5004A0: the config\define.txt value of pszName (g_Game.m_mapDefineValues); 0 when not defined.
int GetDefineValue(const char* pszName);

// 0x00EECD50: queue the outgoing messages instead of sending them (no writer in Game.cpp).
extern BYTE g_bQueueNetMessages;
// 0x00EECD68: log the opcode of every sent message (the console's "MsgShow" toggles it).
extern int g_bShowSentOpcodes;

// 0x00EEEB7C: the ITEM_ETC_AUTOMOB reference object id (LoadGameData publishes it; the slot widgets
// read it for the auto-mob item's reuse delay).
extern DWORD g_dwAutoMobItemRefObjId;
