#include "CTaga.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)

#include <windows.h>
#include <new>         // ::operator new (scalar; maps onto malloc in this CRT)
#include <stdlib.h>    // free
#include <string.h>    // memcpy

#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive/Seek)
#include <strsafe.h>   // StringCchPrintfA (0x0049EBF0; last: it deprecates the unsafe CRT names)

// dead in original (no construct site / 0 callers) - ported for coverage.
//
// CTaga is the TGA image buffer of the SimpleViewer object engine
// (D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\Taga.cpp). All thirteen
// out-of-line methods plus the implicit scalar-deleting destructor (vslot 0, 0x00C65370) are
// reproduced here; the index marks Load (0x00C65940) dead and the three converters are reached
// only from an orphaned fragment (0x00C1CB10), but they are genuine members ported for coverage.

// ---- foreign callees resolved through the sro_client coverage index --------------------------------
// The archive reader is the ported CJArchiveFm, opened through the real IFileManager::OpenArchive
// (no local stack image or method externs).

static const char kTagaSrcFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\Taga.cpp";

// ---- shared TGA row decoder ------------------------------------------------------------------------
// LoadFile and Load share one byte-stream decoder over different sources. A Reader exposes
// Read(dst, n); the body reproduces the original per-row RLE / raw loop exactly.
namespace {

struct Win32FileReader
{
    HANDLE hFile;
    void Read(void* pDst, DWORD nSize)
    {
        DWORD nRead = 0;
        ReadFile(hFile, pDst, nSize, &nRead, 0);
    }
};

struct ArchiveReader
{
    CJArchiveFm* pArchive;
    template <class T> void Read(T* pDst, DWORD nSize)
    {
        pArchive->ReadRaw(pDst, nSize);
    }
};

template <class Reader>
void DecodeTgaBody(CTaga* pImage, const STgaHeader& hdr, Reader& rd)
{
    const int pixelSize = (pImage->m_bpp == 24) ? 3 : 4;
    // Origin test: the original reads the 16-bit {bpp, descriptor} word at header+0x10 and masks
    // 0x1000 - i.e. descriptor bit 4. Set -> top-left origin (rows stored top-down); clear ->
    // bottom-up (rows written in reverse). Reproduced literally.
    const WORD bppDesc = (WORD)(hdr.byBitCount | (hdr.byDescriptor << 8));
    const bool topOrigin = (bppDesc & 0x1000) != 0;

    for (int y = 0; y < pImage->m_height; ++y)
    {
        int rowIndex = topOrigin ? y : (pImage->m_height - y - 1);
        BYTE* pRow = pImage->m_pPixels + (size_t)rowIndex * pImage->m_pitch;

        if (hdr.byImageType == 10)          // RLE truecolor
        {
            int pixelsInRow = 0;
            do
            {
                BYTE packet = 0;
                rd.Read(&packet, 1);
                WORD count = (WORD)((packet & 0x7F) + 1);
                if (packet & 0x80)          // run packet: one pixel repeated `count` times
                {
                    BYTE px[4] = { 0, 0, 0, 0 };
                    for (int c = 0; c < pixelSize; ++c)
                        rd.Read(&px[c], 1);
                    pixelsInRow += count;
                    while (count--)
                        for (int c = 0; c < pixelSize; ++c)
                            *pRow++ = px[c];
                }
                else if ((packet & 0x7F) != 0xFFFF)   // quirk: a byte is never 0xFFFF, so always taken
                {
                    pixelsInRow += count;             // raw packet: `count` fresh pixels
                    while (count--)
                        for (int c = 0; c < pixelSize; ++c)
                        {
                            BYTE b = 0;
                            rd.Read(&b, 1);
                            *pRow++ = b;
                        }
                }
            }
            while (pixelsInRow < pImage->m_width);
        }
        else                                // raw truecolor: one whole row at once
        {
            rd.Read(pRow, pImage->m_pitch);
        }
    }
}

} // namespace

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0x00C65200
CTaga::CTaga()
{
    // The vftable is installed by the compiler. quirk: the original ctor sets only the pixel
    // pointer and then Release()s - it never touches m_fmt, so m_fmt is left uninitialized here
    // exactly as in the binary (Release zeros only width/height/bpp/pitch).
    m_pPixels = 0;
    Release();
}

// 0x00C65220 (scalar-deleting destructor 0x00C65370, vslot 0: ~CTaga(); if (flags & 1) free(this))
CTaga::~CTaga()
{
    // The compiler reinstalls the vftable before the body; the body is just Release().
    Release();
}

