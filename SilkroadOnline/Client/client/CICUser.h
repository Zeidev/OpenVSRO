#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LWString
#include "CICharactor.h"

class CCObjAnimation;
struct SGuildRecord;
struct SNGFontVertex;

// CICUser (RTTI .?AVCICUser@@; original D:\vss-od\Silkroad\Client\client\ICUser.cpp): a player
// character - the other players, and through CICPlayer (ctor 0x9DA6D0, own members from 0x82C) the
// local one; also the base of CICScriptObj (ctor 0x9E4520). Base CICharactor @0 directly (not
// CICNonuser). sizeof 0x82C: the factory CreateObject (0x9DC310) allocates 2092 bytes. Unlike the
// other character classes it has no CClassLink list entry of its own: the user loops walk the
// CICharactor list (CClassLink<CICharactor> at +0x274, statics 0xEC4CEC..) with an IsKindOf test.
//
// Primary vftable 0xDE2E7C (55 slots: CICharactor's 0-54, no new slot), CAnimationCallback table
// 0xDE2E6C (CICharactor's entries). Overridden slots: 0-2, 7 OnCreate (empty), 9 Update, 10 Render,
// 15 OnTransformChanged, 16 RefreshModel, 19 Despawn, 20 IsVisible, 22 LoadReferenceData,
// 23 ReadSpawnPosition, 24 LoadReferenceModel, 25 ReadSpawnData, 27 ApplySpawnPosition, 42 CanAttack,
// 51 HandleEvent, 52 ResetReferenceData, 53 OnPendingStateEntered, 54 OnPendingStateLeft. Runtime-class
// record 0xEF1BC0, class id 0xEF1BCC.
//
// The model is a CCObjCharacter (0x1A4 bytes) - the equipment-wearing CCObjAnimation.
class CICUser : public CICharactor
{
public:
    // Bits of m_byNameEffects (the attached effect over the name; UpdateNameEffects).
    enum
    {
        NAME_FLAG          = 0x01,   // SetNameFlag: the name-flag icon left of the name
        NAME_HOSTILE       = 0x02,   // SetHostileFlag: effect 0x8000001E
        NAME_GUILD_WAR     = 0x04,   // a guild at war with the local one: effect 0x80000028
        NAME_PVP_CAPE      = 0x08,   // a PVP cape outside a siege: effect 0x8000002C + cape - 1
    };
    // Values of m_byPvpCape (1..5; 0 and 0xFF = none).
    enum
    {
        PVP_CAPE_NONE   = 0xFF,
        PVP_CAPE_YELLOW = 5,         // hostile to every cape, the own colour included
    };
    // Values of m_bySiegeAuthority (one bit each; the title text of SetSiegeAuthority).
    enum
    {
        SIEGE_COMMANDER       = 0x01,
        SIEGE_SUBCOMMANDER    = 0x02,
        SIEGE_BATTLEMANAGER   = 0x04,
        SIEGE_PRODUCTMANAGER  = 0x08,
        SIEGE_TRAINERMANAGER  = 0x10,
        SIEGE_ENGINEER        = 0x20,
    };
    // Bits of CICharactor::m_dwPendingStateMask the user sets (the states whose entry / exit reach
    // OnPendingStateEntered / OnPendingStateLeft).
    enum
    {
        STATE_BIT_WEAPON_AURA = 0x0200,  // the weapon aura effect of visual 2 / 3
        STATE_BIT_SWORD_CHAIN = 0x2000,  // the sword afterimages
        STATE_BIT_8000        = 0x8000,
    };
    // Bits of GetCombatRelationFlags.
    enum
    {
        RELATION_GUILD_WAR   = 0x10,     // IsGuildAtWar
        RELATION_JOB         = 0x20,     // a job (object kind other than KIND_DEFAULT)
        RELATION_PVP_CAPE    = 0x40,     // wears a PVP cape
        RELATION_SIEGE       = 0x80,     // the local character is in a siege fortress
    };

    // 0x9DC100 (slot 0): the runtime-class record 0x00EF1BC0. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9DC110 (slot 1): the class id dword 0x00EF1BCC. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9DC120; scalar deleting dtor 0x9DC380 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICUser();

