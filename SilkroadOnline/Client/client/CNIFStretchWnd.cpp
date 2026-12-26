#include "CNIFStretchWnd.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "CNGFontTexture.h"                     // the text board's embedded font texture

// --- runtime-class record (built by the unported class-registration code) ---
// 0x0115E2A0: "CNIFStretchWnd", sizeof 0x7A0, base CNIFWnd.
SGWndRuntimeClass g_CNIFStretchWndRuntimeClass("CNIFStretchWnd", CNIFStretchWnd::CreateObject,
                                              CNIFStretchWnd::DestroyObject, &g_CNIFWndRuntimeClass,
                                              sizeof(CNIFStretchWnd), 0);

namespace
{
    // One texture coordinate pair per quad vertex (TL, TR, BR, BL).
    struct SQuadUV
    {
        float u, v;
    };

    // SetCornerOrientation (0x49A140): the texture coordinates of the four corner quads per mode.
    const SQuadUV s_aCornerUV[3][4][4] =
    {
        {   // 0: one piece mirrored into the corners
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {1,0}, {0,0}, {0,1}, {1,1} },
            { {1,1}, {0,1}, {0,0}, {1,0} }, { {0,1}, {1,1}, {1,0}, {0,0} },
        },
        {   // 1: one piece rotated into the corners
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
            { {1,1}, {0,1}, {0,0}, {1,0} }, { {1,0}, {1,1}, {0,1}, {0,0} },
        },
        {   // 2: four pieces as they are
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,0}, {1,0}, {1,1}, {0,1} },
            { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,0}, {1,0}, {1,1}, {0,1} },
        },
    };

    // SetEdgeOrientation (0x49A410): the texture coordinates of the four edge quads per mode.
    const SQuadUV s_aEdgeUVMode0[4][4] =
    {
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,0}, {1,0}, {1,1}, {0,1} },
        { {1,0}, {0,0}, {0,1}, {1,1} }, { {0,1}, {1,1}, {1,0}, {0,0} },
    };
    const SQuadUV s_aEdgeUVMode1[4][4] =
    {
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
        { {1,1}, {0,1}, {0,0}, {1,0} }, { {1,0}, {1,1}, {0,1}, {0,0} },
    };
    const SQuadUV s_aEdgeUVMode2[4][4] =
    {
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,0}, {1,0}, {1,1}, {0,1} },
        { {0,1}, {1,1}, {1,0}, {0,0} }, { {1,0}, {0,0}, {0,1}, {1,1} },
    };
    const SQuadUV s_aEdgeUVMode3[4][4] =
    {
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
    };

    void ApplyQuadUVs(SIFVertex (*aQuad)[4], const SQuadUV (*aUV)[4])
    {
        for ( int nQuad = 0; nQuad < CNIFStretchWnd::PIECE_COUNT; ++nQuad )
        {
            for ( int nVertex = 0; nVertex < 4; ++nVertex )
            {
                aQuad[nQuad][nVertex].u = aUV[nQuad][nVertex].u;
                aQuad[nQuad][nVertex].v = aUV[nQuad][nVertex].v;
            }
        }
    }

    // Place a quad over (fX0, fY0)-(fX1, fY1) (vertex order TL, TR, BR, BL).
    void PlaceQuad(SIFVertex* q, float fX0, float fY0, float fX1, float fY1)
    {
        q[0].x = fX0; q[0].y = fY0;
        q[1].x = fX1; q[1].y = fY0;
        q[2].x = fX1; q[2].y = fY1;
        q[3].x = fX0; q[3].y = fY1;
    }

    // Loaded piece: record its cache name and hand its texel size (level 0) to the size setter.
    SIZE ReadPieceSize(IDirect3DTexture9* pTexture, LString& strSlotName, const LString& strName)
    {
        strSlotName.assign(strName, 0, LString::npos);
        D3DSURFACE_DESC desc;
        pTexture->GetLevelDesc(0, &desc);
        SIZE size = { (LONG)desc.Width, (LONG)desc.Height };
        return size;
    }
}

