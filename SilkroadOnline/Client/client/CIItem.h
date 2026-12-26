#pragma once

#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LString, LWString
#include "CIGIDObject.h"

class CMsgStreamBuffer;
class CCObjAnimation;
class IPrimSound;

// CIItem (RTTI .?AVCIItem@@; original Silkroad\Client\client): an item lying on the ground (a drop,
// gold, a firework). Its spawn data names the owner who may pick it up, the gold amount or the owner
// name of a named item; the name label shows above it. Base CIGIDObject @0 (ctor 0x9E1BC0 calls
// 0x9C2340, dtor 0x9E1AB0 ends in 0x9C2460). sizeof 0x2AC: the factory CreateObject (0x9E1C90)
// allocates 684 bytes.
//
// Primary vftable 0xDE318C (34 slots), CAnimationCallback table 0xDE317C (slot 0 overridden).
// Overrides slots 0-2, 5 OnTimer, 9 Update, 10 Render, 19 Despawn, 24 LoadReferenceModel, 25
// ReadSpawnData, 26 ReadSpawnType and 33 IntersectRay. Runtime-class record 0xEF1C28 (its registration
// names CIGIDObject's record 0xEEF62C as the base), class id 0xEF1C34. The drop bookkeeping (pickup
// lock, lifetime) lives in g_DropItemManager (CDropItemManager.h).
class CIItem : public CIGIDObject
{
public:
    // Timer ids of OnTimer.
    enum
    {
        TIMER_SHOW_DROPPED_MODEL  = 1,     // the drop animation ended: switch to m_pDroppedModel
        TIMER_DISAPPEAR           = 255,   // fade out (after the last firework explosion)
        TIMER_DROP_SOUND          = 256,   // play *m_pDropSoundName once
        TIMER_FIREWORK_SHOT       = 257,   // a firework shot (up to six), each followed by an explosion
        TIMER_FIREWORK_EXPLOSION  = 258,
    };
    // Values of the spawn type byte (CIGIDObject::m_bySpawnType) ReadSpawnType handles.
    enum
    {
        SPAWN_PICKED_UP = 5,               // m_dwPickerGID is picking the item up
        SPAWN_RELEASED  = 6,               // the pickup was cancelled
    };

    // 0x9E1B80 (slot 0): the runtime-class record 0x00EF1C28. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9E1B90 (slot 1): the class id dword 0x00EF1C34. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9E1AB0; scalar deleting dtor 0x9E1BA0 (slot 2, frees via MemCacheFree 0xB96130). Deletes the
    // pending dropped model and releases the sound interface.
    virtual ~CIItem();

    // 0x9E1720 (slot 5): the TIMER_* steps (model switch, fade-out, drop sound, firework).
    virtual void OnTimer(DWORD dwTimerId);
    // 0x9E13C0 (slot 9): nothing while a character in state 0 is picking the item up; else move the
    // sound to the item and run CIObject's update.
    virtual void Update();
    // 0x9E15B0 (slot 10): unless being picked up, CIObject's render and the name label (always for a
    // highlighted item, else within 300 units while the item names are shown).
    virtual void Render();
    // 0x9E21C0 (slot 19, Release): unregister; a loaded model fades out over 1.5 s, else the entity
    // manager removes the object.
    virtual void Despawn(int bImmediate);
    // 0x9E1460 (slot 24, InitializeModel): load the drop model; a freshly dropped gold pile first
    // plays the record's drop model (m_pDroppedModel waits for the switch) and the drop sound.
    virtual void LoadReferenceModel(int nFlags);
    // 0x9E1D00 (slot 25): the type-dependent block, the spawn position, the owner, the model, the name
    // label, then register the drop with g_DropItemManager.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9E1A30 (slot 26, ReadState): the spawn type; SPAWN_PICKED_UP / SPAWN_RELEASED carry the picker.
    virtual void ReadSpawnType(CMsgStreamBuffer* pMsg);
    // 0x9E1430 (slot 33, ComputeAnimationMetric): the model's ray distance (CCObjAnimation::
    // ComputeAnimationMetric).
    virtual float IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir);
    // CAnimationCallback slot 0 (0x9E1390, HandleMessage, `retn 0Ch`): event 100 (the drop animation
    // ended) with a pending dropped model arms TIMER_SHOW_DROPPED_MODEL. Returns 0.
    virtual int OnAnimationEvent(int nKind, INT_PTR nParam, int nExtra);

