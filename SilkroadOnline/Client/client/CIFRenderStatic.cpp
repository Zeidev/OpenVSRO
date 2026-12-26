#include "CIFRenderStatic.h"
#include "SRenderStaticModel.h"
#include "CCObjCharacter.h"
#include "CICUser.h"                            // g_CICUserRuntimeClass, SetEquipVisual, GetEquipSlotFromTypeId
#include "CICCos.h"                             // g_CICCosRuntimeClass
#include "CEntityManager.h"                     // g_pEntityManager
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGlobalObj.h"                         // g_GlobalObj
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CRStateMgr.h"                         // g_RStateMgr
#include "ICompoundObj.h"
#include "IObjRenderer.h"
#include "TypeID.h"                             // STypeID
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/SObjectDefinition.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <math.h>                               // fabs
#include <string.h>                             // memset
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7A78 (registered at 0xD65CA0): "CIFRenderStatic", sizeof 0x5A4, base CIFStatic.
SGWndRuntimeClass g_CIFRenderStaticRuntimeClass("CIFRenderStatic", CIFRenderStatic::CreateObject,
                                                CIFRenderStatic::DestroyObject, &g_CIFStaticRuntimeClass,
                                                sizeof(CIFRenderStatic), 0);

// 0xD89CA0: the CIFRenderStatic message map (no entries of its own).
BEGIN_MSGMAP(CIFRenderStatic, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFRenderStatic.cpp";
    const float TWO_PI           = 6.283185482025146f;
    const float PI               = 3.141592741012573f;
    const float WHEEL_STEP       = 2.0f;
    const float DEFAULT_DISTANCE = 40.0f;
    const float DEFAULT_FOV      = 60.0f;

    // 0xEAFB20: the preset orientations of SetModelTransform (identity, turned left / right / around,
    // tilted up / down; the second one has a stray 1 at _23 in the original data).
    const D3DXMATRIX s_amatPresets[CIFRenderStatic::PRESET_TRANSFORM_COUNT] =
    {
        D3DXMATRIX( 1, 0, 0, 0,   0, 1, 0, 0,   0, 0, 1, 0,   0, 0, 0, 1),
        D3DXMATRIX( 0, 0, 1, 0,   0, 1, 1, 0,  -1, 0, 0, 0,   0, 0, 0, 1),
        D3DXMATRIX( 0, 0,-1, 0,   0, 1, 0, 0,   1, 0, 0, 0,   0, 0, 0, 1),
        D3DXMATRIX(-1, 0, 0, 0,   0, 1, 0, 0,   0, 0,-1, 0,   0, 0, 0, 1),
        D3DXMATRIX( 1, 0, 0, 0,   0, 0,-1, 0,   0, 1, 0, 0,   0, 0, 0, 1),
        D3DXMATRIX( 1, 0, 0, 0,   0, 0, 1, 0,   0,-1, 0, 0,   0, 0, 0, 1),
    };

    // The bounding box ICompoundObj::GetBounds returns.
    struct SModelBox
    {
        D3DXVECTOR3 vMin;
        D3DXVECTOR3 vMax;
    };

    // 0x55E780: an angle past one turn loses its whole turns (only from two turns on).
    void WrapAngle(float* pfAngle)
    {
        const int nTurns = (int)(*pfAngle / TWO_PI);
        if ( (double)nTurns > 1.0 )
            *pfAngle = (float)(*pfAngle - TWO_PI * (double)nTurns);
    }

    // The model kind of a character record (its +0x260 byte): 1 and 3 kept, else 0.
    DWORD ModelKindOf(const SCharacterRecord* pRecord)
    {
        switch ( pRecord->byExt260 )
        {
        case 1: return 1;
        case 3: return 3;
        }
        return 0;
    }

    // The entity of a preview model goes back to the entity manager when it is still alive; a bare
    // model is released and deleted.
    void ReleaseModel(SRenderStaticModel* pEntry)
    {
        if ( pEntry->pEntity )
        {
            LMap<DWORD, CIEntity*>::Type& active = g_pEntityManager->m_mapActive;
            LMap<DWORD, CIEntity*>::Type::iterator it = active.find(pEntry->pEntity->m_dwEntityId);
            if ( it != active.end() && it->second )
                g_pEntityManager->DeferEntityRemoval(pEntry->pEntity);
            pEntry->pEntity = NULL;
            pEntry->pModel  = NULL;
        }
        else
        {
            if ( pEntry->pModel )
            {
                pEntry->pModel->ResetAnimationResource();
                delete pEntry->pModel;
            }
            pEntry->pModel = NULL;
        }
    }
}

