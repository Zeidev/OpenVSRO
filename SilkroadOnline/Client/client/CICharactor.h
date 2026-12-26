#pragma once

#include <stddef.h>      // offsetof
#include <d3d9.h>        // D3DLIGHT9
#include <d3dx9math.h>   // D3DXVECTOR2, D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LList, LSet, LMap, LVector, LWString
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CIGIDObject.h"
#include "SICharInfo.h"
#include "SInterp.h"
#include "SNavPosition.h"
#include "SAbnormalState.h"
#include "SStateHandlerSlot.h"
#include "SMovementCtl.h"
#include "SCharLodData.h"
#include "SHealthUpdate.h"
#include "SAttachedEffectInfo.h"

class CMsgStreamBuffer;
struct SCharacterRecord;
struct SSkillLight;
struct SSkillAfterimage;
struct SSkillEffectDef;

// CICharactor (RTTI .?AVCICharactor@@; original D:\vss-od\Silkroad\Client\client\ICharactor.cpp).
// Bases (RTTI PMD): CIGIDObject @0, SICharInfo @0x254 (the 0x20-byte move/speed record). The
// CAnimationCallback base inherited through CIObject sits at +0x54. sizeof 0x78C: the factory
// CreateObject (0x9D2EE0) allocates 1932 bytes and CICNonuser / CIParticleObj place their first own
// member at 0x78C. Own members 0x274..0x78B.
//
// Primary vftable 0xDE256C (54 slots: 0-33 CIGIDObject's, 34-53 new); the CAnimationCallback table at
// 0xDE2560 overrides slot 0 (OnAnimationEvent 0x9CB980). Direct base of CICNonuser, CICUser (->
// CICPlayer), CICNPC, CICRide, CICScriptObj, CICATStruct, CICCos, CICGuard, CICMonster,
// CIParticleObj and CICMonsterNPC.
//
// Overridden base slots: 0-2 (metadata / dtor), 5 OnTimer, 8 OnDestroy (ClearRideLinks), 9 Update,
// 10 Render, 13 OnEntityMessage (QueryModelInterface), 14 OnRegionShift (SetEffectOption),
// 15 OnTransformChanged (OnMessage), 20 IsVisible (CanSelect), 21 CanDisplay, 22 LoadReferenceData,
// 23 ReadSpawnPosition (ReadSpawnPositionAndState), 27 ApplySpawnPosition (InitializeSpawn),
// 28 UpdateModelHeight, 29 SetName, 31 GetRefObjId (GetEffectiveReferenceId).
//
// The character states: 16 bits in m_wActiveStates, each with a handler entry in the global table
// g_aStateHandlers (0xEC5FC0) and a scratch slot in m_aStateSlot.
class CICharactor : public CIGIDObject, public SICharInfo
{
public:
    // Kinds of OnTransformChanged besides CIObject's REMOVED / POSITION / ANGLE.
    enum
    {
        TRANSFORM_STATUS = 4,     // redraw the status bars (slot 38)
    };
    // Character timers (CObjChild::AddTimer ids).
    enum
    {
        TIMER_LABEL_FADE     = 10,   // one-shot: clear the label text
        TIMER_MOVE_CHECK     = 11,   // every 3 s: snap to the destination when too far away
        TIMER_STATE_RESET    = 12,   // one-shot: back to state 3
        TIMER_MOVE_STOP      = 14,   // stop moving, enter state 1
    };
    // Values of m_byObjectKind (slot 43).
    enum
    {
        KIND_DEFAULT = 4,            // after construction; the only kind whose title is shown
    };

    // 0x9D2AB0 (slot 0): the runtime-class record 0x00EF1A5C. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9D2AC0 (slot 1): the class id dword 0x00EF1A68. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9D2900; scalar deleting thunk 0x9D2EC0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICharactor();

    // 0x9CA260 (slot 5): the character timers (TIMER_*).
    virtual void OnTimer(DWORD dwTimerId);
    // 0x9D0A30 (slot 8, ClearRideLinks): drop the rider / ride links on both sides.
    virtual void OnDestroy();
    // 0x9D1D60 (slot 9): the per-frame update.
    virtual void Update();
    // 0x9D20D0 (slot 10): draw the character (and its ride), its attached decorations and labels.
    virtual void Render();
    // 0x9C74F0 (slot 13, QueryModelInterface): message 0x10000001 returns the engine model.
    virtual INT_PTR OnEntityMessage(DWORD dwMessage, DWORD dwParam);
    // 0x9CD390 (slot 14, SetEffectOption): shift the model by the region-change offset, then every
    // attached decoration.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);
    // 0x9CF1B0 (slot 15, OnMessage).
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9D11C0 (slot 20, CanSelect): selectable = visible, not hidden, ride not hidden, and drawn in
    // capture mode.
    virtual bool IsVisible();
    // 0x9C75A0 (slot 21): neither visibility mode 4 nor hidden.
    virtual int CanDisplay();
    // 0x9D1220 (slot 22): the message is not read here.
    virtual void LoadReferenceData(CMsgStreamBuffer* pMsg);
    // 0x9D1300 (slot 23, ReadSpawnPositionAndState).
    virtual void ReadSpawnPosition(CMsgStreamBuffer* pMsg);
    // 0x9D17E0 (slot 27, InitializeSpawn).
    virtual void ApplySpawnPosition();
    // 0x9C7780 (slot 28): model height = scaled record height * 20.
    virtual void UpdateModelHeight();
    // 0x9CBB90 (slot 29): the name, decorated per class for the name label.
    virtual void SetName(const LWString* pName, int bRebuild);
    // 0x9C74A0 (slot 31, GetEffectiveReferenceId): the override ref object id, else the own one.
    virtual DWORD GetRefObjId();

