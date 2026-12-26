#pragma once

#include <stddef.h>   // offsetof
#include <windows.h>
#include <d3dx9math.h>                // D3DXVECTOR3
#include "BSLib/PoolStl.h"           // LHashMap / LList / LVector / LString / LWString
#include "CSoundCache.h"             // before the class: its member-function pointers stay 16 bytes
#include "SSoundDispatchEntry.h"     // (the same)
#include "CGEffSound.h"
#include "SEffectSoundDef.h"
#include "SEnvironmentSoundSet.h"

class CIGIDObject;
class IPrimSound;
struct SGWndRuntimeClass;

// CGEffSoundBody (RTTI .?AVCGEffSoundBody@@, vftable 0xDE674C, 30 slots; sizeof 0x170 -- the factory
// 0xA76A70 allocates 368 bytes, CGame::Startup uses operator new 0xA76AE0). Source
// Silkroad\Client\client\GEffSound.cpp. Base chain CGEffSoundBody(+0) -> CGEffSound -> CGObj ->
// CObjChild -> CObj. The sound system of the game; the only instance is g_pSoundBody (0x0110AAD8,
// written by the constructor / destructor). It plays
//   - effect sounds ("cues"): textdata\effectsound.txt maps a cue key ("UI:snd_button_click:-:-:-:-",
//     "ITEM:snd_equip:-:<category>:-:-", ...) to sound variants of prim\snd\; event names
//     ("snd_walk1", "snd_dropitem", ...) go through the dispatch table to a handler that builds the key;
//     the sound primitives come from the resource manager through the name-keyed CSoundCache, and the
//     playing ones are released by the 2-second timer (UpdateSounds);
//   - the area ambience: textdata\effectenvsnd.txt maps an area name to its music and its ambient
//     sounds (day / night), shared by every instance (s_environmentSets);
//   - the music: the area's music, or the highest non-empty priority playlist (title screen, events),
//     through the streaming music player (CStreamingMusicPlayer); the end of a track comes back as the
//     queued main-frame command CMD_ADVANCE_MUSIC (PostMusicFinishedMessage -> AdvanceMusic).
// Volumes are DirectSound attenuations; -10000 mutes (an effect volume of -10000 also skips every play).
//
// The vftable overrides slots 0, 1, 2, 5 and 7..29; slots 3, 4, 6 stay CObjChild's.
class CGEffSoundBody : public CGEffSound
{
public:
    enum
    {
        TIMER_UPDATE_SOUNDS   = 1,      // OnTimer id (2000 ms)
        PRIORITY_COUNT        = 4,      // music priority playlists
        DISPATCH_ENTRY_COUNT  = 52,
        VOLUME_MUTE           = -10000
    };

    // 0xA76540: the maps, the cache (owner this, LoadCachedSound / ReleaseCachedSound), the lists,
    // volumes 0, the update timer, the dispatch map from s_dispatchTable; publishes g_pSoundBody.
    CGEffSoundBody();
    // 0xA768D0 (scalar deleting 0xA76B50, slot 2): ClearSoundTables, g_pSoundBody = NULL, the members.
    virtual ~CGEffSoundBody();

    // Runtime class (record g_CGEffSoundBodyRuntimeClass 0x0110AB04, registered at 0xD77FC0).
    // 0xA76A70 (index CreateObjectA76540): MemCacheAlloc(0x170) + the constructor.
    static CGEffSoundBody* CreateObject();
    // 0xA63520 (index DeleteObjectViaVtable): the scalar deleting destructor of the object.
    static void DestroyObject(CGEffSoundBody* pObject);

    // slot 0 0xA76870 / slot 1 0xA76890: the runtime-class record and its base.
    virtual void* GetClassMetadataAddress();
    virtual INT_PTR   GetClassMetadataValue();

    // slot 5 0xA73120 (index UpdateSounds): on TIMER_UPDATE_SOUNDS release the one-shot sounds that
    // stopped and replay the due interval ambient sounds of the area (unless the ambience is muted).
    virtual void OnTimer(DWORD dwTimerId);

