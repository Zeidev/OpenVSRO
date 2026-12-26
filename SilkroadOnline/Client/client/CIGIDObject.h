#pragma once

#include <stddef.h>      // offsetof
#include <d3dx9math.h>   // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LMap, LHashMap, LString, LWString
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CIObject.h"
#include "SInterp.h"               // SInterpFloat
#include "CGFontTexture.h"         // the name / title labels

class CMsgStreamBuffer;
struct SObjectDefinition;

// CIGIDObject (RTTI .?AVCIGIDObject@@, primary vftable 0xDE1D2C, 34 slots; secondary vftable 0xDE1D1C
// for the CAnimationCallback base, not overridden; original Silkroad\Client\client\IGIDObject.cpp).
// Base CIObject at +0. sizeof 0x254: the factory CreateObject (0x9C2620) allocates 596 bytes, and
// CICharactor's second base SICharInfo starts at +0x254. Direct base of CICharactor, CISkillObj,
// CImitationObj, CIItem and CIRuntimeStruct.
//
// The "global id" layer: an object the server addresses by id. Every spawned object registers its GID
// in the global map g_sHashGID (RegisterGid / UnregisterGid), from which packet handlers resolve it
// (GetGidObject). It also carries the ref-object record that describes it (SetReferenceObjectId:
// m_dwRefObjId -> m_pRefObj / m_pOrgRefObj), the spawn position read from the spawn packet, and the
// name and title texts with their font textures. Some objects are also found by name through the
// second map g_sHashGIDByName (RegisterNameMapping / GetGidByName).
//
// Every CIGIDObject is also in the CClassLink<CIGIDObject> object list (statics: auto-link flag
// 0xEC4ADC, count 0xEC4AE0, head 0xEC4AE4, tail 0xEC4AE8, iteration cursor 0xEC4AEC, cursor flags
// 0xEC4AF0; ctor 0x9C1E30, dtor 0x9C1E90, Unlink 0x9C19D0, vftable 0xDE1CE4). CIItem walks it.
//
// vftable (declaration order is slot order; slots 0-17 are CIObject's, 0-2 overridden here):
//   18 ChangeGID            22 LoadReferenceData   26 ReadSpawnType          30 SetTitle
//   19 Despawn              23 ReadSpawnPosition   27 ApplySpawnPosition     31 GetRefObjId
//   20 IsVisible            24 LoadReferenceModel  28 UpdateModelHeight      32 ChangeReferenceObject
//   21 CanDisplay           25 ReadSpawnData       29 SetName                33 IntersectRay
// CICharactor continues at slot 34.
class CIGIDObject : public CIObject
{
public:
    // 0x9C2430 (slot 0): return the class metadata address 0x00EEF62C. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9C2450 (slot 1): return the class metadata dword 0x00EEF638. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9C2460; scalar deleting thunk 0x9C2690 (slot 2, frees via MemCacheFree 0xB96130). Clears the
    // interface's selection when this object is the selected one; the GID stays registered (the
    // owner unregisters through Despawn first).
    virtual ~CIGIDObject();

    // 0x9C3830 (slot 18): UnregisterGid, then RegisterGid(dwNewGID).
    virtual void ChangeGID(DWORD dwNewGID);
    // 0x9C32F0 (slot 19): remove the object: OnTransformChanged(REMOVED), UnregisterGid, then either
    // spawn a CIDecoDisappear fade-out of the model (1.5 s; 0 s for a substituted monster) or, with
    // bImmediate or no model, hand the object to the entity manager's deferred removal.
    virtual void Despawn(int bImmediate);
    // 0x9C1940 (slot 20): CIObject::m_bVisible (the object passed its last cull).
    virtual bool IsVisible();
    // 0x9C1950 (slot 21): 1. CICharactor overrides it (CanDisplay 0x9C75A0).
    virtual int CanDisplay();
    // 0x9C1880 (slot 22, nullsub `retn 4`): CICharactor loads its reference data here (0x9D1220). The
    // spawn handler passes the spawn message; CICUser reads its reference block from it (0x9DBC30).
    virtual void LoadReferenceData(CMsgStreamBuffer* pMsg);
    // 0x9C3A70 (slot 23): read the spawn position block: GID (registered), region, position and the
    // 16-bit heading (to radians, plus a quarter turn).
    virtual void ReadSpawnPosition(CMsgStreamBuffer* pMsg);
    // 0x9C1D10 (slot 24): load the model of the ref object (the original record's model file, or the
    // origin record's when the first is empty).
    virtual void LoadReferenceModel(int nFlags);
    // 0x9C2440 (slot 25, nullsub `retn 4`): the spawn handler's per-class spawn-data reader, called
    // with the message after the object is created. Default: reads nothing.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9C2180 (slot 26): read the 1-byte spawn type into m_bySpawnType.
    virtual void ReadSpawnType(CMsgStreamBuffer* pMsg);
    // 0x9C1890 (slot 27): move to the spawn position (region + position), place the model, then
    // UpdateModelHeight (slot 28).
    virtual void ApplySpawnPosition();
    // 0x9C18E0 (slot 28): model height = model scale (ICompoundObj slot 8) * bounds max.y (slot 4).
    // No null check of the model (exact).
    virtual void UpdateModelHeight();
    // 0x9C2710 (slot 29): set the name; with bRebuild also push it into the name font texture.
    virtual void SetName(const LWString* pName, int bRebuild);
    // 0x9C28A0 (slot 30): set the title (blank for characters other than kind 4), colour it and, with
    // bRebuild, push it (plus a trailing space when not empty) into the title font texture.
    virtual void SetTitle(LWString* pTitle, int bRebuild);
    // 0x535510 (slot 31): m_dwRefObjId. CICharactor overrides it (GetEffectiveReferenceId 0x9C74A0).
    virtual DWORD GetRefObjId();
    // 0x9C1D40 (slot 32): switch to another ref object: reload the model, rescale it from the record's
    // scale percent, re-place it and keep the yaw; characters also reset their state bits and
    // movement.
    virtual void ChangeReferenceObject(DWORD dwRefObjId);
    // 0x535520 (slot 33, `fld -1.0; retn 8`): distance along the pick ray (pOrigin, pDir) to the
    // object, -1 = not hit. Default: never hit. CICharactor, CIItem and CITeleportGate override it;
    // CISkillObj and CIRuntimeStruct keep this one.
    virtual float IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir);

