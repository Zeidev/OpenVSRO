#include "CRTDunBlock.h"

#include <math.h>                           // sinf / cosf
#include <string.h>                         // memset
#include "BSLib/BSDebug.h"                  // BSAssertDialog
#include "EngineCommon/EngineMath.h"        // Vector3, Matrix44 (Vector3::TransformCoord 0x410C30)
#include "GFXFileManager/JArchiveFm.h"      // CJArchiveFm
#include "CCompoundObj.h"                   // the block / object / fog models
#include "CRTGeometry.h"                    // CRTGeometry::m_resource (BuildWaterVertices)
#include "CResObject.h"                     // CResObject::m_avecPrimitives
#include "CPrimMesh.h"                      // the water quad meshes
#include "CDungeonObj.h"                    // IDungeonObj::GetLight (the owner's light)
#include "CFrustum.h"                       // CFrustum, g_matrixPool64_1112F10
#include "CGlobalObj.h"                     // g_GlobalObj: resource manager, renderer, scratch matrices
#include "ResourceMgr.h"                    // CResourceMgr, AcquireCompoundByType, DestroyCompound

static const char* const s_szRTDunBlockCpp =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\RTDunBlock.cpp";

// The "empty" bounds the constructor writes (flt_E1B85C).
static const float kBoundsEmpty = 9.9999997e37f;

// The packed resource types of the block / object resources and of a compound (.cpd) object.
static const DWORD kResObjectType = 0x2FFFF;
static const DWORD kCompoundType  = 0x3FFFF;


CMemPool<0x5330303030370000ui64, CRTDunBlock, 100, 1>   g_dunBlockPool;       // 0x11140A0
CMemPool<0x5330303034340000ui64, FogParameter, 100, 1>  g_fogParameterPool;   // 0x1114728
CMemPool<0x5330303034350000ui64, D3DLIGHT9, 100, 1>     g_dunLightPool;       // 0x1114780

namespace
{
    // The two 64-byte scratch matrices at the start of the render context's 192-byte block
    // (0x111316C); LoadDungeonObject / IntersectSegment build their matrices there.
    D3DXMATRIX* ScratchMatrices()
    {
        return static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    }

    // 0xC20860 (__cdecl): the box pBounds moved by pOffset is outside the frustum (slot 6, the exact
    // test, when bExact; slot 5 otherwise).
    BOOL IsTranslatedBoxCulled(CFrustum* pFrustum, const float* pBounds, const float* pOffset, BOOL bExact)
    {
        float afBox[6];
        afBox[0] = pBounds[0] + pOffset[0];
        afBox[1] = pBounds[1] + pOffset[1];
        afBox[2] = pBounds[2] + pOffset[2];
        afBox[3] = pBounds[3] + pOffset[0];
        afBox[4] = pBounds[4] + pOffset[1];
        afBox[5] = pBounds[5] + pOffset[2];
        if (bExact)
            return !pFrustum->IntersectsAxisAlignedBoxExact(afBox);
        return !pFrustum->IntersectsAxisAlignedBox(afBox);
    }

    // 0xC68640 (__cdecl): the light's runtime point light (allocated, cleared, on first use) filled
    // from the light; returns it.
    D3DLIGHT9* BuildPointLight(SLight* pLight)
    {
        if (!pLight->pLight)
        {
            pLight->pLight = g_dunLightPool.AllocRaw();
            memset(pLight->pLight, 0, sizeof(D3DLIGHT9));
        }
        D3DLIGHT9* pD3DLight = pLight->pLight;
        pD3DLight->Type         = D3DLIGHT_POINT;
        pD3DLight->Position     = pLight->vPosition;
        pD3DLight->Diffuse.r    = pLight->vDiffuse.x;
        pD3DLight->Diffuse.g    = pLight->vDiffuse.y;
        pD3DLight->Diffuse.b    = pLight->vDiffuse.z;
        pD3DLight->Ambient.r    = pLight->vAmbient.x;
        pD3DLight->Ambient.g    = pLight->vAmbient.y;
        pD3DLight->Ambient.b    = pLight->vAmbient.z;
        pD3DLight->Specular.r   = pLight->vSpecular.x;
        pD3DLight->Specular.g   = pLight->vSpecular.y;
        pD3DLight->Specular.b   = pLight->vSpecular.z;
        pD3DLight->Range        = 99999.0f;
        pD3DLight->Attenuation0 = pLight->afAttenuation[0];
        pD3DLight->Attenuation1 = pLight->afAttenuation[1];
        pD3DLight->Attenuation2 = pLight->afAttenuation[2];
        return pD3DLight;
    }

