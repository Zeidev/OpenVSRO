#pragma once

#include <windows.h>
#include <d3dx9math.h>   // D3DXVECTOR3 (slot 11)
struct FogParameter;      // the fog a fog-override model applies (FogParameter.h; slot 26)
#include "BSLib/PoolStl.h"   // LString: used in the recovered slot signatures (17/31/32/42)

// ICompoundObj (RTTI .?AVICompoundObj@@, type descriptor 0xED9978, vftable 0xE0D25C). Abstract root
// interface with NO base class (hierarchy 0xE31398 lists only itself; no CObj/CObjChild base). It is
// the direct base of CCompoundObj (and CCompBldg / CCompSimple), each at displacement 0; those remain
// their own owner units and their fields are NOT interface fields. G36 proves only the +0 vptr; exact
// object size is unresolved, so the 4-byte vptr-only layout is the working hypothesis.
//
// The vftable has 67 slots (0xE0D25C..0xE0D364). Slots 1..58 and 62..66 are __purecall in ICompoundObj
// itself; the CCompoundObj override wave recovered their real signatures, so they are declared here with
// those recovered signatures but kept pure (`=0`), which keeps ICompoundObj's own vftable __purecall in
// every one of them while giving CCompoundObj a slot to override. Argument/return types that are not a
// primitive are modelled with the neutral ABI word (void*, int, float, DWORD, char) because the typed
// record definitions live in CCompoundObj.h; CCompoundObj's overrides use the same neutral spelling and
// cast to the typed records inside their bodies. Slots 59..61 are the concrete return-0 resource
// operations; slot 0 is the (virtual) destructor.
class ICompoundObj
{
public:
    // slot 0. Nondeleting dtor 0xC26DC0: store vftable 0xE0D25C to [this]; ret (no base/member teardown).
    // The compiler-emitted scalar deleting thunk 0xC26DD0 handles CRT free when its flags bit 0 is set.
    virtual ~ICompoundObj();

