#pragma once

#include <windows.h>          // DWORD, MSG
#include <stddef.h>           // offsetof
#include "CPSilkroad.h"
#include "CInterfaceResource.h"

class CIEntity;
class CGWeatherManager;
class CNetProcessIn;
class CNetProcessSecond;
class CNetProcessThird;
struct SEnvironmentInfo;
struct SObjectDefinition;

// CPSMission (RTTI .?AVCPSMission@@, vftable 0xDD43F4, 41 slots, sizeof 0x13C -- the factory
// CreateObject 0x84C4B0 allocates 316 bytes). Direct base CPSilkroad at +0 (nonvirtual); chain
// CPSMission -> CPSilkroad -> CProcess -> CGWnd -> CGWndBase -> CObjChild -> CObj. The game process:
// the screen that runs while a character is in the world. It owns the in-game interface (CGInterface,
// created by OnCreate), the game server's message handlers (CNetProcessIn / Second / Third), the
// weather manager, and the region loading screen (layout resinfo\psmission.txt, sections "First" /
// "CharSelect"). The one instance is g_pGameProcess (the constructor sets it, the destructor clears it).
//
// Messages: until the own character's data arrives (0x34A5) every other message is dropped; after a
// reset (0x34B5) it waits for the character data again; the rest goes to CNetProcessIn::Dispatch.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x84B240 GetClassMetadataAddress      1 0x84B250 GetClassMetadataValue    2 0x84B260 ~CPSMission
//  [3, 4 CObjChild]                         5 0x84AC30 OnTimer (CPSilkroad's)   6 0x84CAB0 ReturnZeroForArgument
//  [7..9 CGWndBase]                        10 0x84C8D0 OnCreate                11 0x84AB70 OnDestroy
//  12 0x84C300 UpdateChildrenAndOrder      13 0x84AC70 DispatchEnabledPhases
//  [14..16 CGWnd]                          17 0x84AC40 DispatchInputTree
//  [18..39 CGWndBase / CGWnd / CProcess]   40 0x84AE90 ShowQuitDialog
class CPSMission : public CPSilkroad
{
public:
    // slot 0 (0x84B240): return the CPSMission runtime-class record (0x00EED874).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x84B250): return the record's +0x0C dword (0x00EED880, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x84B190; the scalar deleting thunk 0x84B260 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CPSMission();

    // slot 5 (0x84AC30, a jump): CPSilkroad::OnTimer (which skips its distance timer on this class).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 6 (0x84CAB0): the game server's messages (pMsg is a CMsgStreamBuffer). Returns the
    // dispatch result; 0 when the character data arrives unexpectedly (the client restarts), 1 for a
    // message dropped while the character data is awaited.
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x84C8D0): the game starts: zone callback, world caches, the weather manager, the message
    // handlers, the loading screen of the first entry and the in-game interface. Returns 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x84AB70): the game ends: the handlers, the objects, the world, the interface and the
    // weather manager are released. Returns 1.
    virtual char OnDestroy();
    // slot 12 (0x84C300): per frame: the loading screen while loading; afterwards the sound clock, the
    // time of day, the weather, the entities, the world, the dropped items and the async objects.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x84AC70): render the world (not while the loading screen is up). Returns its result;
    // EAX untouched while loading.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x84AC40): message 0x805 hands the distance-to-player index to the world's shadow
    // targets. Always handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 40 (0x84AE90): quit request: during a logout countdown of kind 2 leave the game at once,
    // else the "network is off" box.
    virtual void ShowQuitDialog();

public:
    // 0x84B5B0: CPSilkroad ctor, the loading layout record, g_pGameProcess = this, no interface yet,
    // waiting for the character data, ten environment blocks (the first named), the substitute monster
    // records, timer 1 every 2 s.
    CPSMission();

    // 0x84C4B0: factory create entry: MemCacheAlloc(0x13C) + ctor; NULL when the allocation fails.
    static CPSMission* CreateObject();
    // 0x84AAE0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSMission* pObject);

    // 0x84AB10 (inline setter): the next loading screen's kind (STATE_*).
    void SetState(int nState) { m_nState = nState; }
    // 0x84AB20 (this unused): stop the music, release the area ambience and select no area.
    void ResetSound();
    // 0x84AB50: ResetSound, then let the loading screen close (the own character has entered).
    void ResetSoundAndMarkLoaded();
    // 0x84AC90 (`retn 4`, neither this nor nUnused read): the time of day from the local-time clock:
    // the character visual changes of the hour, the day / night ambience, the area ambience of the local
    // character, the world's time of day and moon phase. Nothing while the interface freezes the time.
    void UpdateWorldTimeOfDay(int nUnused);
    // 0x84B6E0: show the loading screen of m_nState (for the in-world kinds the picture of wRegionId):
    // the world indexes, objects and sounds are reset first.
    void ShowRegionLoadingScreen(WORD wRegionId);
    // 0x84C060: per frame while loading: the gauge follows the main frame's progress; once the own
    // character entered the screen is removed, the game-ready messages are sent and the in-game windows
    // are made.
    void UpdateLoadingProgress();

    enum
    {
        STATE_FIRST_ENTRY       = 0,    // the first entry into the world (Europe pictures)
        STATE_REBIRTH           = 1,    // resurrection in town
        STATE_IN_WORLD          = 2,    // in the world / a teleport (the picture of the region)
        STATE_3                 = 3,    // loads like STATE_IN_WORLD
        STATE_THIEF             = 4,    // the thief town picture
        STATE_CHARACTER_SELECT  = 5,    // back from the character select ("CharSelect" layout)
        STATE_NO_AREA           = 6,    // set by the move handlers: CICPlayer does not prepare the area

        ENVIRONMENT_COUNT       = 10,

        TIMER_MISSION           = 1,    // started by the constructor (no handler of its own)
        MISSION_TIMER_MS        = 2000,

        // Control ids of the loading screen.
        CONTROL_LOADING_PICTURE = 1,    // the layout's picture (FindValueByKey)
        CONTROL_LOADING_PANEL   = 2,    // the layout's second window (hidden with the picture)
        CONTROL_LOADING_GAUGE   = 100,  // CIFGauge
        CONTROL_LOADING_FORM    = 101,  // CIFStatic, the frame around the gauge
        CONTROL_NOW_LOADING     = 102,  // CIFStatic, "now loading"
        CONTROL_INTERFACE       = 0xFFFFFF,  // the CGInterface window
    };