    // The "default" animation of a freshly created model started (inline in LoadRuntimeObjects and
    // LoadDungeonObject: slot 42 FindOrCreateAnimation, slot 29 QueueGeometryCommandTypeZero).
    void PlayDefaultAnimation(CCompoundObj* pModel)
    {
        LString strDefault("default");
        void* pAnimation = pModel->FindOrCreateAnimation(1, strDefault, 0);
        if (pAnimation)
            pModel->QueueGeometryCommandTypeZero(pAnimation, 1.0f, 0, 1.0f, 0);
    }

    // 0xC6BE00 (__cdecl): the model of one placed object: a compound file (".cpd") or a model made
    // from its resource, placed by the object's scale, rotation and position, lit by its light and
    // driven by the block's motion. 0 (with an assert) when it cannot be loaded.
    int LoadDungeonObject(CRTDunBlock* pBlock, SDunBlockObject* pObject)
    {
        const LString& strPath = pObject->strPath;
        bool bCompoundFile = strPath.size() > 4 && strPath.substr(strPath.size() - 4, 4).compare(0, LString::npos, ".cpd", 4) == 0;

        CResourceMgr* pResourceMgr = g_GlobalObj.GetResourceManager();
        CCompoundObj* pModel = NULL;
        if (bCompoundFile)
        {
            int nLod = 0;
            if (!AcquireCompoundByType(kCompoundType, strPath, &nLod, &pModel))
            {
                if (!BSAssertDialog(1304, s_szRTDunBlockCpp, "CPD Object [%s] Loading Failed.", strPath.c_str()))
                    __debugbreak();
                return 0;
            }
        }
        else
        {
            DWORD dwLoadAux = 0;
            IResObject* pResource = NULL;
            if (!pResourceMgr->AcquireResObject(kResObjectType, strPath, &dwLoadAux, &pResource))
            {
                if (!BSAssertDialog(1313, s_szRTDunBlockCpp, "ResObject [%s] Loading Failed.", strPath.c_str()))
                    __debugbreak();
                return 0;
            }
            pModel = static_cast<CCompoundObj*>(g_GlobalObj.GetResourceManager()->CreateCompoundFromResource(pResource, 0));
            if (!pModel)
            {
                g_GlobalObj.GetResourceManager()->ReleaseResObjectRef(pResource);
                if (!BSAssertDialog(1323, s_szRTDunBlockCpp, "ResObject [%s] Loading Failed.", strPath.c_str()))
                    __debugbreak();
                return 0;
            }
        }

        // world = scale * rotation, then the position.
        D3DXMATRIX* pWorld = static_cast<D3DXMATRIX*>(pModel->GetTransform());
        D3DXMATRIX* pScratch = ScratchMatrices();
        D3DXMATRIX& matRotation = pScratch[0];
        D3DXMATRIX& matScale = pScratch[1];
        BuildEulerRotationMatrix(&matRotation, &pObject->vRotation);
        D3DXMatrixIdentity(&matScale);
        matScale._11 = pObject->vScale.x;
        matScale._22 = pObject->vScale.y;
        matScale._33 = pObject->vScale.z;
        D3DXMatrixMultiply(pWorld, &matScale, &matRotation);   // 0xAA37F1
        pWorld->_41 = pObject->vPosition.x;
        pWorld->_42 = pObject->vPosition.y;
        pWorld->_43 = pObject->vPosition.z;

        PlayDefaultAnimation(pModel);
        pModel->SetAuxiliaryValue(reinterpret_cast<INT_PTR>(pBlock->GetLight(pObject->nLightIndex)));
        pObject->pObject = pModel;
        if (pObject->dwFlags & SDunBlockObject::FLAG_DYNAMIC)
        {
            // The squared horizontal distance from the box centre (0x854EB0) to its minimum corner.
            const float* pBounds = static_cast<const float*>(pModel->GetBounds());
            float fCenterX = (pBounds[0] + pBounds[3]) * 0.5f;
            float fCenterZ = (pBounds[2] + pBounds[5]) * 0.5f;
            float fDeltaX = fCenterX - pBounds[0];
            float fDeltaZ = fCenterZ - pBounds[2];
            pObject->fRadiusSq = fDeltaX * fDeltaX + 0.0f * 0.0f + fDeltaZ * fDeltaZ;
        }
        pObject->pObject->m_pEmissionDirection = reinterpret_cast<SCompoundVec3*>(&pBlock->m_vMotionDirection);
        return 1;
    }
}

