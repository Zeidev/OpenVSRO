#include "CIFStretchWnd.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds and the quad draw
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "CGInterface.h"                    // the game interface (g_pCGInterface)

// --- the game interface (CGInterface, g_pCGInterface 0x110F80C) ---

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EECB94: "CIFStretchWnd", sizeof 0x7C4, base CIFWnd.
SGWndRuntimeClass g_CIFStretchWndRuntimeClass("CIFStretchWnd", CIFStretchWnd::CreateObject,
                                              CIFStretchWnd::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFStretchWnd), 0);

namespace
{
    // One texture coordinate pair per quad vertex (TL, TR, BR, BL).
    struct SQuadUV
    {
        float u, v;
    };

    // SetCornerOrientation (0x818A50): the texture coordinates of the four corner quads per mode.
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

    // SetEdgeOrientation (0x818D30): the texture coordinates of the four edge quads for modes 0, 1
    // and 3 (mode 2 changes nothing).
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
    const SQuadUV s_aEdgeUVMode3[4][4] =
    {
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
        { {0,0}, {1,0}, {1,1}, {0,1} }, { {0,1}, {0,0}, {1,0}, {1,1} },
    };

    void ApplyQuadUVs(SIFVertex (*aQuad)[4], const SQuadUV (*aUV)[4])
    {
        for ( int nQuad = 0; nQuad < CIFStretchWnd::PIECE_COUNT; ++nQuad )
        {
            for ( int nVertex = 0; nVertex < 4; ++nVertex )
            {
                aQuad[nQuad][nVertex].u = aUV[nQuad][nVertex].u;
                aQuad[nQuad][nVertex].v = aUV[nQuad][nVertex].v;
            }
        }
    }

    // The texture-coordinate setters take the quad's corners as TL, TR, BL, BR.
    void SetQuadTexCoords(SIFVertex* q, float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                          float uBR, float vBR)
    {
        q[0].u = uTL; q[0].v = vTL;
        q[1].u = uTR; q[1].v = vTR;
        q[2].u = uBR; q[2].v = vBR;
        q[3].u = uBL; q[3].v = vBL;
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

// 0x819120
CIFStretchWnd::CIFStretchWnd()   // : CIFWnd() (0x654520)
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
    SetEdgeOrientation(1);
}

// 0x8192B0 (scalar deleting 0x8199C0, CTextBoard thunk 0x8192A0)
CIFStretchWnd::~CIFStretchWnd()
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
    // The name strings, then ~CIFWnd (0x653720) - implicit.
}

// 0x819950
CIFStretchWnd* CIFStretchWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStretchWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStretchWnd();
}

// 0x817C60 (the record's delete entry)
void CIFStretchWnd::DestroyObject(CIFStretchWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStretchWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7775D0)
void* CIFStretchWnd::GetClassMetadataAddress()
{
    return &g_CIFStretchWndRuntimeClass;
}

// slot 1 (0x777610): the dword at record+0x0C (0xEECBA0).
INT_PTR CIFStretchWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStretchWndRuntimeClass.pParent;
}

// slot 10 (0x818600)
char CIFStretchWnd::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x81A450)
int CIFStretchWnd::DispatchEnabledPhases()
{
    CIFWnd::DispatchEnabledPhases();
    RenderWithOpacity(m_currentAlpha);
    return 0;
}

// slot 38 (0x818690)
void CIFStretchWnd::MoveTo(int x, int y)
{
    CIFWnd::MoveTo(x, y);
}

// slot 39 (0x8190D0)
void CIFStretchWnd::MoveToAlias(int x, int y)
{
    CIFStretchWnd::MoveTo(x, y);
}

// slot 40 (0x817C80)
void CIFStretchWnd::VirtualHook40()
{
    RebuildGeometry();
}

// slot 47 (0x819110)
void CIFStretchWnd::VirtualHook47(int nParam)
{
    ApplyRotatedLayout(nParam);
}

// 0x8190F0
void CIFStretchWnd::ApplyRotatedLayout(int nMode)
{
    if ( nMode == 0 )
    {
        SetCornerOrientation(2);
        SetEdgeOrientation(3);
    }
}

// 0x817C90
void CIFStretchWnd::SetCornerTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                        float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_TOP_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817CF0
void CIFStretchWnd::SetCornerTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                        float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_TOP_RIGHT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817D50
void CIFStretchWnd::SetCornerTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                        float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_BOTTOM_RIGHT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817DB0
void CIFStretchWnd::SetCornerTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                        float uBR, float vBR)
{
    SetQuadTexCoords(m_aCornerQuad[CORNER_BOTTOM_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817ED0
void CIFStretchWnd::SetEdgeTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                      float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_LEFT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817F30 (the original writes edge quad 0)
void CIFStretchWnd::SetEdgeTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                      float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_TOP], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817F90 (the original writes edge quad 0)
void CIFStretchWnd::SetEdgeTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                      float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_RIGHT], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x817FF0 (the original writes edge quad 0)
void CIFStretchWnd::SetEdgeTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL,
                                      float uBR, float vBR)
{
    SetQuadTexCoords(m_aEdgeQuad[EDGE_BOTTOM], uTL, vTL, uTR, vTR, uBL, vBL, uBR, vBR);
}