    // slot 7 0xA75D80: stop the music, drop the effect-sound definitions, release the playing and the
    // parked sounds and the area sounds, and drop every environment set. 1.
    virtual int  ClearSoundTables();
    // slot 8 0xA75020: ClearSoundTables, then read textdata\effectsound.txt and
    // textdata\effectenvsnd.txt of Media.pk2. 0 when a file cannot be opened.
    virtual int  LoadSoundTables();
    // slot 9 0xA72A70: the event sound pszName of pObject. A character (no reference object or not
    // displayed: nothing) dispatches the name as is with nParam (0: its active effect id), any other
    // object dispatches "<name>_obj" with nParam. The handler's result; 0 for an unknown name.
    virtual int  PlayDispatchedSound(const wchar_t* pszName, CIGIDObject* pObject, int nParam);
    // slot 10 0xA72D40: the interface cue "UI:<name>:-:-:-:-".
    virtual int  PlayUiSound(const wchar_t* pszName);
    // slot 11 0xA72E40: dispatch pszName with (pObject, nParam) without the character checks (CIItem:
    // "snd_dropitem" with the item's type id). 0 for an unknown name.
    virtual int  PlayNamedDispatchedSound(const wchar_t* pszName, int nParam, CIGIDObject* pObject);
    // slot 12 0xA72FB0: play the cached sound file strFile once at pPosition (NULL: not positioned)
    // with the distance scale fScale; it is released when it stops. 0 when it cannot be loaded.
    virtual int  PlayOneShotSound(const LString& strFile, const Vector3* pPosition, float fScale);
    // slot 13 0xA73050: the same, looping (the cache reference is kept).
    virtual int  PlayLoopingSound(const LString& strFile, const Vector3* pPosition, float fScale);
    // slot 14 0xA730E0: stop the cached sound file strFile. 0 when it cannot be loaded.
    virtual int  StopNamedSound(const LString& strFile, int nUnused1, int nUnused2);
    // slot 15 0xA67760 (index CreateLoadedSound, owner free): a new, uncached sound primitive of
    // strFile (one buffer); NULL (primitive destroyed) when it cannot be loaded.
    virtual IPrimSound* CreateLoadedSound(const LString& strFile);
    // slot 16 0xA73290: the effect volume: published to the render context (unless muted) and applied
    // to every cached sound when it changes.
    virtual void SetMasterVolume(LONG lVolume);
    // slot 17 0xA6E350: the ambience volume, applied to the area's ambient sounds.
    virtual void SetEnvironmentVolume(LONG lVolume);
    // slot 18 0xA6B560: the music volume: mute stops the music; unmuting restarts the current music.
    virtual void SetMusicVolume(LONG lVolume);
    // slot 19 0xA768A0: stop the music (when one was requested).
    virtual int  StopMusic();
    // slot 20 0xA76880: the current music priority.
    virtual int  GetMusicPriority();
    // slot 21 0xA76060: replace the playlist of nPriority by pszFile (NULL: empty it) and switch to it
    // when it is not below the current priority (CPSTitle: the title music, priority 0).
    virtual void SetMusicPriority(const char* pszFile, UINT nPriority, int nUnused);
    // slot 22 0xA76280: append pszFile to the playlist of nPriority (priority mode only); start it when
    // nothing plays.
    virtual void AppendMusicPriority(const char* pszFile, UINT nPriority);
    // slot 23 0xA6E400: bAll: leave the priority mode (back to the area music); else clear the playlist
    // of nPriority, and when it is the current one fall back to the next lower non-empty playlist.
    virtual void ClearMusicPriority(BOOL bAll, UINT nPriority);
    // slot 24 0xA63640: the playlist of nPriority.
    virtual LVector<LString>::Type* GetPriorityQueue(int nPriority);
    // slot 25 0xA6B6B0: a track ended (CGame's CMD_ADVANCE_MUSIC; the generation is not checked):
    // the next entry of the current playlist, or the area music again while repeats are left.
    virtual int  AdvanceMusic(LONG lGeneration);
    // slot 26 0xA732D0: the player entered the area pszArea (NULL: none): release the old ambience,
    // start the area's music and create its ambient sounds of the requested variant.
    virtual void SelectEnvironmentSoundSet(const char* pszArea);
    // slot 27 0xA63650: the ambience variant the next area uses (0 day, 1 night).
    virtual int  SetEnvironmentVariant(int nVariant);
    // slot 28 0xA6E5E0: destroy the area's ambient sounds; no current area.
    virtual void ReleaseEnvironmentSounds();
    // slot 29 0xA67DD0 (index SetSoundPathPrefix): the debug solo filter: with g_bDebugMode only the
    // sound file named pszFile plays (NULL: no filter).
    virtual void SetSoundSoloFilter(const char* pszFile);

