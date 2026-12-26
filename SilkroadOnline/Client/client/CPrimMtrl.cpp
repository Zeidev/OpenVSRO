#include "client/CPrimMtrl.h"
#include "client/CGlobalObj.h"     // g_GlobalObj (0x01112FB0): the resource manager
#include "client/CPrimMtrlSet.h"   // the owning material set (its directory)
#include "client/CPrimTexture.h"   // the texture primitive and its runtime texture
#include "client/ResourceMgr.h"    // CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the .bmt reader)

// ------------------------------------------------------------------------------------------------
// Record readers (objengine PrimMtrlSet.cpp)
// ------------------------------------------------------------------------------------------------

// 0xBF91B0
CJArchiveFm& operator>>(CJArchiveFm& ar, SPrimMtrlTexture& texture)
{
    ar.ReadString(texture.path);   // 0xA09210
    ar.ReadValue(texture.field1C);
    ar.ReadValue(texture.field20);
    ar.ReadValue(texture.field21);
    ar.ReadValue(texture.bAbsolutePath);
    return ar;
}

// 0xBF9270
CJArchiveFm& operator>>(CJArchiveFm& ar, SPrimMtrlData& data)
{
    ar.ReadString(data.name);   // 0xA09210
    ar.ReadValue(data.material.Ambient);   // the file stores the ambient colour first
    ar.ReadValue(data.material.Diffuse);
    ar.ReadValue(data.material.Specular);
    ar.ReadValue(data.material.Emissive);
    ar.ReadValue(data.material.Power);
    ar.ReadValue(data.dwFlags);
    ar >> data.texture;          // 0xBF91B0
    return ar;
}

// 0xBF88A0: the texture part as operator>> reads it back (path, float, three bytes).
CJArchiveFm& operator<<(CJArchiveFm& ar, const SPrimMtrlTexture& texture)
{
    ar.WriteString(texture.path);
    ar.WriteValue(texture.field1C);
    ar.WriteValue(texture.field20);
    ar.WriteValue(texture.field21);
    ar.WriteValue(texture.bAbsolutePath);
    return ar;
}

// 0xBF8970 (index WriteMaterialRecord): the record in the file order of operator>>.
CJArchiveFm& operator<<(CJArchiveFm& ar, const SPrimMtrlData& data)
{
    ar.WriteString(data.name);
    ar.WriteValue(data.material.Ambient);
    ar.WriteValue(data.material.Diffuse);
    ar.WriteValue(data.material.Specular);
    ar.WriteValue(data.material.Emissive);
    ar.WriteValue(data.material.Power);
    ar.WriteValue(data.dwFlags);
    ar << data.texture;          // 0xBF88A0
    return ar;
}

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBF8F80
CPrimMtrl::CPrimMtrl()
{
    // CSubPrim() has run; m_data constructs itself (empty strings, power 0.5, flags 0, texture defaults).
    m_pTexture = NULL;
    m_field04 = 0x10000;   // format word: material
}

// 0xBF9000 (reached from the slot-0 deleting thunk 0xBF9070, which the compiler generates).
CPrimMtrl::~CPrimMtrl()
{
    Release();   // non-virtual direct call (0xBF84D0); m_data (0xBF8ED0) and the base follow
}

// ------------------------------------------------------------------------------------------------
// CSubPrim overrides
// ------------------------------------------------------------------------------------------------

// 0xBF93D0
int CPrimMtrl::Load(void* pArchive, void* pOwner)
{
    m_field08 = reinterpret_cast<INT_PTR>(pOwner);   // base +0x08 = the owning CPrimMtrlSet
    *static_cast<CJArchiveFm*>(pArchive) >> m_data;   // 0xBF9270
    LoadTexture();
    return 1;
}

// 0xBF8FF0
const LString* CPrimMtrl::GetName()
{
    return &m_data.name;
}

// 0xBF84D0
void CPrimMtrl::Release()
{
    if (m_pTexture)
    {
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_pTexture);   // 0xBEBB20
        m_pTexture = NULL;
    }
}

// ------------------------------------------------------------------------------------------------
// Texture
// ------------------------------------------------------------------------------------------------

// 0xBF8280
IDirect3DTexture9* CPrimMtrl::GetTexture()
{
    if (!m_pTexture)
        return NULL;
    return m_pTexture->m_runtime.GetTexture();   // CTextureRuntime slot 2
}

// 0xBF82A0
BOOL CPrimMtrl::IsTextureReady()
{
    if (!m_pTexture)
        return TRUE;
    return m_pTexture->m_runtime.IsLoaded();   // 0xB875E0
}

// 0xBF9090
int CPrimMtrl::LoadTexture()
{
    if (m_data.texture.path.empty())
        return 1;

    LString strPath;
    if (!m_data.texture.bAbsolutePath)
    {
        // The material set's directory (with its trailing '\'), then the texture name.
        reinterpret_cast<CPrimMtrlSet*>(m_field08)->GetDirectory(strPath);   // 0xBC4A60
        strPath.append(m_data.texture.path, 0, LString::npos);
    }
    else
    {
        strPath.assign(m_data.texture.path, 0, LString::npos);
    }

    m_pTexture = NULL;
    BYTE byLoadContext;   // the original's empty constructor (0xBC49B0) leaves it unset
    CPrim* pTexture = NULL;
    const int bAcquired = g_GlobalObj.GetResourceManager()->AcquirePrimitive(4, strPath, &byLoadContext, &pTexture);
    m_pTexture = static_cast<CPrimTexture*>(pTexture);
    return (bAcquired && m_pTexture) ? 1 : 0;
}
