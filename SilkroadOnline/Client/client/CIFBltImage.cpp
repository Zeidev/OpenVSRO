#include "CIFBltImage.h"
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, g_RStateMgr
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>
#include <stdlib.h>                             // free
#include <string.h>                             // memcpy
#include <zlib.h>                               // uncompress
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE93EC (registered at 0xD6A440): "CIFBltImage", sizeof 0x3E0, base CIFWnd.
SGWndRuntimeClass g_CIFBltImageRuntimeClass("CIFBltImage", CIFBltImage::CreateObject, CIFBltImage::DestroyObject,
                                            &g_CIFWndRuntimeClass, sizeof(CIFBltImage), 0);

namespace
{
    const DWORD PIXEL_SET   = 0xFFFFFFFF;   // opaque white
    const DWORD PIXEL_CLEAR = 0xFF000000;   // opaque black

    // 0x62C4E0: the smallest power of two not below nValue (1 for nValue <= 1).
    int RoundUpToPowerOfTwo(int nValue)
    {
        int nResult = 1;
        while ( nResult < nValue )
            nResult *= 2;
        return nResult;
    }
}

// 0x62C650
CIFBltImage::CIFBltImage()   // : CIFWnd() (0x654520)
    : m_pTexture(NULL)
    , m_pBitmap(NULL)
    , m_bLoaded(false)
{
}

// 0x62C460: ~CIFWnd (0x653720). The texture and the bitmap are released by OnDestroy.
CIFBltImage::~CIFBltImage()
{
}

// 0x62C8C0
CIFBltImage* CIFBltImage::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFBltImage));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFBltImage();
}

// 0x62C440
void CIFBltImage::DestroyObject(CIFBltImage* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFBltImage();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x62C480)
void* CIFBltImage::GetClassMetadataAddress()
{
    return &g_CIFBltImageRuntimeClass;
}

// slot 1 (0x62C640): the dword at record+0x0C (0xEE93F8).
INT_PTR CIFBltImage::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFBltImageRuntimeClass.pParent;
}

// slot 10 (0x62C490)
char CIFBltImage::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 11 (0x62C4A0)
char CIFBltImage::OnDestroy()
{
    if ( m_pTexture )
        m_pTexture->Release();
    m_pTexture = NULL;
    if ( m_pBitmap )
        free(m_pBitmap);   // operator new maps to malloc in this CRT
    m_pBitmap = NULL;
    return 1;
}

// slot 13 (0x62C930)
int CIFBltImage::DispatchEnabledPhases()
{
    const int nResult = CIFWnd::DispatchEnabledPhases();
    if ( m_bLoaded )
    {
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTexture(0, m_pTexture);
        IFDraw::DrawQuadFan(m_aQuad);
    }
    return nResult;
}

// 0x62C6A0
char CIFBltImage::LoadCompressedBitmap(int nWidth, int nHeight, int nPackedSize, size_t nDataSize,
                                       const BYTE* pData)
{
    if ( !pData )
        return 0;
    // A previous picture is let go, and a buffer that does not inflate is freed with its pointer
    // cleared (the original leaks the previous buffer and texture and keeps the freed pointer, which
    // OnDestroy frees again).
    if ( m_pTexture )
    {
        m_pTexture->Release();
        m_pTexture = NULL;
    }
    if ( m_pBitmap )
        free(m_pBitmap);
    m_pBitmap = static_cast<BYTE*>(::operator new(nDataSize));
    uLongf nInflated = nDataSize;
    if ( uncompress(m_pBitmap, &nInflated, pData, nPackedSize) != Z_OK )
    {
        free(m_pBitmap);   // operator new maps to malloc in this CRT
        m_pBitmap = NULL;
        return 0;
    }

    const int nTextureWidth  = RoundUpToPowerOfTwo(nWidth);
    const int nTextureHeight = RoundUpToPowerOfTwo(nHeight);
    if ( FAILED(g_RStateMgr.m_pDevice->CreateTexture(nTextureWidth, nTextureHeight, 1, 0, D3DFMT_A8R8G8B8,
                                                    D3DPOOL_MANAGED, &m_pTexture, NULL)) )
        return 0;
    m_nHeight = nHeight;
    m_nWidth  = nWidth;

    // The quad starts as the window's fill quad; its corners are moved to the bitmap's extent and the
    // texture coordinates cover only the bitmap's part of the texture.
    memcpy(m_aQuad, m_aVertices, sizeof(m_aQuad));
    const float fRight  = (float)nWidth / (float)nTextureWidth;
    const float fBottom = (float)nHeight / (float)nTextureHeight;
    const SIFVertex& topLeft = m_aQuad[0];
    m_aQuad[0].u = 0.0f;
    m_aQuad[0].v = 0.0f;

    m_aQuad[1].x = topLeft.x + (float)m_nWidth;
    m_aQuad[1].y = topLeft.y + 0.0f;
    m_aQuad[1].z = topLeft.z + 0.0f;
    m_aQuad[1].u = fRight;
    m_aQuad[1].v = 0.0f;

    m_aQuad[2].x = topLeft.x + (float)m_nWidth;
    m_aQuad[2].y = topLeft.y + (float)m_nHeight;
    m_aQuad[2].z = topLeft.z + 0.0f;
    m_aQuad[2].u = fRight;
    m_aQuad[2].v = fBottom;

    m_aQuad[3].x = topLeft.x + 0.0f;
    m_aQuad[3].y = topLeft.y + (float)m_nHeight;
    m_aQuad[3].z = topLeft.z + 0.0f;
    m_aQuad[3].u = 0.0f;
    m_aQuad[3].v = fBottom;

    m_bLoaded = UploadMonochromeBitmap(m_pBitmap, nInflated) != 0;
    return m_bLoaded;
}

// 0x62C500
char CIFBltImage::UploadMonochromeBitmap(const BYTE* pBits, size_t /*nSize*/)
{
    D3DLOCKED_RECT locked;
    if ( FAILED(m_pTexture->LockRect(0, &locked, NULL, 0)) )
        return 0;
    for ( int nRow = 0; nRow < m_nHeight; ++nRow )
    {
        DWORD* pPixels = reinterpret_cast<DWORD*>(static_cast<BYTE*>(locked.pBits) + nRow * locked.Pitch);
        for ( int nColumn = 0; nColumn < m_nWidth; ++nColumn )
        {
            const int nBit = nColumn + nRow * m_nWidth;
            pPixels[nColumn] = ( pBits[nBit / 8] & (1 << (nBit % 8)) ) ? PIXEL_SET : PIXEL_CLEAR;
        }
    }
    m_pTexture->UnlockRect(0);
    return 1;
}
