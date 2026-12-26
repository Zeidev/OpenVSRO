#include "CResObject.h"
#include "PrimGroup.h"
#include "PrimAniGroup.h"                  // PrimAniGroup / g_poolPrimAniGroup
#include "CVBStatic.h"
#include "CIBStatic.h"
#include "CGlobalObj.h"                    // g_GlobalObj (0x01112FB0): the resource manager, the program type
#include "ResourceMgr.h"                   // CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef
#include "SResFileHeader.h"                // the .bsr section offsets
#include "CPrimMesh.h"
#include "CPrimBranch.h"
#include "CPrimMtrlSet.h"
#include "CPrimAnimation.h"
#include "CModPalette.h"
#include "CRTBranch.h"                     // the skeleton branch the mesh pass binds to
#include "MtlMeshDataBatch.h"               // the per-material batches of the render-buffer build
#include "MeshDataBlock.h"
#include "FaceDataBlock.h"
#include "CPrimTexture.h"                  // a lightmap range's texture
#include <d3d9.h>                          // D3DFVF_*
#include "BSLib/BSDebug.h"                 // BSAssertDialog (0x49E490)
#include "EngineCommon/MemPool.h"          // CMemPool<tag,T,count,flag>
#include "GFXFileManager/FileManager.h"    // IFileManager (Seek slot 38, GetFileName slot 34)
#include "GFXFileManager/JArchiveFm.h"     // CJArchiveFm
#include <string.h>                        // strlen / memset / memcpy
#include <stdlib.h>                        // _mbstrlen

// The pools of the resource object's owned parts (static initialisers 0xD79290 / 0xD79390).
CMemPool<0x5330303035370000ui64, PrimGroup,   1000, 1> g_poolPrimGroup;    // 0x1113370 "S00057"
CMemPool<0x5330303036310000ui64, CModPalette, 1000, 1> g_poolModPalette;   // 0x11134D0 "S00061"

// The render buffer pools (ReleaseRenderBuffers; the builders allocate from them).
CMemPool<0x5330303036300000ui64, CVBStatic,                 1000, 1> g_poolVBStatic;       // 0x1113478 "S00060"
CMemPool<0x5330303036330000ui64, CIBStatic<unsigned short>, 1000, 1> g_poolIBStaticWord;   // 0x1113580 "S00063"

// The opaque-mesh gate of LoadMesh (a cloth mesh counts as static only while it is 0). 0x0111314C is
// g_GlobalObj+0x19C, the same DWORD CRTGeometry reads as the dynamic batch switch (1 by default): a
// separate copy left cloth meshes batched but never bound, so their MeshBlocks stayed empty.
DWORD& g_dwClothMeshAsSkinned = g_GlobalObj.m_dw19C;   // 0x0111314C
// The animation type version of section 3.
DWORD g_dwAnimationTypeVersion = 0;    // 0x01113310

// Segment tests of the meshes (IntersectSegment): the AABB test SCompoundBounds::IntersectsSegment (0x9FC580),
// the triangle walks CPrimMesh::FindSegmentHit44 / 52.
#include "CCompoundObj.h"   // SCompoundBounds

namespace
{
    const char* const kResObjectCpp =
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ResObject.cpp";

    // Seek the archive to a section of the .bsr file (the flush-and-seek every section read starts with).
    void SeekSection(CJArchiveFm& ar, DWORD dwOffset)
    {
        ar.Flush();
        ar.m_pFileManager->Seek(ar.m_hFile, (LONG)dwOffset, FILE_BEGIN);
    }

    // The current file position (the flush-and-tell every section write starts with).
    DWORD TellSection(CJArchiveFm& ar)
    {
        ar.Flush();
        return ar.m_pFileManager->Seek(ar.m_hFile, 0, FILE_CURRENT);
    }

    // A name as the .bsr sections store it: its multibyte character count, then its bytes.
    void WriteArchiveName(CJArchiveFm& ar, const LString& str)
    {
        const char* psz = str.c_str();
        UINT nLength = (UINT)_mbstrlen(psz);
        ar.WriteRaw(&nLength, sizeof(nLength));
        ar.Write(psz, nLength);
    }

    // The .bsr header's section indices (SResFileHeader::adwSectionOffset).
    enum
    {
        SECTION_MATERIALS   = 0,
        SECTION_MESHES      = 1,
        SECTION_SKELETON    = 2,
        SECTION_ANIMATIONS  = 3,
        SECTION_MESHGROUPS  = 4,
        SECTION_ANIMGROUPS  = 5,
        SECTION_PALETTE     = 6,
        SECTION_GENERAL     = 7,
        FIELD_FILEFLAGS     = 8,
        FIELD_FILEVERSION   = 9
    };
}

// ==================================================================================================
// Lifecycle
// ==================================================================================================

// 0xBE6210. The containers, strings and the general info construct themselves; this body sets the
// empty bounds, the identity matrix, the defaults and creates the palette (its context is this object).
CResObject::CResObject()
    : m_dwFileFlags(0), m_dwFileVersion(0),
      m_dwRenderPasses(0), m_dwMeshKinds(0), m_pVertexBuffer(0), m_pLightmapIndexBuffer(0),
      m_pLightmapVertexBuffer(0), m_pSkeleton(0), m_nCacheRefCount(0),
      m_bSkinnedPass(0), m_bHasLocalMatrix(0), m_pBoundSkeleton(0), m_bHasClothMesh(0), m_bHasSkinnedMesh(0),
      m_nCurMaterialSet(0), m_bHasSerializedMesh(1)
{
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        m_apIndexBuffer[i]  = 0;
        m_apMaterialSets[i] = 0;
    }
    m_vBoundMin  = D3DXVECTOR3( 9.9999997e37f,  9.9999997e37f,  9.9999997e37f);
    m_vBoundMax  = D3DXVECTOR3(-9.9999997e37f, -9.9999997e37f, -9.9999997e37f);
    m_vBoundMin2 = m_vBoundMin;
    m_vBoundMax2 = m_vBoundMax;
    D3DXMatrixIdentity(&m_matLocal);

    m_pPalette = g_poolModPalette.New();
    // The palette's context is the owning resource object (it reads m_dwFileVersion).
    m_pPalette->m_pContext = this;
    m_generalInfo.packedType = 0x2FFFF;
}

// 0xBE5D70. Clear, return the palette to its pool; the members destroy themselves.
CResObject::~CResObject()
{
    CResObject::Clear();
    g_poolModPalette.Delete(m_pPalette);
    m_pPalette = 0;
    m_dwFileFlags = (DWORD)-1;
}

// ==================================================================================================
// Virtual slots
// ==================================================================================================

// slot 1 (0xBE6000)
int CResObject::GetPackedType()
{
    return (int)m_generalInfo.packedType;
}

// slot 2 (0xBE6010)
const ObjGeneralInfo* CResObject::GetGeneralInfo()
{
    return &m_generalInfo;
}

// slot 3 (0xBE6020)
const SAttachmentInfo* CResObject::GetAttachmentInfo()
{
    return 0;
}

// slot 4 (0xBD3BF0)
void CResObject::ResetAnimations()
{
    PrimitiveVector& vecAnimations = m_avecPrimitives[PRIMLIST_ANIMATION];
    for (PrimitiveVector::iterator it = vecAnimations.begin(); it != vecAnimations.end(); ++it)
        static_cast<CPrimAnimation*>(*it)->IsResourceReady();
}