// 0xC67500
void BuildEulerRotationMatrix(D3DXMATRIX* pOut, const D3DXVECTOR3* pAngles)
{
    const float fCosX = cosf(pAngles->x);
    const float fSinX = sinf(pAngles->x);
    const float fCosY = cosf(pAngles->y);
    const float fSinY = sinf(pAngles->y);
    const float fCosZ = cosf(pAngles->z);
    const float fSinZ = sinf(pAngles->z);
    const float fSinYCosX = fSinY * fCosX;
    const float fSinYSinX = fSinY * fSinX;

    pOut->_11 = fCosZ * fCosY;
    pOut->_12 = -fCosY * fSinZ;
    pOut->_13 = -fSinY;
    pOut->_14 = 0.0f;
    pOut->_21 = fSinZ * fCosX - fSinYSinX * fCosZ;
    pOut->_22 = fSinYSinX * fSinZ + fCosZ * fCosX;
    pOut->_23 = -fSinX * fCosY;
    pOut->_24 = 0.0f;
    pOut->_31 = fSinYCosX * fCosZ + fSinZ * fSinX;
    pOut->_32 = fSinX * fCosZ - fSinZ * fSinYCosX;
    pOut->_33 = fCosY * fCosX;
    pOut->_34 = 0.0f;
    pOut->_41 = 0.0f;
    pOut->_42 = 0.0f;
    pOut->_43 = 0.0f;
    pOut->_44 = 1.0f;
}

// -------------------------------------------------------------------------------------------------
// Lifetime
// -------------------------------------------------------------------------------------------------

// 0xC6D410
CRTDunBlock::CRTDunBlock()
{
    m_pRuntimeObject = NULL;
    m_pMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    D3DXMatrixIdentity(m_pMatrix);
    m_nDynamicObjects = 0;
    m_fRotationY = 0.0f;

    m_pFog = g_fogParameterPool.New();
    m_pFog->dwColor  = 0xFFA7A7A7;
    m_pFog->fNear    = -200.0f;
    m_pFog->fFar     = 1000.0f;
    m_pFog->fDensity = 0.002f;

    m_pFogModel = static_cast<CCompoundObj*>(g_GlobalObj.GetResourceManager()->CreateCompoundFromResource(NULL, 0));
    m_pFogModel->SetEmptyTypeSource(m_pFog);
    m_pFogModel->SetEmptyTypeParameter(1);
    m_pObjectFogModel = static_cast<CCompoundObj*>(g_GlobalObj.GetResourceManager()->CreateCompoundFromResource(NULL, 0));
    m_pObjectFogModel->SetEmptyTypeSource(m_pFog);

    m_dwFlags = 0;
    m_dwAmbientColor = 0xFF1E1E1E;
    // (the original writes the empty bounds twice)
    m_afBounds[0] = m_afBounds[1] = m_afBounds[2] = kBoundsEmpty;
    m_afBounds[3] = m_afBounds[4] = m_afBounds[5] = -kBoundsEmpty;
    m_dwField68 = 0;
    m_byMotionMode = MOTION_NONE;
    m_vMotionStart = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
    m_vMotionDirection = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
    m_vMotionOrientation = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_nNameIndex = -1;
    m_nFloorIndex = -1;
    m_nWaterColor = -1;
    m_dwMotionTime = 0;
    m_dwMotionPeriod = 60000;
}