public:
    // 0x9E1BC0: CIGIDObject base, a new (empty) model holder, no sound, no owner.
    CIItem();

    // 0x9E1C90: factory create entry: MemCacheAlloc(0x2AC) + ctor; NULL when the allocation fails.
    static CIItem* CreateObject();
    // 0x9E1370: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIItem* pObject);

    // 0x9E1670: fade the item out over 1.8 s (a CIDecoDisappear on the entity).
    void StartDisappearance();
    // 0xA63500 (index IsCategoryTwoOrSix, owner '?'; CGEffSoundBody::PlayItemCategoryActionSound): the
    // drop source is 2 or 6 (the "RARE" drop sound).
    bool IsRareDrop() const;

public:
    BYTE                m_bHasOwner;          // +0x254 only m_dwOwnerId may pick it up (cleared for the local player)
    BYTE                m_abPad255[3];        // +0x255
    DWORD               m_dwOwnerId;          // +0x258 owner account id (CICPlayer::GetAccountId)
    DWORD               m_dwGoldAmount;       // +0x25C gold pile amount (gold only)
    BYTE                m_byDropSource;       // +0x260 1: the name label is coloured (not the local player's)
    BYTE                m_abPad261[3];        // +0x261
    CCObjAnimation*     m_pDroppedModel;      // +0x264 model shown after the drop animation (owned)
    BYTE                m_abUnknown268[0x14]; // +0x268 not touched by the class
    WORD                m_wTypeId;            // +0x27C the record's packed type word
    WORD                m_wPad27E;            // +0x27E
    const LString*      m_pDropSoundName;     // +0x280 sound of TIMER_DROP_SOUND (set from outside)
    IPrimSound*         m_pSound;             // +0x284 sound interface following the item (set from outside)
    int                 m_nFireworkShots;     // +0x288 TIMER_FIREWORK_SHOT count
    DWORD               m_dwPickerGID;        // +0x28C character picking the item up (SPAWN_PICKED_UP)
    LWString            m_strOwnerName;       // +0x290 owner name of a named item (label suffix)

private:
    CIItem(const CIItem&);              // not defined
    CIItem& operator=(const CIItem&);   // not defined
};

C_ASSERT(offsetof(CIItem, m_bHasOwner)      == 0x254);
C_ASSERT(offsetof(CIItem, m_dwOwnerId)      == 0x258);
C_ASSERT(offsetof(CIItem, m_dwGoldAmount)   == 0x25C);
C_ASSERT(offsetof(CIItem, m_byDropSource)   == 0x260);
C_ASSERT(offsetof(CIItem, m_pDroppedModel)  == 0x264);
C_ASSERT(offsetof(CIItem, m_abUnknown268)   == 0x268);
C_ASSERT(offsetof(CIItem, m_wTypeId)        == 0x27C);
C_ASSERT(offsetof(CIItem, m_pDropSoundName) == 0x280);
C_ASSERT(offsetof(CIItem, m_pSound)         == 0x284);
C_ASSERT(offsetof(CIItem, m_nFireworkShots) == 0x288);
C_ASSERT(offsetof(CIItem, m_dwPickerGID)    == 0x28C);
C_ASSERT(offsetof(CIItem, m_strOwnerName)   == 0x290);
C_ASSERT(sizeof(CIItem) == 0x2AC);

// 0x00EF1C28: the CIItem runtime-class record (defined in CIItem.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIItemRuntimeClass;