public:
    // 0x9C2340: CIObject base, CClassLink<CIGIDObject> member, both strings and font textures; the
    // remaining fields 0, distance 1000, CIEntity::m_dwState 0.
    CIGIDObject();

    // 0x9C2620: factory create entry: MemCacheAlloc(0x254) + ctor; NULL when the allocation fails.
    static CIGIDObject* CreateObject();
    // 0x9C1810: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIGIDObject* pObject);

    // 0x9C1840: set the ref object id and resolve its record (and its origin record, when the record
    // names one). -1 only stores the id.
    void SetReferenceObjectId(DWORD dwRefObjId);
    // 0x9C3790: store dwGID and enter this object into g_sHashGID (asserts it is not there yet).
    void RegisterGid(DWORD dwGID);
    // 0x9C3270: remove m_dwGID from g_sHashGID (asserts it is there) and clear it.
    void UnregisterGid();
    // 0x9C3A00: map strName to m_dwGID in g_sHashGIDByName unless the name is taken. 1 on insert.
    int RegisterNameMapping(const LWString& strName);
    // 0x9C22F0: the name as a narrow string.
    LString GetNarrowName() const;
    // 0x9C1920 / 0x9C1930: set every colour slot of the name / title font texture.
    void SetNameColor(DWORD dwColor);
    void SetTitleColor(DWORD dwColor);

    // --- the GID maps (IGIDObject.cpp statics) ---
    // 0x9C3220: the object registered under dwGID, or NULL.
    static CIGIDObject* GetGidObject(DWORD dwGID);
    // 0x9C31A0: the object registered under dwGID; asserts (with the caller's file and line) that it
    // exists.
    static CIGIDObject* GetGidObjectChecked(DWORD dwGID, const char* pszFile, int nLine);
    // 0x9C35E0: the object whose name maps to strName, or NULL.
    static CIGIDObject* GetGidObjectByName(const LWString& strName);
    // 0x9C3640: the GID strName maps to, or 0.
    static DWORD GetGidByName(const LWString& strName);
    // 0x9C3580: drop strName from g_sHashGIDByName. 1 when it was there.
    static int RemoveNameMapping(const LWString& strName);
    // 0x9C2C20: despawn (immediately) every registered object until g_sHashGID is empty.
    static void ReleaseAllGidObjects();

    // --- spawn factory (IGIDObject.cpp) ---
    // 0x9C1CE0: create an entity of pRuntimeClass through the entity manager and set its ref object.
    static CIGIDObject* CreateGidObjectOfClass(const void* pRuntimeClass, DWORD dwRefObjId);
    // 0x9C1FA0: create the object class of dwRefObjId's TypeID (monster, NPC, user, item, gate, ...).
    static CIGIDObject* CreateIGIDObjectByType(DWORD dwRefObjId);
    // 0x9C40B0: fAngle + PI/2, reduced below 2*PI (only subtracts; the spawn heading is >= 0).
    static float NormalizeAnglePlusHalfPi(float fAngle);

private:
    // The model file LoadReferenceModel / ChangeReferenceObject load: the ref record's, or the
    // origin record's when the first is empty and an origin record exists (inlined twice).
    LString* GetReferenceModelPath() const;