// slot 5 (0xBD8C20)
int CResObject::SetGeneralInfo(const ObjGeneralInfo* pInfo)
{
    m_generalInfo.packedType = pInfo->packedType;
    m_generalInfo.name.assign(pInfo->name, 0, LString::npos);
    m_generalInfo.fieldA = pInfo->fieldA;
    m_generalInfo.fieldB = pInfo->fieldB;
    return 1;
}

// slot 6 (0xBE3F20)
void CResObject::Clear()
{
    m_bSectionsRead = 0;
    ReleaseSkeleton();
    ReleaseMaterialSets();
    ClearMeshes();
    ClearAnimations();
    ReleaseRenderBuffers(0);
}

// slot 7 (0xBE41D0). Section order: general (path, bounds, matrix), materials, meshes, animations,
// skeleton, mesh groups, animation groups, palette; finally the file name becomes the cache key.
int CResObject::ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet)
{
    CJArchiveFm& ar = *pAr;
    const DWORD* adwSection = pHeader->adwSectionOffset;
    LString strGroup("default");
    LString strName;
    BOOL bResult = TRUE;

    m_dwFileFlags   = adwSection[FIELD_FILEFLAGS];
    m_dwFileVersion = adwSection[FIELD_FILEVERSION];

    SeekSection(ar, adwSection[SECTION_GENERAL]);
    ar.ReadString(m_strPath);
    m_bSectionsRead = 1;
    ar.ReadRaw(&m_vBoundMin, 2 * sizeof(D3DXVECTOR3));
    ar.ReadRaw(&m_vBoundMin2, 2 * sizeof(D3DXVECTOR3));
    ar.ReadValue(m_bHasLocalMatrix);
    if (m_bHasLocalMatrix)
        ar.ReadRaw(&m_matLocal, sizeof(m_matLocal));

    unsigned int nMaterialSet = pnMaterialSet ? (unsigned int)*pnMaterialSet : 0;

    // Materials: the named material sets; the selected one is acquired now.
    SeekSection(ar, adwSection[SECTION_MATERIALS]);
    int nSets = 0;
    ar.ReadValue(nSets);
    for (int i = 0; i < nSets; ++i)
    {
        int nSet = 0;
        ar.ReadValue(nSet);
        ar.ReadString(m_astrMaterialSetNames[nSet]);
    }
    if (m_astrMaterialSetNames[nMaterialSet].size() && !LoadMaterialSet(nMaterialSet, FALSE))
        bResult = FALSE;

    // Meshes.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_MESHES]);
        int nMeshes = 0;
        ar.ReadValue(nMeshes);
        m_bHasClothMesh = 0;
        m_bHasSkinnedMesh = 0;
        m_bHasSerializedMesh = 0;
        for (int i = 0; i < nMeshes && bResult; ++i)
        {
            ar.ReadString(strName);
            CPrimMesh* pMesh = LoadMesh(strGroup, strName, FALSE);
            // CPrim slot 4 reads the primitive's payload (bit0 of the file flags: keep the data).
            if (!pMesh || !pMesh->ReadFromArchive(&ar, m_dwFileFlags & 1))
                bResult = FALSE;
            else if (pMesh->m_serializedFlag)
                m_bHasSerializedMesh = 1;
        }
    }

    // Animations.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_ANIMATIONS]);
        if (!ReadAnimations(&ar))
            bResult = FALSE;
    }

    // Skeleton.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_SKELETON]);
        BOOL bHasSkeleton = 0;
        ar.ReadValue(bHasSkeleton);
        if (bHasSkeleton)
        {
            ar.ReadString(strName);
            if (!LoadSkeleton(strName) || !m_pSkeleton->ReadFromArchive(&ar, FALSE))
                bResult = FALSE;
        }
    }

    // Mesh groups: a name and the indices of its meshes.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_MESHGROUPS]);
        int nGroups = 0;
        ar.ReadValue(nGroups);
        if (m_vecMeshGroups.size() != 0
            && !BSAssertDialog(1901, kResObjectCpp, "m_PrimMeshGroups.size() == 0"))
            __debugbreak();
        if (nGroups > 0)
        {
            m_vecMeshGroups.resize(nGroups, 0);
            for (int i = 0; i < nGroups; ++i)
            {
                PrimGroup* pGroup = g_poolPrimGroup.New();
                ar.ReadString(pGroup->strName);
                int nMeshes = 0;
                ar.ReadValue(nMeshes);
                m_vecMeshGroups[i] = pGroup;
                m_hashMeshGroups[pGroup->strName] = pGroup;
                if (nMeshes > 0)
                {
                    pGroup->vecMeshes.resize(nMeshes, 0);
                    for (int j = 0; j < nMeshes; ++j)
                    {
                        unsigned int nMesh = 0;
                        ar.ReadValue(nMesh);
                        pGroup->vecMeshes[j] =
                            static_cast<CPrimMesh*>(m_avecPrimitives[PRIMLIST_MESH][nMesh]);
                    }
                }
            }
        }
    }

    // Animation groups.
    if (bResult)
    {
        SeekSection(ar, adwSection[SECTION_ANIMGROUPS]);
        if (!ReadAnimationGroups(&ar))
            bResult = FALSE;
    }

    if (!bResult)
    {
        Clear();
        return 0;
    }

    // Palette, then the file name as the cache key.
    SeekSection(ar, adwSection[SECTION_PALETTE]);
    m_pPalette->ReadFromArchive(&ar);
    char szFileName[1024];
    ar.m_pFileManager->GetFileName(ar.m_hFile, szFileName, sizeof(szFileName));
    m_strCacheKey.assign(szFileName, strlen(szFileName));
    return 1;
}

// slot 9 (0xBD2DA0). A non-mesh primitive also leaves the palette; the primitive is released and its
// first occurrence erased from its list.
void CResObject::RemovePrimitive(short nKind, int /*nKey*/, CPrim* pPrimitive)
{
    int nList = (nKind != KIND_MESH) ? PRIMLIST_ANIMATION : PRIMLIST_MESH;
    if (nList == PRIMLIST_ANIMATION && m_pPalette)
    {
        m_pPalette->RemoveDataSet(static_cast<CPrimAnimation*>(pPrimitive)->m_animation.m_strName);
    }
    g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(pPrimitive);

    PrimitiveVector& vecList = m_avecPrimitives[nList];
    for (PrimitiveVector::iterator it = vecList.begin(); it != vecList.end(); ++it)
    {
        if (*it == pPrimitive)
        {
            vecList.erase(it);
            return;
        }
    }
}

// ==================================================================================================
// Material sets
// ==================================================================================================

// 0xBC7F90
int CResObject::FindMaterialIndex(int nSet, const char* pszMaterial)
{
    if (!m_apMaterialSets[nSet])
        return -1;
    return m_apMaterialSets[nSet]->FindMaterialIndex(pszMaterial);
}

// 0xBD04E0
BOOL CResObject::LoadMaterialSet(unsigned int nSet, BOOL bReload)
{
    if (bReload)
        ReleaseMaterialSet(nSet);
    if (!m_astrMaterialSetNames[nSet].size())
        return FALSE;
    if (m_apMaterialSets[nSet])
        return TRUE;

    BYTE byLoadContext;
    CPrim* pSet = 0;
    int nResult = g_GlobalObj.GetResourceManager()->AcquirePrimitive(0, m_astrMaterialSetNames[nSet],
                                                                     &byLoadContext, &pSet);
    m_apMaterialSets[nSet] = static_cast<CPrimMtrlSet*>(pSet);
    m_nCurMaterialSet = nSet;
    return nResult && m_apMaterialSets[nSet];
}