    // 0x9C7620 (slot 33, IntersectBounds; CIGIDObject's slot): distance along the ray to the model's
    // bounding box, -1 when not visible / no model.
    virtual float IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir);

    // --- new slots ---
    // 0x9D15A0 (slot 34): read the custom-data block of the spawn packet.
    virtual void ReadCustomData(CMsgStreamBuffer* pMsg);
    // 0x52EA00 (slot 35, shared nullsub `retn 4`): TryEnterState calls it after every entry.
    virtual void OnStateEntered(int nState);
    // 0x9C74D0 (slot 36): the record of the override ref object, else the character record.
    virtual SObjectDefinition* GetEffectiveReferenceData();
    // 0x9CF530 (slot 37).
    virtual void SetWorldPosition(const NavPlace* pPlace);
    // 0x9D0DA0 (slot 38): draw the HP / MP bars over the character (OnTransformChanged kind 4).
    virtual void DrawStatusBars();
    // 0x52EA10 (slot 39) / 0x52EA20 (slot 40): store the maximum HP / MP; return it.
    virtual DWORD SetMaxHealth(DWORD dwMaxHealth);
    virtual DWORD SetMaxMana(DWORD dwMaxMana);
    // 0x9C9C80 (slot 41).
    virtual bool IsFriendly();
    // 0x9D02C0 (slot 42).
    virtual bool CanAttack(int nUnused);
    // 0x9C7A60 (slot 43) / 0x9C7A50 (slot 44): m_byObjectKind.
    virtual BYTE GetObjectKind();
    virtual BYTE SetObjectKind(BYTE byKind);
    // 0x9CFA00 (slot 45): play a named animation on the ride, the rider (default name) and self.
    // Returns the play handle of the own model (CIDecoSkill keeps it).
    virtual void* SetAnimation(LString* pName, int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags,
                              float fBlend, float fRange);
    // 0x9CFAC0 (slot 46): set the animation of a handle on the ride, the rider and self.
    virtual void SetAnimationState(LString* pName, int nIndex, DWORD dwParam);
    // 0x9CFB40 (slot 47): play a default animation on the ride, the rider (not a CICUser) and self.
    // Returns the play handle of the own model (the state handlers keep it in their slot).
    virtual void* PlayAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend,
                                float fRange);
    // 0x9CFC10 (slot 48): FindDefaultAnimation on the ride, the rider (not a CICUser) and self.
    virtual void SetAnimationOption(int nIndex, DWORD dwParam);
    // 0x9CFC80 (slot 49): SetDefaultAnimationSpeed on the ride, the rider and self.
    virtual void SetAnimationSpeed(int nIndex, float fWeight);
    // 0x9CFCF0 (slot 50): stop every animation command of the ride, the rider and self.
    virtual void ResetAnimation();
    // 0x52EA30 (slot 51): 0.
    virtual INT_PTR HandleEvent();
    // 0x9CA510 (slot 52).
    virtual void ResetReferenceData();
    // 0x52EA40 (slot 53, shared nullsub `retn 4`): TryEnterState calls it before the enter handler
    // of a state whose bit is in m_dwPendingStateMask.
    virtual void OnPendingStateEntered(DWORD dwStateBit);
    // Slot 54 does not exist in CICharactor's table (0xDE256C has 54 entries); LeaveState calls it
    // only for a pending-state bit, which only the descendants set. Declared here with an empty body
    // so the call is well-formed (behaviour-equivalent: never reached on a plain CICharactor). The
    // descendants' tables carry it: CICNonuser the shared nullsub 0x52EA50, CICUser (0xDE2E7C, 55
    // entries) its OnStateExit 0x9DB180 next to its slot-53 OnStateEnter 0x9DB9E0.
    virtual void OnPendingStateLeft(DWORD dwStateBit);

    // CAnimationCallback slot 0 (0x9CB980, this = the callback base at +0x54): kind 0 plays the event
    // sound, 5 / 6 switch the point light, 1 / 2 / 100 go to the active state handlers.
    virtual int OnAnimationEvent(int nKind, INT_PTR nParam, int nExtra);

