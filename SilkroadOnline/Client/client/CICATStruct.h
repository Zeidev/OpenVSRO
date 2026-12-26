#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString, LWString
#include "CICNonuser.h"

struct SGuildRecord;

// CICATStruct (RTTI .?AVCICATStruct@@; original D:\vss-od\Silkroad\Client\client\ICATStruct.cpp): an
// attackable structure - the fortress gates, towers and other siege buildings (record type bionic,
// TypeID 1/2/5). Base CICNonuser @0 (ctor 0x52E970 calls CICNonuser's 0x9D4280, dtor 0x52EA90 ends in
// CICNonuser's 0x9D4330). sizeof 0x7F8: the factory CreateObject (0x52EC00) allocates 2040 bytes.
//
// Its look follows its HP through the structure visual table of ICATStruct.cpp (the module's free
// functions 0x5313D0..0x5340C0, keyed by the ref object id): up to three model stages (0 intact, 1 at
// most 60 % HP, 2 broken) with a sound and a camera shake, and up to six effect stages (-1 none, 0..5
// by the lost HP) whose effects run as palette modifiers of the model. The structures of one zone are
// registered under their structure id (RegisterStructure / UnregisterStructure) and their open / close
// animation is driven by UpdateStructureAnimation. A guild-owned structure (TypeID 1/2/5/5) carries
// its guild and draws "[guild]" over its name.
//
// Primary vftable 0xD86EE4 (55 slots, CICNonuser's layout), CAnimationCallback table 0xD86ED4
// (CICharactor's entries). Overrides slots 0-2, 5 OnTimer (0x531E30), 15 OnTransformChanged
// (0x52F3A0), 19 Despawn (0x5319B0), 24 LoadReferenceModel (0x532370) and 25 ReadSpawnData (0x534220).
// Runtime-class record 0xEE774C, class id 0xEE7758.
class CICATStruct : public CICNonuser
{
public:
    // Bits of m_wStructFlags (spawn packet).
    enum
    {
        STRUCT_BROKEN = 0x0001,   // always the last model / effect stage (UpdateHealthVisuals)
        STRUCT_OPEN   = 0x0002,   // spawns playing animation 61 instead of 0
    };
    // Bits of m_dwStageFlags (LoadReferenceModel).
    enum
    {
        STAGE_MODELS  = 0x0001,   // the visual table has model stages for the record
        STAGE_EFFECTS = 0x0002,   // the visual table has effect stages for the record
    };
    // Timers (CObjChild::AddTimer ids).
    enum
    {
        TIMER_HEALTH_VISUALS = 1, // every second: UpdateHealthVisuals
    };

    // 0x52EA60 (slot 0): the runtime-class record 0x00EE774C. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x52EA80 (slot 1): the class id dword 0x00EE7758. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x52EA90; scalar deleting dtor 0x52ECF0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICATStruct();

    // 0x531E30 (slot 5): TIMER_HEALTH_VISUALS refreshes the stages; then CICharactor's timers.
    virtual void OnTimer(DWORD dwTimerId);
    // 0x52F3A0 (slot 15, RenderAssociatedName): the status pass (TRANSFORM_STATUS) moves the label line
    // up 20 px and draws "[guild]" over a guild-owned structure. No CICharactor handler is chained.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x5319B0 (slot 19, OnLeave): unregister the structure, run its leave animation, release the
    // guild record, then CIGIDObject::Despawn.
    virtual void Despawn(int bImmediate);
    // 0x532370 (slot 24, InitializeVisualTransitions): the record model unless the visual table has
    // model stages, the stage flags, the current stages and the one-second refresh timer.
    virtual void LoadReferenceModel(int nFlags);
    // 0x534220 (slot 25, OnEnter): the spawn reader of a structure.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);

public:
    // 0x52E970: CICNonuser base, no stages, no guild; CICharactor::m_dwUnknown464 bit 0.
    CICATStruct();

    // 0x52EC00: factory create entry: MemCacheAlloc(0x7F8) + ctor; NULL when the allocation fails.
    static CICATStruct* CreateObject();
    // 0x52D430: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICATStruct* pObject);