// 0xBCB2D0
void CResObject::ReleaseMaterialSet(unsigned int nSet)
{
    if (!g_GlobalObj.GetProgramType()
        && !BSAssertDialog(271, kResObjectCpp, "GLOBALOBJEG.GetProgramType() != PROGRAM_CLIENT"))
        __debugbreak();
    if (nSet > 4
        && !BSAssertDialog(272, kResObjectCpp, "(iMtrlSet >= 0) && (iMtrlSet < MATERIALSET_MAXCOUNTMAX)"))
        __debugbreak();
    if (m_apMaterialSets[nSet])
    {
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_apMaterialSets[nSet]);
        m_apMaterialSets[nSet] = 0;
    }
    m_nCurMaterialSet = 0;
}

// 0xBCB370
void CResObject::ReleaseMaterialSets()
{
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        if (m_apMaterialSets[i])
        {
            g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_apMaterialSets[i]);
            m_apMaterialSets[i] = 0;
        }
    }
}

// ==================================================================================================
// Primitives / meshes
// ==================================================================================================

// 0xBCB1A0
int CResObject::FindPrimitiveIndex(int nList, CPrim* pPrimitive)
{
    const PrimitiveVector& vecList = m_avecPrimitives[nList];
    for (unsigned int i = 0; (int)i < (int)vecList.size(); ++i)
    {
        if (vecList[i] == pPrimitive)
            return (int)i;
    }
    return -1;
}

// 0xBE3FB0. The current material set must be loaded; the mesh's material is looked up by name
// (asserting when absent), the mesh appended and the cloth / skin / format flags gathered.
CPrimMesh* CResObject::LoadMesh(const LString& strGroup, const LString& strMesh, BOOL bAddToGroup)
{
    if (!m_apMaterialSets[m_nCurMaterialSet])
    {
        if (!BSAssertDialog(735, kResObjectCpp, "Material"))
            __debugbreak();
        return 0;
    }

    BYTE byLoadContext;
    CPrim* pPrim = 0;
    if (!g_GlobalObj.GetResourceManager()->AcquirePrimitive(1, strMesh, &byLoadContext, &pPrim) || !pPrim)
        return 0;
    CPrimMesh* pMesh = static_cast<CPrimMesh*>(pPrim);

    int nMaterial = FindMaterialIndex(m_nCurMaterialSet, pMesh->m_str2.c_str());
    if (nMaterial == -1)
    {
        LString strFile;
        pMesh->GetFileName(strFile);
        if (!BSAssertDialog(776, kResObjectCpp, "Mesh [%s(%s)]", strFile.c_str(), pMesh->m_str2.c_str()))
            __debugbreak();
    }
    pMesh->m_nMaterialIndex = nMaterial;
    m_avecPrimitives[PRIMLIST_MESH].push_back(pMesh);

    if (pMesh->HasClothData())
        m_bHasClothMesh = 1;
    if (pMesh->HasSkinWeights())
        m_bHasSkinnedMesh = 1;
    if (bAddToGroup)
        AssignMeshToGroup(1, strGroup, pMesh);
    if (pMesh->HasSkinWeights())
        m_bHasSkinnedMesh = 1;

    if (pMesh->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP)
        m_dwMeshKinds |= PASS_LIGHTMAP;
    else if (!g_dwClothMeshAsSkinned || !pMesh->HasClothData())
        m_dwMeshKinds |= PASS_MESH;
    return pMesh;
}

// 0xBE04B0. Release every mesh, return every mesh group to its pool, empty the group map.
BOOL CResObject::ClearMeshes()
{
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(*it);
    vecMeshes.erase(vecMeshes.begin(), vecMeshes.end());

    for (MeshGroupVector::iterator it = m_vecMeshGroups.begin(); it != m_vecMeshGroups.end(); ++it)
        g_poolPrimGroup.Delete(*it);
    m_vecMeshGroups.erase(m_vecMeshGroups.begin(), m_vecMeshGroups.end());
    m_hashMeshGroups.clear();
    return TRUE;
}

// 0xBD0460. Line 1453 asserts the skeleton slot is empty.
BOOL CResObject::LoadSkeleton(const LString& strSkeleton)
{
    if (m_pSkeleton)
    {
        // "ÀÌ¹Ì SkeletonÀÌ ..." (CP949: the skeleton is already set)
        if (!BSAssertDialog(1453, kResObjectCpp,
                "ÀÌ¹Ì SkeletonÀÌ ¼¼ÆÃµÇ¾îÀÖ½À´Ï´Ù."))
            __debugbreak();
        return FALSE;
    }
    BYTE byLoadContext;
    CPrim* pPrim = 0;
    int nResult = g_GlobalObj.GetResourceManager()->AcquirePrimitive(2, strSkeleton, &byLoadContext, &pPrim);
    m_pSkeleton = static_cast<CPrimBranch*>(pPrim);
    return nResult && m_pSkeleton;
}

// 0xBCB290
void CResObject::ReleaseSkeleton()
{
    if (m_pSkeleton)
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_pSkeleton);
    m_pSkeleton = 0;
}

// ==================================================================================================
// Mesh groups
// ==================================================================================================

// 0xBD2AD0
PrimGroup* CResObject::FindMeshGroupByMesh(CPrimMesh* pMesh)
{
    for (MeshGroupVector::iterator it = m_vecMeshGroups.begin(); it != m_vecMeshGroups.end(); ++it)
    {
        LVector<CPrimMesh*>::Type& vecMeshes = (*it)->vecMeshes;
        for (LVector<CPrimMesh*>::Type::iterator m = vecMeshes.begin(); m != vecMeshes.end(); ++m)
        {
            if (*m == pMesh)
                return *it;
        }
    }
    return 0;
}

// 0xBD68E0
PrimAniGroup* CResObject::FindAnimGroup(const LString& strName)
{
    AnimGroupMap::iterator it = m_hashAnimGroups.find(strName);
    return it == m_hashAnimGroups.end() ? NULL : it->second;
}

// 0xBE2430
PrimGroup* CResObject::FindOrCreateMeshGroup(const LString& strName, BOOL bCreate)
{
    MeshGroupMap::iterator it = m_hashMeshGroups.find(strName);
    if (it != m_hashMeshGroups.end())
        return it->second;
    if (!bCreate)
        return 0;

    PrimGroup* pGroup = g_poolPrimGroup.New();
    pGroup->strName.assign(strName, 0, LString::npos);
    m_hashMeshGroups[strName] = pGroup;
    m_vecMeshGroups.push_back(pGroup);
    return pGroup;
}

// 0xBE3F60. A mesh already grouped elsewhere leaves that group (the group is removed when it would
// become empty), then joins strGroup.
PrimGroup* CResObject::AssignMeshToGroup(int /*nKind*/, const LString& strGroup, CPrimMesh* pMesh)
{
    PrimGroup* pOld = FindMeshGroupByMesh(pMesh);
    if (pOld)
    {
        // 0xBC6130: erase the first occurrence; a group left empty is removed.
        LVector<CPrimMesh*>::Type& vecOld = pOld->vecMeshes;
        for (LVector<CPrimMesh*>::Type::iterator it = vecOld.begin(); it != vecOld.end(); ++it)
        {
            if (*it == pMesh)
            {
                vecOld.erase(it);
                break;
            }
        }
        if (vecOld.empty())
            RemoveMeshGroup(pOld->strName, FALSE);
    }
    PrimGroup* pGroup = FindOrCreateMeshGroup(strGroup, TRUE);
    pGroup->AddPrimitive(pMesh);
    return pGroup;
}