    // slot 1  (0xC31D70) erase matching filter commands, then append a type3 "filtered stop" command.
    virtual void QueueFilteredStopCommand(int resourceFilter, int stopFilter) = 0;
    // slot 2  (0xC25620) clamp LOD to [0,1], store it and trunc(x*4), notify the mixer.
    virtual void SetNormalizedLod(float normalized, int forced) = 0;
    // slot 3  (0xC26F50) copy a 0x40-byte transform matrix in, recompute the forward vector.
    virtual void SetTransform(const void* matrix) = 0;
    // slot 4  (0xC1F0A0) return &m_bounds.
    virtual void* GetBounds() = 0;
    // slot 5  (0xC25590) pack opacity into bits 24..31 of the color word.
    virtual int SetPackedOpacity(unsigned char opacity) = 0;
    // slot 6  (0xC1F0B0) return m_pTransform.
    virtual void* GetTransform() = 0;
    // slot 7  (0xC255C0) store the mixer callback when the mixer exists.
    virtual void SetAttachedCallback(void* callback) = 0;
    // slot 8  (0xC1F0C0) return m_animationSpeed.
    virtual float GetAnimationSpeed() = 0;
    // slot 9  (0xC25460) store the animation speed; propagate to the primary skeleton branch.
    virtual void SetAnimationSpeed(float speed) = 0;
    // slot 10 (0xC26E50) copy an xyz position into the transform translation; return the translation.
    virtual void* SetPosition(const void* position) = 0;
    // slot 11 (0xC2A980) the world origin moved by a region change: propagate the offset to the driver,
    // callbacks and palettes (their effects translate by it). CIObject::OnRegionShift calls it.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset) = 0;
    // slot 12 (0xC26E70) write the yaw-rotation matrix entries, recompute forward, store the yaw.
    virtual void SetYaw(float yaw) = 0;
    // slot 13 (0xC1F0D0) resource(1) info DWORD+0x28 (no null check in the original).
    virtual int GetResourceInfoFlags() = 0;
    // slot 14 (0xC33230) per-frame update; returns the accumulated mixer delta (double ABI).
    virtual double Update(int dt, int active, float emissionScale) = 0;
    // slot 15 (0xC25430) tail-forward the incoming arguments to AddResource (slot 67).
    virtual int DispatchResourceOperation(void* resource, int lod, int flags) = 0;
    // slot 16 (0xC253F0) set/clear flags bit 0 (primary).
    virtual void SetPrimaryFlag(int enable) = 0;
    // slot 17 (0xC2CB00) require name+skeleton, find the socket, return its transform+0x40 or null.
    virtual void* FindNodeTransform(const LString& name) = 0;
    // slot 18 (0xC25800) start a movement interpolation; returns the duration.
    virtual DWORD StartMovementInterpolation(const void* start, const void* end, DWORD duration) = 0;
    // slot 19 (0xC258B0) clear the movement-enabled byte.
    virtual void StopMovementInterpolation() = 0;
    // slot 20 (0xC1F2C0) copy the transform translation floats into out; return out.
    virtual float* GetPosition(float* out) = 0;
    // slot 21 (0xC255E0) store the material diffuse RGB floats.
    virtual void SetColorComponents(float red, float green, float blue) = 0;
    // slot 22 (0xC29BD0) suppress/show an attachment category and notify the driver.
    virtual void SetAttachmentVisibility(int filter, int suppress) = 0;
    // slot 23 (0xC25490) activate the named modifier set with a value (the mod driver's ActivateModSet).
    virtual int ActivateModSet(const LString* pName, DWORD dwValue) = 0;
    // slot 24 (0xC254B0) deactivate the named modifier set (the mod driver's DeactivateModSet 0xC46130).
    virtual int DeactivateModSet(const LString* pName) = 0;
    // slot 25 (0xC1F120) store and return the auxiliary value.
    virtual int SetAuxiliaryValue(INT_PTR value) = 0;
    // slot 26 (0xC259D0) store the empty-type source; set/clear emptyType bit 0.
    virtual FogParameter* SetEmptyTypeSource(FogParameter* source) = 0;
    // slot 27 (0xC306C0) refresh geometry and animation after a resource-set change.
    virtual void RefreshGeometryAndAnimation() = 0;
    // slot 28 (0xC255A0) return the attached operation index, or -1.
    virtual int GetAttachedOperationIndex(void* entry) = 0;
    // slot 29 (0xC31F00) append a type0 geometry command when a mixer exists; return 0.
    virtual int QueueGeometryCommandTypeZero(void* geometry, float range, DWORD mode, float blend, DWORD flags) = 0;
    // slot 30 (0xC31DE0) append a type1 geometry command when a mixer exists; return 1 else 0.
    virtual int QueueGeometryCommandTypeOne(void* geometry, DWORD arg3, DWORD arg4, float blend, DWORD flags) = 0;
    // slot 31 (0xC30AD0) resolve a socket and insert/update a node-rotation record.
    virtual int SetNodeRotation(const LString& name, float x, float y, float z, float speed) = 0;
    // slot 32 (0xC2F770) stop a node rotation (erase immediately or target zero).
    virtual int StopNodeRotation(const LString& name, int immediate) = 0;
    // slot 33 (0xC30CF0) StartAfterimage on channel 0.
    virtual int StartFirstAfterimage(DWORD key, DWORD lifetime, DWORD_PTR arg4, DWORD arg5, DWORD arg6, int colored) = 0;
    // slot 34 (0xC30D20) StartAfterimage on channel 1.
    virtual int StartSecondAfterimage(DWORD key, DWORD lifetime, DWORD_PTR arg4, DWORD arg5, DWORD arg6, int colored) = 0;
    // slot 35 (0xC275A0) clear both afterimage position-active bytes.
    virtual void ClearAllAfterimagePositions() = 0;
    // slot 36 (0xC275C0) clear the first afterimage position-active byte.
    virtual void ClearFirstAfterimagePosition() = 0;
    // slot 37 (0xC275D0) clear the second afterimage position-active byte.
    virtual void ClearSecondAfterimagePosition() = 0;
    // slot 38 (0xC2A8C0) are all geometry LOD mesh animations ready.
    virtual int AreAllGeometryBuffersReady() = 0;
    // slot 39 (0xC253B0) resource(1)'s CResObject::m_bHasSerializedMesh (+0x310); FALSE without one.
    virtual BOOL HasResourceSerializedMesh() = 0;
    // slot 40 (0xC29A40) gated geometry-intersection test.
    virtual int TestGeometryIntersection(INT_PTR a, INT_PTR b, INT_PTR c) = 0;
    // slot 41 (0xC2F460) Clear then copy general-info and init the FX manager.
    virtual int ApplyGeneralInfo(const void* info) = 0;
    // slot 42 (0xC2BBB0) find or create a named cached animation.
    virtual void* FindOrCreateAnimation(DWORD key, const LString& name, int arg4) = 0;
    // slot 43 (0xC2BC30) create an animation from a primitive via the mixer.
    virtual void* SetGeometryAnimation(DWORD key, void* primitive) = 0;
    // slot 44 (0xC2B0C0) force-rebuild every resource buffer.
    virtual void RebuildResourceBuffers() = 0;
    // slot 45 (0xC29AE0) reset every resource/geometry buffer.
    virtual void ResetResourceAndGeometryBuffers() = 0;
    // slot 46 (0xC31C90) erase geometry commands then append type2.
    virtual void QueueGeometryCommandTypeTwo(void* geometry, DWORD parameter) = 0;
    // slot 47 (0xC31D00) erase geometry commands then append type5.
    virtual void QueueGeometryCommandTypeFive(void* geometry, DWORD parameter) = 0;
    // slot 48 (0xC31C20) append a type6 weight command; return 0.
    virtual int QueueWeightCommand(void* geometry, float weight) = 0;
    // slot 49 (0xC2CA90) set a weight on an indexed node from the global name table.
    virtual void SetIndexedNodeWeight(unsigned int index, float weight) = 0;
    // slot 50 (0xC2B260) find the geometry of nKey, forward the equipment glow to ConfigureGeometryEffectData.
    virtual int ConfigureGeometryEffect(int nKey, const float* pScroll, const LString* pTexture, DWORD dwStage0ColorOp,
                                        DWORD dwStage1ColorOp, const float* pColorFrom, const float* pColorTo,
                                        DWORD dwPulsePeriod, BOOL bAlphaTest) = 0;
    // slot 51 (0xC30C20) find/create a pooled palette and configure its effect.
    virtual int ConfigurePaletteModifier(int arg2, INT_PTR arg3, INT_PTR arg4, INT_PTR arg5, int arg6, float arg7, int arg8) = 0;
    // slot 52 (0xC2BD20) destroy/pool-release palettes and clear the map.
    virtual void ClearPaletteModifiers() = 0;
    // slot 53 (0xC1F130) return m_yaw.
    virtual float GetYaw() = 0;
    // slot 54 (0xC2A850) invoke each resource's reset virtual.
    virtual void ResetAllResources() = 0;
    // slot 55 (0xC31E70) append a type7 resource command; return 0.
    virtual int QueueResourceCommandTypeSeven(DWORD resource, void* geometry, float range, DWORD mode, float blend, DWORD flags) = 0;
    // slot 56 (0xC25600) resource(1)'s cache key (CResObject::m_strCacheKey, +0x258); NULL without one.
    virtual const LString* GetResourceCacheKey() = 0;
    // slot 57 (0xC1F150) return the behavior byte.
    virtual char GetBehaviorByte() = 0;
    // slot 58 (0xC1F160) store and return the behavior byte.
    virtual char SetBehaviorByte(char value) = 0;