public:
    // 0x9D2AD0
    CICharactor();

    // 0x9D2EE0: factory create entry: MemCacheAlloc(0x78C) + ctor; NULL when the allocation fails.
    static CICharactor* CreateObject();
    // 0x9C73E0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICharactor* pObject);

    // --- ported here (used by the slots above / by CIObject / CIGIDObject) ---
    // 0x9C76D0: leave every active state whose bit is in wMask.
    void ClearStatesByMask(WORD wMask);
    // 0x9C7670 (index name EnterState): run the leave handler of state nState (FR19: called on
    // clear).
    void LeaveState(BYTE nState);
    // 0x9CA320: restart the movement from SICharInfo and enter the matching states.
    void ApplyMovementState();
    // 0x9C7740: record height * model scale.
    float GetScaledHeight();
    // 0x9C7760 (inline): the record's configured height.
    float GetConfiguredHeight() { return (float)m_pLodData->nConfiguredHeight; }
    // 0x9C75C0 (inline): the BCRadius column of the character record (0 without a record).
    DWORD GetReferenceHeight();
    // 0x9C74C0 (inline): m_dwOverrideRefObjId.
    DWORD GetOverrideReferenceId() { return m_dwOverrideRefObjId; }
    // 0x9C7580 (inline): render-hidden or the hidden flag.
    BYTE IsHidden();
    // 0x9CE910 / 0x9CE930: the entity riding this character / the one it rides (NULL when none).
    CICharactor* GetRiderObject();
    CICharactor* GetRideObject();
    // 0x9C87B0 / 0x9C87E0: link the rider / the ride (NULL clears; clearing the ride also clears
    // m_dwUnknown2A4).
    void SetRiderGid(CIEntity* pRider);
    void SetRideGid(CIEntity* pRide);
    // 0x9C93E0: start blending the up-normal towards *pNormal.
    void SetOrientationTarget(const D3DXVECTOR3* pNormal);
    // 0x9C9350: start blending the scale towards preset nPreset.
    void SetScaleTarget(int nPreset);
    // 0x9C78F0 (inline): the two scale presets.
    void SetScaleFactors(float fX0, float fY0, float fX1, float fY1);
    // 0x9D0560: drawn while the capture mode (0xEEF5F4) is on: not for CICUser exactly; COS only when
    // it is the local character's ride; other non-player monsters only CICATStruct / CICNPC.
    int ShouldRenderInCapture();
    // The current place (CIObject +0x74..+0x8B) as a NavPlace record; the original passes the
    // address of those fields.
    NavPlace GetCurrentPlace() const;

    // --- states -----------------------------------------------------------------------------------
    // 0x9C9920: enter state nState with nParam: check the masks of its handler entry, leave the
    // states of its clear mask, run its enter handler, then OnStateEntered (slot 35). 0 = refused.
    BYTE TryEnterState(BYTE nState, INT_PTR nParam);
    // 0x9C8810: leave state nState when it is active.
    void ClearState(int nState);
    // 0x9CA2F0: riding (state 12) on / off.
    void SetRideState(BYTE bRiding);
    // 0x9CA430: switch the motion (0 stand, 2 walk, 3 run, 4 sit, 12) and enter its state.
    void SetMotionMode(BYTE byMotion);
    // 0x9C7B20: 0 outside visibility mode 1; else 1, or 2 / 3 in Hwan mode (by m_byUnknown2C3).
    BYTE GetStealthKind();
    // 0x9C7570 (inline): the action delay in ms (counts down; at 0 the character re-enters state 8).
    void SetActionDelay(int nMs) { m_nActionDelayMs = nMs; }
    // 0xA592F0: the loop motion of the standing states (m_aStateSlot[3].nTimer): with bStop, stop it;
    // otherwise play motion 6 while an action delay runs, else 0 (0 on the model alone when riding
    // or when the motion is missing). The extra motion m_nUnknown514 is stopped first.
    void UpdateLoopMotion(int bStop);

    // --- the state handlers of g_aStateHandlers (CICharactorStates.cpp; static initialiser 0xD772A0) --
    // Enter handlers get the active states before the entry, animation-event handlers the event
    // (nKind 1 / 2 / 100, nParam the play handle, nExtra the SAnimationEventKey of a kind-2 event).
    // State 1: 0xA59CC0 / 0xA59E30 / 0xA59400.
    void State1_Enter(int nPrevStates);
    void State1_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State1_Leave();
    // State 2 (a skill cast; the slot parameter is the CIDecoSkill): 0xA59FC0 / 0xA59970 / 0xA599D0.
    void State2_Enter(int nPrevStates);
    void State2_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State2_Leave();
    // State 3: 0xA5A160 / 0xA59430.
    void State3_Enter(int nPrevStates);
    void State3_Leave();
    // State 4: 0xA59F00 / 0xA59580 / 0xA595B0.
    void State4_Enter(int nPrevStates);
    void State4_Update();
    void State4_Leave();
    // State 5 (walk to the destination): 0xA595C0 / 0xA595F0 / 0xA59630.
    void State5_Enter(int nPrevStates);
    void State5_Update();
    void State5_Leave();
    // State 6: 0xA5A270 / 0xA59440.
    void State6_Enter(int nPrevStates);
    void State6_Leave();
    // State 7 (an idle emote): 0xA59460 / 0xA59540 / 0xA59560.
    void State7_Enter(int nPrevStates);
    void State7_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State7_Leave();
    // State 8 (standing): 0xA59640 / 0xA59660.
    void State8_Enter(int nPrevStates);
    void State8_Leave();
    // State 9 (moving): 0xA59680 / 0xA59710 / 0xA5A3F0 (footsteps) / 0xA5A6B0.
    void State9_Enter(int nPrevStates);
    void State9_Update();
    void State9_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State9_Leave();
    // State 10: 0xA59A00 / 0xA59A60 / 0xA59AA0.
    void State10_Enter(int nPrevStates);
    void State10_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State10_Leave();
    // State 11: 0xA59B10 / 0xA59B70 / 0xA59B90 (empty).
    void State11_Enter(int nPrevStates);
    void State11_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State11_Leave();
    // State 12 (riding): 0xA59BA0 / 0xA59BB0 (both empty).
    void State12_Enter(int nPrevStates);
    void State12_Leave();
    // State 13 (the slot parameter is a motion offset): 0xA59BC0 / 0xA59C30 / 0xA59C40.
    void State13_Enter(int nPrevStates);
    void State13_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    void State13_Leave();
    // State 14: 0xA59AC0 / 0xA59AF0.
    void State14_Enter(int nPrevStates);
    void State14_Leave();
    // State 15 (stall): 0xA5A330 / 0xA59C90.
    void State15_Enter(int nPrevStates);
    void State15_Leave();

    // --- action flags (m_dwActionFlags) -----------------------------------------------------------
    // 0x9C7B50
    bool HasActionFlag(DWORD dwFlag);
    // 0x9C9630 / 0x9C9650: set / toggle flags; flag 1 re-applies the attachment visibility rule.
    void AddActionFlags(DWORD dwFlags);
    void ToggleActionFlags(DWORD dwFlags);
    // 0x9C92A0: decide (rule kind nKind) whether the model's attachments are shown, and apply it.
    BYTE ApplyActionFlagRule(int nKind, int nArg1, BYTE byArg2, const void* pArg3, int nArg4, int nArg5,
                             int nArg6);
    // 0x9C8850 / 0x9C88A0 / 0x9C8900: the three rule kinds of ApplyActionFlagRule.
    BYTE ProcessActionFlagKind1(int nSub, BYTE byValue, BYTE* pbShow);
    BYTE ProcessActionFlagKind2(const void* pSource, int nKind, BYTE* pbShow);
    BYTE ProcessActionFlagKind3(int nSub, int nMode, int nValue, BYTE* pbShow);

    // --- health / labels --------------------------------------------------------------------------
    // 0x9C78A0 (inline)
    void SetHealth(DWORD dwHealth) { m_dwHealth = dwHealth; }
    // 0x9C7880: the health, at most the maximum.
    DWORD GetClampedHealth();
    // 0x9C78B0: add nDelta to the health (not below 0).
    void AddHealth(int nDelta);
    // 0x9C77C0: show pText over the character for 10 s in dwColor.
    void ShowChatMessage(const LWString* pText, DWORD dwColor);
    // 0x9C89A0: show pText over the character in dwColor until replaced (an empty text clears the
    // label); stops the label fade timer. CICUser's stall title.
    void SetLabelText(const LWString* pText, DWORD dwColor);
    // 0x9DAFD0 (inline): the stance (4: a stall).
    BYTE SetStance(BYTE byStance)               { m_byStance = byStance; return byStance; }
    // 0x9D0A80: draw the title, name and chat labels; the status bars through OnTransformChanged.
    void DrawNameLabels();
    // 0x9CEF40: the name label is drawn (game options, distance, kind).
    BOOL ShouldDrawName();
    // 0x9CF050: the status bars are drawn (game options, kind, party, selection).
    BOOL ShouldDrawStatusBars();
    // 0x9C7930: colour the name of a player / guard by the guild relation.
    void UpdateGuildNameColor();
    // 0x9CFD50: colour the name by kind, PK state, faction, guild war and party.
    void UpdateNameColor();
    // 0x9D02A0: store the PK state and recolour the name.
    void SetPkState(BYTE byState);
    // 0x9CA930: Hwan mode byMode; the title shows the matching Hwan level name.
    void SetHwanMode(BYTE byMode);

    // --- spawn record -------------------------------------------------------------------------------
    // 0x9C7AB0 / 0x9C7AD0
    void SetSpawnRegionId(const WORD* pRegionId);
    void SetSpawnPosition(const D3DXVECTOR3* pPos);
    // 0x9E4770: the wrapper of EquipGearByLevelImpl (0x9E3C40).
    BYTE EquipGearByLevel(BYTE byRace, int nGender, int nLevel, int nArmorClass, int nWeaponKind, int bRare);

    // --- model / transform --------------------------------------------------------------------------
    // 0x9CA600: load the model pPath, keeping the angle, position and object kind; the states restart.
    void ChangeModel(LString* pPath);
    // 0x9D1AC0: reload the model of the record's current AssocFileObj variant.
    void ReloadModelFromRecord();
    // 0x9CD090: transform into dwRefObjId (0 = back to the own object); players also show the
    // equipment items of pEquipItems.
    void SetTransformObject(DWORD dwRefObjId, const LList<DWORD>::Type* pEquipItems);
    // 0x9C9400: apply the ground-normal and scale blends to the model rotation.
    void UpdateOrientation();
    // 0x9C9AC0: start the coloured point light at *pPos (nothing without pParam).
    void StartColorEffect(const D3DXVECTOR3* pPos, const SSkillLight* pParam);
    // 0x9CF880: visibility mode byMode (1 invisible, 4 translucent). Always 1.
    BYTE SetVisibilityMode(BYTE byMode, int nParam2, BYTE byParam3);
    // 0x9CE950: stealth: hidden / translucent / visible against the local character's detection.
    void UpdateStealthVisibility();

    // --- ride -----------------------------------------------------------------------------------------
    // 0x9D05D0: put this rider on its ride's ride bone.
    void UpdateRiderTransform();
    // 0x9D0660: a ride in mode 2 follows its rider.
    void UpdateRideTransform();
    // 0x9CF600: get off the ride.
    void DetachRide();
    // 0x9CEC60: the ride when its record shows the ride for the rider, else this.
    CICharactor* GetDisplayCharacter();
    // 0x9CF6F0: the origin of an effect aimed at *pTarget, into *pOut.
    D3DXVECTOR3* ComputeEffectOrigin(const D3DXVECTOR3* pTarget, D3DXVECTOR3* pOut);

    // --- attached decorations / effects ---------------------------------------------------------------
    // 0x9CD050: adopt a decoration (m_decoList).
    void AddAttachedEntity(CIEntity* pDeco);
    // 0x9CCF50: leave state 2, delete every decoration and apply every pending health update.
    void ClearEffects();
    // 0x9CEC80: remove the attached entities through the entity manager.
    void ClearAttachedEntities();
    // 0x9CD2B0: finish every skill decoration of effect nEffectId.
    void RemoveAttachedEntitiesWithId(int nEffectId);
    // 0x9CDC20: the skill decoration of effect nEffectId, or NULL.
    CIEntity* FindEffectById(int nEffectId);
    // 0x9CE0D0: the effect id of the first skill decoration with a running animation, or 0.
    int GetActiveEffectId();
    // 0x9CD3F0 / 0x9CD480 / 0x9CD530: of the skill decorations, the effect definition with the highest
    // byLevel that has an afterimage file / a name (pName80) / an afterimage texture name.
    const SSkillEffectDef* FindHighestDetectionEffect(int* pnEffectId);
    const LString* GetHighestEffectName(int* pnEffectId);
    const SSkillAfterimage* GetHighestAfterimage();
    // 0x9CF960 / 0x9CD5C0: the single "attached" effect (m_dwAttachedEffectId).
    void SetAttachedEffect(int nEffectId);
    void ClearAttachedEffect();
    // 0x9CF270: start the buff effects of the spawn packet.
    void CreatePendingSkillEffects();
    // 0x9CF2F0: show (bShow) or remove the quest mark of an NPC.
    void UpdateStateEffect(int bShow);
    // 0x9CB7C0: spawn the absorption particles of the pending hits towards the local character.
    void SpawnPendingHitEffects();
    // 0x9C8A00: request a model refresh at the next Update (with the skill dwSkillId restarted
    // unless bPlain).
    void RequestModelRefresh(DWORD dwSkillId, BYTE bPlain);
    // 0x9D1A50 / 0x9CF3E0: queue a pending health change / apply the finished ones in order.
    void QueueHealthUpdate(SHealthUpdate* pUpdate);
    void ProcessHealthUpdates(SHealthUpdate* pUpdate);

    // --- stealth levels (32 kinds) ----------------------------------------------------------------
    // 0x9CDC90: the stealth levels this character's effects give (visibility modes 6 / 7 only).
    BOOL GetStealthLevels(DWORD adwLevels[32]);
    // 0x9CDD30 / 0x9CDF00: the detection / reveal levels and ranges of the attached effects.
    BOOL GetDetectionLevels(DWORD adwLevels[32], DWORD adwRanges[32]);
    BOOL CollectAttachedEffectLevels(DWORD adwLevels[32], DWORD adwRanges[32]);
    // 0x9D25E0: describe every server skill effect; returns the size of *pOut.
    int CollectAttachedEffectInfos(LVector<SAttachedEffectInfo>::Type* pOut);

    // --- abnormal states ------------------------------------------------------------------------------
    // 0x9CD5E0: show the abnormal-state bits dwMask on the model (effects, colours, speed).
    DWORD SetAbnormalStateMask(DWORD dwMask);
    // 0x9D21E0: store the record of abnormal-state bit dwBit.
    void SetAbnormalState(DWORD dwBit, const SAbnormalState* pState);
    // 0x9CF9A0: the record of abnormal-state bit dwBit, or NULL.
    SAbnormalState* FindAbnormalState(DWORD dwBit);
    // 0x9D2220: read the levels of the abnormal states dwMask from pMsg.
    void ReadAbnormalStates(DWORD dwMask, CMsgStreamBuffer* pMsg);
    // 0x9D2460: rebuild the 32 slots from the records of dwMask.
    void RefreshAbnormalStates(DWORD dwMask);

