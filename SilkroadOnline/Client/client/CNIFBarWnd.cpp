#include "CNIFBarWnd.h"
#include "CNIFStatic.h"                         // the caption label
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "ISNGDynVB.h"                          // g_pFontDynVB_EECD74: the interface vertex ring
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115DF08 (registered at 0xD64650): "CNIFBarWnd", sizeof 0x4E4, base CNIFWnd.
SGWndRuntimeClass g_CNIFBarWndRuntimeClass("CNIFBarWnd", CNIFBarWnd::CreateObject, CNIFBarWnd::DestroyObject,
                                           &g_CNIFWndRuntimeClass, sizeof(CNIFBarWnd), 0);

namespace
{
    const int   kCaptionInset   = 5;      // the caption is 5 pixels in from either side
    const float kTexelOffset    = 0.5f;   // pre-transformed vertices sit half a pixel up-left
    const float kVertexDepth    = 1.0f;
    const float kVertexRhw      = 0.1f;

    // The part suffixes appended to the picture name; a name no longer than its suffix has no prefix
    // and is skipped.
    const char* const kPartSuffix[CNIFBarWnd::PART_COUNT] = { "left.ddj", "mid.ddj", "right.ddj" };
    const size_t kPartSuffixLength[CNIFBarWnd::PART_COUNT] = { 8, 7, 9 };

    // The full texture on a quad: (0,0) (1,0) (1,1) (0,1).
    const float kQuadU[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
    const float kQuadV[4] = { 0.0f, 0.0f, 1.0f, 1.0f };

    // Place quad corners: top-left, top-right, bottom-right, bottom-left.
    void SetQuadRect(SIFVertex* pQuad, float fLeft, float fTop, float fRight, float fBottom)
    {
        pQuad[0].x = fLeft;   pQuad[0].y = fTop;
        pQuad[1].x = fRight;  pQuad[1].y = fTop;
        pQuad[2].x = fRight;  pQuad[2].y = fBottom;
        pQuad[3].x = fLeft;   pQuad[3].y = fBottom;
    }
}

// 0x472480
CNIFBarWnd::CNIFBarWnd()   // : CNIFWnd() (0x46C3D0); the three names empty
{
    m_pCaption = NULL;
    m_bConsumeMouse = 0;
}

// 0x472540 (scalar deleting 0x472520, CNIFTextBoard thunk 0x473530)
CNIFBarWnd::~CNIFBarWnd()
{
    ReleasePartTextures();
    // the three names, then ~CNIFWnd (0x46C690) - implicit.
}

// 0x4723F0
CNIFBarWnd* CNIFBarWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBarWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBarWnd();
}

// 0x472460
void CNIFBarWnd::DestroyObject(CNIFBarWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBarWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4723D0)
void* CNIFBarWnd::GetClassMetadataAddress()
{
    return &g_CNIFBarWndRuntimeClass;
}

// slot 1 (0x4723E0): the dword at record+0x0C.
INT_PTR CNIFBarWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBarWndRuntimeClass.pParent;
}

// 0x472740
void CNIFBarWnd::ResetParts()
{
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        m_apPartTexture[nPart] = NULL;
        m_astrPartTexture[nPart].assign("", (size_t)0);
        m_aPartSize[nPart].cx = 0;
        m_aPartSize[nPart].cy = 0;
        for ( int nCorner = 0; nCorner < 4; ++nCorner )
        {
            SIFVertex& vertex = m_aQuad[nPart][nCorner];
            vertex.x = 0.0f;
            vertex.y = 0.0f;
            vertex.z = kVertexDepth;
            vertex.rhw = kVertexRhw;
            vertex.u = kQuadU[nCorner];
            vertex.v = kQuadV[nCorner];
        }
    }
}