// 0x498E20
CNIFStretchWnd::CNIFStretchWnd()   // : CNIFWnd() (0x46C3D0)
{
    m_stretchSize.cx = 0;
    m_stretchSize.cy = 0;
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        m_apEdgeTex[i] = NULL;
        m_aCornerSize[i].cx = 0;
        m_aCornerSize[i].cy = 0;
        m_aEdgeSize[i].cx = 0;
        m_aEdgeSize[i].cy = 0;
        for ( int nVertex = 0; nVertex < 4; ++nVertex )
        {
            m_aCornerQuad[i][nVertex].z = 1.0f;
            m_aCornerQuad[i][nVertex].rhw = 0.1f;
            m_aEdgeQuad[i][nVertex].z = 1.0f;
            m_aEdgeQuad[i][nVertex].rhw = 0.1f;
        }
    }
    SetCornerOrientation(0);
    SetEdgeOrientation(0);
}

// 0x498FD0 (scalar deleting 0x498FB0, CNIFTextBoard thunk 0x49B560)
CNIFStretchWnd::~CNIFStretchWnd()
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        m_apEdgeTex[i] = NULL;
        if ( m_astrCornerName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrCornerName[i]);
            m_astrCornerName[i].assign("", (size_t)0);
        }
        if ( m_astrEdgeName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrEdgeName[i]);
            m_astrEdgeName[i].assign("", (size_t)0);
        }
    }
    // The name strings, then ~CNIFWnd (0x46C690) - implicit.
}

// 0x498D90
CNIFStretchWnd* CNIFStretchWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFStretchWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFStretchWnd();
}

// 0x498E00
void CNIFStretchWnd::DestroyObject(CNIFStretchWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFStretchWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x498D70)
void* CNIFStretchWnd::GetClassMetadataAddress()
{
    return &g_CNIFStretchWndRuntimeClass;
}

// slot 1 (0x498D80): the dword at record+0x0C (0x115E2AC).
INT_PTR CNIFStretchWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFStretchWndRuntimeClass.pParent;
}

// slot 10 (0x49AEA0)
char CNIFStretchWnd::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x49AEB0)
int CNIFStretchWnd::DispatchEnabledPhases()
{
    if ( m_dwPreOverlayColor )
        RenderOverlay(m_dwPreOverlayColor);
    Render();                      // CNIFTextBoard slot 2
    RenderWithOpacity(m_currentAlpha);
    return 0;
}

// slot 38 (0x49B010)
void CNIFStretchWnd::MoveTo(int x, int y)
{
    SetPosition(x, y);   // through the CGWndBase::OffsetWindowPosition forwarder 0xB90D90
    RebuildGeometry();
}

// slot 39 (0x49AFE0): the same body as slot 38.
void CNIFStretchWnd::MoveToAlias(int x, int y)
{
    SetPosition(x, y);
    RebuildGeometry();
}

// slot 40 (0x4990F0)
void CNIFStretchWnd::VirtualHook40()
{
    RebuildGeometry();
}

// slot 49 (0x49B1E0)
void CNIFStretchWnd::VirtualHook49(int nParam)
{
    if ( nParam == 0 )
    {
        SetCornerOrientation(2);
        SetEdgeOrientation(3);
    }
}

// 0x499E10
void CNIFStretchWnd::UpdateVerticesAtPosition(float x, float y, float z)
{
    const float fRight  = (float)((double)m_stretchSize.cx + x);   // the stretch area's right ...
    const float fBottom = (float)((double)m_stretchSize.cy + y);   // ... and bottom side
    const SIZE* cs = m_aCornerSize;
    const SIZE* es = m_aEdgeSize;

    // The corners outside the stretch area's corners.
    PlaceQuad(m_aCornerQuad[CORNER_TOP_LEFT], (float)(x - (double)cs[0].cx), (float)(y - (double)cs[0].cy), x, y);
    PlaceQuad(m_aCornerQuad[CORNER_TOP_RIGHT], fRight, (float)(y - (double)cs[1].cy),
              (float)((double)cs[1].cx + fRight), y);
    PlaceQuad(m_aCornerQuad[CORNER_BOTTOM_RIGHT], fRight, fBottom, (float)((double)cs[2].cx + fRight),
              (float)((double)cs[2].cy + fBottom));
    PlaceQuad(m_aCornerQuad[CORNER_BOTTOM_LEFT], (float)(x - (double)cs[3].cx), fBottom, x,
              (float)((double)cs[3].cy + fBottom));

    // The edges along the stretch area's sides.
    PlaceQuad(m_aEdgeQuad[EDGE_LEFT], (float)(x - (double)es[0].cx), y, x, fBottom);
    PlaceQuad(m_aEdgeQuad[EDGE_TOP], x, (float)(y - (double)es[1].cy), fRight, y);
    PlaceQuad(m_aEdgeQuad[EDGE_RIGHT], fRight, y, (float)(fRight + (double)es[2].cx), fBottom);
    PlaceQuad(m_aEdgeQuad[EDGE_BOTTOM], x, fBottom, fRight, (float)(fBottom + (double)es[3].cy));

    // Texel alignment and depth on all 32 vertices.
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        for ( int nVertex = 0; nVertex < 4; ++nVertex )
        {
            SIFVertex& c = m_aCornerQuad[i][nVertex];
            c.x = c.x - 0.5f; c.y = c.y - 0.5f; c.z = z;
            SIFVertex& e = m_aEdgeQuad[i][nVertex];
            e.x = e.x - 0.5f; e.y = e.y - 0.5f; e.z = z;
        }
    }
}

