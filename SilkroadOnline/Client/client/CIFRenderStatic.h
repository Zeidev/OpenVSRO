#pragma once

#include <d3d9.h>             // D3DLIGHT9
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFStatic.h"
#include "SGFXCamera.h"

struct SGWndRuntimeClass;
struct SRenderStaticModel;
class CCObjAnimation;
class CCObjCharacter;

// CIFRenderStatic (RTTI .?AVCIFRenderStatic@@, IFRenderStatic.cpp): a static that shows 3D models (the
// character / COS previews of the item mall, the character windows, ...). It owns preview entities
// (SRenderStaticModel, created through the entity manager), draws them with its own camera and light
// into its rect, turns them with a left drag, pans the camera with a right drag and zooms with the
// wheel inside the models' bounds. sizeof 0x5A4 (the factory CreateObject 0x561630 allocates 1444
// bytes). Runtime-class record 0xEE7A78 (registered at 0xD65CA0, deleter 0x55E530), base CIFStatic.
//
// Primary vtable 0xD89CFC (CIFStatic's 52 slots + 4 new); overrides:
//   0 0x55F850 GetClassMetadataAddress   1 0x55F870 GetClassMetadataValue   2 0x55F8B0 ~CIFRenderStatic
//   3 0x55E5A0 GetSharedDispatchMetadata 10 0x55E7C0 OnCreate             11 0x55E7F0 OnDestroy
//  12 0x560FC0 UpdateChildrenAndOrder   13 0x55E800 DispatchEnabledPhases 17 0x560720 DispatchInputTree
//  36 0x55EE20 OnMouseWheel
//  new: 52 0x560C30 BeginRender  53 0x560DB0 EndRender  54 0x560EE0 RenderModels  55 0x560210 GetModel
// Secondary (CTextBoard, 0xD89CB4): only slot 0 0x55F860 (dtor thunk). Message map 0xD89CA0 (no
// entries of its own).
class CIFRenderStatic : public CIFStatic
{
public:
    typedef LVector<SRenderStaticModel*>::Type ModelVec;

    // --- CIFStatic slot overrides ---
    // slot 0 (0x55F850): the CIFRenderStatic runtime-class record (0xEE7A78).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55F870): the record's +0x0C dword (0xEE7A84, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55F7F0 (scalar deleting 0x55F8B0 frees through MemCacheFree).
    virtual ~CIFRenderStatic();
    // slot 3 (0x55E5A0): the message map 0xD89CA0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x55E7C0): CIFStatic::OnCreate. AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x55E7F0): AL=1.
    virtual char OnDestroy();
    // slot 12 (0x560FC0): the light follows the camera direction; every model advances by the frame
    // time.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x55E800): CIFStatic's draw, then the models (slot 54).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x560720): with mouse input on: left drag turns the models, right drag pans the camera
    // target. AL=1 (0 with the mouse input off).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 36 (0x55EE20): the wheel zooms 2 units toward the point under the cursor, inside the
    // models' bounds. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // --- new slots ---
    // slot 52 (0x560C30): a window inside the screen: the viewport, cleared depth, lighting, the
    // camera. 0 when the window leaves the screen.
    virtual char BeginRender();
    // slot 53 (0x560DB0): the interface render states back.
    virtual void EndRender();
    // slot 54 (0x560EE0): every model drawn between BeginRender / EndRender.
    virtual void RenderModels();
    // slot 55 (0x560210): the model of entry nIndex.
    virtual CCObjAnimation* GetModel(unsigned int nIndex);

public:
    // 0x560A50
    CIFRenderStatic();

    // 0x561630: factory create entry of the runtime-class record: MemCacheAlloc(0x5A4) + ctor; NULL
    // when the allocation fails.
    static CIFRenderStatic* CreateObject();
    // 0x55E530: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFRenderStatic* pObject);

    // --- the camera ---
    // 0x55E820: the camera looks at vTarget.
    void SetCameraTarget(const D3DXVECTOR3* pTarget);
    // 0x55EFD0: the camera angles (pitch, yaw, roll) and its distance.
    void SetCameraPositionAndDistance(const D3DXVECTOR3* pAngles, float fDistance);
    // 0x55E5B0: x / y of pTarget kept inside the models' bounds.
    void ClampCameraTarget(D3DXVECTOR3* pTarget);
    // 0x55E6A0: fDelta cut so that the distance stays between near + the bounds' extent and that
    // extent + m_fZoomRange; the change to apply.
    float ClampZoomDelta(float fDistance, float fDelta);
    // 0x5612F0: no models, the default camera (distance 40, angle of view 60) and light.
    void ResetPreview();

