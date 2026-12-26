#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LWString, LMap, LList, LVector, LSet
#include "EngineCommon/EngineMath.h"   // Vector3
#include "CICUser.h"
#include "CSOItem.h"
#include "SBuffToken.h"
#include "SIntLerp.h"
#include "SDungeonState.h"
#include "SDungeonEntry.h"

class CQuestManager;
class CCOSDataMgr;
struct stAbsorptionParticle;
struct SQuestStateRecord;
struct SPlayerSkillLists;

// CICPlayer (RTTI .?AVCICPlayer@@; original D:\vss-od\Silkroad\Client\client\ICPlayer.cpp, asserts at
// lines 487 / 511, ICPlayer.h 446 / 451): the local character. There is exactly one; its constructor
// publishes it in g_pLocalPlayer (0xEEF5EC) and OnDestroy clears it again. Base CICUser @0 (sizeof
// 0x82C); own members 0x82C..0x2117. sizeof 0x2118: the factory CreateObject (0x9DAA40) allocates
// 8472 bytes.
//
// Primary vftable 0xDE2C24 (55 slots: CICUser's 0-54, no new slot), CAnimationCallback table 0xDE2C14
// (CICharactor's entries). Overridden slots: 0-2, 5 OnTimer, 8 OnDestroy (OnRelease), 9 Update,
// 10 Render, 14 OnRegionShift, 15 OnTransformChanged, 18 ChangeGID, 22 LoadReferenceData,
// 25 ReadSpawnData, 27 ApplySpawnPosition (InitializeRegion), 35 OnStateEntered, 37 SetWorldPosition
// (ChangeRegion), 39 SetMaxHealth, 40 SetMaxMana. Runtime-class record 0xEF1B44, class id 0xEF1B50.
class CICPlayer : public CICUser
{
public:
    typedef LMap<BYTE, CSOItem*>::Type                ItemMap;
    typedef LVector<stAbsorptionParticle*>::Type      ParticleVector;

    enum
    {
        EQUIP_SLOT_COUNT  = 13,     // the equipment slots of the spawn packet's item list (0..12)
        HWAN_COUNT_MAX    = 5,      // the Hwan gauge
    };
    // Character timers (CObjChild::AddTimer ids) of the local character, besides CICharactor's.
    enum
    {
        TIMER_DISTANCE_INDEX = 13,  // rebuild the distance indexes of the GID objects
        TIMER_DEATH_MESSAGE  = 15,  // 3 s after death: the revive message box
        TIMER_NAME_COLORS    = 16,  // recolour the names of the users (siege / PVP state)
    };
    // Values of m_bFadeOut (SetFadeMode).
    enum
    {
        FADE_IN  = 0,               // towards alpha 255
        FADE_OUT = 1,               // towards alpha 0
    };

    // 0x9DA6B0 (slot 0): the runtime-class record 0x00EF1B44. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9DA6C0 (slot 1): the class id dword 0x00EF1B50. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9DA470; scalar deleting dtor 0x9DAA20 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICPlayer();

