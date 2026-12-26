#include "CIFStaticWithPictureClip.h"
#include "IFDrawHelpers.h"                      // g_RStateMgr
#include "SIFDualTexVertex.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE9740 (registered at 0xD6B010): "CIFStaticWithPictureClip", sizeof 0x3A4, base CIFStatic.
SGWndRuntimeClass g_CIFStaticWithPictureClipRuntimeClass("CIFStaticWithPictureClip", CIFStaticWithPictureClip::CreateObject, CIFStaticWithPictureClip::DestroyObject,
                                   &g_CIFStaticRuntimeClass, sizeof(CIFStaticWithPictureClip), 0);

namespace
{
    const int   TEXT_BOARD_FLAG_1 = 1;
    const DWORD STYLE_NO_QUADS    = 0x20;   // CIFWnd style: no colour quads / picture
    const float TEXEL_SHIFT       = 0.5f;
    const float QUAD_Z            = 1.0f;
    const float QUAD_RHW          = 0.1f;
}

// 0x64DCC0
CIFStaticWithPictureClip::CIFStaticWithPictureClip()   // : CIFStatic() (0x64D5F0)
{
    AddFlags(TEXT_BOARD_FLAG_1);
}

// 0x64DD70: ~CIFStatic (0x64D690).
CIFStaticWithPictureClip::~CIFStaticWithPictureClip()
{
}

// 0x64DDF0
CIFStaticWithPictureClip* CIFStaticWithPictureClip::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStaticWithPictureClip));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStaticWithPictureClip();
}

// 0x64DC60
void CIFStaticWithPictureClip::DestroyObject(CIFStaticWithPictureClip* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStaticWithPictureClip();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64DD40)
void* CIFStaticWithPictureClip::GetClassMetadataAddress()
{
    return &g_CIFStaticWithPictureClipRuntimeClass;
}

// slot 1 (0x64DD60): the dword at record+0x0C.
INT_PTR CIFStaticWithPictureClip::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStaticWithPictureClipRuntimeClass.pParent;
}

// slot 10 (0x64DC80)
char CIFStaticWithPictureClip::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x64DE80)
int CIFStaticWithPictureClip::DispatchEnabledPhases()
{
    GetText();   // slot 46; the original discards the result
    if ( HasStyle(STYLE_NO_QUADS) || !m_currentPrimaryTexture )
        return 0;

    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const float fLeft   = (float)rcWindow.left - TEXEL_SHIFT;
    const float fTop    = (float)rcWindow.top - TEXEL_SHIFT;
    const float fRight  = (float)(int)((float)rcWindow.left + m_fExtentMulX * (float)rcWindow.right) - TEXEL_SHIFT;
    const float fBottom = (float)(int)((float)rcWindow.top + m_fExtentMulY * (float)rcWindow.bottom) - TEXEL_SHIFT;
    const SIFDualTexVertex aQuad[4] =
    {
        { fLeft,  fTop,    QUAD_Z, QUAD_RHW, 0.0f, 0.0f, 0.0f, 0.0f },
        { fRight, fTop,    QUAD_Z, QUAD_RHW, 1.0f, 0.0f, 1.0f, 0.0f },
        { fRight, fBottom, QUAD_Z, QUAD_RHW, 1.0f, 1.0f, 1.0f, 1.0f },
        { fLeft,  fBottom, QUAD_Z, QUAD_RHW, 0.0f, 1.0f, 0.0f, 1.0f },
    };

    g_RStateMgr.SetFVF(SIFDualTexVertex::FVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
    g_RStateMgr.SetTexture(1, m_pClipTexture);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aQuad, sizeof(SIFDualTexVertex));

    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    return 0;
}
