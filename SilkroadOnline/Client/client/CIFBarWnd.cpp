#include "CIFBarWnd.h"
#include "CIFStatic.h"                          // the label (g_CIFStaticRuntimeClass)
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds, the quad draw,
                                                // RestoreTextureAlphaModes
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <string.h>                             // strlen

// --- runtime-class record ---
// 0x00EECAF4 (registered at 0xD74150): "CIFBarWnd", sizeof 0x508, base CIFWnd.
SGWndRuntimeClass g_CIFBarWndRuntimeClass("CIFBarWnd", CIFBarWnd::CreateObject, CIFBarWnd::DestroyObject,
                                          &g_CIFWndRuntimeClass, sizeof(CIFBarWnd), 0);

namespace
{
    const char* const s_szLeftSuffix  = "left.ddj";
    const char* const s_szMidSuffix   = "mid.ddj";
    const char* const s_szRightSuffix = "right.ddj";

    const int   LABEL_INSET    = 5;       // the label starts 5 pixels in ...
    const int   LABEL_TRIM     = 10;      // ... and is 10 pixels narrower than the bar
    const int   ALIGN_CENTRE   = 1;       // text-board layout value: centred
    const int   STYLE_SLOT_CURRENT = 5;   // CGFontTexture style slot of AddTextStyle
    const float TEXEL_SHIFT    = 0.5f;    // RebuildGeometry: pixel centres
    const float QUAD_Z         = 1.0f;    // ResetBarParts: the quads' depth ...
    const float QUAD_RHW       = 0.1f;    // ... and reciprocal w

    // The full picture on a quad (vertex order top-left, top-right, bottom-right, bottom-left).
    void SetFullTextureCoordinates(SIFVertex* pQuad)
    {
        pQuad[0].u = 0.0f; pQuad[0].v = 0.0f;
        pQuad[1].u = 1.0f; pQuad[1].v = 0.0f;
        pQuad[2].u = 1.0f; pQuad[2].v = 1.0f;
        pQuad[3].u = 0.0f; pQuad[3].v = 1.0f;
    }

    // A quad's x/y: the rect [fLeft, fRight] x [fTop, fBottom].
    void SetQuadRect(SIFVertex* pQuad, float fLeft, float fTop, float fRight, float fBottom)
    {
        pQuad[0].x = fLeft;  pQuad[0].y = fTop;
        pQuad[1].x = fRight; pQuad[1].y = fTop;
        pQuad[2].x = fRight; pQuad[2].y = fBottom;
        pQuad[3].x = fLeft;  pQuad[3].y = fBottom;
    }

    // Load one part: the picture of strName when the name is longer than its bare suffix.
    IDirect3DTexture9* AcquirePart(const LString& strName, size_t nSuffixLength)
    {
        if ( strName.size() > nSuffixLength )
            return AcquireCachedTextureByName(strName);
        return NULL;
    }

    // Bind a picture to stage 0 and draw a quad.
    void DrawPart(IDirect3DTexture9* pTexture, const SIFVertex* pQuad)
    {
        g_RStateMgr.SetTexture(0, pTexture);
        IFDraw::DrawQuadFan(pQuad);
    }
}

// 0x8146E0
CIFBarWnd::CIFBarWnd()   // : CIFWnd() (0x654520), the three names empty
{
    m_pLabel = NULL;
    m_bConsumeMouse = 0;
}

// 0x814B60 (scalar deleting 0x814CB0, CTextBoard thunk 0x814780)
CIFBarWnd::~CIFBarWnd()
{
    ReleaseTextures();
    // the names, then ~CIFWnd (0x653720) - implicit.
}

// 0x8147A0
CIFBarWnd* CIFBarWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFBarWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFBarWnd();
}

// 0x814440
void CIFBarWnd::DestroyObject(CIFBarWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFBarWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x814770)
void* CIFBarWnd::GetClassMetadataAddress()
{
    return &g_CIFBarWndRuntimeClass;
}

