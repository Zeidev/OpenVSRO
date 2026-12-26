#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString, LList, LVector
#include "NavMesh_new/RegionID.h"   // NavPlace
#include "CIDeco.h"
#include "SActiveEffect.h"
#include "SSkillResult.h"
#include "SDelayedSkillSound.h"

class CICharactor;
class CIGIDObject;
class CSkillData;
class CMsgStreamBuffer;
struct SSkillEffectDef;
struct SSkillEffectPhase;
struct SSkillEffectPhaseGroup;
struct SSkillEffectPhaseTable;
struct SSkillAfterimage;

// CIDecoSkill (RTTI .?AVCIDecoSkill@@, vftable 0xDE58BC, 17 slots; source IDecoSkill.cpp): the decoration that
// plays one skill (or a client-side effect id, negative ids) on its caster: the caster's cast / action / end
// animations (SSkillEffectDef::aawAnimation, one picked by m_byRandomSeed), the effect groups of every phase
// (SSkillEffectDef::apPhaseTables: engine effects, models, projectiles (CIDecoMoveObj), stop objects
// (CIDecoStopObj), hawks, sounds, camera shakes) and the server's hit results (m_vecResultGroups, one vector of
// SSkillResult per key effect group), shown on the victims as CIDecoDamageEffect decorations. The caster keeps
// it in its decoration list (CICharactor::AddAttachedEntity); state 2 of the caster drives its phases through
// the animation events (ExecuteNextEffectGroup / AdvanceSkillPhase). sizeof 0x190 (the factory 0xA54420
// allocates 400 bytes). Runtime-class record 0x0110A808 (registered at 0xD77160 under CIDeco's record; its
// create entry 0x0110A820 is what the callers call).
//
// vftable (declaration order is slot order; slots 3-4, 6-13 are inherited):
//   0 GetClassMetadataAddress 0xA53FA0 (override)   14 IsRunning     0xA503F0 (override, index UpdateActiveEffects)
//   1 GetClassMetadataValue   0xA53FB0 (override)   15 Draw          0xA4FD30 (override, index RenderActiveEffects)
//   2 ~CIDecoSkill            0xA54330 (override)   16 OnRegionShift 0xA4FDB0 (override, index SetActiveEffectState)
//   5 OnTimer                 0xA51100 (override)
class CIDecoSkill : public CIDeco
{
public:
    // Values of m_nState: how the decoration was started.
    enum
    {
        STATE_IDLE     = 0,
        STATE_SERVER   = 1,   // BeginSkill / BeginSkillAction: a cast of the server
        STATE_EFFECT   = 2,   // StartSkillAction: an effect played at once
        STATE_SCRIPTED = 3,   // InitializeSkill
    };
    // Values of m_byPhase (the animation / phase-table index; the cast is driven 0 -> 3).
    enum { PHASE_CAST = 0, PHASE_ACTION = 1, PHASE_END = 2, PHASE_COUNT = 3 };
    // Bits of m_byActionFlags (the action packet, ApplyActionPacketState).
    enum
    {
        ACTION_RESULTS = 0x01,   // hit results follow (ReadSkillResults)
        ACTION_PLACE   = 0x02,   // the caster's new place follows
        ACTION_MOVE    = 0x08,   // a skill motion of the caster follows (BeginSkillMovement)
    };
    // Bits of m_dwFlags.
    enum { FLAG_CASTER_OWNED = 0x01 };   // set by CICUser::SetHwanEffect on its Hwan decoration

    // A step of the decoration (m_pfnUpdate / m_pfnOnEnd); 4 bytes (single inheritance).
    typedef int (CIDecoSkill::*PFN_STEP)();

    // 0xA53FA0 (slot 0): the CIDecoSkill runtime-class record 0x0110A808.
    virtual void* GetClassMetadataAddress();
    // 0xA53FB0 (slot 1): the record's +0x0C dword (0x0110A814, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA53DD0; scalar deleting thunk 0xA54330 (slot 2, frees via MemCacheFree 0xB96130). Stops the caster's
    // colour fade, runs m_pfnOnEnd, releases every effect, the skill instance, the caster's attachment rule,
    // the spine rotation and a still running cast (AutoCancelSkillAction).
    virtual ~CIDecoSkill();

    // 0xA51100 (slot 5, `retn 4`): timer 1 (BeginSkillMovement's 2 s guard) cancels the skill.
    virtual void OnTimer(DWORD dwTimerId);