// 0x472800
void CNIFBarWnd::ReleasePartTextures()
{
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        m_apPartTexture[nPart] = NULL;
        if ( !m_astrPartTexture[nPart].empty() )
        {
            ReleaseCachedTextureByName(m_astrPartTexture[nPart]);
            m_astrPartTexture[nPart].assign("", (size_t)0);
        }
    }
}

// 0x472850
void CNIFBarWnd::ResetPartUVs()
{
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        for ( int nCorner = 0; nCorner < 4; ++nCorner )
        {
            m_aQuad[nPart][nCorner].u = kQuadU[nCorner];
            m_aQuad[nPart][nCorner].v = kQuadV[nCorner];
        }
    }
}

// slot 10 (0x4725D0)
char CNIFBarWnd::OnCreate(int /*nParam*/)
{
    ResetParts();
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const RECT rcCaption = { kCaptionInset, 0, rcWindow.right - 2 * kCaptionInset, rcWindow.bottom };
    m_pCaption = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcCaption, 0, 0));
    m_pCaption->m_rcMargins.left = 0;
    m_pCaption->m_rcMargins.top = 0;
    m_pCaption->m_rcMargins.right = 0;
    m_pCaption->m_rcMargins.bottom = 0;
    m_pCaption->SetLayoutValue1(1);   // centred horizontally
    m_pCaption->SetLayoutValue2(1);   // and vertically
    return 1;
}

// slot 21 (0x472690)
int CNIFBarWnd::SetExtentAlias(int cx, int cy)
{
    CGWnd::SetExtentAlias(cx, cy);
    RebuildGeometry();
    LayoutBorderWindows();
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    return m_pCaption->SetExtentAlias(rcWindow.right - 2 * kCaptionInset, rcWindow.bottom);
}

// slot 40 (0x472730)
void CNIFBarWnd::VirtualHook40()
{
    RebuildGeometry();
}

// slot 41 (0x472900)
void CNIFBarWnd::RebuildGeometry()
{
    CNIFWnd::RebuildGeometry();
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const float fLeft = (float)rcWindow.left - kTexelOffset;
    const float fRight = (float)(rcWindow.left + rcWindow.right) - kTexelOffset;
    const float fTop = (float)rcWindow.top - kTexelOffset;
    const float fBottom = (float)(rcWindow.top + rcWindow.bottom) - kTexelOffset;
    const float fMidLeft = (float)m_aPartSize[PART_LEFT].cx + fLeft;
    const float fMidRight = fRight - (float)m_aPartSize[PART_RIGHT].cx;
    SetQuadRect(m_aQuad[PART_LEFT], fLeft, fTop, fMidLeft, fBottom);
    SetQuadRect(m_aQuad[PART_MID], fMidLeft, fTop, fMidRight, fBottom);
    SetQuadRect(m_aQuad[PART_RIGHT], fMidRight, fTop, fRight, fBottom);
}

// slot 47 (0x472EA0)
char CNIFBarWnd::SetText(const wchar_t* pszText)
{
    return m_pCaption->SetText(pszText);
}

// CNIFTextBoard slot 13 (0x472A40)
void CNIFBarWnd::SetPrimaryTextureName(LString strName, int /*nOption1*/, int /*nOption2*/)
{
    static const char kExtension[] = ".ddj";
    const size_t nExtension = sizeof(kExtension) - 1;
    if ( strName.size() && strName.compare(strName.size() - nExtension, nExtension, kExtension, nExtension) == 0 )
    {
        // "<prefix>_<part>.ddj": keep "<prefix>_".
        const size_t nUnderscore = strName.rfind('_');
        strName.assign(strName.substr(0, nUnderscore + 1));
    }
    LoadPartTextures(strName + kPartSuffix[PART_LEFT], strName + kPartSuffix[PART_MID],
                     strName + kPartSuffix[PART_RIGHT]);
}