// ==================================================================================================
// Render data
// ==================================================================================================

// 0xBCB4F0
BOOL CResObject::HasResourceRenderEntries() const
{
    return m_pPalette->m_named.size() + m_pPalette->m_geometrySets.size() > 0;
}

// ==================================================================================================
// Mesh groups / mesh flags
// ==================================================================================================

// 0xBD8C60. The group leaves the map and the list; with bReleaseMeshes 1 its meshes are removed from
// the object (slot 9) as well; the group returns to its pool.
void CResObject::RemoveMeshGroup(const LString& strName, BOOL bReleaseMeshes)
{
    MeshGroupMap::iterator itMap = m_hashMeshGroups.find(strName);
    if (itMap == m_hashMeshGroups.end())
        return;
    PrimGroup* pGroup = itMap->second;
    m_hashMeshGroups.erase(itMap);

    for (MeshGroupVector::iterator it = m_vecMeshGroups.begin(); it != m_vecMeshGroups.end(); ++it)
    {
        if (*it == pGroup)
        {
            m_vecMeshGroups.erase(it);
            break;
        }
    }

    if (bReleaseMeshes == TRUE)
    {
        LVector<CPrimMesh*>::Type& vecMeshes = pGroup->vecMeshes;
        for (LVector<CPrimMesh*>::Type::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
        {
            CPrimMesh* pMesh = *it;
            RemovePrimitive(KIND_MESH, FindPrimitiveIndex(PRIMLIST_MESH, pMesh), pMesh);
        }
    }
    g_poolPrimGroup.Delete(pGroup);
}

// 0xBD3C50 (reached through the forwarder 0xC337F0)
BOOL CResObject::IntersectSegment(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit)
{
    BOOL found = FALSE;
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
    {
        CPrimMesh* pMesh = static_cast<CPrimMesh*>(*it);
        if (!pMesh->m_serializedFlag)
            continue;
        // Later meshes can only improve the hit between the start and the closest surface so far.
        const D3DXVECTOR3* pLimit = found ? &pHit->point : pEnd;
        if (!reinterpret_cast<const SCompoundBounds*>(&pMesh->m_boundMinX)->IntersectsSegment(pStart, pLimit))
            continue;
        SSegmentHit candidate;
        const int nResult = (pMesh->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP)
                                ? pMesh->FindSegmentHit52(pStart, pLimit, &candidate)
                                : pMesh->FindSegmentHit44(pStart, pLimit, &candidate);
        if (nResult == 1 && (!found || candidate.distance < pHit->distance))
        {
            *pHit = candidate;
            found = TRUE;
        }
    }
    return found;
}

// 0xBD2CD0
void CResObject::UpdateMeshKinds()
{
    m_dwMeshKinds = 0;
    const BOOL bClothAsSkinned = g_dwClothMeshAsSkinned;   // read once
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
    {
        CPrimMesh* pMesh = static_cast<CPrimMesh*>(*it);
        if (pMesh->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP)
            m_dwMeshKinds |= PASS_LIGHTMAP;
        else if (!bClothAsSkinned || !pMesh->HasClothData())
            m_dwMeshKinds |= PASS_MESH;
    }
}

// 0xBD3130
void CResObject::UpdateMeshFlags()
{
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
    {
        if (!static_cast<CPrimMesh*>(*it)->m_serializedFlag)
        {
            m_dwFileFlags |= 1;
            return;
        }
    }
    m_dwFileFlags &= ~1u;
}

// 0xBD2E70
BOOL CResObject::HasWeightedGeometry(int nWhich)
{
    if (nWhich == 0)
    {
        PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
        for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
        {
            if (static_cast<CPrimMesh*>(*it)->HasClothData())
                return TRUE;
        }
        return FALSE;
    }
    if (nWhich == 1 && m_pSkeleton)
        return m_pSkeleton->HasVertexAndIndexData();
    return FALSE;
}

// ==================================================================================================
// Animations
// ==================================================================================================

// 0xBDEB50
int CResObject::FindOrAddAnimation(const LString& strName, BOOL bReuse)
{
    BYTE byLoadContext;     // the original's empty constructor (0xBC49B0) leaves it unset
    CPrim* pPrim = 0;
    if (!g_GlobalObj.GetResourceManager()->AcquirePrimitive(3, strName, &byLoadContext, &pPrim) || !pPrim)
        return -1;

    PrimitiveVector& vecAnimations = m_avecPrimitives[PRIMLIST_ANIMATION];
    if (bReuse)
    {
        // Not in the original (fix): a reused animation gives back the extra reference AcquirePrimitive just took (the
        // original kept it, so the primitive could never be freed).
        for (unsigned int i = 0; i < vecAnimations.size(); ++i)
        {
            if (vecAnimations[i] == pPrim)
            {
                g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(pPrim);
                return (int)i;
            }
        }
    }
    int nIndex = (int)vecAnimations.size();
    vecAnimations.push_back(pPrim);
    return nIndex;
}

// 0xBDECF0. Lines 1565 / 1573: a different animation type version, user-defined animation types.
BOOL CResObject::ReadAnimations(CJArchiveFm* pAr)
{
    CJArchiveFm& ar = *pAr;
    DWORD dwVersion = 0;
    ar.ReadValue(dwVersion);
    if (dwVersion != g_dwAnimationTypeVersion)
    {
        // "The animation type version differs. (Tool Version : %d , Data File Version : %d) Stopping."
        if (!BSAssertDialog(1565, kResObjectCpp,
                "Animation Type\xC0\xC7 Version\xC0\xCC \xB4\xD9\xB8\xA5\xB4\xCF\xB4\xD9.\r\n"
                "( Tool Version : %d , Data File Version : %d )\r\n\xC1\xDF\xC1\xF6\xC7\xD5\xB4\xCF\xB4\xD9.",
                g_dwAnimationTypeVersion, dwVersion))
            __debugbreak();
        return FALSE;
    }

    int nUserDefined = 0;
    ar.ReadValue(nUserDefined);
    if (nUserDefined)
    {
        // "User-defined animation types were used. Please ask. Stopping."
        if (!BSAssertDialog(1573, kResObjectCpp,
                "User Define Animation Type\xC0\xBB \xBB\xE7\xBF\xEB \xC7\xCF\xBF\xB4\xBD\xC0\xB4\xCF\xB4\xD9.\r\n"
                "\xB9\xAE\xC0\xC7 \xB9\xD9\xB6\xF8\xB4\xCF\xB4\xD9.\r\n\xC3\xB3\xB8\xAE\xB8\xA6 \xC1\xDF\xC1\xF6\xC7\xD5\xB4\xCF\xB4\xD9."))
            __debugbreak();
        return FALSE;
    }

    int nAnimations = 0;
    ar.ReadValue(nAnimations);
    LString strName;
    for (int i = 0; i < nAnimations; ++i)
    {
        ar.ReadString(strName);
        int nIndex = FindOrAddAnimation(strName, FALSE);
        if (nIndex == -1)
            return FALSE;
        CPrimAnimation* pAnimation = static_cast<CPrimAnimation*>(m_avecPrimitives[PRIMLIST_ANIMATION][nIndex]);
        if (!pAnimation->ReadFromArchive(pAr))
            return FALSE;
    }
    return TRUE;
}

// 0xBCE2E0
BOOL CResObject::WriteAnimations(CJArchiveFm* pAr)
{
    CJArchiveFm& ar = *pAr;
    PrimitiveVector& vecAnimations = m_avecPrimitives[PRIMLIST_ANIMATION];
    int nAnimations = (int)vecAnimations.size();
    ar.WriteValue(g_dwAnimationTypeVersion);
    ar.WriteValue((int)0);   // no user-defined animation types
    ar.WriteValue(nAnimations);
    for (int i = 0; i < nAnimations; ++i)
        static_cast<CPrimAnimation*>(vecAnimations[i])->WriteToArchive(pAr);
    return TRUE;
}

// 0xBE2700. Line 1680 asserts the group list is empty.
BOOL CResObject::ReadAnimationGroups(CJArchiveFm* pAr)
{
    CJArchiveFm& ar = *pAr;
    int nGroups = 0;
    ar.ReadValue(nGroups);
    if (m_vecAnimGroups.size() != 0
        && !BSAssertDialog(1680, kResObjectCpp, "m_PrimAniGroups.size() == 0"))
        __debugbreak();
    m_vecAnimGroups.resize(nGroups, 0);
    for (int i = 0; i < nGroups; ++i)
    {
        PrimAniGroup* pGroup = g_poolPrimAniGroup.New();
        ar.ReadString(pGroup->strName);
        m_hashAnimGroups[pGroup->strName] = pGroup;
        m_vecAnimGroups[i] = pGroup;
        pGroup->ReadAnimationTypes(pAr, m_avecPrimitives[PRIMLIST_ANIMATION]);
    }
    return TRUE;
}

// 0xBD2F80
BOOL CResObject::WriteAnimationGroups(CJArchiveFm* pAr)
{
    pAr->WriteValue((int)m_vecAnimGroups.size());
    for (AnimGroupVector::iterator it = m_vecAnimGroups.begin(); it != m_vecAnimGroups.end(); ++it)
    {
        WriteArchiveName(*pAr, (*it)->strName);
        (*it)->WriteAnimationTypes(pAr, m_avecPrimitives[PRIMLIST_ANIMATION]);
    }
    return TRUE;
}

// 0xBE1E40
BOOL CResObject::ClearAnimations()
{
    PrimitiveVector& vecAnimations = m_avecPrimitives[PRIMLIST_ANIMATION];
    for (PrimitiveVector::iterator it = vecAnimations.begin(); it != vecAnimations.end(); ++it)
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(*it);
    vecAnimations.erase(vecAnimations.begin(), vecAnimations.end());

    for (AnimGroupVector::iterator it = m_vecAnimGroups.begin(); it != m_vecAnimGroups.end(); ++it)
        g_poolPrimAniGroup.Delete(*it);
    m_vecAnimGroups.erase(m_vecAnimGroups.begin(), m_vecAnimGroups.end());
    m_hashAnimGroups.clear();
    return TRUE;
}

// ==================================================================================================
// Render buffers
// ==================================================================================================

// 0xBD2900
void CResObject::ReleaseRenderBuffers(unsigned int nWhich)
{
    if (nWhich <= 1 && m_pVertexBuffer)
    {
        g_poolVBStatic.Delete(m_pVertexBuffer);
        m_pVertexBuffer = 0;
    }
    if ((nWhich == 0 || nWhich == 2) && m_pLightmapVertexBuffer)
    {
        g_poolVBStatic.Delete(m_pLightmapVertexBuffer);
        m_pLightmapVertexBuffer = 0;
    }
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        if (m_apIndexBuffer[i])
        {
            g_poolIBStaticWord.Delete(m_apIndexBuffer[i]);
            m_apIndexBuffer[i] = 0;
        }
    }
    if (m_pLightmapIndexBuffer)
    {
        g_poolIBStaticWord.Delete(m_pLightmapIndexBuffer);
        m_pLightmapIndexBuffer = 0;
    }
}

