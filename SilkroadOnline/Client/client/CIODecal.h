#pragma once

#include <stddef.h>      // offsetof
#include <d3d9.h>        // IDirect3DTexture9
#include "CIObject.h"


// CIODecal (RTTI .?AVCIODecal@@, primary vftable 0xDE60C4, 18 slots; the CAnimationCallback vftable at
// +0x54 is CIObject's). A ground decal drawn by the world's projected-shadow pass: CGInterface creates
// one in InitializeGameWindows (0x786F30) as the selection marker under the selected object
// (CGInterface::m_pSelectionDecal), loads its four marker textures (SetTextureSlot) and points it at
// the selected object (SetTrackedObject); the decal follows that object every frame and is drawn with
// the texture of the current slot.
//
// Runtime-class record 0x0110AAB8 (registered at 0xD779A0): "CIODecal", sizeof 0x13C, base CIObject;
// factory create 0xA63230, destroy 0xA62FB0.
//
// vftable (slots 0-17 as CIObject):
//   0 GetClassMetadataAddress (override, 0xA630D0)   9 Update (override: follow the tracked object)
//   1 GetClassMetadataValue   (override, 0xA63220)  10 Render (override: draw the decal)
//   2 ~CIODecal / scalar dtor (override, 0xA63470)   others inherited
class CIODecal : public CIObject
{
public:
    enum
    {
        TEXTURE_SLOT_COUNT = 10,
    };

    // 0xA630D0 (slot 0): the CIODecal runtime-class record.
    virtual void* GetClassMetadataAddress();
    // 0xA63220 (slot 1): the record's parent link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA632B0; scalar deleting thunk 0xA63470 (slot 2, frees via MemCacheFree 0xB96130). Releases the
    // cached texture of every named slot, then ~CIObject.
    virtual ~CIODecal();

    // 0xA630E0 (slot 9): follow the tracked object: move to its region position while it exists and
    // (for a character) is visible; otherwise stop tracking and hide the decal. Does not run
    // CIObject::Update (the decal has no model).
    virtual void Update();
    // 0xA63160 (slot 10): while shown, draw the texture of the current slot at the world position with
    // the world's projected-shadow pass (SWorld slot 22), white, on water too.
    virtual void Render();

public:
    // 0xA62FD0: CIObject base, size 10, shown, no tracked object, slot 0, all texture slots empty,
    // yaw 0.
    CIODecal();

    // 0xA63230: factory create entry: MemCacheAlloc(0x13C) + ctor; NULL when the allocation fails.
    static CIODecal* CreateObject();
    // 0xA62FB0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIODecal* pObject);

    // 0xA631C0: follow the object dwGID (Update moves the decal to it) and show the decal.
    void SetTrackedObject(DWORD dwGID)
    {
        m_dwTrackedGID = dwGID;
        m_bShown = TRUE;
    }
    // 0xA631E0: stop tracking; place the decal at wRegionId / *pLocalPos, draw texture slot 0, show it.
    void SetPosition(WORD wRegionId, const D3DXVECTOR3* pLocalPos);
    // 0xA633A0: name texture slot nSlot pszName (the pointer is kept; the callers pass string
    // literals) and acquire its texture from the media-texture cache.
    void SetTextureSlot(int nSlot, const char* pszName);

    // The texture slot Render draws (CGInterface::SetSelectedTarget: 1 / 2 / 3 by the target's kind).
    void SetTextureIndex(int nSlot) { m_nTextureIndex = nSlot; }
    void Show(BOOL bShown) { m_bShown = bShown; }

public:
    IDirect3DTexture9*  m_apTexture[TEXTURE_SLOT_COUNT];         // +0x0DC the cached texture of each slot
    float               m_fSize;                                 // +0x104 decal size (10.0)
    BOOL                m_bShown;                                // +0x108 Render draws only while set
    const char*         m_apszTextureName[TEXTURE_SLOT_COUNT];   // +0x10C the name of each slot (released
                                                                 //        by name in the destructor)
    int                 m_nTextureIndex;                         // +0x134 the slot Render draws
    DWORD               m_dwTrackedGID;                          // +0x138 the followed object (0: none)

private:
    CIODecal(const CIODecal&);            // not defined
    CIODecal& operator=(const CIODecal&); // not defined
};

C_ASSERT(sizeof(CIODecal) == 0x13C);
C_ASSERT(offsetof(CIODecal, m_apTexture)       == 0x0DC);
C_ASSERT(offsetof(CIODecal, m_fSize)           == 0x104);
C_ASSERT(offsetof(CIODecal, m_bShown)          == 0x108);
C_ASSERT(offsetof(CIODecal, m_apszTextureName) == 0x10C);
C_ASSERT(offsetof(CIODecal, m_nTextureIndex)   == 0x134);
C_ASSERT(offsetof(CIODecal, m_dwTrackedGID)    == 0x138);

// 0x0110AAB8: the CIODecal runtime-class record (defined in CIODecal.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIODecalRuntimeClass;