    // 0x9D6C80 (slot 5): TIMER_DISTANCE_INDEX / TIMER_DEATH_MESSAGE / TIMER_NAME_COLORS, then
    // CICharactor's timers.
    virtual void OnTimer(DWORD dwTimerId);
    // 0x9D8450 (slot 8, OnRelease): unpublish the local character, drop the temporary inventory, the
    // quest and COS managers, the module buffers and every absorption particle. Does not run
    // CICharactor's slot-8 body.
    virtual void OnDestroy();
    // 0x9D8D30 (slot 9, UpdateVisuals): the model alpha (fade, stealth, translucency), CICUser's
    // update, then the absorption particles.
    virtual void Update();
    // 0x9D87C0 (slot 10): CICUser's render, then the absorption particle effects.
    virtual void Render();
    // 0x9D8740 (slot 14, SetEffectOption): CICharactor's, then move every particle by the offset.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);
    // 0x9D49C0 (slot 15, OnMessage): an angle change refreshes the camera; then CICUser's handler.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9D49A0 (slot 18): re-register under dwNewGID and publish it in g_dwLocalPlayerGID.
    virtual void ChangeGID(DWORD dwNewGID);
    // 0x9D5A70 (slot 22, ReadReferenceData): CICUser's, then the local character's own block (level,
    // experience, gold, points, Hwan, HP / MP, PK, free PVP).
    virtual void LoadReferenceData(CMsgStreamBuffer* pMsg);
    // 0x9D9A80 (slot 25, ReadSpawn): the local character's spawn packet (inventory, avatar items,
    // skills, quests, reference flags, position, free PVP state, name, account).
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9D53D0 (slot 27, InitializeRegion): load the spawn region, place the movement there, then
    // CICUser's.
    virtual void ApplySpawnPosition();
    // 0x9D70B0 (slot 35, OnStateChanged): entering state 1 (death) starts TIMER_DEATH_MESSAGE and, in
    // a siege fortress with revive counting, the fortress revive count.
    virtual void OnStateEntered(int nState);
    // 0x9D5900 (slot 37, ChangeRegion): a region change moves the world origin (every CIObject is
    // shifted), an interior place enters its interior; then CICharactor's.
    virtual void SetWorldPosition(const NavPlace* pPlace);
    // 0x9D4B60 (slot 39) / 0x9D4B90 (slot 40): store the maximum HP / MP; the auto-potion thresholds
    // follow.
    virtual DWORD SetMaxHealth(DWORD dwMaxHealth);
    virtual DWORD SetMaxMana(DWORD dwMaxMana);

public:
    // 0x9DA6D0: CICUser base, the members, the quest and COS managers; publishes g_pLocalPlayer.
    CICPlayer();

    // 0x9DAA40 (CreateInstance): factory create entry: MemCacheAlloc(0x2118) + ctor; NULL when the
    // allocation fails.
    static CICPlayer* CreateObject();
    // 0x9D4910 (DeleteInstance): factory destroy entry: deleting destructor (slot 2, flags 1) on a
    // non-null object.
    static void DestroyObject(CICPlayer* pObject);
    // 0x9D4990 (IsLocalPlayerObject): pObject is the local character.
    static bool IsLocalPlayer(const CIGIDObject* pObject);

    // --- accessors (inlined in the original) ----------------------------------------------------------
    // 0x9D4C60 / 0x9D4C70: the quest / COS managers.
    CQuestManager* GetQuestManager() { return m_pQuestManager; }
    CCOSDataMgr* GetCosDataMgr() { return m_pCosDataMgr; }
    // 0x9D4A60: the free PVP mode.
    BYTE IsFreePvpMode() { return m_bFreePvpMode; }
    // 0x9D4BC0 / 0x9D4BD0: the strength / intellect of the derived stats.
    WORD SetStrength(WORD wValue) { m_wStrength = wValue; return wValue; }
    WORD SetIntellect(WORD wValue) { m_wIntellect = wValue; return wValue; }
    // 0x9D4BE0 / 0x9D4C10, 0x9D4BF0 / 0x9D4C20, 0x9D4C00 / 0x9D4C30: the PK counters.
    BYTE SetDailyPK(BYTE byValue) { m_byDailyPK = byValue; return byValue; }
    BYTE GetDailyPK() { return m_byDailyPK; }
    WORD SetTotalPK(WORD wValue) { m_wTotalPK = wValue; return wValue; }
    WORD GetTotalPK() { return m_wTotalPK; }
    DWORD SetPKPenaltyPoint(DWORD dwValue) { m_dwPKPenaltyPoint = dwValue; return dwValue; }
    DWORD GetPKPenaltyPoint() { return m_dwPKPenaltyPoint; }
    // 0x9D4C40 / 0x9D4C50: bits 0 / 1 of the account flags.
    BYTE GetAccountFlag0() { return m_byAccountFlags & 1; }
    bool GetAccountFlag1() { return (m_byAccountFlags & 2) != 0; }
    // 0x9D4CC0: the account id (the owner id of the dropped items).
    DWORD GetAccountId() { return m_dwAccountId; }
    // 0x9D4CF0 / 0x9D4D20, 0x9D4D00 / 0x9D4D30, 0x9D4D10: the three job dwords of the spawn packet.
    DWORD SetJobData0(DWORD dwValue) { m_dwJobData0 = dwValue; return dwValue; }
    DWORD GetJobData0() { return m_dwJobData0; }
    DWORD SetJobData1(DWORD dwValue) { m_dwJobData1 = dwValue; return dwValue; }
    DWORD GetJobData1() { return m_dwJobData1; }
    DWORD SetJobData2(DWORD dwValue) { m_dwJobData2 = dwValue; return dwValue; }
    // 0x9D4DA0 / 0x9D4DB0, 0x9D4DC0 / 0x9D4DD0
    DWORD SetUnknown20C0(DWORD dwValue) { m_dwUnknown20C0 = dwValue; return dwValue; }
    DWORD GetUnknown20C0() { return m_dwUnknown20C0; }
    DWORD SetUnknown20C4(DWORD dwValue) { m_dwUnknown20C4 = dwValue; return dwValue; }
    DWORD GetUnknown20C4() { return m_dwUnknown20C4; }
    // 0x9D4D70: the highest level reached.
    BYTE GetMaxLevel() { return m_byMaxLevel; }
    // 0x9D4D90: the area id.
    DWORD GetAreaId() { return m_dwAreaId; }
    // 0x9D4E00 / 0x9D4E10
    DWORD SetUnknown20F8(DWORD dwValue) { m_dwUnknown20F8 = dwValue; return dwValue; }
    DWORD GetUnknown20F8() { return m_dwUnknown20F8; }