// 0x499DB0
void CNIFStretchWnd::SetCenteredPosition(const D3DXVECTOR3* pCenter)
{
    UpdateVerticesAtPosition((float)(pCenter->x - (double)(m_stretchSize.cx / 2)),
                             (float)(pCenter->y - (double)(m_stretchSize.cy / 2)), pCenter->z);
}

// 0x49AEF0
void CNIFStretchWnd::RenderAtPosition(const D3DXVECTOR3* pScreen)
{
    if ( pScreen->x != m_vLastScreenPos.x || pScreen->y != m_vLastScreenPos.y || pScreen->z != m_vLastScreenPos.z )
    {
        UpdateVerticesAtPosition(pScreen->x, pScreen->y, pScreen->z);
        m_vLastScreenPos = *pScreen;
    }
    m_font.RenderAtPosition(pScreen);
}

// slot 41 (0x49B220)
void CNIFStretchWnd::RebuildGeometry()
{
    CNIFWnd::RebuildGeometry();

    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    const float fLeft   = (float)rc.left;
    const float fTop    = (float)rc.top;
    const float fRight  = (float)((float)rc.right + fLeft);
    const float fBottom = (float)((float)rc.bottom + fTop);
    const SIZE* cs = m_aCornerSize;
    const SIZE* es = m_aEdgeSize;

    // Corner pieces in the window's corners.
    const float fTLRight  = (float)((double)cs[0].cx + fLeft);
    const float fTLBottom = (float)((double)cs[0].cy + fTop);
    const float fTRLeft   = (float)(fRight - (double)cs[1].cx);
    const float fTRBottom = (float)((double)cs[1].cy + fTop);
    const float fBRLeft   = (float)(fRight - (double)cs[2].cx);
    const float fBRTop    = (float)(fBottom - (double)cs[2].cy);
    const float fBLRight  = (float)((double)cs[3].cx + fLeft);
    const float fBLTop    = (float)(fBottom - (double)cs[3].cy);
    PlaceQuad(m_aCornerQuad[CORNER_TOP_LEFT], fLeft, fTop, fTLRight, fTLBottom);
    PlaceQuad(m_aCornerQuad[CORNER_TOP_RIGHT], fTRLeft, fTop, fRight, fTRBottom);
    PlaceQuad(m_aCornerQuad[CORNER_BOTTOM_RIGHT], fBRLeft, fBRTop, fRight, fBottom);
    PlaceQuad(m_aCornerQuad[CORNER_BOTTOM_LEFT], fLeft, fBLTop, fBLRight, fBottom);

    // Edge pieces between them, inside the window's sides.
    PlaceQuad(m_aEdgeQuad[EDGE_LEFT], fLeft, fTLBottom, (float)((double)es[0].cx + fLeft), fBLTop);
    PlaceQuad(m_aEdgeQuad[EDGE_TOP], fTLRight, fTop, fTRLeft, (float)(fTop + (double)es[1].cy));
    PlaceQuad(m_aEdgeQuad[EDGE_RIGHT], (float)(fRight - (double)es[2].cx), fTRBottom, fRight, fBRTop);
    PlaceQuad(m_aEdgeQuad[EDGE_BOTTOM], fBLRight, (float)(fBottom - (double)es[3].cy), fBRLeft, fBottom);

    // Texel alignment and depth 1.0 on all 32 vertices.
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        for ( int nVertex = 0; nVertex < 4; ++nVertex )
        {
            SIFVertex& c = m_aCornerQuad[i][nVertex];
            c.x = c.x - 0.5f; c.y = c.y - 0.5f; c.z = 1.0f;
            SIFVertex& e = m_aEdgeQuad[i][nVertex];
            e.x = e.x - 0.5f; e.y = e.y - 0.5f; e.z = 1.0f;
        }
    }
}