// 0x560A50
CIFRenderStatic::CIFRenderStatic()   // : CIFStatic() (0x64D5F0); m_camera (0xBAE0A0)
    : m_f390(0.0f),
      m_fModelYaw(0.0f),
      m_fZoomRange(40.0f),
      m_bTurning(0),
      m_bPanning(0),
      m_dw3DC(0),
      m_fBaseDistance(20.0f),
      m_nIdleAnimation(0)
{
    m_afDragOrigin[0] = 0.0f;
    m_afDragOrigin[1] = 0.0f;
    m_camera.vLookAt   = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_camera.fPitch    = 0.0f;
    m_camera.fYaw      = 0.0f;
    m_camera.fRoll     = 0.0f;
    m_camera.fDistance = 20.0f;
    m_camera.fFovDegrees  = DEFAULT_FOV;
    m_camera.bPerspective = 1;
    m_camera.fFar      = 40.0f;

    // A grey directional light along the camera.
    memset(&m_light, 0, sizeof(m_light));
    m_light.Type       = D3DLIGHT_DIRECTIONAL;
    m_light.Diffuse.r  = 0.7f;
    m_light.Diffuse.g  = 0.7f;
    m_light.Diffuse.b  = 0.7f;
    m_light.Specular.r = 1.0f;
    m_light.Specular.g = 1.0f;
    m_light.Specular.b = 1.0f;
    m_light.Ambient.r  = 0.3f;
    m_light.Ambient.g  = 0.3f;
    m_light.Ambient.b  = 0.3f;
    m_light.Direction  = m_camera.vDirection;
    m_light.Range      = 10000.0f;

    m_bConsumeMouse = 0;
}

// 0x55F7F0 (scalar deleting 0x55F8B0, CTextBoard thunk 0x55F860): the model list's buffer (the entries
// are not freed), then ~CIFStatic (0x64D690).
CIFRenderStatic::~CIFRenderStatic()
{
    // The entries are freed (their entities / models are left as the original leaves them).
    for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
        delete *it;
}

// 0x561630
CIFRenderStatic* CIFRenderStatic::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFRenderStatic));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFRenderStatic();
}

// 0x55E530
void CIFRenderStatic::DestroyObject(CIFRenderStatic* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFRenderStatic();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55F850)
void* CIFRenderStatic::GetClassMetadataAddress()
{
    return &g_CIFRenderStaticRuntimeClass;
}

// slot 1 (0x55F870): the dword at record+0x0C (0xEE7A84).
INT_PTR CIFRenderStatic::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFRenderStaticRuntimeClass.pParent;
}

// slot 3 (0x55E5A0)
void* CIFRenderStatic::GetSharedDispatchMetadata()
{
    return &g_CIFRenderStaticMessageMap;
}

// slot 10 (0x55E7C0)
char CIFRenderStatic::OnCreate(int nParam)
{
    CIFStatic::OnCreate(nParam);
    SIZE size;
    GetSize(&size);   // read and dropped
    return 1;
}

// slot 11 (0x55E7F0)
char CIFRenderStatic::OnDestroy()
{
    return 1;
}

// slot 12 (0x560FC0)
void CIFRenderStatic::UpdateChildrenAndOrder()
{
    m_light.Direction = m_camera.vDirection;
    for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
        (*it)->pModel->SetAnimationBlendTime(1, 0.0f);
}

// slot 13 (0x55E800)
int CIFRenderStatic::DispatchEnabledPhases()
{
    CIFStatic::DispatchEnabledPhases();
    RenderModels();
    return 0;
}