    // --- members ----------------------------------------------------------------------------------------
    // 0x9D4A00 (SendMovementRequest): ask the server to switch walk / run (packet 0x704F 2 while
    // running, 3 while walking).
    void RequestMotionToggle();
    // 0x9D4A20 (SendActionRequest): outside state 2 and without an open stall, send packet 0x704F 4.
    void RequestSitToggle();
    // 0x9D4A90: clear the pending action record.
    int ResetPendingAction();
    // 0x9D4AD0: nCount Hwan orbs arrived; the gauge shown grows towards the server's count.
    void ConsumeHwanOrbs(int nCount);
    // 0x9D4C80: the game guide code dwGuideCode (50000 + the topic; CNetProcessIn::OnControllerFlags)
    // opens the topic in the interface (CGInterface::ShowGameGuideOrIcon). 0 without an interface or
    // for code 0.
    BOOL ShowGameGuide(DWORD dwGuideCode);
    // 0x9D4CD0: the job level and the first job dword (packet 0x30E6).
    void UpdateJobLevel(BYTE byJobLevel, DWORD dwJobData0);
    // 0x9D4D50: the highest level reached follows the level; returns the previous value.
    BYTE UpdateMaxLevel();
    // 0x9D4E20: the three dungeon state bytes (packet 0xB045).
    BYTE SetDungeonState(BYTE by0, BYTE by1, BYTE by2);
    // 0x9D54C0: fade the model out (FADE_OUT) or in.
    void SetFadeMode(int bFadeOut);
    // 0x9D5520: wRegionId / *pPos lies in the same interior as this character (two outdoor places
    // always do).
    BOOL IsSameInterior(short wRegionId, const Vector3* pPos);
    // 0x9D5C10: refresh the model of every user (when bCheck, only while in an event team or a siege
    // fortress).
    void RefreshAllUserObjects(int bCheck);
    // 0x9D6580 (GetNameCopy) / 0x9D6690 (SetDisplayName): the character name of the spawn packet.
    LWString GetCharName() const;
    void SetCharName(LWString strName);
    // 0x9D65C0 / 0x9D6880 (NoOpWStringArg): the job alias.
    LWString GetJobAlias() const;
    void SetJobAlias(LWString strAlias);
    // 0x9D6700: a stand-in character for the preview / character screen.
    void InitializePreview();
    // 0x9D68F0: the siege fortress of the current area (REF_SIEGE_FORTRESS), 0 outside.
    BYTE QuerySiegeFortress();
    // 0x9D7100: the free PVP hotkey: off, or on when the area allows it (with the cape buttons).
    void ToggleFreePvpMode();
    // 0x9D7830 / 0x9D7880 (this unused): the text keys of the current interior (dungeon) block - its
    // dungeon name / its floor label ("1F", "B2", ...) from the current dungeon's string lists; NULL
    // without a dungeon or a block index.
    const LString* GetInteriorNameKey();
    const LString* GetInteriorFloorKey();
    // 0x9D7F30 / 0x9D8000: delete every item of the temporary inventory / the avatar items.
    void ClearTemporaryInventory();
    void ClearAvatarItems();
    // 0x9D8610: free every violet (Hwan) particle, flying or arrived (OnPacketCharacterExpStats 0x8A70D0).
    void RemoveVioletParticles();
    // 0x9D8820: fly every particle; arrivals start their indraft effect (violet: one Hwan orb).
    void UpdateAbsorptionParticles();
    // 0x9D8E00 (UpdateStateEffectData): hand a quest state to the quest manager and refresh the
    // quest marks of every character.
    void UpdateQuestState(BYTE byKind, DWORD dwQuestId, SQuestStateRecord* pRecord);
    // 0x9D8F40: hand the entities of m_playerAttachedEntities to the entity manager.
    void ClearPlayerAttachedEntities();
    // 0x9D9400: Hwan orbs flying from *pFrom: byGreen + byYellow + byViolet to this character,
    // byTargeted towards dwTargetGID.
    void CreateAbsorptionParticles(const Vector3* pFrom, BYTE byGreen, BYTE byYellow, BYTE byViolet,
                                   BYTE byTargeted, DWORD dwTargetGID);
    // 0x9D9830: the quest block of the spawn packet.
    void ReadQuestData(CMsgStreamBuffer* pMsg);
    // 0x9D92B0: the mastery and skill lists of the spawn packet into the skill window's lists.
    static void ReadSkillLists(SPlayerSkillLists* pLists, CMsgStreamBuffer* pMsg);

private:
    // The bone position the particles fly to (the model position + 10 up without the bone).
    Vector3 GetAbsorptionTarget(CICharactor* pChar);
    // The free PVP icons of the action window and the under-menu bar (84 off, 85 on).
    static void SetFreePvpIcons(int nIcon);
    // The game-menu button of PVP cape byCape (1..5).
    static void SetCapeMenuButton(BYTE byCape);

public:
    LWString        m_strStallMessage;          // +0x82C the owner message of the own stall (not read by
                                                //        CICPlayer; CIFMessageBox::SetInputBoxLayout)
    DWORD           m_dwUnknown848;             // +0x848
    LWString        m_strCharName;              // +0x84C a copy of the spawn name (SetCharName)
    BYTE            m_byLevel;                  // +0x868
    BYTE            m_abyPad869[7];             // +0x869
    ULONGLONG       m_qwExpOffset;              // +0x870
    DWORD           m_dwSkillExpOffset;         // +0x878
    WORD            m_wStrength;                // +0x87C
    WORD            m_wIntellect;               // +0x87E
    DWORD           m_dwSkillPoints;            // +0x880
    WORD            m_wStatPoints;              // +0x884
    BYTE            m_byHwanCount;              // +0x886 the gauge shown (SetAutoFlagNotifyWnd11 writes it)
    BYTE            m_byHwanCountTarget;        // +0x887 the server's count
    BYTE            m_byHwanOrbsInFlight;       // +0x888 violet orbs still to arrive
    BYTE            m_abyPad889[3];             // +0x889
    DWORD           m_dwGatheredExp;            // +0x88C
    BYTE            m_abyEquipSlotIndex[EQUIP_SLOT_COUNT];  // +0x890 0..12
    BYTE            m_abyPad89D[3];             // +0x89D
    CSOItem         m_aEquipItems[EQUIP_SLOT_COUNT];        // +0x8A0 (ctor 0x8BEF90 / dtor 0x8BEDD0)
    ItemMap         m_mapAvatarItem;            // +0x2030 slot -> avatar item (owned)
    ItemMap         m_mapTempInvenItem;         // +0x203C slot - 13 -> inventory item (owned)
    BYTE            m_byInventorySize;          // +0x2048 the inventory size of the spawn packet - 13
    BYTE            m_abyPad2049[3];            // +0x2049
    LList<SBuffToken>::Type m_listBuffTokens;   // +0x204C the own token buffs (CICharactor::ReadSpawnPosition)
    DWORD           m_adwPendingAction[3];      // +0x2058 ResetPendingAction
    int             m_bFadeOut;                 // +0x2064 FADE_*
    SIntLerp        m_fade;                     // +0x2068 the model alpha
    BYTE            m_bFreePvpMode;             // +0x2088
    BYTE            m_byDailyPK;                // +0x2089
    WORD            m_wTotalPK;                 // +0x208A
    DWORD           m_dwPKPenaltyPoint;         // +0x208C
    BYTE            m_byAccountFlags;           // +0x2090 1 in the preview
    BYTE            m_abyPad2091[3];            // +0x2091
    DWORD           m_dwAccountId;              // +0x2094
    LWString        m_strJobAlias;              // +0x2098
    DWORD           m_dwJobData0;               // +0x20B4 the three job dwords of the user spawn block
    DWORD           m_dwJobData1;               // +0x20B8
    DWORD           m_dwJobData2;               // +0x20BC
    DWORD           m_dwUnknown20C0;            // +0x20C0
    DWORD           m_dwUnknown20C4;            // +0x20C4
    DWORD           m_dwUnknown20C8;            // +0x20C8 not initialised
    DWORD           m_dwUnknown20CC;            // +0x20CC
    CQuestManager*  m_pQuestManager;            // +0x20D0 owned (new 0x40)
    CCOSDataMgr*    m_pCosDataMgr;              // +0x20D4 owned (new 0x18)
    BYTE            m_byMaxLevel;               // +0x20D8
    BYTE            m_byUnknown20D9;            // +0x20D9 1 when bit 0 of the spawn's controller flags is clear
    WORD            m_wPad20DA;                 // +0x20DA
    DWORD           m_dwUnknown20DC;            // +0x20DC
    DWORD           m_dwUnknown20E0;            // +0x20E0
    DWORD           m_dwAreaId;                 // +0x20E4 0x10001 after construction; QuerySiegeFortress
                                                //         keys on its low word
    ParticleVector  m_vecAbsorptionParticles;   // +0x20E8 pooled (g_poolAbsorptionParticle)
    DWORD           m_dwUnknown20F8;            // +0x20F8
    SDungeonState   m_dungeonState;             // +0x20FC
    SDungeonEntry   m_aDungeon[1];              // +0x20FF ICPlayer.h asserts the index is 0
    BYTE            m_abyPad2105[3];            // +0x2105
    LSet<CIEntity*>::Type m_playerAttachedEntities;  // +0x2108 (ClearPlayerAttachedEntities)
    DWORD           m_dwUnknown2114;            // +0x2114 not initialised

private:
    CICPlayer(const CICPlayer&);              // not defined
    CICPlayer& operator=(const CICPlayer&);   // not defined
};