// slot 1 (0x814790): the dword at record+0x0C (0xEECB00).
INT_PTR CIFBarWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFBarWndRuntimeClass.pParent;
}

// 0x814810
void CIFBarWnd::ResetBarParts()
{
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        m_apPartTex[nPart] = NULL;
        m_astrPartName[nPart].assign("", (size_t)0);
        m_aPartSize[nPart].cx = 0;
        m_aPartSize[nPart].cy = 0;
        SIFVertex* pQuad = m_aPartQuad[nPart];
        for ( int nVertex = 0; nVertex < 4; ++nVertex )
        {
            pQuad[nVertex].x = 0.0f;
            pQuad[nVertex].y = 0.0f;
            pQuad[nVertex].z = QUAD_Z;
            pQuad[nVertex].rhw = QUAD_RHW;
        }
        SetFullTextureCoordinates(pQuad);
    }
}

// 0x814630
void CIFBarWnd::ResetTextureCoordinates()
{
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
        SetFullTextureCoordinates(m_aPartQuad[nPart]);
}

// 0x8148D0
void CIFBarWnd::ReleaseTextures()
{
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        m_apPartTex[nPart] = NULL;
        if ( !m_astrPartName[nPart].empty() )
        {
            ReleaseCachedTextureByName(m_astrPartName[nPart]);
            m_astrPartName[nPart].assign("", (size_t)0);
        }
    }
}

// 0x814920
void CIFBarWnd::LoadTextures(LString strLeft, LString strMid, LString strRight)
{
    ResetTextureCoordinates();
    ReleaseTextures();
    m_apPartTex[PART_LEFT]  = AcquirePart(strLeft, strlen(s_szLeftSuffix));
    m_apPartTex[PART_MID]   = AcquirePart(strMid, strlen(s_szMidSuffix));
    m_apPartTex[PART_RIGHT] = AcquirePart(strRight, strlen(s_szRightSuffix));

    const LString* apName[PART_COUNT] = { &strLeft, &strMid, &strRight };
    for ( int nPart = 0; nPart < PART_COUNT; ++nPart )
    {
        if ( !m_apPartTex[nPart] )
            continue;
        m_astrPartName[nPart].assign(*apName[nPart], 0, LString::npos);
        D3DSURFACE_DESC desc;
        m_apPartTex[nPart]->GetLevelDesc(0, &desc);
        m_aPartSize[nPart].cx = desc.Width;
        m_aPartSize[nPart].cy = desc.Height;
    }
    RebuildGeometry();
}

// secondary slot 13 (0x814CD0)
void CIFBarWnd::SetPrimaryTextureName(LString strName, int /*nOption1*/, int /*nOption2*/)
{
    LoadTextures(strName + s_szLeftSuffix, strName + s_szMidSuffix, strName + s_szRightSuffix);
}

// slot 10 (0x814BE0)
char CIFBarWnd::OnCreate(int /*nParam*/)
{
    ResetBarParts();
    RECT rcMargins = { 0, 0, 0, 0 };
    RECT rcBar;   // {x, y, cx, cy}
    GetRect(&rcBar);
    RECT rcLabel = { LABEL_INSET, 0, rcBar.right - LABEL_TRIM, rcBar.bottom };
    m_pLabel = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcLabel,
                                                        CONTROL_LABEL, 0));
    m_pLabel->SetClientMargins(&rcMargins);
    m_pLabel->CTextBoard::SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pLabel->SetLayoutValue1(ALIGN_CENTRE);
    m_pLabel->SetLayoutValue2(ALIGN_CENTRE);
    return 1;
}

// slot 40 (0x814460)
void CIFBarWnd::VirtualHook40()
{
    RebuildGeometry();
}