// slot 17 (0x560720)
char CIFRenderStatic::DispatchInputTree(MSG* pMsg)
{
    if ( !m_bConsumeMouse )
        return 0;
    const int nCursorX = pMsg->pt.x;
    const int nCursorY = pMsg->pt.y;
    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        if ( !IsCapture() )
            return 1;
        if ( m_bTurning )
        {
            // A full window width turns the models once.
            SIZE size;
            GetSize(&size);
            const double dRatio = (double)(nCursorX - m_ptDragStart.x) / (double)size.cx;
            float fYaw = (float)(dRatio * PI + dRatio * PI + m_afDragOrigin[1]);
            WrapAngle(&fYaw);
            for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
                (*it)->SetRotation(fYaw);
            return 1;
        }
        if ( m_bPanning )
        {
            SIZE size;
            GetSize(&size);
            const int nDX = nCursorX - m_ptDragStart.x;
            const int nDY = nCursorY - m_ptDragStart.y;
            m_camera.vLookAt.x = (float)(m_afDragOrigin[0] - (double)nDX * m_camera.fDistance * 2.0 / (double)size.cx);
            m_camera.vLookAt.y = (float)(2.0 * ((double)nDY * m_camera.fDistance) / (double)size.cy + m_afDragOrigin[1]);
            ClampCameraTarget(&m_camera.vLookAt);
        }
        return 1;

    case WM_LBUTTONDOWN:
        if ( IsCapture() && m_bPanning )
        {
            ReleaseCapture();
            return 1;
        }
        m_bTurning        = 1;
        m_afDragOrigin[1] = m_fModelYaw;
        m_ptDragStart.x   = nCursorX;
        m_ptDragStart.y   = nCursorY;
        SetCapture();
        return 1;

    case WM_LBUTTONUP:
    {
        if ( IsCapture() && m_bTurning )
            ReleaseCapture();
        SIZE size;
        GetSize(&size);
        const double dTurn = (double)(nCursorX - m_ptDragStart.x) / (double)size.cx * PI;
        float fYaw = (float)(dTurn + dTurn + m_afDragOrigin[1]);
        WrapAngle(&fYaw);
        m_bTurning  = 0;
        m_fModelYaw = fYaw;
        return 1;
    }

    case WM_RBUTTONDOWN:
        if ( IsCapture() && m_bTurning )
        {
            ReleaseCapture();
            return 1;
        }
        m_bPanning        = 1;
        m_afDragOrigin[0] = m_camera.vLookAt.x;
        m_afDragOrigin[1] = m_camera.vLookAt.y;
        m_ptDragStart.x   = nCursorX;
        m_ptDragStart.y   = nCursorY;
        SetCapture();
        m_bPanning = 1;
        return 1;

    case WM_RBUTTONUP:
        if ( IsCapture() && m_bPanning )
            ReleaseCapture();
        m_bPanning = 0;
        return 1;
    }
    return 1;
}

// slot 36 (0x55EE20)
int CIFRenderStatic::OnMouseWheel(int /*nKeys*/, int nDelta, int x, int y)
{
    if ( !m_bConsumeMouse )
        return 1;
    const float fStep  = ((short)nDelta <= 0) ? -WHEEL_STEP : WHEEL_STEP;
    const float fRatio = ClampZoomDelta(m_camera.fDistance, fStep) / m_camera.fDistance;
    if ( 0.0f == fRatio )
        return 1;

    // The point under the cursor in the camera plane: the target moves toward it with the zoom.
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    g_pCamera->GetViewportSize();   // read and dropped
    D3DXMATRIX matInvView;
    D3DXMatrixInverse(&matInvView, NULL, &m_camera.matView);   // 0xAA3E65
    const float fScreenX = (float)(((double)(x - rcWindow.left) * 2.0 / (double)rcWindow.right - 1.0)
                                   / m_camera.matProj._11);
    const float fScreenY = (float)-((2.0 * (double)(y - rcWindow.top) / (double)rcWindow.bottom - 1.0)
                                    / m_camera.matProj._22);
    const float fOffsetX = (matInvView._11 * fScreenX + matInvView._21 * fScreenY + matInvView._31
                            - m_camera.vDirection.x) * m_camera.fDistance;
    const float fOffsetY = (fScreenX * matInvView._12 + fScreenY * matInvView._22 + matInvView._32
                            - m_camera.vDirection.y) * m_camera.fDistance;
    m_camera.vLookAt.x -= fOffsetX * fRatio;
    m_camera.vLookAt.y -= fOffsetY * fRatio;
    m_camera.vLookAt.z -= 0.0f * fRatio;
    m_camera.fDistance  = fRatio * m_camera.fDistance + m_camera.fDistance;
    ClampCameraTarget(&m_camera.vLookAt);
    return 1;
}