    // 0x9DB550 (slot 7, `retn 4`): nothing.
    virtual void OnCreate(void* pCreateParam);
    // 0x9DE6A0 (slot 9): mount the ride named by the spawn packet once it exists, animate the stall
    // model, refresh the name effects, then CICharactor::Update.
    virtual void Update();
    // 0x9DD350 (slot 10): drawn only when ShouldDisplay; the stall model and the equipment cooldown bar.
    virtual void Render();
    // 0x9DEA30 (slot 15): with TRANSFORM_STATUS draw the job / name-flag / siege / guild icons and the
    // guild label around the name; then CICharactor's handler.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9DB940 (slot 16, UpdateModel): with a loaded model, recolour the equipment and refresh it.
    virtual void RefreshModel();
    // 0x9DAF10 (slot 19): states 4 / 6 / 7 of the visibility mode despawn immediately; the name leaves
    // the name map first.
    virtual void Despawn(int bImmediate);
    // 0x9DB140 (slot 20, CanSelect): CICharactor's test and ShouldDisplay.
    virtual bool IsVisible();
    // 0x9DBC30 (slot 22): CICharactor's, then the user reference block of the spawn message.
    virtual void LoadReferenceData(CMsgStreamBuffer* pMsg);
    // 0x9DDC40 (slot 23, ReadSpawnPositionAndState): CICharactor's block, then the user block (name,
    // job, PK state, ride, guild, stall, equipment cooldown, event team).
    virtual void ReadSpawnPosition(CMsgStreamBuffer* pMsg);
    // 0x9DADE0 (slot 24): CIGIDObject's model, then the body shape.
    virtual void LoadReferenceModel(int nFlags);
    // 0x9DE2F0 (slot 25, ReadSpawn): the spawn reader of a user (equipment, avatar items, transform).
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9DBCC0 (slot 27, InitializeSpawn): the object kind of the local character / a model refresh,
    // the Hwan mode of the spawn packet, then CICharactor's.
    virtual void ApplySpawnPosition();
    // 0x9DE780 (slot 42): event teams, CICharactor's rule, siege relations, PVP capes, job suits and
    // hostile guilds.
    virtual bool CanAttack(int bForce);
    // 0x9DB010 (slot 51, GetModelSlotSix): the item shown in equipment slot 6.
    virtual INT_PTR HandleEvent();
    // 0x9DB160 (slot 52): job type 0, job level 1, then CICharactor's.
    virtual void ResetReferenceData();
    // 0x9DB9E0 (slot 53, OnStateEnter): STATE_BIT_WEAPON_AURA / STATE_BIT_SWORD_CHAIN effects.
    virtual void OnPendingStateEntered(DWORD dwStateBit);
    // 0x9DB180 (slot 54, OnStateExit): the action-flag rule, then the end of those effects.
    virtual void OnPendingStateLeft(DWORD dwStateBit);

public:
    // 0x9DBF50: CICharactor base, the four strings, the CCObjCharacter model and the user defaults.
    CICUser();

    // 0x9DC310: factory create entry: MemCacheAlloc(0x82C) + ctor; NULL when the allocation fails.
    static CICUser* CreateObject();
    // 0x9DACF0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICUser* pObject);