    // 0xA503F0 (slot 14): the per-frame step: the delayed sounds, the movement (m_pfnUpdate), turning the
    // caster towards its target (and the spine towards its height), then every effect (transform, update,
    // fade); a finished effect without an owned entity is removed. 0 once the decoration is done.
    virtual int IsRunning();
    // 0xA4FD30 (slot 15): draw every effect, its model and its child effects.
    virtual void Draw();
    // 0xA4FDB0 (slot 16, `retn 4`): move every effect and model by the region-change offset.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);

public:
    // 0xA54180: CIDeco base, the vptr, the containers, every animation -1, m_dwLoadingSerial from
    // g_nRegionLoadCount, everything else 0.
    CIDecoSkill();

    // 0xA54420: factory create entry of the runtime-class record: MemCacheAlloc(0x190) + ctor; NULL when the
    // allocation fails.
    static CIDecoSkill* CreateObject();
    // 0xA4D4B0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDecoSkill* pObject);

    // --- starting the skill ---------------------------------------------------------------------------
    // 0xA53610: start the server's cast nSkillId of pCaster (the refresh restart of CICharactor): the
    // definition, the three animations, the cast state 2, then AdvanceSkillPhase. 0 (and the decoration
    // deleted when it has no animation) on an unknown or empty definition.
    int BeginSkill(CICharactor* pCaster, int nSkillId);
    // 0xA54F00: the same for the action packet *pMsg of skill nSkillId (instance dwInstanceId), with the
    // packet's state (ApplyActionPacketState), the result groups sized by the key entries and the spine aim
    // height. pFallbackTarget stands in for a target id that resolves to nothing. 0 on an unknown definition
    // (the rest of the packet is skipped) or an empty one (the decoration is deleted).
    int BeginSkillAction(DWORD dwInstanceId, CIGIDObject* pCaster, int nSkillId, CMsgStreamBuffer* pMsg,
                         CIGIDObject* pFallbackTarget);
    // 0xA53850 (index StartSkillAction, owner free): play the effect definition pDef on pCaster at once: the
    // initial / main phase tables (bNoInitialGroup skips the first; bShortPhases uses tables 0..2 instead of
    // 3..5), the skill's special codes (stns, hste, msch, mom), the ready animation, the activation sound;
    // bFinishNow ends it right away (FinishSkillAction).
    void StartSkillAction(DWORD dwInstanceId, CICharactor* pCaster, const SSkillEffectDef* pDef,
                          int bNoInitialGroup, int bFinishNow, int bShortPhases);
    // 0xA54020 (index StartSkillActionById, owner free): StartSkillAction with the definition of nSkillId.
    void StartSkillActionById(DWORD dwInstanceId, CICharactor* pCaster, int nSkillId, int bNoInitialGroup,
                              int bFinishNow, int bShortPhases);
    // 0xA53FC0: StartSkillActionById (short phases) with the extra text *pstrExtra, as a scripted skill.
    // nUnused is not read.
    void InitializeSkill(DWORD dwInstanceId, CICharactor* pCaster, int nSkillId, int bNoInitialGroup,
                         int bFinishNow, int nUnused, const LString* pstrExtra);
    // 0xA530D0: play the phase table byTable of nSkillId once (on FindTarget when there is no caster).
    void PlaySkillPhase(int nSkillId, BYTE byTable);
    // 0xA4D730: the sounds play at *pvPosition (NULL: at the caster).
    void SetOptionalPosition(const D3DXVECTOR3* pvPosition);
    // 0xA4D5B0 (index SetEffectData, owner CIDecoStopObj): the skill instance id; a nonzero one is registered
    // with the skill manager (RegisterSkillInstance 0xA569B0).
    void SetSkillInstance(DWORD dwInstanceId);

    // --- the packet -----------------------------------------------------------------------------------
    // 0xA54BE0 (index ApplyActionPacketState, owner free): a new random seed, the skill's model codes, then
    // the action packet: target id, action flags, hit results / turn angle, skill motion, new place.
    void ApplyActionPacketState(CMsgStreamBuffer* pMsg, int nSkillId, int bFirst);
    // 0xA548E0: the hit results of the packet: nGroups result groups of nTargets hits each (bFirst: the
    // vector is sized to them and they are shown at once).
    void ReadSkillResults(CMsgStreamBuffer* pMsg, int nSkillId, int bFirst);