public:
    CClassLink<CICharactor>      m_charLink;             // +0x274 entry in the CICharactor object list
    // The attached decorations (CIDeco descendants: CIDecoSkill, ...). Each is CIEntity-derived; the
    // character calls their slots 14 (still alive), 15 (render) and 16 (model option) and deletes
    // the finished ones (ClearEffects / Update).
    LList<CIEntity*>::Type       m_decoList;             // +0x284
    // Pending health changes (QueueHealthUpdate 0x9D1A50 / ProcessHealthUpdates 0x9CF3E0): pooled
    // records applied in order once their hits have been shown (PoolReleaseHandle 0xA560B0).
    LList<SHealthUpdate*>::Type  m_healthUpdates;        // +0x290
    DWORD                        m_dwHealthUpdateTime;   // +0x29C g_dwFrameTime of the last queue change
    DWORD                        m_dwOverrideRefObjId;   // +0x2A0 0 = use m_dwRefObjId (GetRefObjId)
    DWORD                        m_dwUnknown2A4;         // +0x2A4 cleared with the ride link
    BYTE                         m_byUnknown2A8;         // +0x2A8
    BYTE                         m_byRideMode;           // +0x2A9 0: a rider snaps to the ride's bone; 2: the ride follows its rider
    WORD                         m_wPad2AA;              // +0x2AA
    DWORD                        m_dwRideEntityId;       // +0x2AC entity id of the ride (SetRideGid)
    DWORD                        m_dwRiderEntityId;      // +0x2B0 entity id of the rider (SetRiderGid)
    LSet<CIEntity*>::Type        m_attachedEntities;     // +0x2B4 entities removed with the character (ClearAttachedEntities)
    BYTE                         m_bDrawnByRide;         // +0x2C0 set while the ride renders this rider
    BYTE                         m_byQuestMarkState;     // +0x2C1 quest mark shown over an NPC; 0xFF = none (UpdateStateEffect)
    BYTE                         m_byVisibilityMode;     // +0x2C2 4 = not displayed (SetVisibilityMode)
    BYTE                         m_byUnknown2C3;         // +0x2C3 SetVisibilityMode third argument (GetStealthKind)
    DWORD                        m_dwAbnormalMask;       // +0x2C4 abnormal-state bits shown on the model (SetAbnormalStateMask)
    LMap<DWORD, SAbnormalState>::Type m_abnormalStates;  // +0x2C8 by state bit
    LVector<SAbnormalState>::Type     m_abnormalSlots;   // +0x2D4 32 slots, one per bit
    BYTE                         m_bNormalPending;       // +0x2E4 SetOrientationTarget
    BYTE                         m_abyPad2E5[3];         // +0x2E5
    SInterpVec3                  m_normalBlend;          // +0x2E8 up-normal (ground slope), 0.3 s
    SInterpVec2                  m_scaleBlend;           // +0x328 scale, 0.1 s
    D3DXVECTOR2                  m_avScalePreset[2];     // +0x358 SetScaleFactors / SetScaleTarget
    BYTE                         m_bPointLightActive;    // +0x368 StartColorEffect 0x9C9AC0
    BYTE                         m_abyPad369[3];         // +0x369
    D3DLIGHT9                    m_pointLight;           // +0x36C point light (diffuse = 2 * fade)
    DWORD                        m_adwUnknown3D4[3];     // +0x3D4
    SInterpFloat                 m_aLightFade[3];        // +0x3E0 red / green / blue fade to 0
    BYTE                         m_bMovementFrozen;      // +0x440 riding (state 12): no movement restart / move check
    BYTE                         m_byUnknown441;         // +0x441
    WORD                         m_wPad442;              // +0x442
    float                        m_fUnknown444;          // +0x444
    BYTE                         m_byUnknown448;         // +0x448 1: no death state; 2: no abnormal colour
    BYTE                         m_abyPad449[3];         // +0x449
    float                        m_fUnknown44C;          // +0x44C
    DWORD                        m_dwUnknown450;         // +0x450 100 after ResetReferenceData
    DWORD                        m_dwMana;               // +0x454 100 after ResetReferenceData (DrawStatusBars)
    DWORD                        m_dwMaxHealth;          // +0x458 SetMaxHealth (slot 39)
    DWORD                        m_dwMaxMana;            // +0x45C SetMaxMana (slot 40)
    DWORD                        m_dwHealth;             // +0x460 SetHealth (custom data kind 1)
    DWORD                        m_dwUnknown464;         // +0x464 bit 0: no idle emotes / action delay
    DWORD                        m_dwUnknown468;         // +0x468
    DWORD                        m_dwUnknown46C;         // +0x46C
    BYTE                         m_bySpawnVisibility;    // +0x470 spawn packet; SetVisibilityMode argument
    BYTE                         m_byStance;             // +0x471 4 = stall (state 15)
    WORD                         m_wPad472;              // +0x472
    CGFontTexture                m_labelFont;          // +0x474 the label (talk / status text)
    DWORD                        m_dwLabelColor;         // +0x4DC colour of the chat label (ShowChatMessage)
    int                          m_nActionDelayMs;       // +0x4E0 counts down; at 0 re-enters state 8
    DWORD                        m_dwUnknown4E4;         // +0x4E4
    float                        m_fHwanSpeed;           // +0x4E8 third speed of the spawn packet
    float                        m_fHwanSpeedRatio;      // +0x4EC 100 / m_fHwanSpeed
    D3DXVECTOR3                  m_vLabelPos;            // +0x4F0 screen x / y of the labels, z = depth
    BYTE                         m_byUnknown4FC;         // +0x4FC
    BYTE                         m_abyPad4FD[3];         // +0x4FD
    LSet<BYTE>::Type             m_customFlags;          // +0x500 custom-data flag bytes (ReadCustomData)
    BYTE                         m_byPkState;            // +0x50C 1 / 2 allow an attack (CanAttack); name colour
    BYTE                         m_byObjectKind;         // +0x50D KIND_DEFAULT after construction
    BYTE                         m_byUnknown50E;         // +0x50E
    BYTE                         m_byPad50F;             // +0x50F
    int                          m_nIdleEmoteTimer;      // +0x510 ms until the next idle emote (state 7)
    int                          m_nUnknown514;          // +0x514 -1 after construction
    SStateHandlerSlot*           m_pCurrentStateSlot;    // +0x518 slot of the handler that runs
    SStateHandlerSlot            m_aStateSlot[16];       // +0x51C
    WORD                         m_wActiveStates;        // +0x65C one bit per state
    WORD                         m_wPad65E;              // +0x65E
    SCharacterRecord*            m_pCharRecord;          // +0x660 the ref record (m_pRefObj)
    const LWString*              m_pSoundClass;          // +0x664 m_pLodData->pSoundClass: the cue class of the model
    SMovementCtl                 m_movement;             // +0x668
    SCharLodData*                m_pLodData;             // +0x728 global-id record of the model
    SInterpFloat                 m_animSpeedBlend;       // +0x72C model animation speed, 0.5 s
    DWORD                        m_dwSpawnScalePercents; // +0x74C four percent bytes of the record (x, y0, y1, ...)
    BYTE                         m_bNormalDirty;         // +0x750 re-read the ground normal next Update
    BYTE                         m_abyPad751[3];         // +0x751
    DWORD                        m_dwAttachedEffectId;   // +0x754
    BYTE                         m_bHidden;              // +0x758 IsHidden
    BYTE                         m_abyPendingHit[3];     // +0x759 pending hit effects
    BYTE                         m_byUnknown75C;         // +0x75C
    BYTE                         m_abyPad75D[3];         // +0x75D
    DWORD                        m_dwUnknown760;         // +0x760
    BYTE                         m_bHwanMode;            // +0x764 SetHwanMode (not set by the ctor)
    BYTE                         m_abyPad765[3];         // +0x765
    DWORD                        m_dwActionFlags;        // +0x768 AddActionFlags / ToggleActionFlags
    DWORD                        m_dwVisualId;           // +0x76C applied visual (CharacterVisualChange)
    BYTE                         m_byUnknown770;         // +0x770 1 after construction
    BYTE                         m_abyPad771[3];         // +0x771
    DWORD                        m_dwPendingStateMask;   // +0x774 states whose leave notifies slot 54
    DWORD                        m_dwModelVariant;       // +0x778 index of the AssocFileObj model (ReadCustomData)
    DWORD                        m_dwRefreshSkillId;     // +0x77C BeginSkill argument after a refresh
    DWORD                        m_dwRefreshRequested;   // +0x780 1 = refresh requested
    BYTE                         m_bRefreshPlain;        // +0x784 1 = refresh without the skill restart
    BYTE                         m_bRefreshPending;      // +0x785
    WORD                         m_wPad786;              // +0x786
    CIEntity*                    m_pRefreshSkill;        // +0x788 CIDecoSkill restarted after a refresh