// 0xC6DF30
CRTDunBlock::~CRTDunBlock()
{
    Clear();
    if (m_pMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pMatrix);   // 0xBC0970
        m_pMatrix = NULL;
    }
    if (m_pFog)
    {
        g_fogParameterPool.Delete(m_pFog);
        m_pFog = NULL;
    }
    if (m_pObjectFogModel)
    {
        DestroyCompound(m_pObjectFogModel);
        m_pObjectFogModel = NULL;
    }
    if (m_pFogModel)
    {
        DestroyCompound(m_pFogModel);
        m_pFogModel = NULL;
    }
}

// 0xC6D750
void CRTDunBlock::ClearObjects()
{
    for (LVector<SDunBlockObject>::Type::iterator it = m_Objects.begin(); it != m_Objects.end(); ++it)
    {
        if (it->pObject)
            DestroyCompound(it->pObject);
    }
    m_Objects.clear();
    m_DynamicObjects.clear();
    m_nDynamicObjects = 0;
}

// 0xC6D8B0
void CRTDunBlock::ClearLights()
{
    for (LVector<SLight>::Type::iterator it = m_Lights.begin(); it != m_Lights.end(); ++it)
    {
        if (it->pLight)
            g_dunLightPool.FreeRaw(it->pLight);
    }
    m_Lights.clear();
}

// 0xC6DA30
void CRTDunBlock::Clear()
{
    ClearObjects();
    ClearLights();
    if (m_pRuntimeObject)
    {
        DestroyCompound(m_pRuntimeObject);
        m_pRuntimeObject = NULL;
    }
    for (int i = 0; i < LAYER_COUNT; ++i)
        m_aLayers[i].clear();
}

// -------------------------------------------------------------------------------------------------
// IRTDunBlock
// -------------------------------------------------------------------------------------------------

// 0xC66A30
int CRTDunBlock::GetNameIndex()
{
    return m_nNameIndex;
}

// 0xC66A40
int CRTDunBlock::GetFloorIndex()
{
    return m_nFloorIndex;
}

// 0xC677D0
void CRTDunBlock::SetPosition(const Vector3* pPosition)
{
    m_pMatrix->_41 = pPosition->x;
    m_pMatrix->_42 = pPosition->y;
    m_pMatrix->_43 = pPosition->z;
    if (m_pRuntimeObject)
        m_pRuntimeObject->SetTransform(m_pMatrix);
}

// 0xC6DC00
int CRTDunBlock::LoadRuntimeObjects()
{
    if (m_pRuntimeObject)
        return 1;

    DWORD dwLoadAux = 0;
    IResObject* pResource = NULL;
    if (!g_GlobalObj.GetResourceManager()->AcquireResObject(kResObjectType, m_strFile, &dwLoadAux, &pResource))
    {
        if (!BSAssertDialog(1012, s_szRTDunBlockCpp, "ResObject [%s] Loading Failed.", m_strFile.c_str()))
            __debugbreak();
        return 0;
    }
    m_pRuntimeObject = static_cast<CCompoundObj*>(g_GlobalObj.GetResourceManager()->CreateCompoundFromResource(pResource, 0));
    if (!m_pRuntimeObject)
    {
        g_GlobalObj.GetResourceManager()->ReleaseResObjectRef(pResource);
        if (!BSAssertDialog(1030, s_szRTDunBlockCpp, "ResObject [%s] Error.", m_strFile.c_str()))
            __debugbreak();
        return 0;
    }

    m_pRuntimeObject->SetTransform(m_pMatrix);
    PlayDefaultAnimation(m_pRuntimeObject);

    for (LVector<SLight>::Type::iterator it = m_Lights.begin(); it != m_Lights.end(); ++it)
        BuildPointLight(&*it);

    m_DynamicObjects.resize(m_nDynamicObjects, NULL);
    size_t nDynamic = 0;
    BOOL bHasWater = FALSE;
    for (LVector<SDunBlockObject>::Type::iterator it = m_Objects.begin(); it != m_Objects.end(); ++it)
    {
        if (it->dwFlags & SDunBlockObject::FLAG_DYNAMIC)
            m_DynamicObjects.at(nDynamic++) = &*it;
        LoadDungeonObject(this, &*it);
        if (it->dwFlags & SDunBlockObject::FLAG_WATER)
            bHasWater = TRUE;
    }
    if (bHasWater)
        BuildWaterVertices();
    return 1;
}

