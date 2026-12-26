#include "CObjRenderer.h"
#include "CVBDynamic.h"
#include "CPrimTexture.h"
#include "CEffectParticle.h"
#include "CGlobalObj.h"          // g_GlobalObj (0x01112FB0): the render context
#include "CRStateMgr.h"          // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CFrustum.h"            // g_matrixPool64_1112F10 (the 64-byte matrix pool)
#include "CPhysiqueModifier.h"   // g_PhysiqueModifier (0x0111456C)

// CEffectParticle's visibility members (unported; ParticleEntry in CRTModParticle.cpp is its view).

namespace
{
    const D3DCOLOR OPAQUE_BLACK = 0xFF000000;   // ApplyColorBlend's "no blend" colour
    const DWORD    ALPHA_REF    = 128;

    // The sphere maps of the environment textures. Only the first ENV_TEXTURE_COUNT are loaded.
    const char* const s_aszEnvTexturePath[4] =
    {
        "prim\\mtrl\\etc\\spheremap_gray.ddj",
        "prim\\mtrl\\etc\\spheremap_highlight.ddj",
        "prim\\mtrl\\etc\\spheremap_highlight_small.ddj",
        "prim\\mtrl\\etc\\spheremap_highlight_large.ddj",
    };

    // A flare particle is occlusion-tested when the test is on and, for a night-only particle, it is
    // night.
    bool IsParticleTestable(const CEffectParticle* pParticle)
    {
        if (!g_GlobalObj.IsParticleOcclusionTestEnabled())
            return false;
        return (pParticle->m_byRequireRenderGate & 1) == 0 || g_GlobalObj.GetOption1A8();
    }
}

// ---- construction --------------------------------------------------------------------------------

// 0xC435E0
CObjRenderer::CObjRenderer()
{
    for (int i = 0; i < 4; ++i)
    {
        m_aScreenQuad[i].rhw = 1.0f;
        m_aScreenQuad[i].dwColor = 0xFFFFFFFF;
    }
    // m_queue / m_visibilityQueue / m_visibleChecker are constructed as members.
    m_pObjectVB = NULL;
    m_pIndexBuffer = NULL;
    m_pTexturedVB = NULL;
    m_apEnvTexture[0] = NULL;
    m_apEnvTexture[1] = NULL;
    m_bEnvTexturesLoaded = FALSE;
    m_nQueuedCount = 0;
    m_dwVisibilityElapsed = VISIBILITY_TEST_INTERVAL;
    m_pEnvTextureMatrix = NULL;
    m_dwSavedFogEnable = 1;
    m_pCurrentGeometry = NULL;
    m_pCurrentGeometryResource = NULL;
    m_pCurrentObject = NULL;
    m_pModDriver = NULL;
    m_dwGeometryKey = 0;
    m_dwModifierFlags = 0;
    m_pBoundIndexBuffer = NULL;
    m_bPointLightDisabled = FALSE;
    m_pObjectWorldMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
    m_bPointLight = FALSE;
    m_pMatrixE4 = NULL;
    m_n10 = -1;
    m_nRenderMode = 0;
    m_dwRenderOption = 0;
}

// 0xC42160 (scalar deleting destructor 0xC42280)
CObjRenderer::~CObjRenderer()
{
    // m_pObjectWorldMatrix is given back by CObjRendererVS::Release, not here. The members
    // (m_visibleChecker, m_visibilityQueue, m_queue) are destroyed afterwards.
    CObjRenderer::Release();
}

// slot 1 (0xC42FF0)
BOOL CObjRenderer::Create()
{
    m_queue.resize(INITIAL_QUEUE_SIZE);
    if (!g_GlobalObj.IsSoftwareSkinning())
        LoadEnvironmentTextures();
    g_PhysiqueModifier.Initialize();
    return TRUE;
}

// slot 2 (0xC41F20)
void CObjRenderer::Release()
{
    InvalidateDeviceObjects();
    ReleaseEnvironmentTextures();
    m_visibilityQueue.clear();
    m_visibleChecker.Release();
    if (m_pEnvTextureMatrix)
    {
        g_matrixPool64_1112F10.Free(m_pEnvTextureMatrix);   // 0xBC0970
        m_pEnvTextureMatrix = NULL;
    }
}