// 0x472C30
void CNIFBarWnd::LoadPartTextures(LString strLeft, LString strMid, LString strRight)
{
    ResetPartUVs();
    ReleasePartTextures();
    const LString* apName[PART_COUNT] = { &strLeft, &strMid, &strRight };
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        if ( apName[nPart]->size() > kPartSuffixLength[nPart] )
            m_apPartTexture[nPart] = AcquireCachedTextureByName(*apName[nPart]);
    }
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        if ( m_apPartTexture[nPart] )
        {
            m_astrPartTexture[nPart].assign(*apName[nPart], 0, LString::npos);
            D3DSURFACE_DESC desc;
            m_apPartTexture[nPart]->GetLevelDesc(0, &desc);
            m_aPartSize[nPart].cx = desc.Width;
            m_aPartSize[nPart].cy = desc.Height;
        }
    }
    RebuildGeometry();
}

void CNIFBarWnd::DrawQuad(const SIFVertex* pQuad)
{
    int nBaseVertex;
    if ( g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, pQuad, 4 * sizeof(SIFVertex), &nBaseVertex) )
    {
        IDirect3DVertexBuffer9* pBuffer = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
        g_RStateMgr.m_pDevice->SetStreamSource(0, pBuffer, 0, sizeof(SIFVertex));
        g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
    }
}

// slot 13 (0x472EB0)
int CNIFBarWnd::DispatchEnabledPhases()
{
    ApplyTextRenderState(0);
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);

    if ( m_apPartTexture[PART_LEFT] )
    {
        g_RStateMgr.SetTexture(0, m_apPartTexture[PART_LEFT]);
        DrawQuad(m_aQuad[PART_LEFT]);
    }

    if ( m_apPartTexture[PART_MID] )
    {
        // The middle picture repeated at its own width across the space between the caps; the rest
        // with the picture cut to fit.
        RECT rcWindow;   // {x, y, cx, cy}
        GetRect(&rcWindow);
        const float fStart = (float)rcWindow.left - kTexelOffset + (float)m_aPartSize[PART_LEFT].cx;
        g_RStateMgr.SetTexture(0, m_apPartTexture[PART_MID]);
        const int nTileWidth = m_aPartSize[PART_MID].cx;
        const int nSpan = rcWindow.right - m_aPartSize[PART_RIGHT].cx - m_aPartSize[PART_LEFT].cx;
        const int nTiles = nSpan / nTileWidth;
        const int nRest = nSpan % nTileWidth;
        SIFVertex* pMid = m_aQuad[PART_MID];
        for ( int nTile = 0; nTile < nTiles; ++nTile )
        {
            const float fTileLeft = (float)(nTile * nTileWidth) + fStart;
            const float fTileRight = fStart + (float)(nTileWidth * (nTile + 1));
            pMid[0].x = fTileLeft;
            pMid[1].x = fTileRight;
            pMid[2].x = fTileRight;
            pMid[3].x = fTileLeft;
            DrawQuad(pMid);
        }
        if ( nRest )
        {
            // The cut texture coordinates are put back after this tile (the original keeps them, so
            // from the next frame on every whole tile shows only the cut part of the picture).
            const float fRestU = (float)nRest / (float)nTileWidth;
            pMid[1].u = fRestU;
            pMid[1].v = 0.0f;
            pMid[2].u = fRestU;
            pMid[2].v = 1.0f;
            const float fRestLeft = fStart + (float)(nTiles * nTileWidth);
            pMid[0].x = fRestLeft;
            pMid[1].x = fRestLeft + (float)nRest;
            pMid[2].x = fRestLeft + (float)nRest;
            pMid[3].x = fRestLeft;
            DrawQuad(pMid);
            pMid[1].u = 1.0f;
            pMid[2].u = 1.0f;
        }
    }

    if ( m_apPartTexture[PART_RIGHT] )
    {
        g_RStateMgr.SetTexture(0, m_apPartTexture[PART_RIGHT]);
        DrawQuad(m_aQuad[PART_RIGHT]);
    }

    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    return 0;
}