// 0x8181A0
void CIFStretchWnd::SetAllCornerSizes(const SIZE* pSize)
{
    SetTopLeftCornerSize(pSize);
    SetTopRightCornerSize(pSize);
    SetBottomRightCornerSize(pSize);
    SetBottomLeftCornerSize(pSize);
}

// 0x818260
void CIFStretchWnd::SetLeftEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_LEFT] = *pSize;
}

// 0x818200
void CIFStretchWnd::SetTopEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_TOP] = *pSize;
}

// 0x818220
void CIFStretchWnd::SetRightEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_RIGHT] = *pSize;
}

// 0x818240
void CIFStretchWnd::SetBottomEdgeSize(const SIZE* pSize)
{
    m_aEdgeSize[EDGE_BOTTOM] = *pSize;
}

// 0x818280
void CIFStretchWnd::SetAllEdgeSizes(const SIZE* pSize)
{
    SetTopEdgeSize(pSize);
    SetRightEdgeSize(pSize);
    SetBottomEdgeSize(pSize);
    SetLeftEdgeSize(pSize);
}

// 0x8185E0
void CIFStretchWnd::SetStretchSize(int cx, int cy)
{
    m_stretchSize.cx = cx;
    m_stretchSize.cy = cy;
}

// 0x8182E0
void CIFStretchWnd::UpdateVerticesAtPosition(float x, float y, float z)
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

// 0x8189F0
void CIFStretchWnd::SetCenteredPosition(const D3DXVECTOR3* pCenter)
{
    UpdateVerticesAtPosition((float)(pCenter->x - (double)(m_stretchSize.cx / 2)),
                             (float)(pCenter->y - (double)(m_stretchSize.cy / 2)), pCenter->z);
}

// 0x819040
void CIFStretchWnd::RenderAtPosition(const D3DXVECTOR3* pScreen, BYTE byAlpha)
{
    if ( pScreen->x != m_vLastScreenPos.x || pScreen->y != m_vLastScreenPos.y || pScreen->z != m_vLastScreenPos.z )
    {
        UpdateVerticesAtPosition(pScreen->x, pScreen->y, pScreen->z);
        m_vLastScreenPos = *pScreen;
    }
    m_fontTexture.RenderBackground(pScreen, byAlpha);
}

// slot 41 (0x8186A0)
void CIFStretchWnd::RebuildGeometry()
{
    CIFWnd::RebuildGeometry();
    // A frame directly under the game interface is placed by position (UpdateVerticesAtPosition).
    if ( (void*)m_pParent == (void*)g_pCGInterface )
        return;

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

// 0x818A50
void CIFStretchWnd::SetCornerOrientation(int nMode)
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

// 0x818D30
void CIFStretchWnd::SetEdgeOrientation(int nMode)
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

// 0x8193D0
void CIFStretchWnd::LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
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
        SetTopLeftCornerSize(&size);
    }
    if ( m_apCornerTex[CORNER_TOP_RIGHT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_TOP_RIGHT], m_astrCornerName[CORNER_TOP_RIGHT], strTopRight);
        SetTopRightCornerSize(&size);
    }
    if ( m_apCornerTex[CORNER_BOTTOM_RIGHT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_BOTTOM_RIGHT], m_astrCornerName[CORNER_BOTTOM_RIGHT],
                             strBottomRight);
        SetBottomRightCornerSize(&size);
    }
    if ( m_apCornerTex[CORNER_BOTTOM_LEFT] )
    {
        size = ReadPieceSize(m_apCornerTex[CORNER_BOTTOM_LEFT], m_astrCornerName[CORNER_BOTTOM_LEFT],
                             strBottomLeft);
        SetBottomLeftCornerSize(&size);
    }
}

// 0x819690
void CIFStretchWnd::LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom)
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
        SetLeftEdgeSize(&size);
    }
    if ( m_apEdgeTex[EDGE_TOP] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_TOP], m_astrEdgeName[EDGE_TOP], strTop);
        SetTopEdgeSize(&size);
    }
    if ( m_apEdgeTex[EDGE_RIGHT] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_RIGHT], m_astrEdgeName[EDGE_RIGHT], strRight);
        SetRightEdgeSize(&size);
    }
    if ( m_apEdgeTex[EDGE_BOTTOM] )
    {
        size = ReadPieceSize(m_apEdgeTex[EDGE_BOTTOM], m_astrEdgeName[EDGE_BOTTOM], strBottom);
        SetBottomEdgeSize(&size);
    }
}

// 0x8199E0
void CIFStretchWnd::LoadSharedCornerTexture(LString strName)
{
    LoadCornerTextures(strName, strName, strName, strName);
}

// 0x819AF0
void CIFStretchWnd::LoadSharedEdgeTexture(LString strName)
{
    LoadEdgeTextures(strName, strName, strName, strName);
}

// 0x819C00
void CIFStretchWnd::LoadFrameTextures(LString strPath)
{
    LoadCornerTextures(strPath + "left_up.ddj", strPath + "right_up.ddj", strPath + "right_down.ddj",
                       strPath + "left_down.ddj");
    LoadEdgeTextures(strPath + "left_side.ddj", strPath + "left_side.ddj", strPath + "right_side.ddj",
                     strPath + "right_side.ddj");
}

// 0x819D80
void CIFStretchWnd::RenderWithOpacity(BYTE byAlpha)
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
