#pragma once

#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LString
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CIEntity.h"
#include "CAnimationCallback.h"
#include "CCObjAnimation.h"
#include "CCompoundObj.h"         // SCompoundBounds (the AABB record ICompoundObj::GetBounds returns)


// CIObject (RTTI .?AVCIObject@@, primary vftable 0xDE1F14, 18 slots; secondary vftable 0xDE1F04 for the
// CAnimationCallback base). Bases: CIEntity at +0 (shared vptr) and CAnimationCallback at +0x54 (a
// vptr-only callback interface; CIObject does not override its two slots). sizeof 0xDC: the factory
// CreateObject (0x9C4A10) allocates 220 bytes, the ctor writes up to the byte at +0xD8, and
// CIGIDObject's first own member (its CClassLink<CIGIDObject>) sits at +0xDC.
//
// CIObject is the "placed, rendered object" layer of the entity chain: a region-relative position, a
// yaw, a model (m_pAnimation, a CCObjAnimation or the derived CCObjCharacter, owned and deleted here),
// a local AABB, an animation speed and the per-frame cull/LOD/render step. Derived classes
// (CIGIDObject -> CICharactor -> ..., CIItem, CImitationObj, CIDeco*, CIODecal, ...) allocate
// m_pAnimation and load the model (LoadModelWithFallback).
//
// Every CIObject is also in the CClassLink<CIObject> object list (statics: count 0xEC4B80, head
// 0xEC4B84, tail 0xEC4B88, iteration cursor 0xEC4B8C, cursor flags 0xEC4B90, auto-link flag 0xEC4B7C;
// ctor 0x9C4690, dtor 0x9C46F0, Unlink 0x9C43C0, scalar deleting dtor 0x9C4740, vftable 0xDE1EFC).
//
// vftable (declaration order is slot order; slots 0-13 are CIEntity's):
//   0 GetClassMetadataAddress (override)   9 Update   (override: model animation)  14 OnRegionShift
//   1 GetClassMetadataValue   (override)  10 Render   (override: cull/LOD/render)  15 OnTransformChanged
//   2 ~CIObject / scalar dtor (override)  11-13 inherited                          16 RefreshModel
//   3-8 inherited                                                                  17 GetLodDistance
class CIObject : public CIEntity, public CAnimationCallback
{
public:
    // Bits of m_dwRenderFlags (+0xD4); AddRenderFlags 0x9C4160 / RemoveRenderFlags 0x9C4170.
    enum
    {
        RENDER_HIDDEN  = 0x02,   // Render does nothing
        RENDER_NO_CULL = 0x04,   // Render skips the region visibility test
    };
    // Bits of m_dwObjectFlags (+0x70).
    enum
    {
        OBJECT_INACTIVE = 0x01,  // no animation update, model option, position update or render
    };
    // Kinds passed to OnTransformChanged (slot 15) by this class and CIGIDObject.
    enum
    {
        TRANSFORM_REMOVED  = 1,  // CIGIDObject::Despawn
        TRANSFORM_POSITION = 2,  // UpdateWorldPosition
        TRANSFORM_ANGLE    = 3,  // SetAngle
    };

    // 0x9C4960 (slot 0): return the class metadata address 0x00EEF6B0. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9C4970 (slot 1): return the class metadata dword 0x00EEF6BC. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9C4980; scalar deleting thunk 0x9C4A80 (slot 2, frees via MemCacheFree 0xB96130). Deletes the
    // owned model, then the CClassLink member unlinks and ~CIEntity runs.
    virtual ~CIObject();

    // 0x9C4180 (slot 9, CIObject's UpdateModelAnimation): advance the model animation by this frame's
    // elapsed time scaled by m_fAnimSpeed (active only while visible and not stopped).
    virtual void Update();
    // 0x9C4AA0 (slot 10): cull against the region, pick the model LOD, then hand the model to the
    // renderer.
    virtual void Render();