    // --- accessors (inlined in the original) ----------------------------------------------------------
    // 0x9DAFB0 / 0x9DB100: the stall title / the guild name.
    LWString* GetStallName() { return &m_strStallName; }
    LWString* GetGuildName() { return &m_strGuildName; }
    // 0x9DB0F0: the guild record (NULL without a guild).
    SGuildRecord* GetGuild() { return m_pGuild; }
    // 0x9DAD40 / 0x9DAD30: the name-flag / hostile bits of m_byNameEffects.
    BYTE HasNameFlag() { return m_byNameEffects & NAME_FLAG; }
    bool HasHostileFlag() { return (m_byNameEffects & NAME_HOSTILE) != 0; }
    // 0x9DB080: m_byNameEffects.
    BYTE GetNameEffects() { return m_byNameEffects; }
    // 0x9DB000: the equipment cooldown seconds (0: no bar).
    BYTE GetEquipCooldownSeconds() { return m_byEquipCooldownSeconds; }
    // 0x9DB060 / 0x9DB070: m_byInCombat.
    BYTE SetInCombat(BYTE byValue) { m_byInCombat = byValue; return byValue; }
    BYTE GetInCombat() { return m_byInCombat; }
    // 0x9DB090: m_byScrollMode.
    BYTE SetScrollMode(BYTE byValue) { m_byScrollMode = byValue; return byValue; }
    // 0x9DB0B0 / 0x9DB0D0, 0x9DB0C0 / 0x9DB0E0: job type and job level.
    BYTE SetJobType(BYTE byValue) { m_byJobType = byValue; return byValue; }
    BYTE GetJobType() { return m_byJobType; }
    BYTE SetJobLevel(BYTE byValue) { m_byJobLevel = byValue; return byValue; }
    BYTE GetJobLevel() { return m_byJobLevel; }
    // 0x9DB200 / 0x9DB210: the PVP cape.
    BYTE SetPvpCape(BYTE byValue) { m_byPvpCape = byValue; return byValue; }
    BYTE GetPvpCape() { return m_byPvpCape; }
    // 0x9DB220 / 0x9DB230: m_dwUnknown828.
    DWORD SetUnknown828(DWORD dwValue) { m_dwUnknown828 = dwValue; return dwValue; }
    DWORD GetUnknown828() { return m_dwUnknown828; }

    // --- members ----------------------------------------------------------------------------------------
    // 0x9D4DE0: the id of the guild (0 without a guild).
    DWORD GetGuildId();
    // 0x9DAD50: false while the game hides this user's siege side (the local character never hides).
    bool ShouldDisplay();
    // 0x9DADB0 / 0x9DB560: set or clear NAME_FLAG / NAME_HOSTILE (the hostile bit also switches the
    // attached effect while no PVP cape and no m_dwUnknown828 override it).
    void SetNameFlag(BYTE bOn);
    void SetHostileFlag(BYTE bOn);
    // 0x9DB970: bit 1 = hostile, bit 0 = name flag.
    void ApplyHostileAndNameFlags(BYTE byFlags);
    // 0x9DAFE0 (SetModeAndStamp): start the equipment cooldown bar of bySeconds (0 = none).
    void StartEquipCooldown(BYTE bySeconds);
    // 0x9DB110: hand the guild record back to the guild manager.
    void ReleaseGuildData();
    // 0x9DB840: the siege / event-team attachment of the model (flags on the back).
    void UpdateEquipmentColor();
    // 0x9DC3A0: the stall title, shown as "[name]".
    void SetStallName(const LWString* pName);
    // 0x9DC460 (SetGuildByName): acquire the guild record of pName / dwGuildId from the guild manager,
    // update its emblems, store the name; release the previous record.
    void SetGuildByName(const LWString* pName, DWORD dwGuildId, DWORD dwCrestRevision, DWORD dwUnionId,
                        DWORD dwUnionCrestRevision);
    // 0x9DC520: the grant name of the spawn packet / the guild packets, for the guild label.
    void SetGrantName(LWString strGrantName);
    // 0x9DC590 (SetJobType): the siege authority and its title text.
    void SetSiegeAuthority(BYTE byAuthority);
    // 0x9DD040: open (stall model, state 15, the title label) or close the stall; the local
    // character's pets follow into / out of state 15.
    void SetStallOpen(int bOpen);
    // 0x9DD620: start (bOn) or end the Hwan effect; with byLink the party members get the link start.
    void SetHwanEffect(int bOn, int nParam, BYTE byLink);
    // 0x9DD8A0 (IsGuildRegistered): the guild is in the guild-war map of the local guild.
    bool IsGuildAtWar();
    // 0x9DD8F0: the RELATION_* bits.
    BYTE GetCombatRelationFlags();
    // 0x9DDB00: switch the attached name effect to the NAME_* bits, then recompute the PVP-cape and
    // guild-war bits for the next frame.
    void UpdateNameEffects();