// 0xC66A50
FogParameter* CRTDunBlock::GetFogParameters()
{
    return m_pFog;
}

// 0xC66A60
D3DCOLOR CRTDunBlock::GetAmbientColor()
{
    return m_dwAmbientColor;
}

// 0xC66D70
void CRTDunBlock::QueueRenderObjects()
{
    IObjRenderer* pRenderer = g_GlobalObj.GetRenderer();
    pRenderer->QueueRenderItem(m_pFogModel, 0);
    pRenderer->QueueRenderItem(m_pRuntimeObject, 0);
}

// 0xC687C0
void CRTDunBlock::Update(DWORD dwElapsed, CFrustum* pFrustum)
{
    if (m_byMotionMode & MOTION_PINGPONG)
        UpdateMotion(dwElapsed);
    m_pRuntimeObject->Update(dwElapsed, 1, 0.0f);
    if (m_Objects.empty())
        return;

    IObjRenderer* pRenderer = g_GlobalObj.GetRenderer();
    pRenderer->QueueRenderItem(m_pObjectFogModel, 0);
    for (LVector<SDunBlockObject>::Type::iterator it = m_Objects.begin(); it != m_Objects.end(); ++it)
    {
        if (it->dwFlags & SDunBlockObject::FLAG_WATER)
            continue;
        CCompoundObj* pModel = it->pObject;
        if (pFrustum)
        {
            float afPosition[3];
            const float* pPosition = pModel->GetPosition(afPosition);
            const float* pBounds = static_cast<const float*>(pModel->GetBounds());
            if (IsTranslatedBoxCulled(pFrustum, pBounds, pPosition, FALSE))
                continue;
        }
        pModel->Update(dwElapsed, 1, 0.0f);
        pRenderer->QueueRenderItem(pModel, 0);
    }
}

// 0xC6AC70
SLight* CRTDunBlock::FindNearestLight(const D3DXVECTOR3* pPosition, int* pnIndex)
{
    if (m_Lights.empty())
    {
        if (pnIndex)
            *pnIndex = -1;
        return NULL;
    }

    float fNearestSq = -1.0f;
    SLight* pNearest = NULL;
    int nIndex = 0;
    for (LVector<SLight>::Type::iterator it = m_Lights.begin(); it != m_Lights.end(); ++it, ++nIndex)
    {
        D3DXVECTOR3 vDelta = *pPosition - it->vPosition;
        float fDistanceSq = vDelta.y * vDelta.y + vDelta.x * vDelta.x + vDelta.z * vDelta.z;
        if (fDistanceSq < fNearestSq || fNearestSq < 0.0f)
        {
            fNearestSq = fDistanceSq;
            pNearest = &*it;
            if (pnIndex)
                *pnIndex = nIndex;
        }
    }
    return pNearest;
}