    // 0x9C4230 (slot 14, `retn 4`): the world origin moved to a new region (CICPlayer::SetWorldPosition
    // calls it on every CIObject); forward the region-change offset to the model (ICompoundObj slot 11)
    // so its effects / particles translate by it.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);
    // 0x4DF110 (slot 15, `retn 8`, shared nullsub): transform-change hook, called with a TRANSFORM_*
    // kind and 0. Default: nothing.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x4DF120 (slot 16): refresh the model (CCObjAnimation slot 8, RefreshAnimation). No null check
    // of m_pAnimation (exact).
    virtual void RefreshModel();
    // 0x4DF130 (slot 17): return m_fLodDistance. Render divides it by 800 to get the model LOD.
    virtual float GetLodDistance();

public:
    // 0x9C4860: CIEntity base, CAnimationCallback base, CClassLink<CIObject> member; zero position,
    // empty (inverted) bounds, scale/speed 1.0, visible.
    CIObject();

    // 0x9C4A10: factory create entry: MemCacheAlloc(0xDC) + ctor; NULL when the allocation fails.
    static CIObject* CreateObject();
    // 0x9C4040: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIObject* pObject);

    // 0x9C4130: set or clear OBJECT_INACTIVE.
    void SetInactive(int bInactive);
    // 0x9C4150 (inlined by most callers): OBJECT_INACTIVE bit (0 or 1).
    int IsInactive() const { return m_dwObjectFlags & OBJECT_INACTIVE; }
    // 0x9C4160: OR dwFlags into m_dwRenderFlags.
    void AddRenderFlags(DWORD dwFlags) { m_dwRenderFlags |= dwFlags; }
    // 0x9C4170: clear dwFlags in m_dwRenderFlags.
    void RemoveRenderFlags(DWORD dwFlags) { m_dwRenderFlags &= ~dwFlags; }

    // 0x9C4200: set the region and the region-local position.
    void SetRegionPosition(WORD wRegionId, const D3DXVECTOR3* pLocalPos);
    // 0x9C4260: normalise fYaw to [0, 2*PI), store it, turn the model, then OnTransformChanged(ANGLE).
    void SetAngle(float fYaw);
    // 0x9C4510: store the scale; with a loaded model, rescale the bounds from the model's and pass
    // the scale to the model (ICompoundObj slot 9).
    void SetScale(float fScale);
    // 0x9C4610: world position = origin of the region relative to the world's origin region + local
    // position; optionally move the model there; then OnTransformChanged(POSITION).
    void UpdateWorldPosition(int bMoveModel);
    // 0x9C4EC0: load the model pPath into m_pAnimation (fallback res\mob\china\mangnyang.bsr when it
    // does not load), take its bounds, register this as its animation callback, reset the yaw.
    void LoadModelWithFallback(LString* pPath, int nFlags);