// slot 52 (0x560C30)
char CIFRenderStatic::BeginRender()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    if ( rcWindow.left < 0 || rcWindow.top < 0
         || rcWindow.left + rcWindow.right > GetCurrentDisplayConfig()->nScreenWidth
         || rcWindow.top + rcWindow.bottom > GetCurrentDisplayConfig()->nScreenHeight )
        return 0;
    SetClippedViewport(&rcWindow);
    m_camera.UpdateMatrices(TRUE);
    g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.m_pDevice->SetLight(0, &m_light);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_pCamera->ApplyCameraTransforms(&m_camera);
    g_GlobalObj.SetViewProjectionMatrices(&m_camera.matView, &m_camera.matProj);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    return 1;
}

// slot 53 (0x560DB0)
void CIFRenderStatic::EndRender()
{
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    RestoreFullViewport();
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// slot 54 (0x560EE0)
void CIFRenderStatic::RenderModels()
{
    if ( m_vecModels.empty() )
        return;
    if ( BeginRender() )
    {
        for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
        {
            g_GlobalObj.GetRenderer()->QueueRenderItem((*it)->pModel->m_pAnim, NULL);
            g_GlobalObj.GetRenderer()->ResetAlphaTestState();
            g_GlobalObj.GetRenderer()->RenderQueue();
            g_GlobalObj.GetRenderer()->ResetQueue();
        }
    }
    EndRender();
}

// slot 55 (0x560210)
CCObjAnimation* CIFRenderStatic::GetModel(unsigned int nIndex)
{
    return m_vecModels.at(nIndex)->pModel;
}

// 0x55E820
void CIFRenderStatic::SetCameraTarget(const D3DXVECTOR3* pTarget)
{
    m_camera.vLookAt = *pTarget;
}

// 0x55EFD0
void CIFRenderStatic::SetCameraPositionAndDistance(const D3DXVECTOR3* pAngles, float fDistance)
{
    m_fBaseDistance    = fDistance;
    m_camera.fPitch    = pAngles->x;
    m_camera.fYaw      = pAngles->y;
    m_camera.fRoll     = pAngles->z;
    m_camera.fDistance = fDistance;
}

// 0x55E5B0
void CIFRenderStatic::ClampCameraTarget(D3DXVECTOR3* pTarget)
{
    const float fAtLeastMinX = (pTarget->x >= m_vBoundsMin.x) ? pTarget->x : m_vBoundsMin.x;
    pTarget->x = (m_vBoundsMax.x <= fAtLeastMinX) ? m_vBoundsMax.x : fAtLeastMinX;
    const float fAtLeastMinY = (pTarget->y >= m_vBoundsMin.y) ? pTarget->y : m_vBoundsMin.y;
    pTarget->y = (m_vBoundsMax.y <= fAtLeastMinY) ? m_vBoundsMax.y : fAtLeastMinY;
}

// 0x55E6A0
float CIFRenderStatic::ClampZoomDelta(float fDistance, float fDelta)
{
    const float fDepth  = (float)fabs(m_vBoundsMax.z - m_vBoundsMin.z);
    const float fWidth  = (float)fabs(m_vBoundsMax.x - m_vBoundsMin.x);
    const float fExtent = (fWidth >= fDepth) ? fWidth : fDepth;
    const float fNearest = m_camera.fNear + fExtent;
    const float fWanted  = fDistance + fDelta;
    const float fAtLeastNearest = (fWanted >= fNearest) ? fWanted : fNearest;
    const float fFarthest = fExtent + m_fZoomRange;
    if ( fAtLeastNearest >= fFarthest )
        return fFarthest - fDistance;
    return fAtLeastNearest - fDistance;
}

// 0x5612F0
void CIFRenderStatic::ResetPreview()
{
    ClearModels();
    m_fBaseDistance    = DEFAULT_DISTANCE;
    m_camera.vLookAt   = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_camera.fPitch    = 0.0f;
    m_camera.fYaw      = 0.0f;
    m_camera.fRoll     = 0.0f;
    m_camera.fDistance = DEFAULT_DISTANCE;
    m_camera.fFovDegrees  = DEFAULT_FOV;
    m_camera.bPerspective = 1;

    memset(&m_light, 0, sizeof(m_light));
    m_light.Type       = D3DLIGHT_DIRECTIONAL;
    m_light.Diffuse.r  = 0.7f;
    m_light.Diffuse.g  = 0.7f;
    m_light.Diffuse.b  = 0.7f;
    m_light.Specular.r = 1.0f;
    m_light.Specular.g = 1.0f;
    m_light.Specular.b = 1.0f;
    m_light.Ambient.r  = 0.3f;
    m_light.Ambient.g  = 0.3f;
    m_light.Ambient.b  = 0.3f;
    m_light.Direction  = m_camera.vDirection;
    m_light.Range      = 10000.0f;

    m_nIdleAnimation  = 0;
    m_dw3DC           = 0;
    m_bTurning        = 0;
    m_bPanning        = 0;
    m_afDragOrigin[0] = 0.0f;
    m_afDragOrigin[1] = 0.0f;
    m_vBoundsMin      = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_vBoundsMax      = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
}

// 0x561780
int CIFRenderStatic::AddModelByObjectId(DWORD dwRefObjId)
{
    const STypeID type = g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId);
    const SGWndRuntimeClass* pClass = NULL;
    if ( type.IsPlayer() )
        pClass = &g_CICUserRuntimeClass;
    else if ( type.IsCos() )
        pClass = &g_CICCosRuntimeClass;
    else if ( !BSAssertDialog(758, s_szSourceFile, "false") )
        __debugbreak();   // the original goes on with an unset class

    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwRefObjId);
    const DWORD dwKind = ModelKindOf(pRecord);
    SRenderStaticModel* pEntry = new SRenderStaticModel();
    pEntry->pEntity = static_cast<CICharactor*>(g_pEntityManager->CreateEntity(pClass, NULL));
    pEntry->pEntity->SetReferenceObjectId(dwRefObjId);
    pEntry->pModel = pEntry->pEntity->m_pAnimation;
    pEntry->pModel->m_dwResKey = dwKind;
    pEntry->pModel->LoadAnimationByName(&pRecord->strModelFile, 1);
    pEntry->pEntity->m_fSpawnAngle = 0.0f;   // inline 0x9C7B00
    pEntry->pEntity->ResetReferenceData();
    pEntry->pEntity->SetInactive(1);
    pEntry->SetModelScale(1.0f);
    m_vecModels.push_back(pEntry);
    return (int)m_vecModels.size() - 1;
}