// 0xC67ED0
BOOL CRTDunBlock::IntersectSegment(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit)
{
    if (!m_pRuntimeObject)
        return FALSE;

    // The segment into the block's space.
    D3DXMATRIX* pInverse = &ScratchMatrices()[0];
    D3DXMatrixInverse(pInverse, NULL, m_pMatrix);   // 0xAA3E65
    D3DXVECTOR3 vLocalStart;
    D3DXVECTOR3 vLocalEnd;
    Vector3::TransformCoord(reinterpret_cast<Vector3*>(&vLocalStart), reinterpret_cast<const Vector3*>(pStart),
                            reinterpret_cast<const Matrix44*>(pInverse));
    Vector3::TransformCoord(reinterpret_cast<Vector3*>(&vLocalEnd), reinterpret_cast<const Vector3*>(pEnd),
                            reinterpret_cast<const Matrix44*>(pInverse));

    const float* pBounds = static_cast<const float*>(m_pRuntimeObject->GetBounds());
    if (!reinterpret_cast<const SCompoundBounds*>(pBounds)->IntersectsSegment(&vLocalStart, &vLocalEnd))
        return FALSE;
    if (!m_pRuntimeObject->IntersectGeometry(reinterpret_cast<DWORD_PTR>(&vLocalStart), reinterpret_cast<DWORD_PTR>(&vLocalEnd),
                                             reinterpret_cast<DWORD_PTR>(pHit), 1))
        return FALSE;

    // The hit back into world space (0x854E30, in place).
    D3DXVECTOR3 vLocalHit = pHit->point;
    Vector3::TransformCoord(reinterpret_cast<Vector3*>(&pHit->point), reinterpret_cast<const Vector3*>(&vLocalHit),
                            reinterpret_cast<const Matrix44*>(m_pMatrix));
    return TRUE;
}

// 0xC66A70
const LString* CRTDunBlock::GetName()
{
    return &m_strName;
}

// 0xC66A80
const float* CRTDunBlock::GetBounds()
{
    return m_afBounds;
}

// 0xC67720
void CRTDunBlock::SetRotation(float fRotationY, BOOL bRecomputeBounds)
{
    m_fRotationY = fRotationY;
    const float fSin = sinf(fRotationY);
    const float fCos = cosf(fRotationY);
    m_pMatrix->_11 = fCos;
    m_pMatrix->_13 = fSin;
    m_pMatrix->_31 = -fSin;
    m_pMatrix->_33 = fCos;
    if (bRecomputeBounds)
        GetCollisionBounds();
    if (m_pRuntimeObject)
        m_pRuntimeObject->SetTransform(m_pMatrix);
}

// 0xC66AB0
LVector<D3DXVECTOR3>::Type* CRTDunBlock::GetWaterVertices()
{
    return &m_WaterVertices;
}

// 0xC66AC0
int CRTDunBlock::GetWaterColor()
{
    return m_nWaterColor;
}

// 0xC6D710
D3DXMATRIX* CRTDunBlock::GetTransform()
{
    return m_pMatrix;
}

// 0xC6D730
D3DXVECTOR3* CRTDunBlock::GetPosition(D3DXVECTOR3* pOut)
{
    pOut->x = m_pMatrix->_41;
    pOut->y = m_pMatrix->_42;
    pOut->z = m_pMatrix->_43;
    return pOut;
}

// 0xC6D720
float CRTDunBlock::GetRotation()
{
    return m_fRotationY;
}

// -------------------------------------------------------------------------------------------------
// Nonvirtual
// -------------------------------------------------------------------------------------------------

// 0xC66AD0
void CRTDunBlock::GetCollisionBounds()
{
    bool bOK = m_pRuntimeObject != NULL || LoadRuntimeObjects() != 0;
    if (!bOK && !BSAssertDialog(1096, s_szRTDunBlockCpp, "bOK"))
        __debugbreak();
    m_pRuntimeObject->ComputeGeometryBounds(m_afBounds);
}

// 0xC66DB0
void CRTDunBlock::ResetMotion()
{
    m_dwMotionTime = 0;
    if (m_byMotionMode == MOTION_LOOP || m_byMotionMode == MOTION_PINGPONG)
        m_vMotionDirection = m_vMotionStart;
}

// 0xC67870
void CRTDunBlock::UpdateMotion(DWORD dwElapsed)
{
    m_dwMotionTime += dwElapsed;
    if (m_dwMotionTime > m_dwMotionPeriod)
    {
        m_dwMotionTime = 0;
        if (m_byMotionMode == MOTION_PINGPONG)
            m_vMotionDirection = -m_vMotionDirection;
    }
}