    // --- the models ---
    // 0x561780: a preview entity of the character dwRefObjId (a player character or a COS) at the
    // origin; its index.
    int  AddModelByObjectId(DWORD dwRefObjId);
    // 0x561930: as AddModelByObjectId; a player character is dressed like pSource. Its index.
    int  AddItemModel(DWORD dwRefObjId, const CCObjCharacter* pSource);
    // 0x561170: the entity nIndex becomes the character dwRefObjId.
    void SetModelAnimationMode(unsigned int nIndex, DWORD dwRefObjId);
    // 0x561480: the entity of the character dwRefObjId is released and its entry removed and freed.
    void RemoveModelByObjectId(DWORD dwRefObjId);
    // 0x561040: every entity / model released, the entries freed, the list emptied.
    void ClearModels();
    // 0x55FE70: entry nIndex placed at *pPosition, turned by the current yaw.
    void SetModelPosition(unsigned int nIndex, const D3DXVECTOR3* pPosition);
    // 0x55FF20: dwItemId taken off the entity nIndex (bRefresh: the model refreshes and idles).
    void UnequipModelItem(unsigned int nIndex, DWORD dwItemId, int bRefresh);
    // 0x560030: dwItemId put on the entity nIndex (bRefresh: as above).
    void EquipModelItem(unsigned int nIndex, DWORD dwItemId, int bRefresh);
    // 0x5602C0: entry nIndex plays the default animation nAnimation. 1.
    int  PlayModelAnimation(unsigned int nIndex, int nAnimation);
    // 0x5603B0: entry nIndex takes the preset orientation nPreset (0 .. 5).
    void SetModelTransform(unsigned int nIndex, int nPreset);
    // 0x561250: the models' bounds rebuilt.
    void RecalculateModelBounds();
    // 0x55F1C0: the bounds grow by the model of pEntry.
    void ExpandModelBounds(const SRenderStaticModel* pEntry);

    enum { PRESET_TRANSFORM_COUNT = 6 };

public:
    ModelVec        m_vecModels;            // +0x380
    float           m_f390;                 // +0x390 (0)
    float           m_fModelYaw;            // +0x394 the yaw of the models (left drag)
    float           m_fZoomRange;           // +0x398 the farthest zoom past the bounds (40)
    D3DXVECTOR3     m_vBoundsMin;           // +0x39C
    D3DXVECTOR3     m_vBoundsMax;           // +0x3A8
    DWORD           m_adw3B4[3];            // +0x3B4 (not touched by the class)
    POINT           m_ptDragStart;          // +0x3C0 the cursor where the drag started
    float           m_afDragOrigin[2];      // +0x3C8 pan: the target x / y at the start; turn: [1] the yaw
    BOOL            m_bTurning;             // +0x3D0 a left drag runs
    BOOL            m_bPanning;             // +0x3D4 a right drag runs
    DWORD           m_dw3D8;                // +0x3D8 (not touched by the class)
    DWORD           m_dw3DC;                // +0x3DC (0)
    float           m_fBaseDistance;        // +0x3E0 the camera distance set last (20; reset 40)
    SGFXCamera      m_camera;               // +0x3E4
    D3DLIGHT9       m_light;                // +0x538 the directional light along the camera
    int             m_nIdleAnimation;       // +0x5A0 the animation played after a change of equipment (0)

private:
    CIFRenderStatic(const CIFRenderStatic&);            // not defined
    CIFRenderStatic& operator=(const CIFRenderStatic&); // not defined
};

C_ASSERT(sizeof(CIFRenderStatic) == 0x5A4);
C_ASSERT(offsetof(CIFRenderStatic, m_vecModels)      == 0x380);
C_ASSERT(offsetof(CIFRenderStatic, m_fModelYaw)      == 0x394);
C_ASSERT(offsetof(CIFRenderStatic, m_vBoundsMin)     == 0x39C);
C_ASSERT(offsetof(CIFRenderStatic, m_vBoundsMax)     == 0x3A8);
C_ASSERT(offsetof(CIFRenderStatic, m_ptDragStart)    == 0x3C0);
C_ASSERT(offsetof(CIFRenderStatic, m_bTurning)       == 0x3D0);
C_ASSERT(offsetof(CIFRenderStatic, m_fBaseDistance)  == 0x3E0);
C_ASSERT(offsetof(CIFRenderStatic, m_camera)         == 0x3E4);
C_ASSERT(offsetof(CIFRenderStatic, m_light)          == 0x538);
C_ASSERT(offsetof(CIFRenderStatic, m_nIdleAnimation) == 0x5A0);

// 0x00EE7A78: the CIFRenderStatic runtime-class record (defined in CIFRenderStatic.cpp).
extern SGWndRuntimeClass g_CIFRenderStaticRuntimeClass;