    // --- the phases -----------------------------------------------------------------------------------
    // 0xA534D0: start the animation of the next phase and run its first effect group; after the last
    // phase the effects stop (unless m_bKeepEffectsOnEnd). Returns AdvanceEffectPhase's result, 0 at the end.
    int AdvanceSkillPhase();
    // 0xA53480: the first effect group of phase byPhase; a phase without animation goes on at once.
    int AdvanceEffectPhase(BYTE byPhase);
    // 0xA52FE0: run the next effect group of the current phase (a key group takes the next result group).
    void ExecuteNextEffectGroup();
    // 0xA53090: the shot of a ready - wait - shot skill: the action animation, then the end phase's group.
    void ExecuteFinalEffectGroup();
    // 0xA53120 (index FinishSkillAction, owner free): end the skill: undo its special codes, stop the
    // animations and the cast state, run the closing phase table, drop the skill visuals and the instance,
    // stop every effect.
    void FinishSkillAction();
    // 0xA50A00 (index AutoCancelSkillAction, owner free): cancel a cast that did not finish: show every
    // result not shown yet and end it like FinishSkillAction.
    void AutoCancelSkillAction();
    // 0xA53090's helper 0xA4D660: stop the action animation, start the current phase's one.
    void StartAnimation();
    // 0xA4D610: stop the action animation and mark the decoration finished.
    void StopAnimation();

    // --- the effect groups ----------------------------------------------------------------------------
    // 0xA513A0: start every entry of the first group of pTable (no hit results).
    void ExecuteInitialEffectGroups(const SSkillEffectPhaseTable* pTable);
    // 0xA51BC0: start every entry of pGroup; the key entries show pResults (NULL: none).
    void ExecuteSkillEffectCommands(const SSkillEffectPhaseGroup* pGroup, LVector<SSkillResult>::Type* pResults);
    // 0xA51A10: the two bone effects of the definition (pFileE4 / pFileE8) as child effects of *pEffect.
    void SpawnBoneEffects(const SSkillEffectPhase* pPhase, SActiveEffect* pEffect, int bFadeIn);
    // 0xA4FE70: the start / end sounds of pPhase (queued when the entry has a delay).
    void PlaySkillSounds(const SSkillEffectPhase* pPhase);
    // 0xA4DDC0: place the effect / model of *pEffect at its target (node of the caster's model, or the
    // attachment transform turned by the entry's rotation).
    void UpdateAttachedEffectTransform(SActiveEffect* pEffect);

    // --- the effect list ------------------------------------------------------------------------------
    // 0xA4FC90: release every effect and model and empty the list.
    void ClearActiveEffects();
    // 0xA4FE10: fade out the effects of tag byTag (SSkillEffectPhase::byColumn05; 0: none).
    void StopEffectsByTag(BYTE byTag);
    // 0xA4FFE0: fade out (and drop the children of) every effect, or with bAll 0 only the untagged ones.
    void StopActiveEffects(int bAll);
    // 0xA4DB00: fade out *pEffect, stop its looping, release its model and undo the entry's scale script.
    void StopEffectAndRestoreActor(SActiveEffect* pEffect);
    // 0xA50360: take the effect of tag pPhase->byColumn07 out of the list into *pOut. 0 when none.
    int ExtractEffectByTag(const SSkillEffectPhase* pPhase, SActiveEffect* pOut);
    // 0xA50960 (index FindActiveChildSkill): the first entity an effect owns that still exists (the gone
    // ones are forgotten). NULL when none.
    CIEntity* FindOwnedEntity();

    // --- targets and results --------------------------------------------------------------------------
    // 0xA4D5D0: the target (m_dwTargetGID), else m_pFallbackTarget.
    CIGIDObject* GetTarget();
    // 0xA50D00: GetTarget, else the first victim of the results that exists.
    CIGIDObject* FindTarget();
    // 0xA50BF0: GetTarget when it is a CICUser, else the first CICUser victim of the results.
    CIGIDObject* FindUserTarget();
    // 0xA4F6B0: the victim of hit nIndex of *pResults (m_pFallbackTarget when it is gone).
    CIGIDObject* ResolveResultTarget(const LVector<SSkillResult>::Type* pResults, UINT nIndex);
    // 0xA4F720: show every hit of *pResults on its victim (a CIDecoDamageEffect; the death state) and
    // release its health reference.
    void ApplySkillResults(LVector<SSkillResult>::Type* pResults);