public:
    int                 m_nState;           // +0x0E0 STATE_*: the next loading screen's kind
    BYTE                m_bLoading;         // +0x0E4 the loading screen is up
    BYTE                m_bLoadReady;       // +0x0E5 the own character entered: remove the loading screen
    BYTE                m_abPad0E6[2];      // +0x0E6
    CInterfaceResource  m_loadingLayout;    // +0x0E8 resinfo\psmission.txt
    BOOL                m_bWaitMyCharData;  // +0x118 drop the messages until the character data
    CNetProcessIn*      m_pNetProcessIn;    // +0x11C
    CGWeatherManager*   m_pWeather;         // +0x120 created through its runtime-class factory
    // The local time and the weather of the CNetProcessIn handlers 0x3020 / 0x3027 / 0x3809.
    DWORD               m_dwLocalRealTime;  // +0x124 the timer interval (0x3020 sets 30)
    WORD                m_wLocalDay;        // +0x128
    BYTE                m_byLocalHour;      // +0x12A
    BYTE                m_byLocalMinute;    // +0x12B
    BYTE                m_byReserved12C;    // +0x12C
    BYTE                m_byWeatherType;    // +0x12D 1 / 2 / 3 (anything else is stored as 1)
    BYTE                m_byWeatherIntensity; // +0x12E
    BYTE                m_byPad12F;         // +0x12F
    SEnvironmentInfo*   m_pEnvironments;    // +0x130 ENVIRONMENT_COUNT blocks (new[])
    CNetProcessSecond*  m_pNetProcessSecond;// +0x134
    CNetProcessThird*   m_pNetProcessThird; // +0x138

private:
    CPSMission(const CPSMission&);              // not defined
    CPSMission& operator=(const CPSMission&);   // not defined
};

// 0x00EED874: the CPSMission runtime-class record (defined in CPSMission.cpp).
extern SGWndRuntimeClass g_CPSMissionRuntimeClass;

// 0x00EED870: the game process (the constructor sets it, the destructor clears it).
extern CPSMission* g_pGameProcess;
// 0x00EF1A7C: the object record of EVENT_REF_AUTOMOB (the constructor looks it up); a CICMonster of
// that record takes the interface's substitute.
extern SObjectDefinition* g_pSubstituteMonsterRecord;
// 0x0110A7D4: ++ by every loading screen (CIDecoSkill 0xA54180 compares it).
extern int g_nRegionLoadCount;

C_ASSERT(sizeof(CPSMission) == 0x13C);
C_ASSERT(offsetof(CPSMission, m_nState)           == 0x0E0);
C_ASSERT(offsetof(CPSMission, m_bLoading)         == 0x0E4);
C_ASSERT(offsetof(CPSMission, m_bLoadReady)       == 0x0E5);
C_ASSERT(offsetof(CPSMission, m_loadingLayout)    == 0x0E8);
C_ASSERT(offsetof(CPSMission, m_bWaitMyCharData)  == 0x118);
C_ASSERT(offsetof(CPSMission, m_pNetProcessIn)    == 0x11C);
C_ASSERT(offsetof(CPSMission, m_pWeather)         == 0x120);
C_ASSERT(offsetof(CPSMission, m_dwLocalRealTime)  == 0x124);
C_ASSERT(offsetof(CPSMission, m_wLocalDay)        == 0x128);
C_ASSERT(offsetof(CPSMission, m_byLocalMinute)    == 0x12B);
C_ASSERT(offsetof(CPSMission, m_byWeatherType)    == 0x12D);
C_ASSERT(offsetof(CPSMission, m_byWeatherIntensity) == 0x12E);
C_ASSERT(offsetof(CPSMission, m_pEnvironments)    == 0x130);
C_ASSERT(offsetof(CPSMission, m_pNetProcessSecond) == 0x134);
C_ASSERT(offsetof(CPSMission, m_pNetProcessThird) == 0x138);

// 0x84C700 (cdecl; defined in CPSMission.cpp): the world's render-phase hook CGame::InitializeGame installs
// (phase 1: the weather + the interface render states; phase 2: the distance indexes to the world).
int __cdecl UiRenderStateCallback(int nPhase);
