#pragma once

#include <windows.h>
#include <stddef.h>      // offsetof
#include <d3d9.h>        // IDirect3DVertexBuffer9 / IDirect3DIndexBuffer9
#include <d3dx9math.h>   // D3DXVECTOR3
#include "CIObject.h"
#include "SConsoleDebugVertex.h"

class CCameraScenario;

// CCamerWorkingObject (RTTI .?AVCCamerWorkingObject@@, primary vftable 0xD81974, 18 slots; the
// CAnimationCallback vftable at +0x54): the camera tool's camera (CIFCameraDataWnd creates it through the
// entity manager). It owns the camera scenario the tool edits (m_pScenario), keeps the pose the tool started
// from (region, focus point, pitch / yaw / roll / distance) and draws the scenario's preview: a small camera
// gizmo (a frustum-like box from its own vertex / index buffers) at every preview frame, the current key's
// gizmo in wireframe and a red line through the frames.
//
// Runtime-class record 0x00EE73A0 (registered at 0xD65140): "CCamerWorkingObject", sizeof 0x18C, base
// CIObject; factory create 0x4E0EF0, destroy 0x4DF090.
//
// vftable (slots 0-17 as CIObject):
//   0 GetClassMetadataAddress (override, 0x4DF140)    7 OnCreate  (override, 0x4E76E0)
//   1 GetClassMetadataValue   (override, 0x4DFF50)    8 OnDestroy (override, 0x4E7F30)
//   2 ~CCamerWorkingObject / scalar dtor (override, 0x4E01C0)  10 Render (override, 0x4E7770)
//   others inherited
class CCamerWorkingObject : public CIObject
{
public:
    enum
    {
        VERTEX_COUNT = 8,
        INDEX_COUNT  = 36,   // 12 triangles
    };

    // 0x4DF140 (slot 0): the CCamerWorkingObject runtime-class record.
    virtual void* GetClassMetadataAddress();
    // 0x4DFF50 (slot 1): the record's parent link.
    virtual INT_PTR GetClassMetadataValue();
    // 0x4DF0F0; scalar deleting thunk 0x4E01C0 (slot 2, frees via MemCacheFree 0xB96130). Nothing of its own
    // (OnDestroy releases the buffers and the scenario), then ~CIObject.
    virtual ~CCamerWorkingObject();
    // 0x4E76E0 (slot 7, `ret 4`): a new camera scenario and the gizmo (half size 5 at the origin).
    virtual void OnCreate(void* pCreateParam);
    // 0x4E7F30 (slot 8): the index and vertex buffers released (the pointers are kept), the scenario deleted.
    virtual void OnDestroy();
    // 0x4E7770 (slot 10): with m_bDrawPath and preview frames: the gizmo at every frame, the current key's in
    // wireframe, a red line through the frames; unlit diffuse colours, no texture; the touched states and the
    // world transform restored.
    virtual void Render();

public:
    // 0x4E0180: CIObject base, no buffers, no scenario, the path drawn.
    CCamerWorkingObject();

    // 0x4E0EF0: factory create entry: MemCacheAlloc(0x18C) + ctor; NULL when the allocation fails.
    static CCamerWorkingObject* CreateObject();
    // 0x4DF090: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CCamerWorkingObject* pObject);

    // 0x4DF180 (inline accessor): the scenario the tool edits.
    CCameraScenario* GetScenario() const { return m_pScenario; }
    // 0x4E04E0: the pose the tool starts from (pafTrack: pitch, yaw, roll, distance).
    void SetCameraPose(const WORD* pwRegionId, const D3DXVECTOR3* pvLookAt, const float* pafTrack);
    // 0x4E0540: the pose back.
    void GetCameraPose(WORD* pwRegionId, D3DXVECTOR3* pvLookAt, float* pafTrack) const;
    // 0x4E01E0: the gizmo around *pvCenter (fHalfSize; the far face red, the near face blue and half as
    // large) written into new vertex / index buffers.
    void CreateDebugMesh(const D3DXVECTOR3* pvCenter, float fHalfSize);

public:
    IDirect3DVertexBuffer9* m_pVertexBuffer;            // +0x0DC the gizmo (8 SConsoleDebugVertex)
    IDirect3DIndexBuffer9*  m_pIndexBuffer;             // +0x0E0 36 WORD indices
    SConsoleDebugVertex     m_aVertices[VERTEX_COUNT];  // +0x0E4
    BOOL                    m_bDrawPath;                // +0x164 Render draws the preview (CIFCameraDataMainWnd)
    CCameraScenario*        m_pScenario;                // +0x168 owned (OnCreate / OnDestroy)
    WORD                    m_wRegionId;                // +0x16C the start pose
    WORD                    m_wPad16E;                  // +0x16E
    D3DXVECTOR3             m_vLookAt;                  // +0x170
    float                   m_afTrack[4];               // +0x17C pitch, yaw, roll, distance

private:
    CCamerWorkingObject(const CCamerWorkingObject&);            // not defined
    CCamerWorkingObject& operator=(const CCamerWorkingObject&); // not defined
};

C_ASSERT(sizeof(CCamerWorkingObject) == 0x18C);
C_ASSERT(offsetof(CCamerWorkingObject, m_pVertexBuffer) == 0x0DC);
C_ASSERT(offsetof(CCamerWorkingObject, m_aVertices)     == 0x0E4);
C_ASSERT(offsetof(CCamerWorkingObject, m_bDrawPath)     == 0x164);
C_ASSERT(offsetof(CCamerWorkingObject, m_pScenario)     == 0x168);
C_ASSERT(offsetof(CCamerWorkingObject, m_wRegionId)     == 0x16C);
C_ASSERT(offsetof(CCamerWorkingObject, m_vLookAt)       == 0x170);
C_ASSERT(offsetof(CCamerWorkingObject, m_afTrack)       == 0x17C);

// 0x00EE73A0: the CCamerWorkingObject runtime-class record (defined in CCamerWorkingObject.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CCamerWorkingObjectRuntimeClass;