// ---- device objects ------------------------------------------------------------------------------

// slot 7 (0xC41010)
void CObjRenderer::InvalidateDeviceObjects()
{
    if (m_pObjectVB)
    {
        delete m_pObjectVB;
        m_pObjectVB = NULL;
    }
    if (m_pIndexBuffer)
    {
        delete m_pIndexBuffer;
        m_pIndexBuffer = NULL;
    }
    if (m_pTexturedVB)
    {
        delete m_pTexturedVB;
        m_pTexturedVB = NULL;
    }
    IEasyFxSystem* pEffectManager = g_GlobalObj.GetEffectManager();
    if (pEffectManager)
        pEffectManager->InvalidateDeviceObjects();
    m_visibleChecker.ReleaseQuery();
}

// slot 8 (0xC41A40)
BOOL CObjRenderer::RestoreDeviceObjects()
{
    g_RStateMgr.ResetCachedStates();

    if (!m_pObjectVB)
    {
        m_pObjectVB = new CVBDynamic;
        int nFVF = OBJECT_VB_FVF;
        int nCount = OBJECT_VB_CAPACITY;
        if (!m_pObjectVB->InitializeDescriptor(&nFVF, OBJECT_VB_STRIDE, &nCount, g_GlobalObj.IsSoftwareSkinning()))
        {
            delete m_pObjectVB;
            m_pObjectVB = NULL;
            return FALSE;
        }
    }
    if (!m_pIndexBuffer)
    {
        m_pIndexBuffer = new CIBDynamic<unsigned short>;
        UINT nCount = INDEX_BUFFER_CAPACITY;
        if (!m_pIndexBuffer->Create(&nCount, g_GlobalObj.IsSoftwareSkinning()))
        {
            delete m_pIndexBuffer;
            m_pIndexBuffer = NULL;
            return FALSE;
        }
    }
    if (!m_pTexturedVB)
    {
        m_pTexturedVB = new CVBDynamic;
        int nFVF = TEXTURED_VB_FVF;
        int nCount = TEXTURED_VB_CAPACITY;
        if (!m_pTexturedVB->InitializeDescriptor(&nFVF, TEXTURED_VB_STRIDE, &nCount, g_GlobalObj.IsSoftwareSkinning()))
        {
            delete m_pTexturedVB;
            m_pTexturedVB = NULL;
            return FALSE;
        }
    }

    IEasyFxSystem* pEffectManager = g_GlobalObj.GetEffectManager();
    if (pEffectManager)
        pEffectManager->RestoreDeviceObjects();
    g_GlobalObj.SetOcclusionQueryAvailable(m_visibleChecker.CreateQuery() ? TRUE : FALSE);
    ResetShaderConstants();
    return TRUE;
}

// ---- environment textures ------------------------------------------------------------------------

// 0xC42420
void CObjRenderer::LoadEnvironmentTextures()
{
    if (m_bEnvTexturesLoaded || !g_GlobalObj.GetFileManager(0))
        return;

    // quirk: all four sphere-map names are built, only the first two are loaded.
    LString astrPath[4];
    for (int i = 0; i < 4; ++i)
        astrPath[i] = s_aszEnvTexturePath[i];

    m_bEnvTexturesLoaded = TRUE;
    BYTE loadContext;   // the empty context object of the texture load (0xBC49B0 only returns it)
    for (int i = 0; i < ENV_TEXTURE_COUNT; ++i)
    {
        CPrimTexture* pTexture = new CPrimTexture;
        if (!pTexture->OnQueryName(&astrPath[i], reinterpret_cast<INT_PTR>(&loadContext)))
        {
            delete pTexture;
            pTexture = NULL;
        }
        m_apEnvTexture[i] = pTexture;
    }

    if (!m_pEnvTextureMatrix)
    {
        // Sphere-map texture coordinates: scale 0.8 around the centre (0.5, 0.5).
        m_pEnvTextureMatrix = static_cast<D3DXMATRIX*>(g_matrixPool64_1112F10.Alloc());
        *m_pEnvTextureMatrix = D3DXMATRIX(0.8f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.8f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f,
                                          0.5f, 0.5f, 0.0f, 1.0f);
    }
}