    // --- the model (forwarders 0x9DAF50 .. 0x9DAFA0 to the CCObjCharacter) -----------------------------
    // 0x9DAF50: the item shown in equipment slot nSlot.
    DWORD GetEquipmentItem(int nSlot);
    // 0x9DAF70: show dwItemId with its plus value in equipment slot nSlot.
    void SetEquipVisual(int nSlot, DWORD dwItemId, BYTE byPlus);
    // 0x9DAF80 / 0x9DAF90: show / remove the visuals of an avatar item.
    void ApplyItemVisualChange(DWORD dwItemId);
    void RemoveItemVisuals(DWORD dwItemId);
    // 0x9DAFA0: back to the bare model.
    void ResetEquipment();

    // --- module functions of ICUser.cpp -----------------------------------------------------------------
    // 0x9DB8B0: the object kind a job suit gives (1 trader, 2 thief, 3 hunter; 4 = none / no suit).
    static BYTE GetJobKindFromItem(DWORD dwItemId);
    // 0x9DAE10: the local character is in an event team or a siege fortress.
    static bool IsInEventOrSiege();
    // 0x9DBD10: recolour the names of every user.
    static void UpdateAllUserNameColors();
    // 0x9DB020 / 0x9DB040 (two identical copies): recolour the name of the character named strName.
    static void UpdateNameColorByName(const LWString& strName);
    // 0x9DCEB0 / 0x9DCF00: recolour the characters of the party members (g_charDependentData.m_party.listMembers); the second
    // also whitens the names of the ones without PK state that cannot be attacked.
    static void UpdateListedNameColors();
    static void UpdateListedNameColorsAndReset();

private:
    // 0x9DAE50 (a tail chunk of UpdateEquipmentColor): the event-team attachment (team 0 -> 3, 1 -> 4).
    void ApplyEventTeamAttachment();
    // 0x9DB750 (a tail chunk of UpdateEquipmentColor): the siege attachment by guild relation.
    void ApplySiegeAttachment();
    // The parts of OnTransformChanged (0x9DEA30).
    void DrawNameIcons(SNGFontVertex* quad);
    void DrawSiegeIcon(SNGFontVertex* quad, const D3DXVECTOR3* pScreen);
    void DrawGuildLabel(const D3DXVECTOR3* pScreen);

public:
    // Statics of ICUser.cpp.
    static int   s_nRenderCount;            // 0x00EF1BBC users drawn (Render)
    static BYTE  s_bySpawnHwanLevel;        // 0x00EF1BB8 LoadReferenceData -> ApplySpawnPosition (SetHwanMode)
    static BYTE  s_bySpawnNameFlags;        // 0x00EF1BB9 LoadReferenceData -> ReadSpawnData (ApplyHostileAndNameFlags)
    static BYTE  s_byCooldownTenths;        // 0x00EF1C00 elapsed tenths of the last drawn cooldown bar
    static float s_fCooldownShrink;         // 0x00EF1C04 its shrink in pixels (0.48 per tenth)

public:
    CCObjAnimation* m_pStallModel;          // +0x78C the stall model while the stall is open (owned)
    DWORD           m_dwStallItemId;        // +0x790 item whose visual is the stall model (0: by race)
    BYTE            m_byBodyShape;          // +0x794 spawn reference block; CCObjCharacter::SetBodyShape
    BYTE            m_abyPad795[3];         // +0x795
    LWString        m_strStallName;         // +0x798 "[title]" of the open stall
    BYTE            m_byUnknown7B4;         // +0x7B4 1 after construction (getter 0x9DAFC0, dead)
    BYTE            m_byNameEffects;        // +0x7B5 NAME_* bits wanted
    BYTE            m_byAppliedNameEffects; // +0x7B6 NAME_* bits the attached effect shows
    BYTE            m_byPad7B7;             // +0x7B7
    DWORD           m_dwEquipCooldownStart; // +0x7B8 GetTickCount at StartEquipCooldown
    BYTE            m_byEquipCooldownSeconds; // +0x7BC
    BYTE            m_byInCombat;           // +0x7BD spawn
    BYTE            m_byJobType;            // +0x7BE spawn; 0 after ResetReferenceData
    BYTE            m_byJobLevel;           // +0x7BF spawn; 1 after ResetReferenceData
    BYTE            m_byScrollMode;         // +0x7C0 spawn
    BYTE            m_abyPad7C1[3];         // +0x7C1
    SGuildRecord*     m_pGuild;               // +0x7C4 guild record (guild manager)
    LWString        m_strGrantName;         // +0x7C8 shown as " * name" in the guild label
    LWString        m_strGuildName;         // +0x7E4
    LWString        m_strSiegeTitle;        // +0x800 text of the siege authority
    BYTE            m_bySiegeAuthority;     // +0x81C SIEGE_* bit
    BYTE            m_byEventTeam;          // +0x81D 0 / 1 in a team event, 0xFF none
    WORD            m_wPad81E;              // +0x81E
    DWORD           m_dwWeaponAuraEffect;   // +0x820 effect id started for STATE_BIT_WEAPON_AURA (0: none)
    BYTE            m_byPvpCape;            // +0x824 PVP_CAPE_* (0xFF after construction)
    BYTE            m_abyPad825[3];         // +0x825
    DWORD           m_dwUnknown828;         // +0x828 nonzero: the hostile bit leaves the attached effect alone

private:
    CICUser(const CICUser&);              // not defined
    CICUser& operator=(const CICUser&);   // not defined
};