// 0xC67810
D3DLIGHT9* CRTDunBlock::GetLight(int nIndex)
{
    if (nIndex >= 0 && (size_t)nIndex < m_Lights.size())
        return m_Lights.at(nIndex).pLight;
    return m_pOwner->GetLight();
}

// 0xC6C870
int CRTDunBlock::BuildWaterVertices()
{
    m_WaterVertices.clear();
    for (LVector<SDunBlockObject>::Type::iterator it = m_Objects.begin(); it != m_Objects.end(); ++it)
    {
        if (!(it->dwFlags & SDunBlockObject::FLAG_WATER))
            continue;
        m_nWaterColor = it->nWaterColor;
        if (!it->pObject && !BSAssertDialog(741, s_szRTDunBlockCpp, "objdata.pObject"))
            __debugbreak();

        const D3DXVECTOR3& vBase = it->vPosition;
        LMap<DWORD, CRTGeometry*>::Type* pGeometries =
            static_cast<LMap<DWORD, CRTGeometry*>::Type*>(it->pObject->GetGeometryStorage());
        for (LMap<DWORD, CRTGeometry*>::Type::iterator itGeometry = pGeometries->begin();
             itGeometry != pGeometries->end(); ++itGeometry)
        {
            CResObject::PrimitiveVector& vecPrims = itGeometry->second->m_resource->m_avecPrimitives[0];
            for (CResObject::PrimitiveVector::iterator itPrim = vecPrims.begin(); itPrim != vecPrims.end(); ++itPrim)
            {
                CPrimMesh* pMesh = static_cast<CPrimMesh*>(*itPrim);
                if (pMesh->m_vec44.size() != 4 && !BSAssertDialog(753, s_szRTDunBlockCpp, "data.VList.size() == 4"))
                    __debugbreak();
                if (pMesh->m_vec6a.size() != 2 && !BSAssertDialog(754, s_szRTDunBlockCpp, "data.Faces.size() == 2"))
                    __debugbreak();

                // The corner only the first triangle has and the one only the second has; the
                // outline runs shared, only-first, shared, only-second.
                const CPrimMesh::Elem6& face0 = pMesh->m_vec6a.at(0);
                const CPrimMesh::Elem6& face1 = pMesh->m_vec6a.at(1);
                const unsigned short pFace0[3] = { face0.a, face0.b, face0.c };
                const unsigned short pFace1[3] = { face1.a, face1.b, face1.c };
                int nOnlyFirst = 0;
                for (int i = 0; i < 3; ++i)
                {
                    int j = 0;
                    while (j < 3 && pFace0[i] != pFace1[j])
                        ++j;
                    if (j == 3)
                    {
                        nOnlyFirst = (short)pFace0[i];
                        break;
                    }
                }
                int nOnlySecond = 0;
                for (int i = 0; i < 3; ++i)
                {
                    int j = 0;
                    while (j < 3 && pFace1[i] != pFace0[j])
                        ++j;
                    if (j == 3)
                    {
                        nOnlySecond = (short)pFace1[i];
                        break;
                    }
                }

                BOOL bFirst = TRUE;
                for (int k = 0; k < 3; ++k)
                {
                    int nVertex = (short)pFace0[k];
                    if (nVertex == nOnlyFirst)
                        continue;
                    const float* pPos = pMesh->m_vec44.at(nVertex).pos;
                    m_WaterVertices.push_back(D3DXVECTOR3(vBase.x + pPos[0], vBase.y + pPos[1], vBase.z + pPos[2]));
                    if (bFirst)
                    {
                        const float* pOnly = pMesh->m_vec44.at(nOnlyFirst).pos;
                        m_WaterVertices.push_back(D3DXVECTOR3(pOnly[0] + vBase.x, vBase.y + pOnly[1], vBase.z + pOnly[2]));
                        bFirst = FALSE;
                    }
                }
                const float* pOnly = pMesh->m_vec44.at(nOnlySecond).pos;
                m_WaterVertices.push_back(D3DXVECTOR3(pOnly[0] + vBase.x, vBase.y + pOnly[1], vBase.z + pOnly[2]));
            }
        }
    }
    return 1;
}

