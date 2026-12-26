#include "ModDataBumpEnv.h"
#include "SBumpTexture.h"
#include "CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the resource manager, the bump-map format
#include "CPrimTexture.h"                // the bump texture primitives
#include "ResourceMgr.h"                 // CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef
#include "EngineCommon/MemPool.h"        // CMemPool: the bump-texture entries
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)
#include <new>                           // placement new (CMemPool::New)
#include <ctype.h>                       // tolower
#include <mbstring.h>                    // _mbstrlen

static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// The bump-texture entries (static initialiser 0xD7A7A0, destroyed at exit by 0xD7EAA0).
CMemPool<0x5330303032320000ui64, SBumpTexture, 1000, 1> g_bumpTexturePool;   // 0x1114620 "S00022"

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC09F60
ModDataBumpEnv::ModDataBumpEnv()
{
    // ModDataEnvMap() wrote the defaults (word2 0x100, the four environment-map words).
    m_fBump38 = 0.0f;
    m_fBump3C = 0.0f;
    m_fBump34 = 0.5f;
    m_word1 = 2;
    m_fBump40 = 0.5f;
    m_fBump44 = 4.0f;
    m_fBump48 = 1.0f;
}

// 0xC5FB50
ModDataBumpEnv::~ModDataBumpEnv()
{
    for (LVector<SBumpTexture*>::Type::iterator it = m_bumpTextures.begin(); it != m_bumpTextures.end(); ++it)
    {
        SBumpTexture* pEntry = *it;
        if (!pEntry)
            continue;
        if (pEntry->pTexture)
            g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(pEntry->pTexture);   // 0xBEBB20
        g_bumpTexturePool.Delete(pEntry);   // 0xC5FAC0
    }
    m_bumpTextures.clear();
}

// ------------------------------------------------------------------------------------------------
// Textures
// ------------------------------------------------------------------------------------------------

// 0xC62C80
void ModDataBumpEnv::ResizeBumpTextures(int nCount)
{
    m_bumpTextures.resize(nCount, NULL);
    for (LVector<SBumpTexture*>::Type::iterator it = m_bumpTextures.begin(); it != m_bumpTextures.end(); ++it)
        *it = NULL;
}

// 0xC5FED0
int ModDataBumpEnv::SetBumpTexture(unsigned int nIndex, const LString* pName)
{
    if (!m_bumpTextures[nIndex])
        m_bumpTextures[nIndex] = g_bumpTexturePool.New();   // BUG: the pool New is not null-checked

    SBumpTexture* pEntry = m_bumpTextures[nIndex];
    if (pEntry->pTexture)
    {
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(pEntry->pTexture);   // 0xBEBB20
        pEntry->pTexture = NULL;
    }

    BYTE byLoadContext;   // the original's empty constructor (0xBC49B0) leaves it unset
    CPrim* pTexture = pEntry->pTexture;
    const int bAcquired = g_GlobalObj.GetResourceManager()->AcquirePrimitive(4, *pName, &byLoadContext, &pTexture);
    pEntry->pTexture = static_cast<CPrimTexture*>(pTexture);
    if (!bAcquired || !pEntry->pTexture)
        return 0;
    if (pEntry->pTexture->m_state != 3)
        CPrimTexture::QueryReady(static_cast<int>(g_GlobalObj.GetBumpMapFormat()));   // 0xC1CE70
    pEntry->name.assign(*pName, 0, LString::npos);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Serialization
// ------------------------------------------------------------------------------------------------

// 0xC5EE60 (vslot 3)
int ModDataBumpEnv::Serialize(SModDataArchive* ar)
{
    if (!ModDataEnvMap::Serialize(ar))   // 0xC5C430
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->WriteValue(m_fBump34);
    fm->WriteValue(m_fBump38);
    fm->WriteValue(m_fBump3C);
    fm->WriteValue(m_fBump40);
    fm->WriteValue(m_fBump44);
    fm->WriteValue(m_fBump48);

    const int nCount = static_cast<int>(m_bumpTextures.size());
    fm->WriteValue(nCount);
    for (int i = 0; i < nCount; ++i)
    {
        SBumpTexture* pEntry = m_bumpTextures[i];
        if (!pEntry)
        {
            fm->WriteValue(static_cast<BYTE>(0));
            continue;
        }
        // The stored name itself is lower-cased (std::transform with tolower, 0xBC1EE0), then written as
        // its mbcs length (4 bytes) and its bytes.
        for (LString::iterator it = pEntry->name.begin(); it != pEntry->name.end(); ++it)
            *it = static_cast<char>(tolower(static_cast<unsigned char>(*it)));
        fm->WriteValue(static_cast<BYTE>(1));
        const char* pszName = pEntry->name.c_str();
        UINT length = static_cast<UINT>(_mbstrlen(pszName));   // 4 bytes in the file
        fm->WriteRaw(&length, 4);
        fm->Write(pszName, length);   // 0x40EE60
    }
    return 1;
}

// 0xC62CF0 (vslot 4)
int ModDataBumpEnv::DeserializePayload(SModDataArchive* ar)
{
    if (!ModDataEnvMap::DeserializePayload(ar))   // 0xC5C4E0
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->ReadValue(m_fBump34);
    fm->ReadValue(m_fBump38);
    fm->ReadValue(m_fBump3C);
    fm->ReadValue(m_fBump40);
    fm->ReadValue(m_fBump44);
    fm->ReadValue(m_fBump48);

    int nCount = 0;
    fm->ReadValue(nCount);
    ResizeBumpTextures(nCount);   // 0xC62C80
    for (int i = 0; i < nCount; ++i)
    {
        BYTE bPresent = 0;
        fm->ReadValue(bPresent);
        if (bPresent == 1)
        {
            SBumpTexture* pEntry = g_bumpTexturePool.New();   // BUG: the pool New is not null-checked
            m_bumpTextures[i] = pEntry;
            fm->ReadString(pEntry->name);   // 0xA09210
            SetBumpTexture(i, &pEntry->name);
        }
        else
        {
            m_bumpTextures[i] = NULL;
        }
    }
    return 1;
}