    // 0x9DAF60: forward to the character model's equipment-variant getter. Only valid when
    // m_pAnimation is a CCObjCharacter (CCObjCharacter::GetEquipPlus 0xA5BB90).
    int GetEquipmentVariant(int nSlot);

public:     // CGScript reads the model of an object
    // The engine model behind m_pAnimation (CCObjAnimation::m_pAnim, an ICompoundObj).
    ICompoundObj* GetCompoundObj() const { return m_pAnimation->m_pAnim; }

public:
    DWORD                   m_adwUnknown58[2];    // +0x58  never written by CIObject
    CClassLink<CIObject>    m_link;               // +0x60  entry in the CIObject object list
    DWORD                   m_dwObjectFlags;      // +0x70  OBJECT_* bits
    DWORD_PTR                   m_dwUnknown74;        // +0x74  0 (no reader in CIObject)
    DWORD_PTR                   m_dwUnknown78;        // +0x78  0 (no reader in CIObject)
    WORD                    m_wRegionId;          // +0x7C  region of m_vLocalPos
    WORD                    m_wPad7E;             // +0x7E
    D3DXVECTOR3             m_vLocalPos;          // +0x80  position inside the region
    float                   m_fYaw;               // +0x8C  radians in [0, 2*PI) (not set by the ctor)
    D3DXVECTOR3             m_vWorldPos;          // +0x90  UpdateWorldPosition result (not set by the ctor)
    CCObjAnimation*         m_pAnimation;         // +0x9C  owned model (CCObjAnimation / CCObjCharacter)
    SCompoundBounds         m_bounds;             // +0xA0  model-local AABB, scaled by m_fScale
    DWORD                   m_dwLastRenderFrame;  // +0xB8  CIEntity::m_dwFrameStamp of the last visible Render
    BYTE                    m_bVisible;           // +0xBC  passed the last cull (1 after construction)
    BYTE                    m_bAnimationStopped;  // +0xBD  freezes the animation (Update passes inactive)
    BYTE                    m_abPadBE[2];         // +0xBE
    float                   m_fAnimSpeed;         // +0xC0  multiplier of the frame time fed to the model
    float                   m_fScale;             // +0xC4  model scale (SetScale)
    float                   m_fUnknownC8;         // +0xC8  1.0 (no reader in CIObject)
    float                   m_fAnimUpdateParam;   // +0xCC  third argument of the model update (ICompoundObj slot 14)
    float                   m_fLodDistance;       // +0xD0  GetLodDistance (slot 17)
    DWORD                   m_dwRenderFlags;      // +0xD4  RENDER_* bits
    BYTE                    m_bSkipCullOnce;      // +0xD8  next Render skips the visibility test, then clears it
    BYTE                    m_abPadD9[3];         // +0xD9

private:
    CIObject(const CIObject&);            // not defined; no copy reached in the original
    CIObject& operator=(const CIObject&); // not defined
};

C_ASSERT(sizeof(CClassLink<CIObject>) == 0x10);
C_ASSERT(sizeof(SCompoundBounds) == 0x18);
C_ASSERT(sizeof(CIObject) == 0xDC);

// 0x00EEF6B0: the CIObject runtime-class record (defined in CIObject.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIObjectRuntimeClass;
C_ASSERT(offsetof(CIObject, m_adwUnknown58)     == 0x58);
C_ASSERT(offsetof(CIObject, m_link)             == 0x60);
C_ASSERT(offsetof(CIObject, m_dwObjectFlags)    == 0x70);
C_ASSERT(offsetof(CIObject, m_dwUnknown74)      == 0x74);
C_ASSERT(offsetof(CIObject, m_dwUnknown78)      == 0x78);
C_ASSERT(offsetof(CIObject, m_wRegionId)        == 0x7C);
C_ASSERT(offsetof(CIObject, m_vLocalPos)        == 0x80);
C_ASSERT(offsetof(CIObject, m_fYaw)             == 0x8C);
C_ASSERT(offsetof(CIObject, m_vWorldPos)        == 0x90);
C_ASSERT(offsetof(CIObject, m_pAnimation)       == 0x9C);
C_ASSERT(offsetof(CIObject, m_bounds)           == 0xA0);
C_ASSERT(offsetof(CIObject, m_dwLastRenderFrame)== 0xB8);
C_ASSERT(offsetof(CIObject, m_bVisible)         == 0xBC);
C_ASSERT(offsetof(CIObject, m_bAnimationStopped)== 0xBD);
C_ASSERT(offsetof(CIObject, m_fAnimSpeed)       == 0xC0);
C_ASSERT(offsetof(CIObject, m_fScale)           == 0xC4);
C_ASSERT(offsetof(CIObject, m_fUnknownC8)       == 0xC8);
C_ASSERT(offsetof(CIObject, m_fAnimUpdateParam) == 0xCC);
C_ASSERT(offsetof(CIObject, m_fLodDistance)     == 0xD0);
C_ASSERT(offsetof(CIObject, m_dwRenderFlags)    == 0xD4);
C_ASSERT(offsetof(CIObject, m_bSkipCullOnce)    == 0xD8);
