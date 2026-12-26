#include "CRTModProgEquipPow.h"
#include "CGlobalObj.h"            // g_GlobalObj: the object renderer (the default texture matrix)
#include "CRStateMgr.h"            // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CPrimTexture.h"          // the data's texture primitive (its runtime texture)
#include "IObjRenderer.h"
#include "ModDataProgEquipPow.h"

namespace
{
    const ModDataProgEquipPow* GetData(const CRTModProgEquipPow* pMod)
    {
        return reinterpret_cast<const ModDataProgEquipPow*>(pMod->m_field04);
    }

    // The colour as an opaque 0xFFrrggbb texture factor (each channel truncated from 0..1 * 255).
    D3DCOLOR PackOpaqueColor(float r, float g, float b)
    {
        return 0xFF000000
             | ((DWORD)(BYTE)(int)(r * 255.0) << 16)
             | ((DWORD)(BYTE)(int)(g * 255.0) << 8)
             |  (DWORD)(BYTE)(int)(255.0 * b);
    }
}

// 0xC847F0
CRTModProgEquipPow::CRTModProgEquipPow()
    : m_dwTextureFactor(0xFFFFFFFF)
    , m_dwPulseTime(0)
    , m_nPulseDirection(1)
{
    // CRTMod::CRTMod ran first. (The original makes both matrices the identity twice.)
    D3DXMatrixIdentity(&m_matScroll);
    D3DXMatrixIdentity(&m_matTexture0);
    m_field18 = 11;   // mod-type id
}

// 0xC844C0 (scalar-deleting thunk 0xC845B0)
CRTModProgEquipPow::~CRTModProgEquipPow()
{
}

bool CRTModProgEquipPow::IsActive()
{
    return MeetsContextThreshold()
        && reinterpret_cast<const SRTModContext*>(m_context08)->signature4C == SRTModContext::SIGNATURE_RENDER;
}

// 0xC844D0 (vslot 1)
int CRTModProgEquipPow::Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14)
{
    if (!CRTMod::Initialize(param0C, context08, param10, param04, param14))
        return 0;
    const ModDataProgEquipPow* pData = GetData(this);
    m_dwTextureFactor = PackOpaqueColor(pData->m_afColorFrom[0], pData->m_afColorFrom[1], pData->m_afColorFrom[2]);
    return 1;
}

// 0xC845D0 (vslot 2)
int CRTModProgEquipPow::Reserved02(int nElapsedMs)
{
    if (!IsActive())
        return 0;

    const ModDataProgEquipPow* pData = GetData(this);
    if (pData->m_dwPulsePeriod)
    {
        // The blend position of the half pulse: up from the start colour, then back down.
        float fBlend;
        m_dwPulseTime += nElapsedMs;
        if (m_dwPulseTime >= pData->m_dwPulsePeriod)
        {
            fBlend = (m_nPulseDirection >= 0) ? 1.0f : 0.0f;
            m_dwPulseTime = 0;
            m_nPulseDirection = -m_nPulseDirection;
        }
        else
        {
            fBlend = (float)((double)m_dwPulseTime / (double)pData->m_dwPulsePeriod);
            if (m_nPulseDirection < 0)
                fBlend = 1.0f - fBlend;
        }
        const float r = pData->m_afColorFrom[0] + (pData->m_afColorTo[0] - pData->m_afColorFrom[0]) * fBlend;
        const float g = pData->m_afColorFrom[1] + (pData->m_afColorTo[1] - pData->m_afColorFrom[1]) * fBlend;
        const float b = pData->m_afColorFrom[2] + (pData->m_afColorTo[2] - pData->m_afColorFrom[2]) * fBlend;
        m_dwTextureFactor = PackOpaqueColor(r, g, b);
    }

    // The texture scroll (the data's speeds are per 20 ms).
    const float fElapsed = (float)nElapsedMs;
    const float fScrollU = (float)(pData->m_fScrollU * fElapsed / 20.0);
    const float fScrollV = (float)(fElapsed * pData->m_fScrollV / 20.0);
    m_matScroll._41   += fScrollU;
    m_matScroll._42   += fScrollV;
    m_matTexture0._31 += fScrollU;
    m_matTexture0._32 += fScrollV;
    return 1;
}

// 0xC848A0 (vslot 4)
int CRTModProgEquipPow::Reserved04(int /*id*/, INT_PTR /*param2*/, int* pStateFlags)
{
    if (!IsActive())
        return 0;

    m_dwSavedStateFlags = *pStateFlags;
    *pStateFlags = (*pStateFlags & 0x1DE0EFFF) | 0xE21F0000;

    const ModDataProgEquipPow* pData = GetData(this);
    if (pData->m_bAlphaTest)
    {
        g_RStateMgr.SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
        g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, 1);
    }
    else
    {
        g_RStateMgr.SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, 128);
    }
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwTextureFactor);

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, pData->m_dwStage0ColorOp);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, pData->m_dwStage1ColorOp);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);

    CPrimTexture* pTexture = static_cast<CPrimTexture*>(pData->m_pResource);
    g_RStateMgr.SetTexture(0, pTexture->m_runtime.GetTexture());   // CTextureRuntime slot 2

    D3DXMATRIX matScrollT;
    D3DXMatrixTranspose(&matScrollT, &m_matScroll);   // import thunk 0xAA3AFE
    g_RStateMgr.m_pDevice->SetVertexShaderConstantF(17, matScrollT, 4);
    return g_RStateMgr.m_pDevice->SetTransform(D3DTS_TEXTURE0, &m_matTexture0);
}

// 0xC84B00 (vslot 5)
int CRTModProgEquipPow::Reserved05(int /*id*/, int* pStateFlags)
{
    if (!IsActive())
        return 0;

    *pStateFlags = m_dwSavedStateFlags;
    g_RStateMgr.SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHAREF, 128);
    g_RStateMgr.SetTexture(0, NULL);

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    // The renderer's default texture matrix (IObjRenderer slot 12) for both paths.
    const D3DXMATRIX* pDefault = g_GlobalObj.GetRenderer()->GetMatrixE4();   // 0xBC1030
    g_RStateMgr.m_pDevice->SetVertexShaderConstantF(17, *pDefault, 4);
    return g_RStateMgr.m_pDevice->SetTransform(D3DTS_TEXTURE0, pDefault);
}