private:
    CICharactor(const CICharactor&);            // not defined
    CICharactor& operator=(const CICharactor&); // not defined
};

C_ASSERT(sizeof(CClassLink<CICharactor>) == 0x10);
C_ASSERT(sizeof(LList<CIEntity*>::Type) == 0x0C);
C_ASSERT(sizeof(LSet<CIEntity*>::Type) == 0x0C);
C_ASSERT(sizeof(LMap<DWORD, SAbnormalState>::Type) == 0x0C);
C_ASSERT(sizeof(LVector<SAbnormalState>::Type) == 0x10);
C_ASSERT(sizeof(D3DLIGHT9) == 0x68);
C_ASSERT(sizeof(CICharactor) == 0x78C);

// 0x00EF1A5C: the CICharactor runtime-class record (defined in CICharactor.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICharactorRuntimeClass;
C_ASSERT(offsetof(CICharactor, walkSpeed)            == 0x254);
C_ASSERT(offsetof(CICharactor, m_charLink)           == 0x274);
C_ASSERT(offsetof(CICharactor, m_decoList)           == 0x284);
C_ASSERT(offsetof(CICharactor, m_healthUpdates)      == 0x290);
C_ASSERT(offsetof(CICharactor, m_dwHealthUpdateTime)  == 0x29C);
C_ASSERT(offsetof(CICharactor, m_dwOverrideRefObjId) == 0x2A0);
C_ASSERT(offsetof(CICharactor, m_dwUnknown2A4)       == 0x2A4);
C_ASSERT(offsetof(CICharactor, m_byUnknown2A8)       == 0x2A8);
C_ASSERT(offsetof(CICharactor, m_dwRideEntityId)     == 0x2AC);
C_ASSERT(offsetof(CICharactor, m_dwRiderEntityId)    == 0x2B0);
C_ASSERT(offsetof(CICharactor, m_attachedEntities)   == 0x2B4);
C_ASSERT(offsetof(CICharactor, m_bDrawnByRide)       == 0x2C0);
C_ASSERT(offsetof(CICharactor, m_byVisibilityMode)   == 0x2C2);
C_ASSERT(offsetof(CICharactor, m_dwAbnormalMask)     == 0x2C4);
C_ASSERT(offsetof(CICharactor, m_abnormalStates)     == 0x2C8);
C_ASSERT(offsetof(CICharactor, m_abnormalSlots)      == 0x2D4);
C_ASSERT(offsetof(CICharactor, m_bNormalPending)     == 0x2E4);
C_ASSERT(offsetof(CICharactor, m_normalBlend)        == 0x2E8);
C_ASSERT(offsetof(CICharactor, m_scaleBlend)         == 0x328);
C_ASSERT(offsetof(CICharactor, m_avScalePreset)      == 0x358);
C_ASSERT(offsetof(CICharactor, m_bPointLightActive)  == 0x368);
C_ASSERT(offsetof(CICharactor, m_pointLight)         == 0x36C);
C_ASSERT(offsetof(CICharactor, m_adwUnknown3D4)      == 0x3D4);
C_ASSERT(offsetof(CICharactor, m_aLightFade)         == 0x3E0);
C_ASSERT(offsetof(CICharactor, m_bMovementFrozen)    == 0x440);
C_ASSERT(offsetof(CICharactor, m_fUnknown444)        == 0x444);
C_ASSERT(offsetof(CICharactor, m_byUnknown448)       == 0x448);
C_ASSERT(offsetof(CICharactor, m_fUnknown44C)        == 0x44C);
C_ASSERT(offsetof(CICharactor, m_dwUnknown450)       == 0x450);
C_ASSERT(offsetof(CICharactor, m_dwMaxHealth)        == 0x458);
C_ASSERT(offsetof(CICharactor, m_dwMaxMana)          == 0x45C);
C_ASSERT(offsetof(CICharactor, m_dwHealth)           == 0x460);
C_ASSERT(offsetof(CICharactor, m_dwUnknown46C)       == 0x46C);
C_ASSERT(offsetof(CICharactor, m_bySpawnVisibility)  == 0x470);
C_ASSERT(offsetof(CICharactor, m_byStance)           == 0x471);
C_ASSERT(offsetof(CICharactor, m_labelFont)        == 0x474);
C_ASSERT(offsetof(CICharactor, m_dwLabelColor)       == 0x4DC);
C_ASSERT(offsetof(CICharactor, m_nActionDelayMs)     == 0x4E0);
C_ASSERT(offsetof(CICharactor, m_fHwanSpeed)         == 0x4E8);
C_ASSERT(offsetof(CICharactor, m_fHwanSpeedRatio)    == 0x4EC);
C_ASSERT(offsetof(CICharactor, m_vLabelPos)          == 0x4F0);
C_ASSERT(offsetof(CICharactor, m_byUnknown4FC)       == 0x4FC);
C_ASSERT(offsetof(CICharactor, m_customFlags)        == 0x500);
C_ASSERT(offsetof(CICharactor, m_byPkState)          == 0x50C);
C_ASSERT(offsetof(CICharactor, m_byObjectKind)       == 0x50D);
C_ASSERT(offsetof(CICharactor, m_nIdleEmoteTimer)    == 0x510);
C_ASSERT(offsetof(CICharactor, m_nUnknown514)        == 0x514);
C_ASSERT(offsetof(CICharactor, m_pCurrentStateSlot)  == 0x518);
C_ASSERT(offsetof(CICharactor, m_aStateSlot)         == 0x51C);
C_ASSERT(offsetof(CICharactor, m_wActiveStates)      == 0x65C);
C_ASSERT(offsetof(CICharactor, m_pCharRecord)        == 0x660);
C_ASSERT(offsetof(CICharactor, m_pSoundClass)        == 0x664);
C_ASSERT(offsetof(CICharactor, m_movement)           == 0x668);
C_ASSERT(offsetof(CICharactor, m_pLodData)           == 0x728);
C_ASSERT(offsetof(CICharactor, m_animSpeedBlend)     == 0x72C);
C_ASSERT(offsetof(CICharactor, m_dwSpawnScalePercents) == 0x74C);
C_ASSERT(offsetof(CICharactor, m_bNormalDirty)       == 0x750);
C_ASSERT(offsetof(CICharactor, m_dwAttachedEffectId) == 0x754);
C_ASSERT(offsetof(CICharactor, m_bHidden)            == 0x758);
C_ASSERT(offsetof(CICharactor, m_abyPendingHit)      == 0x759);
C_ASSERT(offsetof(CICharactor, m_byUnknown75C)       == 0x75C);
C_ASSERT(offsetof(CICharactor, m_dwUnknown760)       == 0x760);
C_ASSERT(offsetof(CICharactor, m_bHwanMode)          == 0x764);
C_ASSERT(offsetof(CICharactor, m_dwActionFlags)      == 0x768);
C_ASSERT(offsetof(CICharactor, m_dwVisualId)         == 0x76C);
C_ASSERT(offsetof(CICharactor, m_byUnknown770)       == 0x770);
C_ASSERT(offsetof(CICharactor, m_dwPendingStateMask) == 0x774);
C_ASSERT(offsetof(CICharactor, m_dwModelVariant)     == 0x778);
C_ASSERT(offsetof(CICharactor, m_dwRefreshSkillId)   == 0x77C);
C_ASSERT(offsetof(CICharactor, m_dwRefreshRequested) == 0x780);
C_ASSERT(offsetof(CICharactor, m_bRefreshPlain)      == 0x784);
C_ASSERT(offsetof(CICharactor, m_bRefreshPending)    == 0x785);
C_ASSERT(offsetof(CICharactor, m_pRefreshSkill)      == 0x788);