// 0x9DB5E0 (free, cdecl; ICUser.cpp): the equipment slot of an item type word (0 head .. 5 boots,
// 6 weapon, 7 shield, 8 job suit, 9 earring, 10 necklace, 11 ring), or -1.
int GetEquipSlotFromTypeId(WORD wTypeId);

C_ASSERT(sizeof(LWString) == 0x1C);
C_ASSERT(offsetof(CICUser, m_pStallModel)           == 0x78C);
C_ASSERT(offsetof(CICUser, m_dwStallItemId)         == 0x790);
C_ASSERT(offsetof(CICUser, m_byBodyShape)           == 0x794);
C_ASSERT(offsetof(CICUser, m_strStallName)          == 0x798);
C_ASSERT(offsetof(CICUser, m_byUnknown7B4)          == 0x7B4);
C_ASSERT(offsetof(CICUser, m_byNameEffects)         == 0x7B5);
C_ASSERT(offsetof(CICUser, m_byAppliedNameEffects)  == 0x7B6);
C_ASSERT(offsetof(CICUser, m_dwEquipCooldownStart)  == 0x7B8);
C_ASSERT(offsetof(CICUser, m_byEquipCooldownSeconds) == 0x7BC);
C_ASSERT(offsetof(CICUser, m_byInCombat)            == 0x7BD);
C_ASSERT(offsetof(CICUser, m_byJobType)             == 0x7BE);
C_ASSERT(offsetof(CICUser, m_byJobLevel)            == 0x7BF);
C_ASSERT(offsetof(CICUser, m_byScrollMode)          == 0x7C0);
C_ASSERT(offsetof(CICUser, m_pGuild)                == 0x7C4);
C_ASSERT(offsetof(CICUser, m_strGrantName)          == 0x7C8);
C_ASSERT(offsetof(CICUser, m_strGuildName)          == 0x7E4);
C_ASSERT(offsetof(CICUser, m_strSiegeTitle)         == 0x800);
C_ASSERT(offsetof(CICUser, m_bySiegeAuthority)      == 0x81C);
C_ASSERT(offsetof(CICUser, m_byEventTeam)           == 0x81D);
C_ASSERT(offsetof(CICUser, m_dwWeaponAuraEffect)    == 0x820);
C_ASSERT(offsetof(CICUser, m_byPvpCape)             == 0x824);
C_ASSERT(offsetof(CICUser, m_dwUnknown828)          == 0x828);
C_ASSERT(sizeof(CICUser) == 0x82C);

// 0x00EF1BC0: the CICUser runtime-class record (defined in CICUser.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICUserRuntimeClass;
