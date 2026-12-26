#include "CIFFade.h"
#include "IFDrawHelpers.h"                      // g_RStateMgr, RestoreTextureAlphaModes
#include "SIFColorVertex.h"
#include "CGFXVideo3d.h"                        // g_pCamera
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEECA34 (registered at 0xD73F80): "CIFFade", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFFadeRuntimeClass("CIFFade", CIFFade::CreateObject, CIFFade::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFFade), 0);

namespace
{
    const DWORD FADE_COLOR = 0xFF000000;   // opaque black
    const float FADE_RHW   = 0.1f;         // flt_E1B7FC
}

// 0x80C6C0
CIFFade::CIFFade()   // : CIFWnd() (0x654520)
{
}

// 0x80C6F0: ~CIFWnd (0x653720).
CIFFade::~CIFFade()
{
}

// 0x80C740
CIFFade* CIFFade::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFade));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFade();
}

// 0x80C6A0
void CIFFade::DestroyObject(CIFFade* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFade();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x80C6E0)
void* CIFFade::GetClassMetadataAddress()
{
    return &g_CIFFadeRuntimeClass;
}

// slot 1 (0x80C730): the dword at record+0x0C.
INT_PTR CIFFade::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFadeRuntimeClass.pParent;
}

// slot 10 (0x80C710)
char CIFFade::OnCreate(int /*nParam*/)
{
    m_dwColor = FADE_COLOR;
    return 1;
}

// slot 13 (0x80C7D0)
int CIFFade::DispatchEnabledPhases()
{
    RECT rcClient;   // {x, y, cx, cy}
    GetClientAreaRect(&rcClient);
    g_pCamera->GetResolution();   // the result is not used

    const float fLeft   = (float)rcClient.left;
    const float fTop    = (float)rcClient.top;
    const float fRight  = (float)(rcClient.left + rcClient.right);
    const float fBottom = (float)(rcClient.top + rcClient.bottom);
    SIFColorVertex aQuad[4] =
    {
        { fLeft,  fTop,    0.0f, FADE_RHW, m_dwColor },
        { fRight, fTop,    0.0f, FADE_RHW, m_dwColor },
        { fRight, fBottom, 0.0f, FADE_RHW, m_dwColor },
        { fLeft,  fBottom, 0.0f, FADE_RHW, m_dwColor },
    };

    g_RStateMgr.SetFVF(SIFColorVertex::FVF);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 0);
    g_RStateMgr.SetRenderState(D3DRS_COLORVERTEX, 1);
    g_RStateMgr.SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    ApplyTextureFactor(0);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aQuad, sizeof(SIFColorVertex));
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    RestoreTextureAlphaModes();
    return 0;   // the original returns RestoreTextureAlphaModes' residue
}