// 0x49A140
void CNIFStretchWnd::SetCornerOrientation(int nMode)
{
    if ( nMode < 0 || nMode > 2 )
        return;
    ApplyQuadUVs(m_aCornerQuad, s_aCornerUV[nMode]);
    if ( nMode == 1 )
    {
        // The rotated top-right / bottom-left pieces are the top-left piece turned on its side.
        m_aCornerSize[CORNER_TOP_RIGHT].cx   = m_aCornerSize[CORNER_TOP_LEFT].cy;
        m_aCornerSize[CORNER_TOP_RIGHT].cy   = m_aCornerSize[CORNER_TOP_LEFT].cx;
        m_aCornerSize[CORNER_BOTTOM_LEFT].cx = m_aCornerSize[CORNER_TOP_LEFT].cy;
        m_aCornerSize[CORNER_BOTTOM_LEFT].cy = m_aCornerSize[CORNER_TOP_LEFT].cx;
    }
}

// 0x49A410
void CNIFStretchWnd::SetEdgeOrientation(int nMode)
{
    if ( nMode == 0 )
    {
        ApplyQuadUVs(m_aEdgeQuad, s_aEdgeUVMode0);
    }
    else if ( nMode == 1 )
    {
        ApplyQuadUVs(m_aEdgeQuad, s_aEdgeUVMode1);
        // The top and bottom edges are the left piece turned on its side.
        m_aEdgeSize[EDGE_TOP].cx    = m_aEdgeSize[EDGE_LEFT].cy;
        m_aEdgeSize[EDGE_TOP].cy    = m_aEdgeSize[EDGE_LEFT].cx;
        m_aEdgeSize[EDGE_BOTTOM].cx = m_aEdgeSize[EDGE_LEFT].cy;
        m_aEdgeSize[EDGE_BOTTOM].cy = m_aEdgeSize[EDGE_LEFT].cx;
    }
    else if ( nMode == 2 )
    {
        ApplyQuadUVs(m_aEdgeQuad, s_aEdgeUVMode2);
    }
    else if ( nMode == 3 )
    {
        ApplyQuadUVs(m_aEdgeQuad, s_aEdgeUVMode3);
        // The top edge is the left piece, the bottom edge the right piece, turned on their sides.
        m_aEdgeSize[EDGE_TOP].cx    = m_aEdgeSize[EDGE_LEFT].cy;
        m_aEdgeSize[EDGE_TOP].cy    = m_aEdgeSize[EDGE_LEFT].cx;
        m_aEdgeSize[EDGE_BOTTOM].cx = m_aEdgeSize[EDGE_RIGHT].cy;
        m_aEdgeSize[EDGE_BOTTOM].cy = m_aEdgeSize[EDGE_RIGHT].cx;
    }
}