// 0xC410C0
void CObjRenderer::ReleaseEnvironmentTextures()
{
    for (int i = 0; i < ENV_TEXTURE_COUNT; ++i)
    {
        if (m_apEnvTexture[i])
        {
            delete m_apEnvTexture[i];
            m_apEnvTexture[i] = NULL;
        }
    }
    m_bEnvTexturesLoaded = FALSE;
}

// slot 9 (0xC41090): NULL until the textures are loaded.
IDirect3DTexture9* CObjRenderer::GetEnvironmentTexture(int nIndex)
{
    if (!m_bEnvTexturesLoaded)
        return NULL;
    // quirk: a texture that failed to load is NULL here and is dereferenced.
    return m_apEnvTexture[nIndex]->m_runtime.GetTexture();
}

// slot 11 (0xC413C0): the environment texture matrix on texture stage 0..2.
void CObjRenderer::ApplyTextureTransform(int nStage)
{
    if (!m_pEnvTextureMatrix)
        return;
    switch (nStage)
    {
    case 0: g_RStateMgr.m_pDevice->SetTransform(D3DTS_TEXTURE0, m_pEnvTextureMatrix); break;
    case 1: g_RStateMgr.m_pDevice->SetTransform(D3DTS_TEXTURE1, m_pEnvTextureMatrix); break;
    case 2: g_RStateMgr.m_pDevice->SetTransform(D3DTS_TEXTURE2, m_pEnvTextureMatrix); break;
    }
}

// ---- the render queue ----------------------------------------------------------------------------

// slot 10 (0xC43040)
void CObjRenderer::QueueRenderItem(ICompoundObj* pModel, const D3DXMATRIX* pWorldMatrix)
{
    if (m_queue.size() <= (size_t)(m_nQueuedCount + 1))
        m_queue.resize(2 * m_queue.size());
    SRenderItem& item = m_queue[m_nQueuedCount];
    item.pModel = pModel;
    item.pWorldMatrix = pWorldMatrix;
    ++m_nQueuedCount;
}

// slot 6 (0xC41100)
void CObjRenderer::ResetQueue()
{
    m_nQueuedCount = 0;
    m_pBoundIndexBuffer = NULL;
}

// The stage-1 states both queue passes leave behind: stage 1 off, texture coordinates 1.
static void DisableSecondTextureStage()
{
    g_RStateMgr.SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
}

// slot 4 (0xC414A0)
void CObjRenderer::RenderItems(int nCount, const LVector<SRenderItem>::Type* pItems)
{
    RenderObjects(nCount, pItems);
    DisableSecondTextureStage();
}

// slot 5 (0xC41420)
void CObjRenderer::RenderQueue()
{
    RenderQueuedObjects();
    DisableSecondTextureStage();
}

// slot 31 (0xBF7700)
LVector<SRenderItem>::Type* CObjRenderer::GetQueuedObjects()
{
    return &m_queue;
}

// slot 32 (0xBF76F0)
int CObjRenderer::GetQueuedObjectCount()
{
    return m_nQueuedCount;
}

// ---- render states -------------------------------------------------------------------------------

// 0xC41620
void CObjRenderer::BindIndexBuffer(IIndexBuffer<unsigned short>* pIndexBuffer)
{
    if (m_pBoundIndexBuffer == pIndexBuffer)
        return;
    m_pBoundIndexBuffer = pIndexBuffer;
    if (pIndexBuffer)
        g_RStateMgr.m_pDevice->SetIndices(pIndexBuffer->m_pIB);
}

// 0x011143BC: the stage-token counter of the CRTMod* passes (CRTModBumpEnv / CRTModMultiTex /
// CRTModMultiTexRev take their texture stages from it).
int g_renderPassCounter_11143BC = 0;

// 0xC437D0
void CObjRenderer::ResetRenderPassCounter()
{
    g_renderPassCounter_11143BC = 0;
}

// slot 3 (0xC42860)
void CObjRenderer::ResetAlphaTestState()
{
    g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, ALPHA_REF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    m_pBoundIndexBuffer = NULL;
}