    // --- the skill motion -----------------------------------------------------------------------------
    // 0xA51320: move the caster to (wRegionId, *pvPosition) at fSpeed per second, dropping a trail effect
    // every fTrailInterval of the way; timer 1 cancels it after 2 s.
    void BeginSkillMovement(WORD wRegionId, const D3DXVECTOR3* pvPosition, float fSpeed, float fTrailInterval);
    // 0xA50F70 (m_pfnUpdate): one step of the motion. 0 once the skill was cancelled.
    int UpdateSkillMovement();
    // 0xA4D600 (m_pfnOnEnd, index TriggerEvent11, owner free): enable timer 11 again. Returns 1.
    int EnableEndTimer();

public:
    int                              m_nState;            // +0x054 STATE_*
    CICharactor*                     m_pCaster;           // +0x058
    int                              m_nSkillId;          // +0x05C the skill (effect) id; negative: a client-side
                                                          //        effect; 0 once finished
    const SSkillEffectDef*           m_pEffectDef;        // +0x060 the skill effect definition (NULL: unknown)
    BYTE                             m_bHasSoundPosition; // +0x064 SetOptionalPosition
    BYTE                             m_abyPad065[3];      // +0x065
    D3DXVECTOR3                      m_vSoundPosition;    // +0x068
    LString                          m_strName;           // +0x074 InitializeSkill's extra text
    LList<SActiveEffect>::Type       m_listEffects;       // +0x090 the running effects
    LVector<LVector<SSkillResult>::Type>::Type m_vecResultGroups; // +0x09C one result group per key effect group
    LList<SDelayedSkillSound>::Type  m_listDelayedSounds; // +0x0AC
    short                            m_nResultCount;      // +0x0B8 result groups read so far
    short                            m_nAppliedGroups;    // +0x0BA result groups handed to the effect groups
    short                            m_nPhaseBase;        // +0x0BC 0 or 3: the first of the three phase tables
    BYTE                             m_byPhase;           // +0x0BE PHASE_* (the next phase to start)
    BYTE                             m_byPad0BF;          // +0x0BF
    int                              m_nGroupIndex;       // +0x0C0 the next effect group of the phase
    BYTE                             m_bKeepEffectsOnEnd; // +0x0C4 StartSkillAction: the effects stay after the
                                                          //        last phase
    BYTE                             m_bCastAnimating;    // +0x0C5 the action / ready animation runs
    BYTE                             m_bCastState;        // +0x0C6 the caster is in state 2 for this cast
    BYTE                             m_byPad0C7;          // +0x0C7
    DWORD                            m_dwParamC8;         // +0x0C8 set by CNetProcessIn (SAttachedEffectInfo)
    DWORD                            m_dwTargetGID;       // +0x0CC the target of the action packet
    BYTE                             m_bFinished;         // +0x0D0
    BYTE                             m_abyPad0D1[3];      // +0x0D1
    DWORD                            m_adwUnknown0D4[2];  // +0x0D4 never touched
    BYTE                             m_byUnknown0DC;      // +0x0DC 0 (no reader here)
    BYTE                             m_abyPad0DD[3];      // +0x0DD
    DWORD                            m_dwInstanceId;      // +0x0E0 the skill manager's instance (SetSkillInstance)
    BYTE                             m_byRandomSeed;      // +0x0E4 picks the animations (ApplyActionPacketState)
    BYTE                             m_byActionFlags;     // +0x0E5 ACTION_*
    BYTE                             m_abyPad0E6[2];      // +0x0E6
    DWORD                            m_dwHasteValue;      // +0x0E8 the skill's 'hste' value
    BYTE                             m_bCancelled;        // +0x0EC AutoCancelSkillAction ran
    BYTE                             m_abyPad0ED[3];      // +0x0ED
    int                              m_bNoInitialGroup;   // +0x0F0 StartSkillAction
    BYTE                             m_bAimSpine;         // +0x0F4 the caster's spine follows the target height
    BYTE                             m_abyPad0F5[3];      // +0x0F5
    float                            m_fAimHeightOffset;  // +0x0F8 node height difference of the aim
    DWORD                            m_dwFlags;           // +0x0FC FLAG_*
    DWORD                            m_adwLinkedEntity[10]; // +0x100 by the entries' link tags (byColumn05 /
                                                          //        byColumn06): the entity id the tag spawned
    CIGIDObject*                     m_pFallbackTarget;   // +0x128 BeginSkillAction
    int                              m_nLoadingSerial;    // +0x12C g_nRegionLoadCount at construction
    LString*                         m_pAnimationName;    // +0x130 the definition's animation set (pFile04)
    int                              m_anAnimation[6];    // +0x134 per phase (PHASE_*; [4] the ready animation),
                                                          //        -1 for none
    DWORD_PTR                            m_dwAnimHandle;      // +0x14C the caster's play handle of the running animation
    const SSkillAfterimage*          m_pAfterimage;       // +0x150 &definition->afterimage
    CSkillData*                      m_pSkillData;        // +0x154 the skill record (NULL for client-side effects)
    NavPlace                         m_moveTarget;        // +0x158 the place of the skill motion / packet
    float                            m_fMoveSpeed;        // +0x170 per second
    float                            m_fTrailInterval;    // +0x174 distance between two trail effects
    float                            m_fTrailDistance;    // +0x178 distance since the last trail effect
    const SSkillEffectPhase*         m_pCurrentPhase;     // +0x17C the entry started last
    const SSkillEffectPhase*         m_pColorPhase;       // +0x180 the entry whose colour fade runs on the caster
    PFN_STEP                         m_pfnUpdate;         // +0x184 per-frame step (UpdateSkillMovement)
    PFN_STEP                         m_pfnOnEnd;          // +0x188 run by the destructor (EnableEndTimer)
    DWORD                            m_dwCastTargetGID;   // +0x18C the cast's target (CNetProcessIn::OnSkillCast)

private:
    CIDecoSkill(const CIDecoSkill&);              // not defined; no copy reached in the original
    CIDecoSkill& operator=(const CIDecoSkill&);   // not defined
};