// 0xBC7FF0
CPrimMtrl* CResObject::GetMaterial(int nSet, DWORD nIndex)
{
    if (!m_apMaterialSets[nSet])
        return NULL;
    return m_apMaterialSets[nSet]->GetMaterial(static_cast<int>(nIndex));
}

// 0xBC8050
int CResObject::GetMaterialCount(unsigned int nSet)
{
    if (nSet > 4 && !BSAssertDialog(2145, kResObjectCpp, "(iMtrlID >= 0) && (iMtrlID < MATERIALSET_MAXCOUNTMAX)"))
        __debugbreak();
    if (!m_apMaterialSets[nSet])
        return 0;
    return m_apMaterialSets[nSet]->GetMaterialCount();
}

// 0xBD34D0
void CResObject::BindSkeletonToClothMeshes(CRTBranch* pBranch, BOOL bReset)
{
    CPrimBranch* pSkeleton = pBranch ? pBranch->m_primitive : NULL;
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it)
    {
        CPrimMesh* pMesh = static_cast<CPrimMesh*>(*it);
        if (pMesh->HasClothData() && !(pMesh->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP))
            pMesh->BindSkeleton(pSkeleton, bReset);
    }
}

namespace
{
    // The three vertex-buffer fills (0xBD3590 / 0xBD37D0 / 0xBD39D0) differ only in the format, the
    // stride, the block vector and the buffer slot: count the vertices, create the buffer, then append
    // every block in batch order, recording each batch's and block's first vertex.
    template <class TElem>
    BOOL FillVertexBuffer(CVBStatic*& pBuffer, CResObject::MeshBatchVector& vecBatches, int nFvf,
                          BOOL bSoftware, typename LVector<TElem>::Type MeshDataBlock::* pVertices,
                          int nAssertLine)
    {
        int nVertices = 0;
        for (CResObject::MeshBatchVector::iterator it = vecBatches.begin(); it != vecBatches.end(); ++it)
            nVertices += (*it)->SumVertexCounts();
        if (!nVertices)
            return 0;

        pBuffer = g_poolVBStatic.New();
        if (!pBuffer->InitializeDescriptor(&nFvf, sizeof(TElem), &nVertices, bSoftware))
        {
            g_poolVBStatic.Delete(pBuffer);
            pBuffer = NULL;
            return 0;
        }

        int nBaseVertex = 0;
        if (!pBuffer->BeginWrite(nVertices) && !BSAssertDialog(nAssertLine, kResObjectCpp, "bOK"))
            __debugbreak();
        for (CResObject::MeshBatchVector::iterator it = vecBatches.begin(); it != vecBatches.end(); ++it)
        {
            MtlMeshDataBatch* pBatch = *it;
            pBatch->m_nBaseVertex = nBaseVertex;
            for (MtlMeshDataBatch::BlockVector::iterator bit = pBatch->m_vecBlocks.begin();
                 bit != pBatch->m_vecBlocks.end(); ++bit)
            {
                MeshDataBlock* pBlock = *bit;
                pBlock->m_nBaseVertex = nBaseVertex;
                const typename LVector<TElem>::Type& vecVertices = pBlock->*pVertices;
                // The original takes &vecVertices[0] unchecked (an empty block trips the checked iterator).
                pBuffer->Write(&vecVertices[0], sizeof(TElem) * vecVertices.size());
                nBaseVertex += pBlock->GetVertexCount();
            }
        }
        pBuffer->EndWrite();
        return 1;
    }

