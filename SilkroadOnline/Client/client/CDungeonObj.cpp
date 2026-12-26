#include "CDungeonObj.h"

#include <string>                            // std::vector element for the cell grid
#include "BSLib/BSDebug.h"                   // BSAssertDialog
#include "GFXFileManager/JArchiveFm.h"       // CJArchiveFm: the ported buffered reader
#include "GFXFileManager/GFXFileManager.h"   // IFileManager (Seek)
#include "JmxvFileHeader.h"                  // ReadJmxvFileHeader: the shared header check

static const char* const s_szFile =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\DungeonObj.cpp";


// The bbox sentinels the constructor writes (flt_E1B85C / flt_E1B858 = +/-9.9999997e37).
static const float kBoundsMax =  9.9999997e37f;

// -------------------------------------------------------------------------------------------------
// IDungeonObj: abstract base, vptr only. The destructor body (0xC20310) merely restores the vptr.
// -------------------------------------------------------------------------------------------------
IDungeonObj::~IDungeonObj()
{
}

// -------------------------------------------------------------------------------------------------
// Construction / destruction
// -------------------------------------------------------------------------------------------------
CDungeonObj::CDungeonObj()
{
    m_field04 = 0;

    m_bounds.vMin[0] =  kBoundsMax; m_bounds.vMin[1] =  kBoundsMax; m_bounds.vMin[2] =  kBoundsMax;
    m_bounds.vMax[0] = -kBoundsMax; m_bounds.vMax[1] = -kBoundsMax; m_bounds.vMax[2] = -kBoundsMax;

    // m_unk54 / m_unk74 / m_unk94 are left uninitialised, exactly as the original.

    m_ambient[0] = 0.6f; m_ambient[1] = 0.6f; m_ambient[2] = 0.6f; m_ambient[3] = 1.0f;
    m_vec84[0] = 0.0f; m_vec84[1] = 0.0f; m_vec84[2] = 0.0f; m_vec84[3] = 0.0f;
    m_vec98[0] = 0.0f; m_vec98[1] = 0.0f; m_vec98[2] = -1.0f;

    // ObjGeneralInfo's own constructor set packedType to 0x2FFFF; the dungeon object overrides it.
    m_generalInfo.packedType = 0x4FFFF;

    m_curBlockIndex = -1;
    m_curBlock = NULL;
    m_activeCount = 0;
    m_word178 = 0;
    m_pad17A = 0;

    ZeroMemory(&m_light, sizeof(m_light));
    m_light.Type = D3DLIGHT_DIRECTIONAL;
    m_light.Diffuse.r  = m_light.Diffuse.g  = m_light.Diffuse.b  = m_light.Diffuse.a  = 0.8f;
    m_light.Specular.r = m_light.Specular.g = m_light.Specular.b = m_light.Specular.a = 0.7f;
    m_light.Ambient.r  = m_light.Ambient.g  = m_light.Ambient.b  = m_light.Ambient.a  = 0.4f;
    m_light.Direction.x = -1.0f; m_light.Direction.y = -1.0f; m_light.Direction.z = -1.0f;

    // m_blocks / m_flaggedBlockIndices / m_activeBlocks / m_stringListA / m_stringListB / m_cellGrid
    // default-construct empty.
}

CDungeonObj::~CDungeonObj()
{
    ClearBlocks();
    // m_stringListB, m_stringListA, m_cellGrid, m_generalInfo, m_activeBlocks (empty),
    // m_flaggedBlockIndices and m_blocks (empty) destruct through their own member destructors.
}

// -------------------------------------------------------------------------------------------------
// Block lifetime
// -------------------------------------------------------------------------------------------------
void CDungeonObj::ClearBlocks()
{
    m_curBlock = NULL;
    m_activeCount = 0;

    for (LVector<CRTDunBlock*>::Type::iterator it = m_blocks.begin(); it != m_blocks.end(); ++it)
    {
        CRTDunBlock* b = *it;
        // The block destroyed and its item returned to the pool (CheckFree, the virtual destructor,
        // poison + free-list push).
        g_dunBlockPool.Delete(b);
    }

    m_blocks.clear();
    m_activeBlocks.clear();
    // quirk: m_flaggedBlockIndices is deliberately NOT cleared here (stale after a reload).
}

