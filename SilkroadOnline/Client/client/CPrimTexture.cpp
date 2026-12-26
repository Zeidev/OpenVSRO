#include "CPrimTexture.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "GFXFileManager/FileManager.h"   // IFileManager (the packed resource file manager)
#include "BSLib/PoolStl.h"                // LString (the name path is a pooled std::string)
#include "CRStateMgr.h"                    // g_RStateMgr: the D3D9 device
#include <d3dx9math.h>                     // D3DXVec3Normalize (the d3dx9 dispatch thunk 0xAA2B2F)

// 0xC1C940 (a free function of PrimTexture.cpp): the size value the texture keeps per D3D format -
// 16 for the DXT1..DXT5 formats and R8G8B8 / R5G6B5 / X1R5G5B5 / A1R5G5B5 / A4R4G4B4 / X4R4G4B4 /
// A8R3G3B2, 32 for A8R8G8B8 / X8R8G8B8, 8 for R3G3B2 / A8, -1 for any other format.
static int TextureFormatBlockSize(int d3dFormat)
{
    switch (d3dFormat)
    {
    case D3DFMT_DXT1: case D3DFMT_DXT2: case D3DFMT_DXT3: case D3DFMT_DXT4: case D3DFMT_DXT5:
    case D3DFMT_R8G8B8: case D3DFMT_R5G6B5: case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5:
    case D3DFMT_A4R4G4B4: case D3DFMT_A8R3G3B2: case D3DFMT_X4R4G4B4:
        return 16;
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8:
        return 32;
    case D3DFMT_R3G3B2: case D3DFMT_A8:
        return 8;
    }
    return -1;
}

// Globals (named file-scope, address in the comment; never raw g_dword_XXXX in code).

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC1C9F0
CPrimTexture::CPrimTexture()
{
    // CPrim::CPrim ran first; m_runtime (a real member) self-constructs and registers with the
    // texture loading manager.
    m_width     = 0;
    m_height    = 0;
    m_blockSize = 0;
    m_mipLevels = 1;
    m_format    = 0;
    m_state     = 0;
    m_formatType = 4;   // texture format selector
}

// 0xC1CA70 (vtable slot 2)
void CPrimTexture::ClearElements()
{
    CPrim::ClearElements();          // release base child handles
    m_runtime.ResetTexture();
}

// 0xC1CFB0 (scalar-deleting thunk 0xC1D460, compiler re-emitted)
CPrimTexture::~CPrimTexture()
{
    ClearElements();                 // clears base + resets the runtime
    // m_runtime destroys itself (unregister + free) as a member; CPrim::~CPrim runs after.
}

// ------------------------------------------------------------------------------------------------
// Load (vtable slot 1)
// ------------------------------------------------------------------------------------------------

// 0xC1D020
int CPrimTexture::OnQueryName(void* pNamePath, INT_PTR nContext)
{
    // Base stores the path into CPrim::m_name.
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    if (g_GlobalObj.GetOption1B4())
    {
        IFileManager* fm = g_GlobalObj.GetFileManager(0);
        m_runtime.LoadFromFileSync(fm, *(const LString*)pNamePath, TRUE);
    }
    else
    {
        // Loose path: queue an async load through the primary resource file-manager slot (index 0).
        m_runtime.RequestLoad(0, *(const LString*)pNamePath, TRUE);
    }

    // Query the loaded device texture.
    if (m_runtime.GetTexture())
    {
        IDirect3DTexture9* tex = m_runtime.GetTexture();

        // IDirect3DTexture9::GetLevelDesc (vtable slot 17) of the top level.
        D3DSURFACE_DESC desc;
        memset(&desc, 0, sizeof(desc));
        tex->GetLevelDesc(0, &desc);

        int width  = (int)desc.Width;
        int height = (int)desc.Height;
        int format = (int)desc.Format;

        int mipLevels;
        if (!ComputeMipLevels(width, height, &mipLevels))
            return 0;

        m_width     = width;
        m_height    = height;
        m_format    = format;
        m_blockSize = TextureFormatBlockSize(format);
        m_mipLevels = 1;
        m_runtime.SetLOD(g_GlobalObj.m_nTextureLOD);
    }
    return 1;
}