// 0x561930
int CIFRenderStatic::AddItemModel(DWORD dwRefObjId, const CCObjCharacter* pSource)
{
    const int nIndex = AddModelByObjectId(dwRefObjId);
    const STypeID type = g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId);
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    if ( type.IsPlayer() )
        static_cast<CCObjCharacter*>(pEntry->pModel)->CopyCharacterAppearance(pSource, 0);
    pEntry->pModel->RefreshAnimation();
    pEntry->pModel->m_pAnim->SetAttachedCallback(
        pEntry->pEntity ? static_cast<CAnimationCallback*>(pEntry->pEntity) : NULL);
    return nIndex;
}

// 0x561170
void CIFRenderStatic::SetModelAnimationMode(unsigned int nIndex, DWORD dwRefObjId)
{
    if ( nIndex > m_vecModels.size() )
        return;
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwRefObjId);
    const DWORD dwKind = ModelKindOf(pRecord);
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    pEntry->pEntity->SetReferenceObjectId(dwRefObjId);
    pEntry->pEntity->SetInactive(1);
    pEntry->pModel = pEntry->pEntity->m_pAnimation;
    pEntry->pModel->LoadAnimationByName(&pRecord->strModelFile, 1);
    pEntry->pModel->m_dwResKey = dwKind;
    pEntry->pEntity->m_fSpawnAngle = 0.0f;   // inline 0x9C7B00
    pEntry->pEntity->ResetReferenceData();
    pEntry->SetModelScale(1.0f);
}

// 0x561480
void CIFRenderStatic::RemoveModelByObjectId(DWORD dwRefObjId)
{
    for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
    {
        SRenderStaticModel* pEntry = *it;
        if ( pEntry->pEntity )
        {
            if ( pEntry->pEntity->m_dwRefObjId != dwRefObjId )
                continue;
            ReleaseModel(pEntry);
            delete pEntry;
            m_vecModels.erase(it);
            return;
        }
        // A bare model met on the way is left as it is (the original released it).
    }
}

// 0x561040
void CIFRenderStatic::ClearModels()
{
    for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
    {
        ReleaseModel(*it);
        delete *it;
    }
    m_vecModels.clear();
}

// 0x55FE70
void CIFRenderStatic::SetModelPosition(unsigned int nIndex, const D3DXVECTOR3* pPosition)
{
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    pEntry->vPosition = *pPosition;
    pEntry->UpdateTransform();
    pEntry->SetRotation(m_fModelYaw);   // inlined 0x55F520
}