    // 0x52D590 / 0x52D5A0 (inline): the STRUCT_BROKEN / STRUCT_OPEN bit.
    WORD IsBroken() { return m_wStructFlags & STRUCT_BROKEN; }
    WORD IsOpen() { return m_wStructFlags & STRUCT_OPEN; }
    // 0x52D5B0 (inline): the guild id.
    DWORD GetGuildId() { return m_dwGuildId; }
    // 0x52D570: the visual table has model or effect stages for the record.
    BOOL HasVisualTransitions();

    // 0x52DC70 (InitializeVisual): the spawn place, heading, movement state, buffs, visibility and
    // name of a (re)loaded model; bFadeIn fades it in over 2 s, otherwise the local character gets
    // its timer 13.
    void InitializeVisual(int bFadeIn);
    // 0x52F320: load the model pModelFile when it differs from the current one (the first load fades
    // in) and remember its name.
    void SetModel(LString* pModelFile);
    // 0x531A10: model stage nStage (clamped to 0..2): its model, and on a growing stage its sound and
    // camera shake. 0 when the stage did not change.
    int SetVisualStage(int nStage);
    // 0x531B10: effect stage nStage (clamped to -1..5): restart the palette modifiers of the stage.
    // 0 when the stage did not change (and not bForce) or there is no model / stage.
    int SetEffectStage(int nStage, int bForce);
    // 0x531CA0: the model and effect stages of the current HP.
    void UpdateHealthVisuals();

public:
    // 0x531D60 (CNetProcessSecond, the fortress structure state): the structure flags wFlags. A gate that
    // opens plays its opening animation (122) then the open one (61); one that closes its closing
    // animation (81) then the closed one (0). Then the model and effect stages of the current HP.
    void SetStructFlags(WORD wFlags);

public:
    DWORD        m_dwStructId;        // +0x79C structure / zone id (spawn packet)
    WORD         m_wStructFlags;      // +0x7A0 STRUCT_* (spawn packet)
    WORD         m_wPad7A2;           // +0x7A2
    int          m_nVisualStage;      // +0x7A4 model stage, -1 after construction
    int          m_nEffectStage;      // +0x7A8 effect stage, -1 after construction
    DWORD        m_dwStageFlags;      // +0x7AC STAGE_*
    DWORD        m_dwGuildId;         // +0x7B0 owning guild (guild-owned structures; 0 = none)
    LWString     m_strGuildName;      // +0x7B4 its name
    LString      m_strModelName;      // +0x7D0 the model file loaded by SetModel
    DWORD        m_bStructureActive;  // +0x7EC UpdateStructureAnimation's result at the spawn
    SGuildRecord*  m_pGuild;            // +0x7F0 the shared guild record (CGuildManager::AcquireGuild)
    DWORD        m_dwFortressId;      // +0x7F4 the local character's siege fortress at the spawn

private:
    CICATStruct(const CICATStruct&);              // not defined
    CICATStruct& operator=(const CICATStruct&);   // not defined
};

C_ASSERT(sizeof(LWString) == 0x1C);
C_ASSERT(sizeof(LString) == 0x1C);
C_ASSERT(offsetof(CICATStruct, m_dwStructId)       == 0x79C);
C_ASSERT(offsetof(CICATStruct, m_wStructFlags)     == 0x7A0);
C_ASSERT(offsetof(CICATStruct, m_nVisualStage)     == 0x7A4);
C_ASSERT(offsetof(CICATStruct, m_nEffectStage)     == 0x7A8);
C_ASSERT(offsetof(CICATStruct, m_dwStageFlags)     == 0x7AC);
C_ASSERT(offsetof(CICATStruct, m_dwGuildId)        == 0x7B0);
C_ASSERT(offsetof(CICATStruct, m_strGuildName)     == 0x7B4);
C_ASSERT(offsetof(CICATStruct, m_strModelName)     == 0x7D0);
C_ASSERT(offsetof(CICATStruct, m_bStructureActive) == 0x7EC);
C_ASSERT(offsetof(CICATStruct, m_pGuild)           == 0x7F0);
C_ASSERT(offsetof(CICATStruct, m_dwFortressId)     == 0x7F4);
C_ASSERT(sizeof(CICATStruct) == 0x7F8);

// 0x00EE774C: the CICATStruct runtime-class record (defined in CICATStruct.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICATStructRuntimeClass;