// slot 41 (0x814470)
void CIFBarWnd::RebuildGeometry()
{
    CIFWnd::RebuildGeometry();
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    const float fLeft     = (float)rc.left - TEXEL_SHIFT;
    const float fRight    = (float)(rc.left + rc.right) - TEXEL_SHIFT;
    const float fTop      = (float)rc.top - TEXEL_SHIFT;
    const float fBottom   = (float)(rc.top + rc.bottom) - TEXEL_SHIFT;
    const float fMidLeft  = (float)m_aPartSize[PART_LEFT].cx + fLeft;
    const float fMidRight = fRight - (float)m_aPartSize[PART_RIGHT].cx;
    SetQuadRect(m_aPartQuad[PART_LEFT], fLeft, fTop, fMidLeft, fBottom);
    SetQuadRect(m_aPartQuad[PART_MID], fMidLeft, fTop, fMidRight, fBottom);
    SetQuadRect(m_aPartQuad[PART_RIGHT], fMidRight, fTop, fRight, fBottom);
}

// slot 45 (0x8145B0)
char CIFBarWnd::SetText(const wchar_t* pszText)
{
    return m_pLabel->SetText(pszText);
}

// 0x8145C0
void CIFBarWnd::SetTextAlignment(int nHorizontal, int nVertical)
{
    m_pLabel->SetLayoutValue1(nHorizontal);
    m_pLabel->SetLayoutValue2(nVertical);
}

// 0x814600
void CIFBarWnd::AddTextStyle(DWORD dwStyle)
{
    CGFontTexture& font = m_pLabel->FontTexture();
    font.AddMaskSlot(STYLE_SLOT_CURRENT, dwStyle | font.m_nStyle);
}

// slot 13 (0x814DA0)
int CIFBarWnd::DispatchEnabledPhases()
{
    ApplyTextureFactor(0);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);

    if ( m_apPartTex[PART_LEFT] )
        DrawPart(m_apPartTex[PART_LEFT], m_aPartQuad[PART_LEFT]);

    if ( m_apPartTex[PART_MID] )
    {
        // The middle piece is tiled at its picture width; the last tile shows only the part that fits.
        RECT rc;   // {x, y, cx, cy}
        GetRect(&rc);
        const float fStart = (float)rc.left - TEXEL_SHIFT + (float)m_aPartSize[PART_LEFT].cx;
        const int nTileWidth = m_aPartSize[PART_MID].cx;
        const int nSpan = rc.right - m_aPartSize[PART_RIGHT].cx - m_aPartSize[PART_LEFT].cx;
        const int nTiles = nSpan / nTileWidth;
        const int nRest = nSpan % nTileWidth;
        SIFVertex* pQuad = m_aPartQuad[PART_MID];
        g_RStateMgr.SetTexture(0, m_apPartTex[PART_MID]);
        // The full tiles take the whole picture again (the original keeps the previous frame's cut u, so
        // every tile shows only the cut part, stretched).
        pQuad[1].u = 1.0f;
        pQuad[2].u = 1.0f;
        for ( int nTile = 0; nTile < nTiles; ++nTile )
        {
            const float fTileLeft = fStart + (float)(nTile * nTileWidth);
            const float fTileRight = fStart + (float)(nTileWidth * (nTile + 1));
            pQuad[0].x = fTileLeft;
            pQuad[1].x = fTileRight;
            pQuad[2].x = fTileRight;
            pQuad[3].x = fTileLeft;
            IFDraw::DrawQuadFan(pQuad);
        }
        if ( nRest )
        {
            const float fCut = (float)nRest / (float)nTileWidth;
            pQuad[1].u = fCut; pQuad[1].v = 0.0f;
            pQuad[2].u = fCut; pQuad[2].v = 1.0f;
            const float fTileLeft = fStart + (float)(nTiles * nTileWidth);
            const float fTileRight = fTileLeft + (float)nRest;
            pQuad[0].x = fTileLeft;
            pQuad[1].x = fTileRight;
            pQuad[2].x = fTileRight;
            pQuad[3].x = fTileLeft;
            IFDraw::DrawQuadFan(pQuad);
        }
    }

    if ( m_apPartTex[PART_RIGHT] )
        DrawPart(m_apPartTex[PART_RIGHT], m_aPartQuad[PART_RIGHT]);

    RestoreTextureAlphaModes();
    return 0;   // the original returns RestoreTextureAlphaModes' residue
}