// 0xC6F1D0
int CRTDunBlock::Load(CJArchiveFm* pArchive)
{
    pArchive->ReadString(m_strFile);
    pArchive->ReadString(m_strName);
    pArchive->ReadValue(m_dwField68);
    Vector3 vPosition;
    pArchive->ReadValue(vPosition);
    pArchive->ReadValue(m_fRotationY);
    pArchive->ReadValue(m_dwFlags);
    pArchive->ReadRaw(m_afBounds, sizeof(m_afBounds));
    pArchive->ReadValue(m_dwAmbientColor);

    pArchive->ReadValue(m_pFog->dwColor);
    pArchive->ReadValue(m_pFog->fNear);
    pArchive->ReadValue(m_pFog->fFar);
    pArchive->ReadValue(m_pFog->fDensity);
    pArchive->ReadValue(m_pFog->bEnable);
    if (m_pFog->bEnable)
    {
        for (int i = 0; i < 4; ++i)
            pArchive->ReadValue(m_pFog->afExtra[i]);
    }

    pArchive->ReadValue(m_byMotionMode);
    if (m_byMotionMode)
    {
        pArchive->ReadValue(m_vMotionStart);
        pArchive->ReadValue(m_vMotionOrientation);
        pArchive->ReadValue(m_dwMotionPeriod);
    }

    pArchive->ReadString(m_strRegionName);
    pArchive->ReadValue(m_nNameIndex);
    pArchive->ReadValue(m_nFloorIndex);
    SetPosition(&vPosition);
    SetRotation(m_fRotationY, FALSE);

    // The first two layer lists (raw DWORD arrays).
    int nCount = 0;
    pArchive->ReadValue(nCount);
    if (nCount >= 100 && !BSAssertDialog(871, s_szRTDunBlockCpp, "iCount<100"))
        __debugbreak();
    if (nCount > 0)
    {
        m_aLayers[0].resize(nCount, 0);
        pArchive->ReadRaw(&m_aLayers[0].at(0), 4 * nCount);
    }
    pArchive->ReadValue(nCount);
    if (nCount > 0)
    {
        m_aLayers[1].resize(nCount, 0);
        pArchive->ReadRaw(&m_aLayers[1].at(0), 4 * nCount);
    }

    int nObjects = 0;
    pArchive->ReadValue(nObjects);
    pArchive->ReadValue(m_nDynamicObjects);
    if (nObjects)
    {
        m_Objects.resize(nObjects);
        for (LVector<SDunBlockObject>::Type::iterator it = m_Objects.begin(); it != m_Objects.end(); ++it)
        {
            pArchive->ReadString(it->strName);
            pArchive->ReadString(it->strPath);
            pArchive->ReadValue(it->vPosition);
            pArchive->ReadValue(it->vRotation);
            pArchive->ReadValue(it->vScale);
            pArchive->ReadValue(it->dwFlags);
            pArchive->ReadValue(it->nLightIndex);
            pArchive->ReadValue(it->fRadiusSq);
            if (it->dwFlags & SDunBlockObject::FLAG_WATER)
                pArchive->ReadValue(it->nWaterColor);
        }
    }

    int nLights = 0;
    pArchive->ReadValue(nLights);
    if (nLights)
    {
        m_Lights.resize(nLights, SLight());
        for (LVector<SLight>::Type::iterator it = m_Lights.begin(); it != m_Lights.end(); ++it)
        {
            pArchive->ReadString(it->strName);
            pArchive->ReadValue(it->vPosition);
            pArchive->ReadValue(it->vDiffuse);
            pArchive->ReadValue(it->vAmbient);
            pArchive->ReadValue(it->vSpecular);
            pArchive->ReadValue(it->afAttenuation[0]);
            pArchive->ReadValue(it->afAttenuation[1]);
            pArchive->ReadValue(it->afAttenuation[2]);
        }
    }

    ResetMotion();
    return 1;
}