int CDungeonObj::InitializeGeneralInfo(const ObjGeneralInfo* src)
{
    ClearBlocks();
    m_generalInfo.packedType = src->packedType;
    m_generalInfo.name.assign(src->name, 0, LString::npos);
    m_generalInfo.fieldA = src->fieldA;
    m_generalInfo.fieldB = src->fieldB;
    return 1;
}

// -------------------------------------------------------------------------------------------------
// IDungeonObj overrides
// -------------------------------------------------------------------------------------------------
CRTDunBlock* CDungeonObj::GetBlock(unsigned idx)
{
    return idx < m_blocks.size() ? m_blocks[idx] : NULL;
}

CRTDunBlock* CDungeonObj::FindBlockByName(const LString& name)
{
    const char* pszWanted = name.c_str();
    const int   cchWanted = lstrlenA(pszWanted);

    for (LVector<CRTDunBlock*>::Type::iterator it = m_blocks.begin(); it != m_blocks.end(); ++it)
    {
        CRTDunBlock*   b = *it;
        const LString* pszName = b->GetName();
        const char*    psz = pszName->c_str();
        // Case-sensitive comparison on the user locale, as the original (CompareStringA == CSTR_EQUAL).
        if (CompareStringA(LOCALE_USER_DEFAULT, 0, psz, lstrlenA(psz), pszWanted, cchWanted) == CSTR_EQUAL)
            return b;
    }
    return NULL;
}

LVector<LString>::Type* CDungeonObj::GetStringListA()
{
    return &m_stringListA;
}

LVector<LString>::Type* CDungeonObj::GetStringListB()
{
    return &m_stringListB;
}

D3DLIGHT9* CDungeonObj::GetLight()
{
    return &m_light;
}

void CDungeonObj::SetDirectionalLight(const D3DLIGHT9* pLight)
{
    if (!pLight)
        BSAssertDialog(478, s_szFile, "pLight");
    if (pLight->Type != D3DLIGHT_DIRECTIONAL)
        BSAssertDialog(479, s_szFile, "pLight->Type == D3DLIGHT_DIRECTIONAL");

    // Only the three colours and the direction are copied; Type, Position, Range and the attenuation
    // terms are left as the constructor set them.
    m_light.Diffuse   = pLight->Diffuse;
    m_light.Specular  = pLight->Specular;
    m_light.Ambient   = pLight->Ambient;
    m_light.Direction = pLight->Direction;
}