C_ASSERT(sizeof(CIDecoSkill::PFN_STEP) == 4);
C_ASSERT(sizeof(CIDecoSkill) == 0x190);
C_ASSERT(offsetof(CIDecoSkill, m_nState)           == 0x054);
C_ASSERT(offsetof(CIDecoSkill, m_pEffectDef)       == 0x060);
C_ASSERT(offsetof(CIDecoSkill, m_vSoundPosition)   == 0x068);
C_ASSERT(offsetof(CIDecoSkill, m_strName)          == 0x074);
C_ASSERT(offsetof(CIDecoSkill, m_listEffects)      == 0x090);
C_ASSERT(offsetof(CIDecoSkill, m_vecResultGroups)  == 0x09C);
C_ASSERT(offsetof(CIDecoSkill, m_listDelayedSounds) == 0x0AC);
C_ASSERT(offsetof(CIDecoSkill, m_nResultCount)     == 0x0B8);
C_ASSERT(offsetof(CIDecoSkill, m_byPhase)          == 0x0BE);
C_ASSERT(offsetof(CIDecoSkill, m_nGroupIndex)      == 0x0C0);
C_ASSERT(offsetof(CIDecoSkill, m_bKeepEffectsOnEnd) == 0x0C4);
C_ASSERT(offsetof(CIDecoSkill, m_dwParamC8)        == 0x0C8);
C_ASSERT(offsetof(CIDecoSkill, m_bFinished)        == 0x0D0);
C_ASSERT(offsetof(CIDecoSkill, m_byUnknown0DC)     == 0x0DC);
C_ASSERT(offsetof(CIDecoSkill, m_dwInstanceId)     == 0x0E0);
C_ASSERT(offsetof(CIDecoSkill, m_byRandomSeed)     == 0x0E4);
C_ASSERT(offsetof(CIDecoSkill, m_dwHasteValue)     == 0x0E8);
C_ASSERT(offsetof(CIDecoSkill, m_bCancelled)       == 0x0EC);
C_ASSERT(offsetof(CIDecoSkill, m_bNoInitialGroup)  == 0x0F0);
C_ASSERT(offsetof(CIDecoSkill, m_bAimSpine)        == 0x0F4);
C_ASSERT(offsetof(CIDecoSkill, m_fAimHeightOffset) == 0x0F8);
C_ASSERT(offsetof(CIDecoSkill, m_dwFlags)          == 0x0FC);
C_ASSERT(offsetof(CIDecoSkill, m_adwLinkedEntity)  == 0x100);
C_ASSERT(offsetof(CIDecoSkill, m_pFallbackTarget)  == 0x128);
C_ASSERT(offsetof(CIDecoSkill, m_pAnimationName)   == 0x130);
C_ASSERT(offsetof(CIDecoSkill, m_anAnimation)      == 0x134);
C_ASSERT(offsetof(CIDecoSkill, m_dwAnimHandle)     == 0x14C);
C_ASSERT(offsetof(CIDecoSkill, m_pSkillData)       == 0x154);
C_ASSERT(offsetof(CIDecoSkill, m_moveTarget)       == 0x158);
C_ASSERT(offsetof(CIDecoSkill, m_fMoveSpeed)       == 0x170);
C_ASSERT(offsetof(CIDecoSkill, m_pCurrentPhase)    == 0x17C);
C_ASSERT(offsetof(CIDecoSkill, m_pfnUpdate)        == 0x184);
C_ASSERT(offsetof(CIDecoSkill, m_pfnOnEnd)         == 0x188);
C_ASSERT(offsetof(CIDecoSkill, m_dwCastTargetGID)  == 0x18C);

// 0x0110A808: the CIDecoSkill runtime-class record (defined in CIDecoSkill.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDecoSkillRuntimeClass;
