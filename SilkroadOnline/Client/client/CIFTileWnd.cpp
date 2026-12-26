#include "CIFTileWnd.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                       // Acquire / ReleaseCachedTextureByName
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EECBD4 (registered at 0xD742F0): "CIFTileWnd", sizeof 0x7B0, base CIFWnd.
SGWndRuntimeClass g_CIFTileWndRuntimeClass("CIFTileWnd", CIFTileWnd::CreateObject, CIFTileWnd::DestroyObject,
                                           &g_CIFWndRuntimeClass, sizeof(CIFTileWnd), 0);

namespace
{
    // Loaded piece: record its cache name and its texel size (level 0 of the texture).
    void RecordPiece(IDirect3DTexture9* pTexture, LString& strSlotName, const LString& strName, SIZE& size)
    {
        // The original assigns the name before and again after reading the size.
        strSlotName.assign(strName, 0, LString::npos);
        D3DSURFACE_DESC desc;
        pTexture->GetLevelDesc(0, &desc);
        size.cx = (LONG)desc.Width;
        size.cy = (LONG)desc.Height;
    }

    // Full texture coordinates on one quad: TL (0,0), TR (1,0), BR (1,1), BL (0,1).
    void SetFullQuadUVs(SIFVertex* pQuad)
    {
        pQuad[0].u = 0.0f; pQuad[0].v = 0.0f;
        pQuad[1].u = 1.0f; pQuad[1].v = 0.0f;
        pQuad[2].u = 1.0f; pQuad[2].v = 1.0f;
        pQuad[3].u = 0.0f; pQuad[3].v = 1.0f;
    }
}

// 0x81AB10
CIFTileWnd::CIFTileWnd()   // : CIFWnd() (0x654520), then the two LString[4] arrays
{
    SetTileFlag(0);
}

// 0x81B490 (scalar deleting 0x81B6F0, CTextBoard thunk 0x81ABC0)
CIFTileWnd::~CIFTileWnd()
{
    ReleaseTextures();
    // m_astrEdgeName, m_astrCornerName, then ~CIFWnd (0x653720) - implicit.
}

// 0x81ABE0
CIFTileWnd* CIFTileWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTileWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTileWnd();
}

// 0x81A700
void CIFTileWnd::DestroyObject(CIFTileWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTileWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x81ABB0)
void* CIFTileWnd::GetClassMetadataAddress()
{
    return &g_CIFTileWndRuntimeClass;
}

// slot 1 (0x81ABD0): the dword at record+0x0C (0xEECBE0).
INT_PTR CIFTileWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTileWndRuntimeClass.pParent;
}

// slot 10 (0x81B530)
char CIFTileWnd::OnCreate(int /*nParam*/)
{
    InitializeTextures();
    return 1;
}

// slot 13 (0x81A730)
int CIFTileWnd::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 21 (0x81A920)
int CIFTileWnd::SetExtentAlias(int cx, int cy)
{
    return CIFWnd::SetExtentAlias(cx, cy);
}

// slot 40 (0x81A720)
void CIFTileWnd::VirtualHook40()
{
    RebuildGeometry();
}

// slot 41 (0x81A740)
void CIFTileWnd::RebuildGeometry()
{
    CIFWnd::RebuildGeometry();

    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    float fLeft   = (float)((double)rc.left - 0.5);
    float fRight  = (float)((double)(rc.left + rc.right) - 0.5);
    float fTop    = (float)((double)rc.top - 0.5);
    float fBottom = (float)((double)(rc.top + rc.bottom) - 0.5);

    // Top-left corner: from the window's top-left, inwards by its size.
    SIFVertex* q = m_aCornerQuad[CORNER_TOP_LEFT];
    const SIZE& tl = m_aCornerSize[CORNER_TOP_LEFT];
    q[0].x = fLeft;                                  q[0].y = fTop;
    q[1].x = (float)(tl.cx + (double)fLeft);         q[1].y = fTop;
    q[2].x = q[1].x;                                 q[2].y = (float)(tl.cy + (double)fTop);
    q[3].x = fLeft;                                  q[3].y = q[2].y;

    // Top-right corner.
    q = m_aCornerQuad[CORNER_TOP_RIGHT];
    const SIZE& tr = m_aCornerSize[CORNER_TOP_RIGHT];
    q[0].x = (float)(fRight - (double)tr.cx);        q[0].y = fTop;
    q[1].x = fRight;                                 q[1].y = fTop;
    q[2].x = fRight;                                 q[2].y = (float)(fTop + (double)tr.cy);
    q[3].x = q[0].x;                                 q[3].y = q[2].y;

    // Bottom-right corner.
    q = m_aCornerQuad[CORNER_BOTTOM_RIGHT];
    const SIZE& br = m_aCornerSize[CORNER_BOTTOM_RIGHT];
    q[0].x = (float)(fRight - (double)br.cx);        q[0].y = (float)(fBottom - (double)br.cy);
    q[1].x = fRight;                                 q[1].y = q[0].y;
    q[2].x = fRight;                                 q[2].y = fBottom;
    q[3].x = q[0].x;                                 q[3].y = fBottom;

    // Bottom-left corner.
    q = m_aCornerQuad[CORNER_BOTTOM_LEFT];
    const SIZE& bl = m_aCornerSize[CORNER_BOTTOM_LEFT];
    q[0].x = fLeft;                                  q[0].y = (float)(fBottom - (double)bl.cy);
    q[1].x = (float)(bl.cx + (double)fLeft);         q[1].y = q[0].y;
    q[2].x = q[1].x;                                 q[2].y = fBottom;
    q[3].x = fLeft;                                  q[3].y = fBottom;
}

// slot 49 (0x81B540)
void CIFTileWnd::LoadFrameTextures(LString strName)
{
    LoadCornerTextures(LString(), LString(), LString(), LString());
    LoadEdgeTextures(strName, strName, strName, strName);
}

// secondary slot 13 (0x81AC50)
void CIFTileWnd::SetPrimaryTextureName(LString nameByValue, int /*option1*/, int /*option2*/)
{
    LoadFrameTextures(nameByValue);
}

// 0x81ACE0
void CIFTileWnd::InitializeTextures()
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        m_apEdgeTex[i] = NULL;
        m_astrCornerName[i].assign("", (size_t)0);
        m_astrEdgeName[i].assign("", (size_t)0);
        m_aCornerSize[i].cx = 0;
        m_aCornerSize[i].cy = 0;
        m_aEdgeSize[i].cx = 0;
        m_aEdgeSize[i].cy = 0;

        for ( int v = 0; v < 4; ++v )
        {
            SIFVertex& corner = m_aCornerQuad[i][v];
            corner.x = 0.0f; corner.y = 0.0f; corner.z = 1.0f; corner.rhw = 0.1f;
            SIFVertex& edge = m_aEdgeQuad[i][v];
            edge.x = 0.0f; edge.y = 0.0f; edge.z = 1.0f; edge.rhw = 0.1f;
        }
        SetFullQuadUVs(m_aCornerQuad[i]);
        SetFullQuadUVs(m_aEdgeQuad[i]);
    }
}

// 0x81AE00
void CIFTileWnd::ReleaseTextures()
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
}

// 0x81AE80
void CIFTileWnd::LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
                                    LString strBottomLeft)
{
    LString* apName[PIECE_COUNT] = { &strTopLeft, &strTopRight, &strBottomRight, &strBottomLeft };

    ResetCornerTextureCoordinates();
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apCornerTex[i] = NULL;
        if ( m_astrCornerName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrCornerName[i]);
            m_astrCornerName[i].assign("", (size_t)0);
        }
    }
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        if ( apName[i]->size() )
            m_apCornerTex[i] = AcquireCachedTextureByName(*apName[i]);
    }
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        if ( m_apCornerTex[i] )
            RecordPiece(m_apCornerTex[i], m_astrCornerName[i], *apName[i], m_aCornerSize[i]);
    }
}

// 0x81B1B0
void CIFTileWnd::LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom)
{
    LString* apName[PIECE_COUNT] = { &strLeft, &strTop, &strRight, &strBottom };

    ResetEdgeTextureCoordinates();
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        m_apEdgeTex[i] = NULL;
        if ( m_astrEdgeName[i].size() )
        {
            ReleaseCachedTextureByName(m_astrEdgeName[i]);
            m_astrEdgeName[i].assign("", (size_t)0);
        }
    }
    // Unlike the corners, every edge name is looked up (an empty one too).
    for ( int i = 0; i < PIECE_COUNT; ++i )
        m_apEdgeTex[i] = AcquireCachedTextureByName(*apName[i]);
    for ( int i = 0; i < PIECE_COUNT; ++i )
    {
        if ( m_apEdgeTex[i] )
            RecordPiece(m_apEdgeTex[i], m_astrEdgeName[i], *apName[i], m_aEdgeSize[i]);
    }
}

// 0x81AA20
void CIFTileWnd::ResetCornerTextureCoordinates()
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
        SetFullQuadUVs(m_aCornerQuad[i]);
}

// 0x81A930
void CIFTileWnd::ResetEdgeTextureCoordinates()
{
    for ( int i = 0; i < PIECE_COUNT; ++i )
        SetFullQuadUVs(m_aEdgeQuad[i]);
}