    // 0xA67D70 (index PlayMusicIfChanged): request strFile from the music player unless it is the
    // current music.
    int  PlayMusicIfChanged(const LString& strFile);
    // 0xA74E70: add pVariant to the effect sound pszKey (created when new).
    void AddEffectSoundDefinition(const wchar_t* pszKey, SSoundVariant* pVariant);
    // 0xA6F7F0 (index PlayCueByName, owner free): play a random variant of the cue strKey (each variant
    // only every (wInterval + 1)-th time). With pPosition: nothing beyond 600 units of the camera focus;
    // with a range too, the position is pulled to 40 / fRange of its distance. 0 for an unknown cue (or
    // the solo filter), else 1.
    int  PlayCueByName(const LWString& strKey, const Vector3* pPosition, float fRange);

    // The cache callbacks (this is not used).
    // 0xA67600 (index LoadCachedSoundCallback): a new sound primitive of strFile (3 buffers) into
    // *ppSound; always true (a failed load is reported in dev mode and stays cached).
    bool LoadCachedSound(const LString& strFile, IPrimSound** ppSound);
    // 0xA635A0 (index CallSingletonSlot10): destroy the primitive through the resource manager.
    void ReleaseCachedSound(IPrimSound* pSound);

    // The dispatch handlers (SSoundDispatchEntry::PFN_PLAY). They build a cue key and play it.
    // 0xA72580 (snd_levup): "UI:<name>:-:CHINESS:-:-".
    int  PlayChineseUiActionSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA72680 (snd_cos_summon) / 0xA72780 (snd_hyan): "UI:<name>:-:-:-:-".
    int  PlayGenericUiActionSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    int  PlayGenericUiActionSound2(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA72880 (snd_dropitem; nParam = the item's type id): "ITEM:<name>:-:GOLD:-:-" for gold,
    // ":-:ELIXIR:-:-" for the elixirs, ":-:RARE:-:-" for a rare drop, else ":-:-:-:-".
    int  PlayItemCategoryActionSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA6FB60 (snd_equip) / 0xA6FC90 (snd_drop): "ITEM:<name>:-:<equipment category of nParam>:-:-".
    int  PlayItemActionSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    int  PlayItemActionSound2(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA6FDC0 (snd_dropfly) / 0xA6FEC0 (snd_pickup, ...): "ITEM:<name>:-:-:-:-".
    int  PlayGenericItemActionSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    int  PlayGenericItemActionSound2(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA635C0 .. 0xA63630 (index _DllMain@12_49..56: mov eax, 1 / retn 0Ch): the events without a
    // sound (snd_down, snd_help, the hwan sounds, snd_deactivate, snd_throw, voc_emo). 1.
    int  PlayNoSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // The character handlers (index owner free). pObject is the character (CICharactor), nParam its
    // active skill id (PlayDispatchedSound). A player character (bionic, TypeID1 1, TypeID2 1) builds a
    // "PLAYER:<name>:..." key, any other character "<its sound class>:<name>:...". The cue plays at
    // the character's position (pulled towards the listener for big models, ScalePositionTowardCamera).
    // The 5-byte jumps to them in the table (0xA70230.., 0xA74890..) are folded into the target.
    // 0xA6FFC0 (snd_walk1..3, snd_run1..3): a player "PLAYER:<name>:-:FIELD:<ground kind>:-"; 0 without
    // a navigation cell.
    int  PlayFootstepSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA70280 (snd_blocking): players only, "PLAYER:<name>:-:-:<CRITYCAL|NORMAL>:-".
    int  PlayBlockSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA70410 (snd_cridmg): a player "PLAYER:<name>:-:HWAN:-:-" in the hwan mode, else
    // "PLAYER:<name>:-:-:-:-"; others "<class>:<name>:<skill code>:-:-:-".
    int  PlayCriticalDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA70740 (snd_death*): "<class>:<name>:-:-:-:-".
    int  PlayDeathSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA708F0 (snd_dmg): a player "PLAYER:<name>:-:HWAN:-:-" in the hwan mode, else
    // "PLAYER:<name>:<skill group>:-:-:-", falling back to "PLAYER:<name>:<weapon>:-:NORMAL"; others
    // "<class>:<name>:<skill code>:-:-:-".
    int  PlayDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA70CF0 (snd_dmg_obj, snd_cridmg_obj; any object, at its exact position):
    // "PLAYER:<name>:<skill group>:-:-:-", falling back to "PLAYER:<name>:-:PUNCH:-:NORMAL".
    int  PlayObjectDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA70F30 (snd_ddmg): as PlayDamageSound, the fallback is "PLAYER:<name>:-:<weapon>:-:NORMAL".
    int  PlayDoubleDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA71350 (snd_stand*): "<class>:<name>:-:-:-:-".
    int  PlayStandSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA71510 (snd_swing1..4, snd_struct1..2): a player "PLAYER:snd_swing3:-:HWAN:<weapon>:-" in the
    // hwan mode, else "PLAYER:<name>:-:<weapon>:-:-"; others "<class>:<name>:<skill code>:-:-:-".
    int  PlaySwingSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA718D0 (snd_swing_s1..4): a player "PLAYER:<name>:<skill group>:-:-:-"; others
    // "<class>:<name>:<skill code>:-:-:-".
    int  PlaySkillSwingSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA71C10 (snd_activate): players only, "PLAYER:<name>:<skill group>:-:-:-".
    int  PlayActivateSound(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA71DA0 (voc_avoid): "<class>:<name>:-:-:-:-".
    int  PlayAvoidVoice(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA71F30 (voc_death): "<class>:<name>:-:-:-:-".
    int  PlayDeathVoice(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA720B0 (voc_moan): "<class>:<name>:-:<CRITYCAL|NORMAL>:-:-".
    int  PlayMoanVoice(const LWString& strName, CIGIDObject* pObject, int nParam);
    // 0xA72260 (voc_shout1..2): a player "<class>:<name>:-:-:-:-"; others
    // "<class>:<name>:<skill code>:-:-:-".
    int  PlayShoutVoice(const LWString& strName, CIGIDObject* pObject, int nParam);

    // 0xA64900 (index ScalePositionTowardCamera, owner free; this is not used): *pPosition, pulled to
    // 40 / fModelHeight of its offset from the camera focus for a model taller than 200. pOut.
    Vector3* ScalePositionTowardCamera(Vector3* pOut, const D3DXVECTOR3* pPosition, float fModelHeight);

public:
    // 0x0110AADC: the area ambience sets of effectenvsnd.txt (shared, owned; ClearSoundTables).
    static LHashMap<LString, SEnvironmentSoundSet*>::Type s_environmentSets;
    // 0x00EC6660: the event dispatch table (names and kinds static, handlers set by 0xD779E0).
    static const SSoundDispatchEntry s_dispatchTable[DISPATCH_ENTRY_COUNT];

    LHashMap<LWString, SEffectSoundDef*>::Type            m_effectSoundDefs;     // +0x20 cue key -> variants (owned)
    LHashMap<LWString, const SSoundDispatchEntry*>::Type  m_dispatchEntries;     // +0x48 event name -> table entry
    CSoundCache                     m_soundCache;           // +0x70 sound file -> primitive
    DWORD                           m_dwReservedB4;         // +0xB4 untouched
    LList<IPrimSound*>::Type        m_activeSounds;         // +0xB8 the playing one-shot sounds (one cache reference each)
    LONG                            m_lMasterVolume;        // +0xC4 effect sounds
    LONG                            m_lEnvironmentVolume;   // +0xC8 ambient sounds
    LONG                            m_lMusicVolume;         // +0xCC music
    LString                         m_strMusicPath;         // +0xD0 the requested music file (empty: none)
    SEnvironmentSoundSet*           m_pEnvironment;         // +0xEC the current area's set (NULL: none)
    int                             m_nRequestedVariant;    // +0xF0 SetEnvironmentVariant
    int                             m_nLoadedVariant;       // +0xF4 the variant of the current area's sounds
    const char*                     m_pszArea;              // +0xF8 the current area name (the caller's pointer)
    LONG                            m_lMusicRequest;        // +0xFC generation of the music request (0: none)
    int                             m_nMusicRepeatLeft;     // +0x100 repeats of the area music left (-1: forever)
    BOOL                            m_bPriorityMode;        // +0x104 a priority playlist overrides the area music
    UINT                            m_nPriority;            // +0x108 the current priority (-1: none)
    UINT                            m_nPlaylistIndex;       // +0x10C position in the current playlist
    LVector<LString>::Type          m_priorityPlaylists[PRIORITY_COUNT];   // +0x110
    LString                         m_strSoloFilter;        // +0x150 SetSoundSoloFilter
    DWORD                           m_dwReserved16C;        // +0x16C untouched
};

C_ASSERT(offsetof(CGEffSoundBody, m_effectSoundDefs)   == 0x20);
C_ASSERT(offsetof(CGEffSoundBody, m_dispatchEntries)   == 0x48);
C_ASSERT(offsetof(CGEffSoundBody, m_soundCache)        == 0x70);
C_ASSERT(offsetof(CGEffSoundBody, m_activeSounds)      == 0xB8);
C_ASSERT(offsetof(CGEffSoundBody, m_lMasterVolume)     == 0xC4);
C_ASSERT(offsetof(CGEffSoundBody, m_strMusicPath)      == 0xD0);
C_ASSERT(offsetof(CGEffSoundBody, m_pEnvironment)      == 0xEC);
C_ASSERT(offsetof(CGEffSoundBody, m_nRequestedVariant) == 0xF0);
C_ASSERT(offsetof(CGEffSoundBody, m_lMusicRequest)     == 0xFC);
C_ASSERT(offsetof(CGEffSoundBody, m_nPriority)         == 0x108);
C_ASSERT(offsetof(CGEffSoundBody, m_priorityPlaylists) == 0x110);
C_ASSERT(offsetof(CGEffSoundBody, m_strSoloFilter)     == 0x150);
C_ASSERT(sizeof(CGEffSoundBody)                        == 0x170);

// 0x0110AAD8: the sound body (CGEffSoundBody constructor / destructor).
extern CGEffSoundBody* g_pSoundBody;
// 0x0110AB04 (registered at 0xD77FC0): "CGEffSoundBody", sizeof 0x170, base CGObj.
extern SGWndRuntimeClass g_CGEffSoundBodyRuntimeClass;

// The free functions of GEffSound.cpp (cdecl).
// 0xA63540 (index DestroyAudioSingleton; CGame::Shutdown): delete g_pSoundBody.
void DestroyAudioSingleton();
// 0xA63680 (index SubmitBufferDesc; the streaming player's finish callback, on its thread): queue the
// main-frame command CMD_ADVANCE_MUSIC with lGeneration in the controller's event queue.
void PostMusicFinishedMessage(LONG lGeneration);
// 0xA64560 (cdecl; the snd_equip / snd_drop cues, the weapon of a character): the cue category of
// the item type wTypeId: the armor part (CAP .. SHOES of the garments, HELM .. GREAVE of the others),
// SHIELD, the weapon kind (SWORD .. HAMMER), the accessory (EARRING / NECKLACE / RING), POTION,
// QUIVER, SCROLL, GOLD or the job suit (HUNTER / TRADER / THIEF); L"" for anything else.
const wchar_t* GetEquipCategoryName(WORD wTypeId);