    // slot 59 (+0xEC) 0xC1FBB0: the key of the resource with attachment kind nAttachKind (CCompChar);
    // the base returns 0.
    virtual int FindResourceKeyByKind(int nAttachKind);
    // slot 60 (+0xF0) 0xC1FBC0: remove the resource with attachment kind nAttachKind (CCompChar); the
    // base returns 0.
    virtual int RemoveResourceByKind(int nAttachKind);
    // slot 61 (+0xF4) 0xC1FBD0: remove the resource of key dwKey (CCompChar); the base returns 0.
    virtual int RemoveResourceByKey(DWORD dwKey);

    // slot 62 (0xC2A1B0) sum CountGeometryVertices over the geometry (historical name differs).
    virtual int CountGeometryPrimitives() = 0;
    // slot 63 (0xC2A230) sum CountGeometryTriangles over the geometry (historical name differs).
    virtual int CountGeometryVertices() = 0;
    // slot 64 (0xC2B870) refresh flag aggregates; rebuild dirty geometry.
    virtual void RefreshResourceAnimations() = 0;
    // slot 65 (0xC2B1D0) find geometry, forward to SetMaterialPairOverride (historical name differs).
    virtual int QueryGeometryTransform(DWORD key, DWORD arg3, DWORD arg4, DWORD_PTR arg5) = 0;
    // slot 66 (0xC25930) return flags & 0x10 (afterimage, not normalized bool).
    virtual int GetAfterimageFlag() = 0;
};

// Only the +0 vptr is proven (G36); exact sizeof is unresolved. 4 (vptr-only) is the working hypothesis.
C_ASSERT(sizeof(ICompoundObj) == 4);