// 0x55FF20
void CIFRenderStatic::UnequipModelItem(unsigned int nIndex, DWORD dwItemId, int bRefresh)
{
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordById(dwItemId);
    pEntry->pEntity->ResetAnimation();
    const int nSlot = GetEquipSlotFromTypeId(pItem->wTypeBits);
    CICUser* pUser = static_cast<CICUser*>(pEntry->pEntity);
    const STypeID type(pItem->wTypeBits);
    if ( type.IsTypeId_3_1_13() || type.IsTypeId_3_1_14() )
        pUser->RemoveItemVisuals(dwItemId);
    else
        pUser->SetEquipVisual(nSlot, 0, 0);
    if ( bRefresh )
    {
        pEntry->pModel->RefreshAnimation();
        pEntry->pEntity->PlayAnimation(m_nIdleAnimation, 0, 0, 0, 1.0f, 1.0f);
    }
}

// 0x560030
void CIFRenderStatic::EquipModelItem(unsigned int nIndex, DWORD dwItemId, int bRefresh)
{
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordById(dwItemId);
    const int nSlot = GetEquipSlotFromTypeId(pItem->wTypeBits);
    CICUser* pUser = static_cast<CICUser*>(pEntry->pEntity);
    const STypeID type(pItem->wTypeBits);
    if ( type.IsTypeId_3_1_13() || type.IsTypeId_3_1_14() )
        pUser->ApplyItemVisualChange(dwItemId);
    else
        pUser->SetEquipVisual(nSlot, dwItemId, 0);
    if ( bRefresh )
    {
        pEntry->pModel->RefreshAnimation();
        pEntry->pEntity->PlayAnimation(m_nIdleAnimation, 0, 0, 0, 1.0f, 1.0f);
    }
}

// 0x5602C0
int CIFRenderStatic::PlayModelAnimation(unsigned int nIndex, int nAnimation)
{
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    if ( pEntry->pEntity )
        pEntry->pEntity->PlayAnimation(nAnimation, 0, 0, 0, 1.0f, 1.0f);
    else
        pEntry->pModel->PlayDefaultAnimation(nAnimation, 0, 200, 0, 1.0f, 1.0f);
    return 1;
}

// 0x5603B0
void CIFRenderStatic::SetModelTransform(unsigned int nIndex, int nPreset)
{
    SRenderStaticModel* pEntry = m_vecModels.at(nIndex);
    const D3DXMATRIX matPreset = s_amatPresets[nPreset];
    pEntry->pModel->SetModelTransform(&matPreset);
}

// 0x561250
void CIFRenderStatic::RecalculateModelBounds()
{
    m_vBoundsMin = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_vBoundsMax = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    for ( ModelVec::iterator it = m_vecModels.begin(); it != m_vecModels.end(); ++it )
        ExpandModelBounds(*it);
}

// 0x55F1C0
void CIFRenderStatic::ExpandModelBounds(const SRenderStaticModel* pEntry)
{
    // The model's box {min x, min y, min z, max x, max y, max z} at the entry's place; the top is the
    // entity's height value, the bottom the middle of the box.
    const SModelBox* pBox = static_cast<const SModelBox*>(pEntry->pModel->m_pAnim->GetBounds());
    const float fTop    = pEntry->pEntity->m_blend22C.vCurrent;
    const float fMaxX   = pEntry->vPosition.x + pBox->vMax.x;
    const float fMaxZ   = pEntry->vPosition.z + pBox->vMax.z;
    const float fMinX   = pEntry->vPosition.x + pBox->vMin.x;
    const float fMiddle = pEntry->vPosition.y + pBox->vMin.y * 0.5f;
    const float fMinZ   = pEntry->vPosition.z + pBox->vMin.z;
    if ( fMaxX >= m_vBoundsMax.x )   m_vBoundsMax.x = fMaxX;
    if ( fTop >= m_vBoundsMax.y )    m_vBoundsMax.y = fTop;
    if ( fMaxZ >= m_vBoundsMax.z )   m_vBoundsMax.z = fMaxZ;
    if ( fMinX <= m_vBoundsMin.x )   m_vBoundsMin.x = fMinX;
    if ( fMiddle <= m_vBoundsMin.y ) m_vBoundsMin.y = fMiddle;
    if ( fMinZ <= m_vBoundsMin.z )   m_vBoundsMin.z = fMinZ;
}