    const int kFvfSkinned  = D3DFVF_XYZB2 | D3DFVF_NORMAL | D3DFVF_TEX1 | D3DFVF_LASTBETA_UBYTE4;   // 0x1118
    const int kFvfMesh     = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1;                             // 0x112
    const int kFvfLightmap = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX2;                             // 0x212
}

// 0xBD3590
BOOL CResObject::CreateSkinnedVertexBuffer(MeshBatchVector& vecBatches)
{
    return FillVertexBuffer<MeshDataBlock::SkinnedVertex>(m_pVertexBuffer, vecBatches, kFvfSkinned,
                                                   g_GlobalObj.IsSoftwareSkinning(), &MeshDataBlock::m_vecSkinnedVertices, 3589);
}

// 0xBD37D0
BOOL CResObject::CreateMeshVertexBuffer(MeshBatchVector& vecBatches)
{
    return FillVertexBuffer<MeshDataBlock::MeshVertex>(m_pVertexBuffer, vecBatches, kFvfMesh,
                                                   g_GlobalObj.IsSoftwareSkinning(), &MeshDataBlock::m_vecMeshVertices, 3636);
}

// 0xBD39D0
BOOL CResObject::CreateLightmapVertexBuffer(MeshBatchVector& vecBatches)
{
    return FillVertexBuffer<MeshDataBlock::LightmapVertex>(m_pLightmapVertexBuffer, vecBatches, kFvfLightmap, 0,
                                                   &MeshDataBlock::m_vecLightmapVertices, 3688);
}

// 0xBE3940
BOOL CResObject::BuildMeshBatches(CRTBranch* pBranch, MeshBatchVector& vecBatches, BOOL bLod)
{
    int nMaterials = GetMaterialCount(m_nCurMaterialSet);
    vecBatches.resize(nMaterials, NULL);
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (int nMaterial = 0; nMaterial < nMaterials; ++nMaterial)
    {
        MtlMeshDataBatch* pBatch = g_poolMtlMeshDataBatch.New();
        vecBatches[nMaterial] = pBatch;

        int nMesh = 0;
        for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it, ++nMesh)
        {
            CPrimMesh* pMesh = static_cast<CPrimMesh*>(*it);
            if (pMesh->m_nMaterialIndex == nMaterial
                && !(pMesh->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP)
                && (!g_dwClothMeshAsSkinned || !pMesh->HasClothData()))
            {
                pBatch->AddMesh(pBranch, nMesh, pMesh,
                                pBranch ? MeshDataBlock::KIND_SKINNED : MeshDataBlock::KIND_MESH, bLod);
            }
        }
    }

    if (pBranch)
    {
        m_bSkinnedPass = 1;
        return CreateSkinnedVertexBuffer(vecBatches);
    }
    m_bSkinnedPass = 0;
    return CreateMeshVertexBuffer(vecBatches);
}

// 0xBE3BD0
BOOL CResObject::BuildLightmapBatches(MeshBatchVector& vecBatches, BOOL bLod)
{
    int nMaterials = GetMaterialCount(m_nCurMaterialSet);
    vecBatches.resize(nMaterials, NULL);
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    for (int nMaterial = 0; nMaterial < nMaterials; ++nMaterial)
    {
        MtlMeshDataBatch* pBatch = g_poolMtlMeshDataBatch.New();
        vecBatches[nMaterial] = pBatch;

        int nMesh = 0;
        for (PrimitiveVector::iterator it = vecMeshes.begin(); it != vecMeshes.end(); ++it, ++nMesh)
        {
            CPrimMesh* pMesh = static_cast<CPrimMesh*>(*it);
            if ((pMesh->m_dwVertexFlags & CPrimMesh::VERTEX_LIGHTMAP)
                && pMesh->m_nMaterialIndex == nMaterial
                && (!g_dwClothMeshAsSkinned || !pMesh->HasClothData()))
            {
                pBatch->AddMesh(NULL, nMesh, pMesh, MeshDataBlock::KIND_LIGHTMAP, bLod);
            }
        }
    }
    return CreateLightmapVertexBuffer(vecBatches);
}

// 0xBE7640
BOOL CResObject::BuildRenderBuffers(CRTBranch* pBranch, BOOL bForce)
{
    const DWORD dwClothAsSkinned = g_dwClothMeshAsSkinned;

    // A cloth mesh whose skinned / unskinned state no longer matches the last build forces a rebuild.
    if (m_bHasClothMesh)
    {
        BOOL bBuiltAsSkinned = (m_dwRenderPasses & PASS_CLOTH) != 0;
        if ((dwClothAsSkinned != 0) != (bBuiltAsSkinned != 0))
            bForce = 1;
    }
    if (bForce)
    {
        ReleaseRenderBuffers(0);
        m_pBoundSkeleton = NULL;
        m_dwRenderPasses = 0;
        for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
        {
            m_avecBatches[i].erase(m_avecBatches[i].begin(), m_avecBatches[i].end());
            m_avecLightmapBatches[i].erase(m_avecLightmapBatches[i].begin(), m_avecLightmapBatches[i].end());
        }
    }

    if (!GetMaterialCount(m_nCurMaterialSet))
        return 1;
    if (m_avecPrimitives[PRIMLIST_MESH].empty())
        return 1;

    if (dwClothAsSkinned)
        BindSkeletonToClothMeshes(pBranch, bForce);

    // Nothing to do while the buffers already match the skeleton (or exist at all, unskinned).
    if (m_bHasSkinnedMesh && pBranch)
    {
        if (pBranch->m_primitive == m_pBoundSkeleton || m_pVertexBuffer)
            return 1;
        m_pBoundSkeleton = pBranch->m_primitive;
    }
    else
    {
        m_pBoundSkeleton = NULL;
        if (m_pVertexBuffer || m_pLightmapVertexBuffer)
            return 1;
    }

    m_dwRenderPasses = 0;
    MeshBatchVector vecMeshBatches;
    MeshBatchVector vecLightmapBatches;
    WORD wClassification = GetClassification();
    BOOL bLod = wClassification < 2 || wClassification == 5;

    BOOL bOk = 1;
    BOOL bHaveMeshPass = 0;
    if (m_dwMeshKinds & PASS_MESH)
    {
        bOk = BuildMeshBatches(pBranch, vecMeshBatches, bLod);
        bHaveMeshPass = bOk;
    }
    if (bOk)
    {
        if (m_dwMeshKinds & PASS_LIGHTMAP)
        {
            bOk = BuildLightmapBatches(vecLightmapBatches, bLod);
            if (bOk)
                bOk = BuildRenderIndexBuffers(vecMeshBatches, vecLightmapBatches, bLod);
        }
        else if (bHaveMeshPass)
        {
            bOk = BuildRenderIndexBuffers(vecMeshBatches, vecLightmapBatches, bLod);
        }
        if (bOk)
        {
            m_dwRenderPasses = m_dwMeshKinds;
            if (dwClothAsSkinned && m_bHasClothMesh)
                m_dwRenderPasses |= PASS_CLOTH;
        }
    }

    for (MeshBatchVector::iterator it = vecMeshBatches.begin(); it != vecMeshBatches.end(); ++it)
        g_poolMtlMeshDataBatch.Delete(*it);
    for (MeshBatchVector::iterator it = vecLightmapBatches.begin(); it != vecLightmapBatches.end(); ++it)
        g_poolMtlMeshDataBatch.Delete(*it);
    return bOk;
}

