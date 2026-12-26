#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "SIFVertex.h"

struct IDirect3DTexture9;
struct SGWndRuntimeClass;

// CIFBltImage (RTTI .?AVCIFBltImage@@): an image control that shows a server-sent 1-bit bitmap (the
// confirmation picture of CIFConfirmbox): LoadCompressedBitmap inflates the zlib data, creates a
// power-of-two A8R8G8B8 texture, expands the bits to opaque white / black pixels and builds its own
// textured quad at the window's position; Render draws it after the CIFWnd draw. sizeof 0x3E0 (the
// factory CreateObject 0x62C8C0 allocates 992 bytes). Runtime-class record 0xEE93EC (registered at
// 0xD6A440, deleter 0x62C440), base CIFWnd.
//
// Primary vtable 0xD9A324 (CIFWnd's 49 slots); overrides:
//   0 0x62C480 GetClassMetadataAddress   1 0x62C640 GetClassMetadataValue   2 0x62C680 ~CIFBltImage
//  10 0x62C490 OnCreate                 11 0x62C4A0 OnDestroy              13 0x62C930 DispatchEnabledPhases
// Secondary (CTextBoard): only the destructor thunk (0x62C5F0).
class CIFBltImage : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x62C480): the CIFBltImage runtime-class record (0xEE93EC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x62C640): the record's +0x0C dword (0xEE93F8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x62C460 (scalar deleting 0x62C680 frees through MemCacheFree).
    virtual ~CIFBltImage();
    // slot 10 (0x62C490): nothing to build; accept. (CIFWnd::OnCreate is not called.)
    virtual char OnCreate(int nParam);
    // slot 11 (0x62C4A0): the texture released and the inflated bitmap freed (the pointers are kept).
    // AL=1.
    virtual char OnDestroy();
    // slot 13 (0x62C930): CIFWnd's draw, then the bitmap quad once a bitmap is loaded.
    virtual int DispatchEnabledPhases();

public:
    // 0x62C650
    CIFBltImage();

    // 0x62C8C0: factory create entry of the runtime-class record: MemCacheAlloc(0x3E0) + ctor; NULL
    // when the allocation fails.
    static CIFBltImage* CreateObject();
    // 0x62C440: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFBltImage* pObject);

    // 0x62C6A0 (CIFConfirmbox::LoadConfirmationBitmap): nPackedSize bytes of zlib data at pData inflate
    // to nDataSize bytes, one bit per pixel of an nWidth x nHeight bitmap; the texture and the quad are
    // built. 0 when there is no data, the data does not inflate or the texture cannot be created.
    char LoadCompressedBitmap(int nWidth, int nHeight, int nPackedSize, size_t nDataSize, const BYTE* pData);

private:
    // 0x62C500: the bits of pBits (row-major, least significant bit first) written into the texture as
    // white (set) / black (clear) opaque pixels; 0 when the texture cannot be locked.
    char UploadMonochromeBitmap(const BYTE* pBits, size_t nSize);

public:
    IDirect3DTexture9*  m_pTexture;         // +0x36C the bitmap texture (power-of-two extent)
    SIFVertex           m_aQuad[4];         // +0x370 the bitmap quad (top left, top right, bottom right,
                                            //        bottom left), from the window's fill quad
    BYTE*               m_pBitmap;          // +0x3D0 the inflated bits (operator new; free)
    int                 m_nHeight;          // +0x3D4 the bitmap's height in pixels
    int                 m_nWidth;           // +0x3D8 the bitmap's width in pixels
    bool                m_bLoaded;          // +0x3DC the upload succeeded (Render draws)
    BYTE                m_abyPad3DD[3];     // +0x3DD

private:
    CIFBltImage(const CIFBltImage&);            // not defined
    CIFBltImage& operator=(const CIFBltImage&); // not defined
};

C_ASSERT(sizeof(CIFBltImage) == 0x3E0);
C_ASSERT(offsetof(CIFBltImage, m_pTexture) == 0x36C);
C_ASSERT(offsetof(CIFBltImage, m_aQuad)    == 0x370);
C_ASSERT(offsetof(CIFBltImage, m_pBitmap)  == 0x3D0);
C_ASSERT(offsetof(CIFBltImage, m_nHeight)  == 0x3D4);
C_ASSERT(offsetof(CIFBltImage, m_nWidth)   == 0x3D8);
C_ASSERT(offsetof(CIFBltImage, m_bLoaded)  == 0x3DC);

// 0x00EE93EC: the CIFBltImage runtime-class record (defined in CIFBltImage.cpp).
extern SGWndRuntimeClass g_CIFBltImageRuntimeClass;