// 0x00C64B90
void CTaga::Release()
{
    if (m_pPixels)
    {
        free(m_pPixels);   // operator new backs onto malloc in this CRT; freed with CRT free
        m_pPixels = 0;
    }
    m_width  = 0;
    m_height = 0;
    m_bpp    = 0;
    m_pitch  = 0;
    m_fmt    = 0;   // 0xC64B90: mov [esi+4], edi (0)
}

// 0x00C64BC0
void* CTaga::Create(int w, int h)
{
    Release();
    m_width  = w;
    m_height = h;
    m_pitch  = 4 * w;
    m_bpp    = 32;
    // quirk: not zero-filled and the result is not checked by the caller (Resize).
    m_pPixels = (BYTE*)::operator new((size_t)4 * h * w);  // operator new == malloc
    return m_pPixels;
}

// ------------------------------------------------------------------------------------------------
// Pixel access
// ------------------------------------------------------------------------------------------------

// 0x00C650D0
void CTaga::SetPixel(int x, int y, DWORD c)
{
    if (x >= 0 && y >= 0 && x < m_width && y < m_height)
    {
        BYTE* p = m_pPixels + (size_t)y * m_pitch + (size_t)x * (m_bpp / 8);
        p[0] = (BYTE)(c >> 16);   // bits 16-23
        p[1] = (BYTE)(c >> 8);    // bits  8-15
        p[2] = (BYTE)c;           // bits  0- 7
        if (m_bpp == 32)
            p[3] = (BYTE)(c >> 24);
    }
}

// 0x00C65140
DWORD CTaga::GetPixel(int x, int y)
{
    DWORD c = 0;   // out of bounds -> 0 (alpha 0)
    if (x >= 0 && y >= 0 && x < m_width && y < m_height)
    {
        const BYTE* p = m_pPixels + (size_t)y * m_pitch + (size_t)x * (m_bpp / 8);
        BYTE alpha = (m_bpp == 32) ? p[3] : 0xFF;
        c = (DWORD)p[2] | ((DWORD)p[1] << 8) | ((DWORD)p[0] << 16) | ((DWORD)alpha << 24);
    }
    return c;
}

// 0x00C65230
void CTaga::Resize(int newW, int newH)
{
    if (!m_pPixels)
        return;   // no-op on an empty surface

    CTaga temp;
    temp.Create(newW, newH);   // temp is always 32bpp; temp.m_fmt stays 0

    // Fixed 16.16 nearest-neighbour steps. quirk: no guard against newW/newH == 0 (division trap).
    unsigned stepY = (unsigned)((m_height << 16) / newH);
    unsigned stepX = (unsigned)((m_width  << 16) / newW);

    unsigned accY = 0;
    for (int y = 0; y < newH; ++y)
    {
        unsigned accX = 0;
        for (int x = 0; x < newW; ++x)
        {
            temp.SetPixel(x, y, GetPixel((int)(accX >> 16), (int)(accY >> 16)));
            accX += stepX;
        }
        accY += stepY;
    }

    // Adopt temp's buffer and scalars (always a 32bpp result, m_fmt reset to 0); detach it from
    // temp so temp's destructor does not free the buffer we just took.
    Release();
    m_fmt     = temp.m_fmt;
    m_width   = temp.m_width;
    m_height  = temp.m_height;
    m_bpp     = temp.m_bpp;
    m_pitch   = temp.m_pitch;
    m_pPixels = temp.m_pPixels;
    temp.m_pPixels = 0;
    // temp's destructor runs here (Release) - now a no-op for the adopted buffer.
}

// 0x00C651D0
CTaga& CTaga::operator=(const CTaga& rhs)
{
    // The pixels are copied into a buffer of its own (the original copies the pointer, so both
    // objects free one buffer). The vptr is not copied.
    if (this == &rhs)
        return *this;
    Release();
    m_fmt     = rhs.m_fmt;
    m_width   = rhs.m_width;
    m_height  = rhs.m_height;
    m_bpp     = rhs.m_bpp;
    m_pitch   = rhs.m_pitch;
    if (rhs.m_pPixels && m_height > 0 && m_pitch > 0)
    {
        size_t nBytes = (size_t)m_height * m_pitch;
        m_pPixels = (BYTE*)::operator new(nBytes);  // operator new == malloc
        memcpy(m_pPixels, rhs.m_pPixels, nBytes);
    }
    return *this;
}

// ------------------------------------------------------------------------------------------------
// Format converters (24/32bpp -> 16bpp in place)
// quirk: byte 0 of the source is read as blue and byte 2 as red (the opposite of SetPixel's
// packing). Reproduced across all three.
// ------------------------------------------------------------------------------------------------