namespace
{
    // The level's index count of every face of the batches.
    UINT CountLodIndices(const CResObject::MeshBatchVector& vecBatches, int nLod)
    {
        UINT nIndices = 0;
        for (CResObject::MeshBatchVector::const_iterator it = vecBatches.begin(); it != vecBatches.end(); ++it)
        {
            const MtlMeshDataBatch::FaceList& listFaces = (*it)->m_listFaces;
            for (MtlMeshDataBatch::FaceList::const_iterator fit = listFaces.begin(); fit != listFaces.end(); ++fit)
                nIndices += static_cast<UINT>((*fit)->avecLodIndices[nLod].size());
        }
        return nIndices;
    }

    // Lock the whole buffer for AppendLockedIndices (nCount 0: its capacity).
    void LockIndexBuffer(CIBStatic<unsigned short>* pIB, UINT nCount, int nAssertLine)
    {
        UINT nLock = nCount ? nCount : pIB->m_nCapacity;
        pIB->m_nUsed = 0;
        DWORD dwError = 0;
        pIB->m_pLockedBuf = pIB->Lock(nLock, &dwError);
        if (pIB->m_pLockedBuf)
            pIB->m_iLockedByte = sizeof(unsigned short) * nLock;
        else if (!BSAssertDialog(nAssertLine, kResObjectCpp, "bOK"))
            __debugbreak();
    }

    void UnlockIndexBuffer(CIBStatic<unsigned short>* pIB)
    {
        pIB->m_pLockedBuf = NULL;
        pIB->m_iLockedByte = 0;
        pIB->Unlock();
    }

    const char* const kResObjectH =
        "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\ResObject.h";
}

// 0xBE6710
BOOL CResObject::BuildRenderIndexBuffers(MeshBatchVector& vecMeshBatches, MeshBatchVector& vecLightmapBatches, BOOL bLod)
{
    if (m_nCurMaterialSet > 4
        && !BSAssertDialog(495, kResObjectH, "(iMtrlID >= 0) && (iMtrlID < MATERIALSET_MAXCOUNTMAX)"))
        __debugbreak();
    CPrimMtrlSet* pMaterialSet = m_apMaterialSets[m_nCurMaterialSet];
    // Classification 0 also lists each mesh range's meshes (the CPU-side mesh selection).
    const BOOL bRangeMeshes = GetClassification() == 0;
    const int nLodCount = bLod ? MATERIALSET_MAXCOUNT : 1;   // one index buffer per level of detail
    UINT nLightmapIndices = 0;

    for (int nLod = 0; nLod < nLodCount; ++nLod)
    {
        UINT nIndices = 0;
        int nCreateMode = g_GlobalObj.IsSoftwareSkinning();
        if (m_dwMeshKinds & PASS_MESH)
            nIndices = CountLodIndices(vecMeshBatches, nLod);

        if (m_dwMeshKinds & PASS_LIGHTMAP)
        {
            if (nLod && !BSAssertDialog(3204, kResObjectCpp, "iLOD == 0"))
                __debugbreak();
            nLightmapIndices = CountLodIndices(vecLightmapBatches, nLod);
            if (nCreateMode && static_cast<int>(nIndices) > 0)
            {
                // A software-processed mesh pass keeps the lightmap indices in their own hardware buffer.
                CIBStatic<unsigned short>* pLightmapIB = g_poolIBStaticWord.New();
                if (!pLightmapIB->Create(&nLightmapIndices, 0))
                {
                    // The buffer that failed to create goes back to its pool.
                    g_poolIBStaticWord.Delete(pLightmapIB);
                    ReleaseRenderBuffers(1);
                    return 0;
                }
                m_pLightmapIndexBuffer = pLightmapIB;
            }
            else
            {
                // Otherwise both passes share the one buffer (created hardware-processed when the mesh
                // pass has no indices).
                nCreateMode = 0;
                nIndices += nLightmapIndices;
            }
        }

        if (static_cast<int>(nIndices) <= 0
            && !BSAssertDialog(3240, kResObjectCpp, "Index Buffer Create Count Error : %d (%s)", nIndices,
                               m_strCacheKey.c_str()))
            __debugbreak();

        CIBStatic<unsigned short>* pIndexBuffer = g_poolIBStaticWord.New();
        if (!pIndexBuffer->Create(&nIndices, nCreateMode))
        {
            g_poolIBStaticWord.Delete(pIndexBuffer);
            ReleaseRenderBuffers(1);
            return 0;
        }
        m_apIndexBuffer[nLod] = pIndexBuffer;
        LockIndexBuffer(pIndexBuffer, nIndices, 3253);
        CIBStatic<unsigned short>* pTarget = pIndexBuffer;
        int nIndexBase = 0;

        // --- the mesh pass: one slot per material, one range per vertex block ------------------------
        if (m_dwMeshKinds & PASS_MESH)
        {
            BatchVector& vecSlots = m_avecBatches[nLod];
            vecSlots.resize(pMaterialSet->GetMaterialCount());
            int nVertexBase = 0;
            for (int nMaterial = 0; nMaterial < pMaterialSet->GetMaterialCount(); ++nMaterial)
            {
                MtlMeshDataBatch* pBatch = vecMeshBatches[nMaterial];
                SCRTGeometryMaterialSlotElem& slot = vecSlots[nMaterial];
                slot.Clear();
                if (pBatch->m_vecBlocks.empty())
                    continue;

                slot.ranges.resize(pBatch->m_vecBlocks.size());
                slot.primitives.resize(pBatch->m_listFaces.size(), NULL);
                slot.field14 = pBatch->m_vecBlocks.front()->m_nBaseVertex;

                MtlMeshDataBatch::BlockVector::iterator bit = pBatch->m_vecBlocks.begin();
                int nBlock = 0;
                for (LVector<SCRTGeometryRangeElem>::Type::iterator rit = slot.ranges.begin(); rit != slot.ranges.end();
                     ++rit, ++bit, ++nBlock)
                {
                    MeshDataBlock* pBlock = *bit;
                    SCRTGeometryRangeElem& range = *rit;
                    range.baseVertex = nVertexBase;

                    // The block's bone palette: the skeleton bone of each palette entry.
                    range.indices.resize(pBlock->m_vecBonePalette.size());
                    for (size_t i = 0; i < pBlock->m_vecBonePalette.size(); ++i)
                        range.indices[i] = static_cast<WORD>(pBlock->m_vecBonePalette[i].nSocketIndex);

                    range.firstIndex = nIndexBase;
                    int nFace = 0;
                    for (MtlMeshDataBatch::FaceList::iterator fit = pBatch->m_listFaces.begin();
                         fit != pBatch->m_listFaces.end(); ++fit, ++nFace)
                    {
                        FaceDataBlock* pFace = *fit;
                        if (pFace->nBlockIndex != nBlock)
                            continue;
                        if (bRangeMeshes)
                            range.primitives.push_back(pFace->pMesh);
                        LVector<WORD>::Type& vecIndices = pFace->avecLodIndices[nLod];
                        int nCount = static_cast<int>(vecIndices.size());
                        if (nCount > 0)
                            pTarget->AppendLockedIndices(&vecIndices[0], sizeof(WORD) * nCount);
                        range.indexCount += nCount;
                        nIndexBase += nCount;
                        slot.primitives[nFace] = pFace->pMesh;
                    }
                    range.vertexCount = pBlock->GetVertexCount();
                    nVertexBase += pBlock->GetVertexCount();
                }
                slot.RecountTriangles();
                slot.field18 = nVertexBase;
            }
        }

        // A separate lightmap buffer takes the lightmap pass's indices from offset 0.
        if (m_pLightmapIndexBuffer)
        {
            UnlockIndexBuffer(pIndexBuffer);
            LockIndexBuffer(m_pLightmapIndexBuffer, nLightmapIndices, 3344);
            pTarget = m_pLightmapIndexBuffer;
            nIndexBase = 0;
        }

        // --- the lightmap pass: one slot per material, one range per mesh ----------------------------
        if (m_dwMeshKinds & PASS_LIGHTMAP)
        {
            BatchVector& vecSlots = m_avecLightmapBatches[nLod];
            vecSlots.resize(pMaterialSet->GetMaterialCount());
            for (int nMaterial = 0; nMaterial < pMaterialSet->GetMaterialCount(); ++nMaterial)
            {
                MtlMeshDataBatch* pBatch = vecLightmapBatches[nMaterial];
                SCRTGeometryMaterialSlotElem& slot = vecSlots[nMaterial];
                slot.Clear();
                if (pBatch->m_vecBlocks.empty())
                    continue;

                const size_t nFaces = pBatch->m_listFaces.size();
                slot.ranges.resize(nFaces);
                slot.primitives.resize(nFaces, NULL);
                MeshDataBlock* pBlock = pBatch->m_vecBlocks.front();

                int nFace = 0;
                for (MtlMeshDataBatch::FaceList::iterator fit = pBatch->m_listFaces.begin();
                     fit != pBatch->m_listFaces.end(); ++fit, ++nFace)
                {
                    FaceDataBlock* pFace = *fit;
                    SCRTGeometryRangeElem& range = slot.ranges[nFace];
                    range.firstIndex = nIndexBase;
                    CPrimMesh* pMesh = static_cast<CPrimMesh*>(m_avecPrimitives[PRIMLIST_MESH][pFace->nMeshIndex]);
                    range.pLightmapTexture = static_cast<CPrimTexture*>(pMesh->m_pTexture);

                    // The original takes &vecIndices[0] unchecked (an empty level trips the checked iterator).
                    LVector<WORD>::Type& vecIndices = pFace->avecLodIndices[nLod];
                    int nCount = static_cast<int>(vecIndices.size());
                    pTarget->AppendLockedIndices(&vecIndices[0], sizeof(WORD) * nCount);
                    range.indexCount += nCount;
                    nIndexBase += nCount;
                    slot.primitives[nFace] = pMesh;
                    range.baseVertex = pBlock->m_nBaseVertex;
                    range.vertexCount = pBlock->GetVertexCount();
                }
                slot.RecountTriangles();
                slot.field14 = pBlock->m_nBaseVertex;
                slot.field18 = pBlock->GetVertexCount();
            }
        }

        UnlockIndexBuffer(pTarget);
    }
    return 1;
}