// The local character (published by the constructor, cleared by OnDestroy) and its GID.
extern CICPlayer* g_pLocalPlayer;      // 0x00EEF5EC
extern DWORD      g_dwLocalPlayerGID;  // 0x00EEF5E8

C_ASSERT(sizeof(LMap<BYTE, CSOItem*>::Type) == 0x0C);
C_ASSERT(sizeof(LList<SBuffToken>::Type) == 0x0C);
C_ASSERT(sizeof(LVector<stAbsorptionParticle*>::Type) == 0x10);
C_ASSERT(sizeof(LSet<CIEntity*>::Type) == 0x0C);
C_ASSERT(offsetof(CICPlayer, m_strStallMessage)        == 0x82C);
C_ASSERT(offsetof(CICPlayer, m_dwUnknown848)           == 0x848);
C_ASSERT(offsetof(CICPlayer, m_strCharName)            == 0x84C);
C_ASSERT(offsetof(CICPlayer, m_byLevel)                == 0x868);
C_ASSERT(offsetof(CICPlayer, m_qwExpOffset)            == 0x870);
C_ASSERT(offsetof(CICPlayer, m_dwSkillExpOffset)       == 0x878);
C_ASSERT(offsetof(CICPlayer, m_wStrength)              == 0x87C);
C_ASSERT(offsetof(CICPlayer, m_wIntellect)             == 0x87E);
C_ASSERT(offsetof(CICPlayer, m_dwSkillPoints)          == 0x880);
C_ASSERT(offsetof(CICPlayer, m_wStatPoints)            == 0x884);
C_ASSERT(offsetof(CICPlayer, m_byHwanCount)            == 0x886);
C_ASSERT(offsetof(CICPlayer, m_byHwanCountTarget)      == 0x887);
C_ASSERT(offsetof(CICPlayer, m_byHwanOrbsInFlight)     == 0x888);
C_ASSERT(offsetof(CICPlayer, m_dwGatheredExp)          == 0x88C);
C_ASSERT(offsetof(CICPlayer, m_abyEquipSlotIndex)      == 0x890);
C_ASSERT(offsetof(CICPlayer, m_aEquipItems)            == 0x8A0);
C_ASSERT(offsetof(CICPlayer, m_mapAvatarItem)          == 0x2030);
C_ASSERT(offsetof(CICPlayer, m_mapTempInvenItem)       == 0x203C);
C_ASSERT(offsetof(CICPlayer, m_byInventorySize)        == 0x2048);
C_ASSERT(offsetof(CICPlayer, m_listBuffTokens)         == 0x204C);
C_ASSERT(offsetof(CICPlayer, m_adwPendingAction)       == 0x2058);
C_ASSERT(offsetof(CICPlayer, m_bFadeOut)               == 0x2064);
C_ASSERT(offsetof(CICPlayer, m_fade)                   == 0x2068);
C_ASSERT(offsetof(CICPlayer, m_bFreePvpMode)           == 0x2088);
C_ASSERT(offsetof(CICPlayer, m_byDailyPK)              == 0x2089);
C_ASSERT(offsetof(CICPlayer, m_wTotalPK)               == 0x208A);
C_ASSERT(offsetof(CICPlayer, m_dwPKPenaltyPoint)       == 0x208C);
C_ASSERT(offsetof(CICPlayer, m_byAccountFlags)         == 0x2090);
C_ASSERT(offsetof(CICPlayer, m_dwAccountId)            == 0x2094);
C_ASSERT(offsetof(CICPlayer, m_strJobAlias)            == 0x2098);
C_ASSERT(offsetof(CICPlayer, m_dwJobData0)             == 0x20B4);
C_ASSERT(offsetof(CICPlayer, m_dwJobData2)             == 0x20BC);
C_ASSERT(offsetof(CICPlayer, m_dwUnknown20C0)          == 0x20C0);
C_ASSERT(offsetof(CICPlayer, m_dwUnknown20CC)          == 0x20CC);
C_ASSERT(offsetof(CICPlayer, m_pQuestManager)          == 0x20D0);
C_ASSERT(offsetof(CICPlayer, m_pCosDataMgr)            == 0x20D4);
C_ASSERT(offsetof(CICPlayer, m_byMaxLevel)             == 0x20D8);
C_ASSERT(offsetof(CICPlayer, m_byUnknown20D9)          == 0x20D9);
C_ASSERT(offsetof(CICPlayer, m_dwUnknown20DC)          == 0x20DC);
C_ASSERT(offsetof(CICPlayer, m_dwAreaId)               == 0x20E4);
C_ASSERT(offsetof(CICPlayer, m_vecAbsorptionParticles) == 0x20E8);
C_ASSERT(offsetof(CICPlayer, m_dwUnknown20F8)          == 0x20F8);
C_ASSERT(offsetof(CICPlayer, m_dungeonState)           == 0x20FC);
C_ASSERT(offsetof(CICPlayer, m_aDungeon)               == 0x20FF);
C_ASSERT(offsetof(CICPlayer, m_playerAttachedEntities) == 0x2108);
C_ASSERT(offsetof(CICPlayer, m_dwUnknown2114)          == 0x2114);
C_ASSERT(sizeof(CICPlayer) == 0x2118);

// 0x00EF1B44: the CICPlayer runtime-class record (defined in CICPlayer.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICPlayerRuntimeClass;