// slot 16 (0xC42E40)
void CObjRenderer::ResetRenderStates()
{
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_STENCILENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
}

// slot 18 (0xC41530): the screen quad over pRect (left/top at 0), a triangle strip.
void CObjRenderer::SetScreenQuad(const RECT* pRect)
{
    float fWidth = (float)(pRect->right - pRect->left);
    float fHeight = (float)(pRect->bottom - pRect->top);
    const float afX[4] = { 0.0f, 0.0f, fWidth, fWidth };
    const float afY[4] = { fHeight, 0.0f, fHeight, 0.0f };
    for (int i = 0; i < 4; ++i)
    {
        m_aScreenQuad[i].x = afX[i];
        m_aScreenQuad[i].y = afY[i];
        m_aScreenQuad[i].z = 0.0f;
        m_aScreenQuad[i].rhw = 1.0f;
        m_aScreenQuad[i].dwColor = SCREEN_QUAD_COLOR;
    }
}

// 0xC428C0
void CObjRenderer::ApplyColorBlend(D3DCOLOR dwColor, DWORD dwMaterialFlags)
{
    if (dwColor == OPAQUE_BLACK)
        return;
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    DWORD dwAlphaTest;
    g_RStateMgr.GetRenderState(D3DRS_ALPHATESTENABLE, &dwAlphaTest);
    if (dwAlphaTest == TRUE)
    {
        // The alpha reference is scaled by the blend alpha.
        DWORD dwAlphaRef;
        g_RStateMgr.GetRenderState(D3DRS_ALPHAREF, &dwAlphaRef);
        g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, (dwAlphaRef * (dwColor >> 24)) >> 8);
    }
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    if (dwMaterialFlags & MTRL_FACTOR_ALPHA_ONLY)
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    else
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
}

// 0xC429F0
void CObjRenderer::RestoreColorBlend(D3DCOLOR dwColor)
{
    if (dwColor == OPAQUE_BLACK)
        return;
    // quirk: the alpha reference ApplyColorBlend scaled is not restored.
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
}

// 0xC42A60
void CObjRenderer::ApplyMaterialFlags(DWORD dwMaterialFlags)
{
    if (dwMaterialFlags & MTRL_MODULATE2X)
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    if (dwMaterialFlags & MTRL_TWO_SIDED)
        g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    if (dwMaterialFlags & MTRL_SPECULAR)
        g_RStateMgr.SetRenderState(D3DRS_SPECULARENABLE, TRUE);
    if ((dwMaterialFlags & MTRL_ALPHA_TEST) && !(dwMaterialFlags & MTRL_NO_ALPHA_TEST))
    {
        g_RStateMgr.SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, ALPHA_REF);
    }
    if (g_GlobalObj.GetOption1A8() && (dwMaterialFlags & MTRL_SELF_LIT_AT_NIGHT))
    {
        g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    }
}

// 0xC42B40
void CObjRenderer::RestoreMaterialFlags(DWORD dwMaterialFlags)
{
    if (dwMaterialFlags & MTRL_TWO_SIDED)
        g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
    if (dwMaterialFlags & MTRL_SPECULAR)
        g_RStateMgr.SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    if ((dwMaterialFlags & MTRL_ALPHA_TEST) && !(dwMaterialFlags & MTRL_NO_ALPHA_TEST))
    {
        g_RStateMgr.SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, ALPHA_REF);
    }
    if (g_GlobalObj.GetOption1A8() && (dwMaterialFlags & MTRL_SELF_LIT_AT_NIGHT))
    {
        g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    }
}

// ---- the occlusion test of the flare particles ---------------------------------------------------

// slot 13 (0xC430C0)
void CObjRenderer::QueueVisibilityCheck(CEffectParticle* pParticle)
{
    if (pParticle)
        m_visibilityQueue.push_back(pParticle);
}