// 0x4996C0
void CNIFStretchWnd::LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
                                       LString strBottomLeft)
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        if ( m_astrCornerName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrCornerName[i]);
            m_astrCornerName[i].assign("", (size_t)0);
        }
    }
    m_apCornerTex[CORNER_TOP_LEFT]     = AcquireCachedTextureByName(strTopLeft);
    m_apCornerTex[CORNER_TOP_RIGHT]    = AcquireCachedTextureByName(strTopRight);
    m_apCornerTex[CORNER_BOTTOM_RIGHT] = AcquireCachedTextureByName(strBottomRight);
    m_apCornerTex[CORNER_BOTTOM_LEFT]  = AcquireCachedTextureByName(strBottomLeft);

    SIZE size;
    if ( m_apCornerTex[CORNER_TOP_LEFT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_TOP_LEFT], m_astrCornerName[CORNER_TOP_LEFT], strTopLeft);
        m_aCornerSize[CORNER_TOP_LEFT] = size;
    }
    if ( m_apCornerTex[CORNER_TOP_RIGHT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_TOP_RIGHT], m_astrCornerName[CORNER_TOP_RIGHT], strTopRight);
        m_aCornerSize[CORNER_TOP_RIGHT] = size;
    }
    if ( m_apCornerTex[CORNER_BOTTOM_RIGHT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_BOTTOM_RIGHT], m_astrCornerName[CORNER_BOTTOM_RIGHT],
                             strBottomRight);
        m_aCornerSize[CORNER_BOTTOM_RIGHT] = size;
    }
    if ( m_apCornerTex[CORNER_BOTTOM_LEFT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_BOTTOM_LEFT], m_astrCornerName[CORNER_BOTTOM_LEFT],
                             strBottomLeft);
        m_aCornerSize[CORNER_BOTTOM_LEFT] = size;
    }
}

// 0x499980
void CNIFStretchWnd::LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom)
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apEdgeTex[i] = NULL;
        if ( m_astrEdgeName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrEdgeName[i]);
            m_astrEdgeName[i].assign("", (size_t)0);
        }
    }
    m_apEdgeTex[EDGE_LEFT]   = AcquireCachedTextureByName(strLeft);
    m_apEdgeTex[EDGE_TOP]    = AcquireCachedTextureByName(strTop);
    m_apEdgeTex[EDGE_RIGHT]  = AcquireCachedTextureByName(strRight);
    m_apEdgeTex[EDGE_BOTTOM] = AcquireCachedTextureByName(strBottom);

    SIZE size;
    if ( m_apEdgeTex[EDGE_LEFT] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_LEFT], m_astrEdgeName[EDGE_LEFT], strLeft);
        m_aEdgeSize[EDGE_LEFT] = size;
    }
    if ( m_apEdgeTex[EDGE_TOP] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_TOP], m_astrEdgeName[EDGE_TOP], strTop);
        m_aEdgeSize[EDGE_TOP] = size;
    }
    if ( m_apEdgeTex[EDGE_RIGHT] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_RIGHT], m_astrEdgeName[EDGE_RIGHT], strRight);
        m_aEdgeSize[EDGE_RIGHT] = size;
    }
    if ( m_apEdgeTex[EDGE_BOTTOM] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_BOTTOM], m_astrEdgeName[EDGE_BOTTOM], strBottom);
        m_aEdgeSize[EDGE_BOTTOM] = size;
    }
}

// 0x499460
void CNIFStretchWnd::LoadSharedCornerTexture(LString strName)
{
    LoadCornerTextures(strName, strName, strName, strName);
}

// 0x499590
void CNIFStretchWnd::LoadSharedEdgeTexture(LString strName)
{
    LoadEdgeTextures(strName, strName, strName, strName);
}

// 0x49B040
void CNIFStretchWnd::LoadFrameTextures(LString strPath)
{
    LoadCornerTextures(strPath + "left_up.ddj", strPath + "right_up.ddj", strPath + "right_down.ddj",
                       strPath + "left_down.ddj");
    LoadEdgeTextures(strPath + "left_side.ddj", strPath + "left_side.ddj", strPath + "right_side.ddj",
                     strPath + "right_side.ddj");
}

// 0x49A7D0
void CNIFStretchWnd::RenderWithOpacity(BYTE byAlpha)
{
    // Texture alpha times the texture-factor alpha.
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)byAlpha << 24);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    // The fog state is read (and not used afterwards) and fog switched off.
    DWORD dwFog;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &dwFog);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        g_RStateMgr.SetTexture(0, m_apCornerTex[i]);
        IFDraw::DrawQuadFan(m_aCornerQuad[i]);
    }
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        g_RStateMgr.SetTexture(0, m_apEdgeTex[i]);
        IFDraw::DrawQuadFan(m_aEdgeQuad[i]);
    }

    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    // The alpha op is put back only for a translucent frame; at full alpha it stays MODULATE.
    if ( byAlpha != 255 )
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
}
