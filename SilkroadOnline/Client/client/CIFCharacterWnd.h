#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CCObjCharacter.h"
#include "CIFWnd.h"
#include "BlendVariable.h"
#include "SGFXCamera.h"

// CIFCharacterWnd (RTTI .?AVCIFCharacterWnd@@; source "...\client\IFCharacterWnd.cpp"; sizeof 0x6D0 --
// the factory CreateObject 0x80C350 allocates 1744 bytes and returns the CIFWnd sub-object). Bases
// CCObjCharacter at +0 (vftable 0xDD1284) and CIFWnd at +0x1A4 (vftable 0xDD11BC; its CTextBoard at
// +0x228). The character preview window of the character creation screens: a model drawn with its own
// camera into the window, whose body scale and height blend to the chosen appearance.
//
// CIFWnd vtable overrides: 0 0x80BE70 GetClassMetadataAddress   1 0x80BEA0 GetClassMetadataValue
//   2 0x80BE90 (destructor thunk)   12 0x80BFE0 UpdateChildrenAndOrder   13 0x80C3C0 DispatchEnabledPhases
// CCObjCharacter vtable: 0 0x80BFC0 (scalar deleting destructor); the rest CCObjCharacter's.
class CIFCharacterWnd : public CCObjCharacter, public CIFWnd
{
public:
    // slot 0 (0x80BE70): return the CIFCharacterWnd runtime-class record (0x00EECA14).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x80BEA0): return the record's +0x0C dword (0x00EECA20, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // body 0x80BDE0 (the fades, ~CIFWnd, ~CCObjCharacter); scalar deleting 0x80BFC0 (MemCacheFree).
    virtual ~CIFCharacterWnd();
    // slot 12 (0x80BFE0): while a blend runs: both advance and the model takes the height and scale;
    // then the model's frame update.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x80C3C0, index RenderCharacter): draw the model with the window's camera (no fog,
    // lighting on, a cleared z-buffer), then restore the frame's camera and render states.
    virtual int DispatchEnabledPhases();

public:
    // 0x80C090: no owner, the fades at scale 1 / height 2, the camera (mode 6, distance 30), no
    // appearance yet.
    CIFCharacterWnd();

    // 0x80C350: factory create entry: MemCacheAlloc(0x6D0) + ctor; the CIFWnd sub-object, NULL when
    // the allocation fails.
    static CIFWnd* CreateObject();
    // 0x80BDA0: factory destroy entry: the deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWnd* pObject);

    // 0x80BDC0 (index SetModelRotation): remember fYaw and turn the model.
    void SetModelRotation(float fYaw);
    // 0x80BF80 (index SetCharacterPreviewTransform): place the model at (x, y, z) turned by fYaw.
    void SetModelTransform(float x, float y, float z, float fYaw);
    // 0x80C250: the appearance byte (low nibble the body shape, high nibble the height level): the
    // first one is applied at once, later ones blend (the default duration).
    void SetAppearance(BYTE byAppearance);

public:
    D3DXVECTOR3             m_vModelPosition;   // +0x510
    float                   m_fModelYaw;        // +0x51C
    BYTE                    m_byAppearance;     // +0x520 0xFF until the first SetAppearance
    BYTE                    abReserved521[3];
    BlendVariable<float>    m_scaleBlend;       // +0x524 the uniform model scale
    BlendVariable<float>    m_heightBlend;      // +0x550 the height level (ApplyBodyHeightScales)
    SGFXCamera              m_camera;           // +0x57C the preview camera

private:
    CIFCharacterWnd(const CIFCharacterWnd&);              // not defined
    CIFCharacterWnd& operator=(const CIFCharacterWnd&);   // not defined
};

// 0x00EECA14: the CIFCharacterWnd runtime-class record (defined in CIFCharacterWnd.cpp).
extern SGWndRuntimeClass g_CIFCharacterWndRuntimeClass;

C_ASSERT(offsetof(CIFCharacterWnd, m_vModelPosition) == 0x510);
C_ASSERT(offsetof(CIFCharacterWnd, m_byAppearance)   == 0x520);
C_ASSERT(offsetof(CIFCharacterWnd, m_scaleBlend)     == 0x524);
C_ASSERT(offsetof(CIFCharacterWnd, m_heightBlend)    == 0x550);
C_ASSERT(offsetof(CIFCharacterWnd, m_camera)         == 0x57C);
C_ASSERT(sizeof(CIFCharacterWnd)                     == 0x6D0);