// 0x00C64C10
bool CTaga::ConvertTo1555()
{
    if (m_bpp < 24 || !m_pPixels)
        return false;

    WORD* pOut = (WORD*)::operator new((size_t)2 * m_height * m_width);  // operator new == malloc
    if (!pOut)
        return false;

    const BYTE* src = m_pPixels;
    WORD* dst = pOut;
    if (m_bpp == 24)
    {
        for (int y = 0; y < m_height; ++y)
            for (int x = 0; x < m_width; ++x)
            {
                BYTE b = src[0], g = src[1], r = src[2];
                // alpha bit (0x20 marker) always set for a 24bpp source
                *dst++ = (WORD)((b >> 3) | (((g >> 3) | (((r >> 3) | 0x20) << 5)) << 5));
                src += 3;
            }
    }
    else   // 32bpp
    {
        for (int y = 0; y < m_height; ++y)
            for (int x = 0; x < m_width; ++x)
            {
                BYTE b = src[0], g = src[1], r = src[2], a = src[3];
                WORD v = (WORD)((b >> 3) | (((g >> 3) | ((r >> 3) << 5)) << 5));
                if (a)
                    v |= 0x8000;   // bit 15 = (alpha != 0)
                *dst++ = v;
                src += 4;
            }
    }

    free(m_pPixels);   // old buffer (operator new / malloc) freed with CRT free
    m_pPixels = (BYTE*)pOut;
    m_pitch   = 2 * m_width;
    m_bpp     = 16;
    m_fmt     = FMT_A1R5G5B5;
    return true;
}

// 0x00C64DB0
bool CTaga::ConvertTo565()
{
    if (m_bpp < 24 || !m_pPixels)
        return false;

    WORD* pOut = (WORD*)::operator new((size_t)2 * m_height * m_width);
    if (!pOut)
        return false;

    const BYTE* src = m_pPixels;
    WORD* dst = pOut;
    if (m_bpp == 24)
    {
        for (int y = 0; y < m_height; ++y)
            for (int x = 0; x < m_width; ++x)
            {
                BYTE b = src[0], g = src[1], r = src[2];
                *dst++ = (WORD)((b >> 3) | (((g >> 2) | ((r >> 3) << 6)) << 5));
                src += 3;
            }
    }
    else   // 32bpp (alpha dropped)
    {
        for (int y = 0; y < m_height; ++y)
            for (int x = 0; x < m_width; ++x)
            {
                BYTE b = src[0], g = src[1], r = src[2];
                *dst++ = (WORD)((b >> 3) | (((g >> 2) | ((r >> 3) << 6)) << 5));
                src += 4;
            }
    }

    free(m_pPixels);
    m_pPixels = (BYTE*)pOut;
    m_pitch   = 2 * m_width;
    m_bpp     = 16;
    m_fmt     = FMT_R5G6B5;
    return true;
}

// 0x00C64F20
bool CTaga::ConvertTo4444()
{
    if (m_bpp < 24 || !m_pPixels)
        return false;

    WORD* pOut = (WORD*)::operator new((size_t)2 * m_height * m_width);
    if (!pOut)
        return false;

    const BYTE* src = m_pPixels;
    WORD* dst = pOut;
    if (m_bpp == 24)
    {
        for (int y = 0; y < m_height; ++y)
            for (int x = 0; x < m_width; ++x)
            {
                BYTE b = src[0], g = src[1], r = src[2];
                // alpha nibble (0xF) always set for a 24bpp source
                *dst++ = (WORD)((b >> 4) | (((g >> 4) | (((r >> 4) | 0xF0) << 4)) << 4));
                src += 3;
            }
    }
    else   // 32bpp (alpha = source alpha's high nibble)
    {
        for (int y = 0; y < m_height; ++y)
            for (int x = 0; x < m_width; ++x)
            {
                BYTE b = src[0], g = src[1], r = src[2], a = src[3];
                *dst++ = (WORD)((b >> 4) | (((g >> 4) | (((WORD)(a & 0xF0) | (r >> 4)) << 4)) << 4));
                src += 4;
            }
    }

    free(m_pPixels);
    m_pPixels = (BYTE*)pOut;
    m_pitch   = 2 * m_width;
    m_bpp     = 16;
    m_fmt     = FMT_A4R4G4B4;
    return true;
}

// ------------------------------------------------------------------------------------------------
// File I/O
// ------------------------------------------------------------------------------------------------