public:
    CClassLink<CIGIDObject> m_gidLink;            // +0xDC  entry in the CIGIDObject object list
    BYTE                    m_bSpawnedNew;        // +0xEC  set by the spawn handler for a newly created object
    BYTE                    m_abPadED[3];         // +0xED
    DWORD                   m_dwDisplayFlags;     // +0xF0  name/selection display bits (read by derived classes)
    BYTE                    m_bySpawnType;        // +0xF4  ReadSpawnType
    BYTE                    m_abPadF5[3];         // +0xF5
    DWORD                   m_dwGID;              // +0xF8  key in g_sHashGID (0 when unregistered)
    WORD                    m_wSpawnRegionId;     // +0xFC  ReadSpawnPosition
    WORD                    m_wPadFE;             // +0xFE
    D3DXVECTOR3             m_vSpawnPos;          // +0x100 ReadSpawnPosition, region-local
    float                   m_fSpawnAngle;        // +0x10C ReadSpawnPosition, radians
    LWString                m_strName;            // +0x110
    CGFontTexture           m_nameFont;         // +0x12C the name label
    LWString                m_strTitle;           // +0x194
    CGFontTexture           m_titleFont;        // +0x1B0 the title label
    float                   m_fUnknown218;        // +0x218 not touched by CIGIDObject; CICUser's ctor sets 20
    DWORD                   m_dwRefObjId;         // +0x21C ref object id (-1 = none)
    SObjectDefinition*      m_pRefObj;            // +0x220 its record
    SObjectDefinition*      m_pOrgRefObj;         // +0x224 the record of m_pRefObj->dwOrgObjID (or 0)
    float                   m_fModelHeight;       // +0x228 UpdateModelHeight
    SInterpFloat            m_blend22C;           // +0x22C float blend, stepped by CICharactor::Update
                                                  //        (FR19: reset by SetTransformReference)
    float                   m_fDistanceToPlayer;  // +0x24C 1000 after construction; set by the derived classes
    DWORD                   m_dwUnknown250;       // +0x250 not touched by CIGIDObject

private:
    CIGIDObject(const CIGIDObject&);            // not defined; no copy reached in the original
    CIGIDObject& operator=(const CIGIDObject&); // not defined
};

// The global GID map (0xEEF5F8, assert text "g_sHashGID"; node key +0xC, value +0x10) and the name
// map (stdext::hash_map at 0xEEF604; its list node value at +0x24).
extern LMap<DWORD, CIGIDObject*>::Type g_sHashGID;
extern LHashMap<LWString, DWORD>::Type g_sHashGIDByName;

C_ASSERT(sizeof(CClassLink<CIGIDObject>) == 0x10);
C_ASSERT(sizeof(CIGIDObject) == 0x254);

// 0x00EEF62C: the CIGIDObject runtime-class record (defined in CIGIDObject.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIGIDObjectRuntimeClass;
C_ASSERT(offsetof(CIGIDObject, m_gidLink)           == 0xDC);
C_ASSERT(offsetof(CIGIDObject, m_bSpawnedNew)       == 0xEC);
C_ASSERT(offsetof(CIGIDObject, m_dwDisplayFlags)    == 0xF0);
C_ASSERT(offsetof(CIGIDObject, m_bySpawnType)       == 0xF4);
C_ASSERT(offsetof(CIGIDObject, m_dwGID)             == 0xF8);
C_ASSERT(offsetof(CIGIDObject, m_wSpawnRegionId)    == 0xFC);
C_ASSERT(offsetof(CIGIDObject, m_vSpawnPos)         == 0x100);
C_ASSERT(offsetof(CIGIDObject, m_fSpawnAngle)       == 0x10C);
C_ASSERT(offsetof(CIGIDObject, m_strName)           == 0x110);
C_ASSERT(offsetof(CIGIDObject, m_nameFont)        == 0x12C);
C_ASSERT(offsetof(CIGIDObject, m_strTitle)          == 0x194);
C_ASSERT(offsetof(CIGIDObject, m_titleFont)       == 0x1B0);
C_ASSERT(offsetof(CIGIDObject, m_fUnknown218)       == 0x218);
C_ASSERT(offsetof(CIGIDObject, m_dwRefObjId)        == 0x21C);
C_ASSERT(offsetof(CIGIDObject, m_pRefObj)           == 0x220);
C_ASSERT(offsetof(CIGIDObject, m_pOrgRefObj)        == 0x224);
C_ASSERT(offsetof(CIGIDObject, m_fModelHeight)      == 0x228);
C_ASSERT(offsetof(CIGIDObject, m_blend22C)         == 0x22C);
C_ASSERT(offsetof(CIGIDObject, m_fDistanceToPlayer) == 0x24C);
C_ASSERT(offsetof(CIGIDObject, m_dwUnknown250)      == 0x250);

// 0x4FB510 (index name SetActiveIdAndRefreshList; a free function): make wRegionId the origin region of
// the world coordinates (g_wOriginRegionId, the world's current region) and recompute the world
// position of every CIGIDObject.
void SetOriginRegion(WORD wRegionId);