// 0xC1D100
int CPrimTexture::LoadFromParams(int width, int height, int format, int levels)
{
    int fmt = (format == 20) ? 22 : format;   // adjust the one aliased format the original remaps

    IDirect3DTexture9* pCreated = NULL;
    if (FAILED(g_RStateMgr.m_pDevice->CreateTexture(width, height, levels, 0, static_cast<D3DFORMAT>(fmt),
                                                   D3DPOOL_MANAGED, &pCreated, NULL)))
        return 0;

    m_width     = width;
    m_height    = height;
    m_blockSize = TextureFormatBlockSize(fmt);
    m_format    = fmt;
    m_mipLevels = levels;

    m_runtime.ReplaceTexture(pCreated, 0);
    m_runtime.SetLOD(g_GlobalObj.m_nTextureLOD);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Normal-map generation
// ------------------------------------------------------------------------------------------------

// 0xC1D1E0
int CPrimTexture::BuildNormalMap()
{
    IDirect3DTexture9* tex = m_runtime.GetTexture();

    // IDirect3DTexture9::GetLevelDesc (slot 17) and LockRect (slot 19) of the top level; a failed
    // lock ends the build.
    D3DSURFACE_DESC desc;
    tex->GetLevelDesc(0, &desc);
    D3DLOCKED_RECT locked = {0, NULL};
    if (tex->LockRect(0, &locked, NULL, 0))
        return 0;

    int   pitch = locked.Pitch;
    BYTE* pBits = (BYTE*)locked.pBits;
    unsigned width  = desc.Width;
    unsigned height = desc.Height;
    const int pitchTexels = pitch >> 2;

    for (unsigned row = 0; row < height; ++row)
    {
        BYTE* texel = pBits + (size_t)row * pitch;
        for (unsigned col = 0; col < width; ++col, texel += 4)
        {
            // Height samples from the current texel, its right neighbour and its bottom neighbour
            // (channel 2 of each). Byte-level texel access is inherent to the pixel math.
            double hCenter = (double)texel[2] / 255.0;
            double hRight  = (double)texel[6] / 255.0;                      // +1 texel across
            double hDown   = (double)texel[4 * pitchTexels + 2] / 255.0;    // +1 row down

            // Tangent edges (1,0,dRight) and (0,1,dDown); surface normal = cross(edgeRight, edgeDown).
            float ax = 1.0f, ay = 0.0f, az = (float)(hRight - hCenter);
            float bx = 0.0f, by = 1.0f, bz = (float)(hDown  - hCenter);

            D3DXVECTOR3 normal(ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx);
            D3DXVec3Normalize(&normal, &normal);   // 0xAA2B2F
            *(DWORD*)texel = (DWORD)PackNormalColor(normal, (float)hCenter);
        }
    }

    // IDirect3DTexture9::UnlockRect (slot 20).
    tex->UnlockRect(0);

    m_state = 2;
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Size / format helpers
// ------------------------------------------------------------------------------------------------

// 0xC1CC40
int CPrimTexture::ComputeMipLevels(int width, int height, int* pOut)
{
    // Both dimensions must be powers of two. Level count = max(log2 width, log2 height) + 1.
    int widthLevels = 1;
    for (int w = width; (w & 1) == 0; w >>= 1)
        ++widthLevels;

    int heightLevels = 1;
    if ((height & 1) == 0)
    {
        int h = height;
        do { h >>= 1; ++heightLevels; } while ((h & 1) == 0);
    }

    // After the shifts the reduced value is 1 iff the dimension was a power of two.
    int wReduced = width;  while ((wReduced & 1) == 0) wReduced >>= 1;
    int hReduced = height; while ((hReduced & 1) == 0) hReduced >>= 1;
    if (wReduced == 1 && hReduced == 1)
    {
        *pOut = (widthLevels > heightLevels) ? widthLevels : heightLevels;
        return 1;
    }
    // Dev builds pop BSAssertDialog("Texture Size Error. [%d x %d]"); suppressed in retail.
    return 0;
}

// 0xC1CCC0
int CPrimTexture::PackNormalColor(const float* normal, float height)
{
    // Round-to-nearest (matches the original's fistp with the control word forced to 0xC00).
    return (int)(__int64)(127.0 * normal[2] + 128.0)
         + (((unsigned int)(__int64)(normal[1] * 127.0 + 128.0)
            + (((unsigned int)(__int64)(normal[0] * 127.0 + 128.0)
               - ((unsigned int)(__int64)(height * -255.0) << 8)) << 8)) << 8);
}

// ------------------------------------------------------------------------------------------------
// Misc
// ------------------------------------------------------------------------------------------------

// 0xC1CE70
int CPrimTexture::QueryReady(int /*a1*/)
{
    return 1;
}

// 0xC1CFA0
int CPrimTexture::GetField0x1DC(void* pOwner)
{
    // Owner type unresolved and the offset is outside CPrimTexture; raw access retained for coverage.
    return *(const int*)((const char*)pOwner + 0x1DC);
}