// -------------------------------------------------------------------------------------------------
// LoadArchive (0xC24B90). Every seek is the original's inlined archive seek (Flush + IFileManager::
// Seek from the start); every value read is an inlined archive read.
// -------------------------------------------------------------------------------------------------
int CDungeonObj::LoadArchive(CJArchiveFm& ar, const SDunFileHeader* header)
{
    // --- bounds section ---
    ar.Flush();
    ar.m_pFileManager->Seek(ar.m_hFile, (LONG)header->offBounds, FILE_BEGIN);
    ar.ReadValue(m_word178);
    ar.ReadRaw(&m_bounds, sizeof(m_bounds));   // 24 bytes
    ar.ReadValue(m_field04);

    // --- block section ---
    ar.Flush();
    ar.m_pFileManager->Seek(ar.m_hFile, (LONG)header->offBlocks, FILE_BEGIN);
    int nBlocks = 0;
    ar.ReadValue(nBlocks);
    if (nBlocks > 0)
    {
        m_blocks.resize(nBlocks, NULL);
        m_activeBlocks.resize(nBlocks, NULL);

        int nFlagged = 0;
        for (int i = 0; i < nBlocks; ++i)
        {
            CRTDunBlock* b = g_dunBlockPool.New();   // 0xC20BF0, no null check (as original)
            b->m_pOwner = this;
            b->Load(&ar);
            m_blocks[i] = b;
            if (b->m_dwFlags & 1)
                ++nFlagged;
        }

        m_flaggedBlockIndices.resize(nFlagged, 0);
        int w = 0;
        for (int i = 0; i < nBlocks; ++i)
            if (m_blocks[i]->m_dwFlags & 1)
                m_flaggedBlockIndices[w++] = (DWORD)i;
    }

    // --- cell-grid section ---
    if (header->offGrid)
    {
        ar.Flush();
        ar.m_pFileManager->Seek(ar.m_hFile, (LONG)header->offGrid, FILE_BEGIN);

        // Reading order: the three leading dwords, then the cell count last.
        ar.ReadValue(m_cellGrid.m_adw00[1]);
        ar.ReadValue(m_cellGrid.m_adw00[2]);
        ar.ReadValue(m_cellGrid.m_adw00[3]);
        ar.ReadValue(m_cellGrid.m_adw00[0]);

        const DWORD nCells = m_cellGrid.m_adw00[0];
        for (DWORD k = 0; k < nCells; ++k)
        {
            DWORD key = 0;
            int   cnt = 0;
            ar.ReadValue(key);
            ar.ReadValue(cnt);

            std::vector<DWORD> indices;
            if (cnt > 0)
            {
                indices.resize(cnt);
                ar.ReadRaw(&indices[0], 4 * cnt);
            }
            m_cellGrid.m_mapCell.insert(std::make_pair(key, indices));
        }
    }

    // --- string-list section ---
    if (header->offStrings)
    {
        ar.Flush();
        ar.m_pFileManager->Seek(ar.m_hFile, (LONG)header->offStrings, FILE_BEGIN);

        int cnt1 = 0;
        ar.ReadValue(cnt1);
        if (cnt1 > 0)
        {
            m_stringListA.resize(cnt1);
            for (int i = 0; i < cnt1; ++i)
                ar.ReadString(m_stringListA[i]);
        }

        int cnt2 = 0;
        ar.ReadValue(cnt2);
        if (cnt2 > 0)
        {
            // The list takes cnt2 strings (the original resizes it to cnt1, still live in ebx,
            // while the read loop runs cnt2 times).
            m_stringListB.resize(cnt2);
            for (int i = 0; i < cnt2; ++i)
                ar.ReadString(m_stringListB[i]);
        }
    }

    return 1;
}

// 0xC209A0 (a loader-local free function of DungeonObj.cpp; the shared steps are ReadJmxvFileHeader):
// the .dof header, "DOF " version "0101".
BOOL ReadAndValidateDofHeader(CJArchiveFm& ar, SDunFileHeader& header)
{
    static const SJmxvHeaderCheck s_check =
    {
        0x444F4620, 0x30313031,     // "DOF ", "0101"
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\DungeonObj.cpp",
        495, "\"%s\", Dof File Error.",
        503, "\"%s\", Dof File Error.",
        // "\"%s\", File Version Error. [current version: %d - data file version: %d]" (CP949)
        509, "\"%s\", File Version Error. [\xC7\xF6\xC0\xE7 \xB9\xF6\xC0\xFC: %d - Data \xC8\xAD\xC0\xCF \xB9\xF6\xC0\xFC: %d]",
    };
    return ReadJmxvFileHeader(ar, header, s_check);
}

// -------------------------------------------------------------------------------------------------
// SaveLayerLists (0xC21ED0): the writing counterpart of the layer lists of LoadArchive. Every value
// written is the original's inlined archive write.
// -------------------------------------------------------------------------------------------------
int CDungeonObj::SaveLayerLists(CJArchiveFm& ar, SDunFileHeader* header)
{
    ar.Flush();
    header->offLayerLists = ar.m_pFileManager->Seek(ar.m_hFile, 0, FILE_CURRENT);

    ar.WriteValue((int)m_blocks.size());
    for (LVector<CRTDunBlock*>::Type::iterator itBlock = m_blocks.begin(); itBlock != m_blocks.end(); ++itBlock)
    {
        const LVector<DWORD>::Type& layer = (*itBlock)->m_aLayers[2];
        ar.WriteValue((int)layer.size());
        for (LVector<DWORD>::Type::const_iterator itObject = layer.begin(); itObject != layer.end(); ++itObject)
            ar.WriteValue(*itObject);
    }
    return 1;
}