// ==================================================================================================
// Saving
// ==================================================================================================

// slot 8 (0xBD9040). The header is written last: a 64-byte gap, the general info and ten reserved
// words come first, then the sections in the order general, materials, meshes, animations, skeleton,
// mesh groups, animation groups, palette; the header (each section's offset) then goes to the start
// and the file name becomes the cache key.
int CResObject::WriteToArchive(CJArchiveFm* pAr)
{
    CJArchiveFm& ar = *pAr;
    SResFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.szSignature, "JMXVRES 0109", sizeof(header.szSignature));
    DWORD* adwSection = header.adwSectionOffset;

    ar.Flush();
    ar.m_pFileManager->Seek(ar.m_hFile, sizeof(SResFileHeader), FILE_BEGIN);
    m_generalInfo.Write(pAr);
    UpdateMeshFlags();
    adwSection[FIELD_FILEFLAGS]   = m_dwFileFlags;
    adwSection[FIELD_FILEVERSION] = 0;
    for (int i = 0; i < 10; ++i)
        ar.WriteValue((DWORD)0);

    // General: the path, the bounds, the local matrix.
    adwSection[SECTION_GENERAL] = TellSection(ar);
    WriteArchiveName(ar, m_strPath);
    m_bSectionsRead = 1;
    ar.WriteRaw(&m_vBoundMin, 2 * sizeof(D3DXVECTOR3));
    ar.WriteRaw(&m_vBoundMin2, 2 * sizeof(D3DXVECTOR3));
    ar.WriteValue(m_bHasLocalMatrix);
    if (m_bHasLocalMatrix)
        ar.WriteRaw(&m_matLocal, sizeof(m_matLocal));

    // Materials: the named material sets.
    adwSection[SECTION_MATERIALS] = TellSection(ar);
    int nSets = 0;
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        if (m_astrMaterialSetNames[i].size())
            ++nSets;
    }
    ar.WriteValue(nSets);
    for (int i = 0; i < MATERIALSET_MAXCOUNT; ++i)
    {
        if (m_astrMaterialSetNames[i].size())
        {
            ar.WriteValue(i);
            WriteArchiveName(ar, m_astrMaterialSetNames[i]);
        }
    }

    // Meshes (bit0 of the file flags: with their serialized flag).
    adwSection[SECTION_MESHES] = TellSection(ar);
    PrimitiveVector& vecMeshes = m_avecPrimitives[PRIMLIST_MESH];
    int nMeshes = (int)vecMeshes.size();
    ar.WriteValue(nMeshes);
    for (int i = 0; i < nMeshes; ++i)
        vecMeshes[i]->WriteToArchive(pAr, m_dwFileFlags & 1);

    adwSection[SECTION_ANIMATIONS] = TellSection(ar);
    WriteAnimations(pAr);

    // Skeleton.
    adwSection[SECTION_SKELETON] = TellSection(ar);
    if (!m_pSkeleton)
    {
        ar.WriteValue((int)0);
    }
    else
    {
        ar.WriteValue((int)1);
        m_pSkeleton->WriteToArchive(pAr, 0);
    }

    // Mesh groups: a name and the indices of its meshes.
    adwSection[SECTION_MESHGROUPS] = TellSection(ar);
    ar.WriteValue((int)m_vecMeshGroups.size());
    for (MeshGroupVector::iterator it = m_vecMeshGroups.begin(); it != m_vecMeshGroups.end(); ++it)
    {
        PrimGroup* pGroup = *it;
        WriteArchiveName(ar, pGroup->strName);
        LVector<CPrimMesh*>::Type& vecGroupMeshes = pGroup->vecMeshes;
        ar.WriteValue((int)vecGroupMeshes.size());
        for (LVector<CPrimMesh*>::Type::iterator m = vecGroupMeshes.begin(); m != vecGroupMeshes.end(); ++m)
            ar.WriteValue(FindPrimitiveIndex(PRIMLIST_MESH, *m));
    }

    adwSection[SECTION_ANIMGROUPS] = TellSection(ar);
    WriteAnimationGroups(pAr);

    adwSection[SECTION_PALETTE] = TellSection(ar);
    m_pPalette->WriteToArchive(pAr);

    // The header goes to the start, then back to the end of the file.
    DWORD dwEnd = TellSection(ar);
    ar.Flush();
    ar.m_pFileManager->Seek(ar.m_hFile, 0, FILE_BEGIN);
    WriteResourceHeader(ar, header);
    ar.Flush();
    ar.m_pFileManager->Seek(ar.m_hFile, (LONG)dwEnd, FILE_BEGIN);

    char szFileName[1024];
    ar.m_pFileManager->GetFileName(ar.m_hFile, szFileName, sizeof(szFileName));
    m_strCacheKey.assign(szFileName, strlen(szFileName));
    return 1;
}