// 0x00C65390
bool CTaga::LoadFile(const LString& path)
{
    HANDLE hFile = CreateFileA(path.c_str(), 0x80000000 /*GENERIC_READ*/, 0, 0,
                               OPEN_EXISTING, FILE_ATTRIBUTE_ARCHIVE, 0);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    STgaHeader hdr;   // ctor zeroes the block and sets imageType = 2 / bitCount = 32 (short-read defaults)
    DWORD nRead = 0;
    ReadFile(hFile, &hdr, 0x12, &nRead, 0);

    // Accept only truecolor: no color map, raw (2) or RLE (10). LoadFile is silent on a bad header.
    if (hdr.byColorMapType != 0 || (hdr.byImageType != 10 && hdr.byImageType != 2))
    {
        CloseHandle(hFile);
        return false;
    }

    if (hdr.byIdLength)
        SetFilePointer(hFile, hdr.byIdLength, 0, FILE_CURRENT);

    m_bpp     = hdr.byBitCount;
    m_pitch   = hdr.wWidth * (hdr.byBitCount / 8);
    m_width   = hdr.wWidth;
    m_height  = hdr.wHeight;
    m_pPixels = (BYTE*)::operator new((size_t)m_height * m_pitch);  // operator new == malloc
    if (!m_pPixels)
    {
        CloseHandle(hFile);
        Release();
        return false;
    }

    Win32FileReader rd;
    rd.hFile = hFile;
    DecodeTgaBody(this, hdr, rd);

    CloseHandle(hFile);
    return true;
}

// 0x00C65940  (index marks this dead - no callers - ported for coverage)
bool CTaga::Load(const LString& path)
{
    CJArchiveFm ar;
    IFileManager* fm = g_GlobalObj.GetFileManager(0);

    STgaHeader hdr;   // ctor sets the imageType = 2 / bitCount = 32 defaults

    if (!fm->OpenArchive(&ar, path.c_str(), 0x80000000 /*GENERIC_READ*/, 0))
        return false;   // ar's destructor flushes the (empty) archive on scope exit

    ar.ReadRaw(&hdr, 0x12);

    if (hdr.byColorMapType != 0 || (hdr.byImageType != 10 && hdr.byImageType != 2))
    {
        // Taga.cpp:56 dev assert; retail continues (returns nonzero) and the call returns false.
        if (!BSAssertDialog(56, kTagaSrcFile, "Only Support True Color TGA Image!!!"))
            DebugBreak();
        return false;
    }

    if (hdr.byIdLength)
    {
        // Skip the image-id text: flush the read buffer, then a current-position seek (the
        // original inlines CJArchiveFm::Flush + IFileManager::Seek).
        ar.Flush();
        fm->Seek(ar.m_hFile, hdr.byIdLength, FILE_CURRENT);
    }

    m_bpp     = hdr.byBitCount;
    m_pitch   = hdr.wWidth * (hdr.byBitCount / 8);
    m_width   = hdr.wWidth;
    m_height  = hdr.wHeight;
    m_pPixels = (BYTE*)::operator new((size_t)m_height * m_pitch);
    if (!m_pPixels)
        return false;   // ar's destructor closes the archive

    ArchiveReader rd;
    rd.pArchive = &ar;
    DecodeTgaBody(this, hdr, rd);

    return true;   // ar's destructor flushes + closes the archive
}

// 0x00C657F0
bool CTaga::Save(const LString& path)
{
    HANDLE hFile = CreateFileA(path.c_str(), 0x40000000 /*GENERIC_WRITE*/, 0, 0,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_ARCHIVE, 0);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        char msg[512];
        StringCchPrintfA(msg, sizeof(msg), "%s - Save Failed.", path.c_str());
        if (!BSAssertDialog(347, kTagaSrcFile, msg))   // Taga.cpp:347
            DebugBreak();
        return false;
    }

    STgaHeader hdr;       // ctor sets imageType = 2 / bitCount = 32 (the Save defaults)
    hdr.wWidth    = (WORD)m_width;
    hdr.wHeight   = (WORD)m_height;
    hdr.byBitCount = 32;  // quirk: hard-coded 32bpp regardless of m_bpp (ctor already set it)
    DWORD nWritten = 0;
    WriteFile(hFile, &hdr, 0x12, &nWritten, 0);

    // quirk: 4*width bytes per row (assumes 32bpp), written bottom-up.
    for (int y = 0; y < m_height; ++y)
        WriteFile(hFile, m_pPixels + (size_t)4 * m_width * (m_height - y - 1),
                  4 * m_width, &nWritten, 0);

    CloseHandle(hFile);
    return true;
}