// slot 19 (0xC43100): every 500 ms the queued particles get a fresh occlusion query (from a point
// pulled toward the eye); in between their fade is only advanced. The queue is emptied every frame.
void CObjRenderer::UpdateVisibilityChecks(DWORD dwElapsed)
{
    if (m_visibilityQueue.empty())
        return;

    // The eye: the translation row of inverse(view * projection), in the render context's scratch
    // block.
    D3DXMATRIX* pInverse = static_cast<D3DXMATRIX*>(g_GlobalObj.m_pBlock192);
    D3DXMatrixInverse(pInverse, NULL, g_GlobalObj.m_pViewProjection);
    D3DXVECTOR3 vEye(pInverse->_41, pInverse->_42, pInverse->_43);

    LList<D3DXVECTOR3>::Type testPoints;
    LList<CEffectParticle*>::Type testedParticles;

    m_dwVisibilityElapsed += dwElapsed;
    if (m_dwVisibilityElapsed <= VISIBILITY_TEST_INTERVAL)
    {
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
        for (LList<CEffectParticle*>::Type::iterator it = m_visibilityQueue.begin();
             it != m_visibilityQueue.end(); ++it)
        {
            CEffectParticle* pParticle = *it;
            if (IsParticleTestable(pParticle))
            {
                pParticle->TickVisibilityAlpha();   // 0xC81180
                pParticle->RenderVisibleRuntime();   // 0xC81130
            }
            else
            {
                pParticle->UpdateVisibilityAlpha(FALSE);   // 0xC81080
            }
        }
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    }
    else
    {
        m_dwVisibilityElapsed %= VISIBILITY_TEST_INTERVAL;
        for (LList<CEffectParticle*>::Type::iterator it = m_visibilityQueue.begin();
             it != m_visibilityQueue.end(); ++it)
        {
            CEffectParticle* pParticle = *it;
            if (IsParticleTestable(pParticle))
            {
                D3DXVECTOR3 vPosition(pParticle->m_worldPosition[0], pParticle->m_worldPosition[1],
                                      pParticle->m_worldPosition[2]);
                D3DXVECTOR3 vToEye = vEye - vPosition;
                D3DXVec3Normalize(&vToEye, &vToEye);
                float fPull = (float)pParticle->m_byDeferredRender - 1.0f;
                testedParticles.push_back(pParticle);
                testPoints.push_back(vToEye * fPull + vPosition);
            }
            else
            {
                pParticle->UpdateVisibilityAlpha(FALSE);   // 0xC81080
            }
        }

        // The checker overwrites each point's x with 1.0 (visible) or 0.0.
        m_visibleChecker.CheckListVisibility(&testPoints);
        LList<D3DXVECTOR3>::Type::iterator itPoint = testPoints.begin();
        for (LList<CEffectParticle*>::Type::iterator it = testedParticles.begin();
             it != testedParticles.end(); ++it, ++itPoint)
        {
            (*it)->UpdateVisibilityAlpha(itPoint->x == 1.0f);   // 0xC81080
        }

        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
        for (LList<CEffectParticle*>::Type::iterator it = m_visibilityQueue.begin();
             it != m_visibilityQueue.end(); ++it)
        {
            (*it)->RenderVisibleRuntime();   // 0xC81130
        }
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    }
    m_visibilityQueue.clear();
}

// ---- the empty slots and the getters -------------------------------------------------------------

// slot 20 (0xC42220)
void CObjRenderer::ClearTexture()
{
}

// slot 21 (0xC42230)
void CObjRenderer::RenderObjectWithoutTranslation(ICompoundObj* /*pModel*/)
{
}

// slot 23 (0xC42210)
void CObjRenderer::RenderObject(ICompoundObj* /*pModel*/)
{
}

// slot 12 (0xBF76D0)
D3DXMATRIX* CObjRenderer::GetMatrixE4()
{
    return m_pMatrixE4;
}

// slot 27 (0xBF76E0)
IVisibleChecker* CObjRenderer::GetVisibleChecker()
{
    return &m_visibleChecker;
}

// slot 28 (0xC40FE0)
int CObjRenderer::GetRenderMode()
{
    return m_nRenderMode;
}

// slot 29 (0xC40FF0)
DWORD CObjRenderer::GetRenderOption()
{
    return m_dwRenderOption;
}

// slot 30 (0xC41000)
void CObjRenderer::SetRenderOption(DWORD dwOption)
{
    m_dwRenderOption = dwOption;
}
