#include "CIFCharacterWnd.h"
#include <new>                                  // placement new
#include <string.h>                             // memcpy
#include <d3d9.h>                               // D3DRS_* / D3DTSS_*
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "ICompoundObj.h"
#include "IObjRenderer.h"
#include "CGlobalObj.h"                         // g_GlobalObj: the renderer, the frame matrices
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CRStateMgr.h"                         // g_RStateMgr
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime

// 0x00EECA14 (registered at 0xD73F50): "CIFCharacterWnd", sizeof 0x6D0, base CIFWnd.
SGWndRuntimeClass g_CIFCharacterWndRuntimeClass("CIFCharacterWnd", CIFCharacterWnd::CreateObject,
                                                CIFCharacterWnd::DestroyObject, &g_CIFWndRuntimeClass,
                                                sizeof(CIFCharacterWnd), 0);

namespace
{
    // A float render-state value as the DWORD the device takes.
    DWORD FloatBits(float fValue)
    {
        DWORD dwBits;
        memcpy(&dwBits, &fValue, sizeof(dwBits));
        return dwBits;
    }

    const DWORD kCameraMode      = 6;
    const float kCameraDistance  = 30.0f;
    const float kNoFog           = 1000.0f;
}

// 0x80C090
CIFCharacterWnd::CIFCharacterWnd()
    : CCObjCharacter(NULL)
{
    // m_camera: SGFXCamera ctor 0xBAE0A0, then the preview settings.
    m_camera.dwMode = kCameraMode;
    m_camera.bPerspective = 1;
    m_camera.fPitch = 0.0f;
    m_camera.fYaw = 0.0f;
    m_camera.fRoll = 0.0f;
    m_camera.fDistance = kCameraDistance;
    m_camera.vLookAt = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_byAppearance = 0xFF;
    m_scaleBlend.Restart(1.0f);
    m_heightBlend.Restart(2.0f);
    m_vModelPosition = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
}

// 0x80C350
CIFWnd* CIFCharacterWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCharacterWnd));
    if ( !pBlock )
        return NULL;
    CIFCharacterWnd* pWnd = new (pBlock) CIFCharacterWnd();
    return static_cast<CIFWnd*>(pWnd);
}

// 0x80BDA0
void CIFCharacterWnd::DestroyObject(CIFWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2, flags 1) of the CIFWnd sub-object.
    if ( pObject )
    {
        CIFCharacterWnd* pWnd = static_cast<CIFCharacterWnd*>(pObject);
        pWnd->~CIFCharacterWnd();
        MemCacheFree(pWnd);
    }
}

// body 0x80BDE0
CIFCharacterWnd::~CIFCharacterWnd()
{
}

// slot 0 (0x80BE70)
void* CIFCharacterWnd::GetClassMetadataAddress()
{
    return &g_CIFCharacterWndRuntimeClass;
}

// slot 1 (0x80BEA0): the dword at record+0x0C (0x00EECA20).
INT_PTR CIFCharacterWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCharacterWndRuntimeClass.pParent;
}

// 0x80BDC0
void CIFCharacterWnd::SetModelRotation(float fYaw)
{
    m_fModelYaw = fYaw;
    CCObjAnimation::SetModelYaw(fYaw);
}

// 0x80BF80
void CIFCharacterWnd::SetModelTransform(float x, float y, float z, float fYaw)
{
    m_vModelPosition.x = x;
    m_vModelPosition.y = y;
    m_vModelPosition.z = z;
    SetModelPosition(&m_vModelPosition);
    SetModelRotation(fYaw);
}

// 0x80C250
void CIFCharacterWnd::SetAppearance(BYTE byAppearance)
{
    if ( m_byAppearance == 0xFF )
    {
        SetBodyShape(byAppearance, 0);
        m_byAppearance = byAppearance;
        return;
    }
    // Presets 5..15 are preset 0, as SetBodyShape.
    int nPreset = byAppearance & 0xF;
    float fScale = s_afBodyScales[nPreset < BODY_SHAPE_COUNT ? nPreset : 0];
    m_scaleBlend.SetTargetDefault(fScale);
    m_heightBlend.SetTargetDefault((float)(byAppearance >> 4));
    m_byAppearance = byAppearance;
}

// slot 12 (0x80BFE0)
void CIFCharacterWnd::UpdateChildrenAndOrder()
{
    if ( m_scaleBlend.m_fDuration != m_scaleBlend.m_fElapsed || m_heightBlend.m_fDuration != m_heightBlend.m_fElapsed )
    {
        m_scaleBlend.Update(g_fElapsedTime);
        m_heightBlend.Update(g_fElapsedTime);
        if ( m_pAnim )
        {
            ApplyBodyHeightScales(m_pAnim, m_heightBlend.m_current, 0);
            m_pAnim->SetAnimationSpeed(m_scaleBlend.m_current);   // slot 9: the uniform model scale
        }
    }
    SetAnimationBlendTime(1, 0.0f);
}

// slot 13 (0x80C3C0)
int CIFCharacterWnd::DispatchEnabledPhases()
{
    g_RStateMgr.SetRenderState(D3DRS_FOGSTART, FloatBits(kNoFog));
    g_RStateMgr.SetRenderState(D3DRS_FOGEND, FloatBits(kNoFog));
    IObjRenderer* pRenderer = g_GlobalObj.GetRenderer();
    pRenderer->SetFog(kNoFog, kNoFog, 0.0f);
    SGFXCamera frameCamera = g_pCamera->m_Camera;   // 0x6D8000
    m_camera.UpdateMatrices(TRUE);
    g_GlobalObj.SetViewProjectionMatrices(&m_camera.matView, &m_camera.matProj);
    g_pCamera->ApplyCameraTransforms(&m_camera);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, 1);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    if ( m_pAnim )
        g_GlobalObj.GetRenderer()->QueueRenderItem(m_pAnim, NULL);
    g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    g_GlobalObj.GetRenderer()->ResetAlphaTestState();
    g_GlobalObj.GetRenderer()->RenderQueue();
    g_GlobalObj.GetRenderer()->ResetQueue();
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 0);

    SGFXCamera restoreCamera = frameCamera;   // 0x80BEB0
    g_pCamera->ApplyCameraTransforms(&restoreCamera);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, 0);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, 0);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    return 0;
}
