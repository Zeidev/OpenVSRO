#include "ResourceMgr.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context, its file manager and this manager
#include "BSLib/BSDebug.h"           // BSAssertDialog (0x49E490)
#include "ObjGeneralInfo.h"          // the general info every objengine file starts its body with
#include "GFXFileManager/JArchiveFm.h"     // CJArchiveFm: the loaders' buffered file reader
#include "GFXFileManager/FileManager.h"    // IFileManager::OpenArchive (slot 10)
#include "JmxvFileHeader.h"          // ReadJmxvFileHeader: the shared header check
#include "SResFileHeader.h"          // the .bsr header (ReadAndValidateResourceHeader / WriteResourceHeader)
#include "CResChar.h"                // CResObject / CResAttachable / CResChar: the resource objects
#include "CResObjSimple.h"
#include "SCompoundFileHeader.h"     // the .cpd header (ReadAndValidateCompoundHeader 0xC27FD0)
#include "IResObject.h"

#include "EngineCommon/MemPool.h"    // CMemPool<tag,T,count,flag> : the engine's typed object pool

// The pooled element classes that are ported complete types; their pools' New()/Delete() need them.
#include "CPrimMtrlSet.h"
#include "CPrimMesh.h"
#include "CPrimBranch.h"
#include "CPrimAnimation.h"
#include "CPrimTexture.h"
#include "CPrimSound.h"
#include "CCompoundObj.h"
#include "CCompChar.h"
#include "CCompBldg.h"
#include "CCompSimple.h"
#include "CDungeonObj.h"
#include "CDxSound.h"                // slot 11 / 12
#include "CFrustum.h"                // slot 13 / 14
#include "CVBDynamic.h"              // slot 15 / 16 (IVBDynamic at +0x18)
#include "CVBStatic.h"               // slot 17 / 18 (IVBStatic at +0x18)
#include "CIBStaticW.h"              // the static index buffers (slots 21 / 22)
#include "CIBDynamicW.h"             // the dynamic index buffers (slots 19 / 20)

#include <new>
#include <stdlib.h>
#include <windows.h>

// ---------------------------------------------------------------------------------------------------------
// Memory pools (EngineCommon CMemPool template)
// ---------------------------------------------------------------------------------------------------------
// The manager's object pools are global CMemPool objects (the engine's typed object pool: Alloc +
// placement-new on New(), CheckFree + destruct + PushFree on Delete()), built by the static initialisers
// 0xD79xxx in this order (tag = the pool's 8-char type name as a qword, "S00064" .. "S00076"; 1000
// elements per block, flag 1; the dungeon pool 1 element).

CMemPool<0x5330303036340000ui64, CPrimMtrlSet,   1000, 1> g_poolPrimMtrlSet;    // 0x11135D8 "S00064"
CMemPool<0x5330303036350000ui64, CPrimMesh,      1000, 1> g_poolPrimMesh;       // 0x1113630 "S00065"
CMemPool<0x5330303036360000ui64, CPrimBranch,    1000, 1> g_poolPrimBranch;     // 0x1113688 "S00066"
CMemPool<0x5330303036370000ui64, CPrimAnimation, 1000, 1> g_poolPrimAnimation;  // 0x11136E0 "S00067"
CMemPool<0x5330303036380000ui64, CPrimTexture,   1000, 1> g_poolPrimTexture;    // 0x1113738 "S00068"
CMemPool<0x5330303036390000ui64, CPrimSound,     1000, 1> g_poolPrimSound;      // 0x1113790 "S00069"
CMemPool<0x5330303037340000ui64, CCompBldg,      1000, 1> g_poolCompBldg;       // 0x1113948 "S00074"
CMemPool<0x5330303037350000ui64, CCompSimple,    1000, 1> g_poolCompSimple;     // 0x11139A0 "S00075"
CMemPool<0x5330303037360000ui64, CDungeonObj,    1,    1> g_poolDungeonObj;     // 0x11139F8 "S00076"

CMemPool<0x5330303037300000ui64, CResChar,       1000, 1> g_poolResChar;        // 0x11137E8 "S00070"
CMemPool<0x5330303037310000ui64, CResObjSimple,  1000, 1> g_poolResObjSimple;   // 0x1113840 "S00071"
CMemPool<0x5330303037320000ui64, CResAttachable, 1000, 1> g_poolResAttachable;  // 0x1113898 "S00072"

CMemPool<0x5330303037330000ui64, CCompChar,      1000, 1> g_poolCompChar;       // 0x11138F0 "S00073"

namespace
{
    // The low word of a packed type (the kind every dispatcher switches on).
    short PackedKind(DWORD dwPackedType)
    {
        return static_cast<short>(dwPackedType);
    }

    // "%s Loading Failed." (objengine\ResourceMgr.h line 125): the shared failure path of the acquire
    // templates.
    void AssertLoadingFailed(const LString& strKey)
    {
        if (!BSAssertDialog(125,
                "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\ResourceMgr.h",
                "%s Loading Failed.", strKey.c_str()))
            __debugbreak();
    }

    const char* const kResourceMgrCpp =
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ResourceMgr.cpp";
}

// ---------------------------------------------------------------------------------------------------------
// Lifetime
// ---------------------------------------------------------------------------------------------------------

// 0xBED5A0: base ctor then the eight pooled std::map members self-construct empty (each builds its own
// self-linked, nil-marked sentinel with count 0 - exactly what the original's inlined tree constructors
// did). The derived vptr store is supplied by the compiler.
CResourceMgr::CResourceMgr()
{
}

// 0xBEB9E0 Clear: release every cached resource pointer (node +0x28) through the resource dispatcher, then
// every primitive through the primitive dispatcher, then empty every cache, keeping the map sentinels. The
// original walks the resource cache first (without clearing it), then releases and clears each primitive
// cache, then clears the resource cache; the visible effect is identical. Returns NULL (the original
// returned the resource sentinel, which no repo caller consumes).
void* CResourceMgr::Clear()
{
    for (ResourceCache::iterator it = m_resCache.begin(); it != m_resCache.end(); ++it)
        DestroyResObject(static_cast<IResObject*>(it->second));

    for (int i = 0; i < 7; ++i)
    {
        for (ResourceCache::iterator it = m_primCache[i].begin(); it != m_primCache[i].end(); ++it)
            DestroyPrimitive(static_cast<CPrim*>(it->second));
        m_primCache[i].clear();
    }

    m_resCache.clear();
    return 0;
}

// 0xBED0F0 (scalar deleting thunk 0xBED640, compiler-emitted): release and empty the caches, then the eight
// pooled std::map members free their own node storage and sentinels in the implicit member destructors.
CResourceMgr::~CResourceMgr()
{
    Clear();
}

// 0xBEA840
void CResourceMgr::NotifyAllRegisteredObjects()
{
    for (LSet<CCompoundObj*>::Type::iterator it = g_liveCompounds.begin(); it != g_liveCompounds.end(); ++it)
    {
        CCompoundObj* pCompound = *it;
        pCompound->RefreshResourceAnimations();
        pCompound->RefreshGeometryAndAnimation();
    }
}

// ---------------------------------------------------------------------------------------------------------
// The primitive cache
// ---------------------------------------------------------------------------------------------------------

// 0xBE91D0: each case is the pool's New() (Alloc + placement-construct the element).
CPrim* CreatePrimitiveByKind(short nKind)
{
    switch (nKind)
    {
        case 0:  return g_poolPrimMtrlSet.New();
        case 1:  return g_poolPrimMesh.New();
        case 2:  return g_poolPrimBranch.New();
        case 3:  return g_poolPrimAnimation.New();
        case 4:  return g_poolPrimTexture.New();
        case 5:  return g_poolPrimSound.New();
        default: return 0;
    }
}

// 0xBEA480
void DestroyPrimitive(CPrim* pPrim)
{
    switch (pPrim->GetKind())
    {
        case 0: g_poolPrimMtrlSet.Delete(static_cast<CPrimMtrlSet*>(pPrim));     break;
        case 1: g_poolPrimMesh.Delete(static_cast<CPrimMesh*>(pPrim));           break;
        case 2: g_poolPrimBranch.Delete(static_cast<CPrimBranch*>(pPrim));       break;
        case 3: g_poolPrimAnimation.Delete(static_cast<CPrimAnimation*>(pPrim)); break;
        case 4: g_poolPrimTexture.Delete(static_cast<CPrimTexture*>(pPrim));     break;
        case 5: g_poolPrimSound.Delete(static_cast<CPrimSound*>(pPrim));         break;
        default: break;
    }
}

// 0xBEAC40
CPrim* CResourceMgr::FindPrimitive(short nKind, const LString& strKey)
{
    ResourceCache& cache = m_primCache[nKind];
    ResourceCache::iterator it = cache.find(strKey);
    return it != cache.end() ? static_cast<CPrim*>(it->second) : 0;
}

// 0xBED860: the primitive's slot 1 loads it from strKey (the second argument is the caller's load
// context, passed through untouched).
CPrim* CResourceMgr::LoadPrimitive(short nKind, const LString& strKey, void* pLoadContext)
{
    CPrim* pPrim = CreatePrimitiveByKind(nKind);
    if (pPrim->OnQueryName(const_cast<LString*>(&strKey), reinterpret_cast<INT_PTR>(pLoadContext)))
    {
        m_primCache[nKind][strKey] = pPrim;
    }
    else if (nKind != 5)
    {
        DestroyPrimitive(pPrim);
        return 0;
    }
    return pPrim;
}

// 0xBCF590
int CResourceMgr::AcquirePrimitive(short nKind, const LString& strKey, void* pLoadContext, CPrim** ppOut)
{
    CPrim* pPrim = FindPrimitive(nKind, strKey);
    if (pPrim || (pPrim = LoadPrimitive(nKind, strKey, pLoadContext)) != 0)
    {
        *ppOut = pPrim;
        pPrim->AddRef();                    // 0xBE7C40
        return 1;
    }
    if (nKind != 5)
        AssertLoadingFailed(strKey);
    *ppOut = 0;
    return 0;
}

// 0xBEBB20
int CResourceMgr::ReleasePrimitiveRef(CPrim* pPrim)
{
    int nRemaining = pPrim->Release();
    if (nRemaining)
        return nRemaining;

    ResourceCache& cache = m_primCache[pPrim->GetKind()];
    ResourceCache::iterator it = cache.find(pPrim->GetKey());
    if (it != cache.end())
        cache.erase(it);
    DestroyPrimitive(pPrim);
    return 0;
}

// ---------------------------------------------------------------------------------------------------------
// The resource-object cache
// ---------------------------------------------------------------------------------------------------------

// 0xBE9250
IResObject* CreateResObjectByType(short nKind)
{
    switch (nKind)
    {
        case 0:
            return g_poolResChar.New();
        case 5:
            return g_poolResAttachable.New();
        case 1: case 2: case 3: case 4: case 6: case 7:
            return g_poolResObjSimple.New();
        default:
            return 0;
    }
}

// 0xBEA510
void DestroyResObject(IResObject* pResource)
{
    switch (PackedKind(pResource->GetPackedType()))
    {
        case 0:
            g_poolResChar.Delete(static_cast<CResChar*>(pResource));
            break;
        case 5:
            g_poolResAttachable.Delete(static_cast<CResAttachable*>(pResource));
            break;
        case 1: case 2: case 3: case 4: case 6: case 7:
            g_poolResObjSimple.Delete(static_cast<CResObjSimple*>(pResource));
            break;
        default:
            break;
    }
}

// 0xBEACC0
IResObject* CResourceMgr::FindResObject(short /*nKind*/, const LString& strKey)
{
    ResourceCache::iterator it = m_resCache.find(strKey);
    return it != m_resCache.end() ? static_cast<IResObject*>(it->second) : 0;
}

// 0xBCE3B0 (a loader-local free function of ResObject.cpp; the shared steps are ReadJmxvFileHeader): the
// .bsr header, "RES " version "0109".
BOOL ReadAndValidateResourceHeader(CJArchiveFm& ar, SResFileHeader& header)
{
    static const SJmxvHeaderCheck s_check =
    {
        0x52455320, 0x30313039,     // "RES ", "0109"
        "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ResObject.cpp",
        // "%s is not a valid Resource file." (CP949)
        1723, "%s\xB4\xC2 \xBF\xC3\xB9\xD9\xB8\xA5 Resource\xC8\xAD\xC0\xCF\xC0\xCC \xBE\xC6\xB4\xD5\xB4\xCF\xB4\xD9.",
        // "%s not a valid Resource file." (CP949)
        1731, "%s \xBF\xC3\xB9\xD9\xB8\xA5 Resource\xC8\xAD\xC0\xCF\xC0\xCC \xBE\xC6\xB4\xD5\xB4\xCF\xB4\xD9.",
        // "The file version of %s does not match. [current version: %d - data file version: %d]" (CP949)
        1738, "%s\xC0\xC7 \xC8\xAD\xC0\xCF \xB9\xF6\xC0\xFC\xC0\xCC \xB8\xC2\xC1\xF6 \xBE\xCA\xBD\xC0\xB4\xCF\xB4\xD9. [\xC7\xF6\xC0\xE7 \xB9\xF6\xC0\xFC: %d - Data \xC8\xAD\xC0\xCF \xB9\xF6\xC0\xFC: %d]",
    };
    return ReadJmxvFileHeader(ar, header, s_check);
}

// 0xBCFD10 (ResObject.cpp; caller CResObject's saver 0xBD9040): the signature, then each section offset.
CJArchiveFm& WriteResourceHeader(CJArchiveFm& ar, const SResFileHeader& header)
{
    ar.Write(header.szSignature, sizeof(header.szSignature));
    for (int i = 0; i < 13; ++i)
        ar.WriteValue(header.adwSectionOffset[i]);
    return ar;
}

// 0xBED8D0
IResObject* CResourceMgr::LoadResObject(DWORD /*dwPackedType*/, const LString& strKey, void* pLoadAux)
{
    CJArchiveFm ar;
    IFileManager* pFileManager = g_GlobalObj.GetFileManager(0);
    if (!pFileManager->OpenArchive(&ar, strKey.c_str(), GENERIC_READ, 0))
        return 0;

    SResFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.szSignature, "JMXVRES 0109", sizeof(header.szSignature));
    if (!ReadAndValidateResourceHeader(ar, header))
        return 0;

    ObjGeneralInfo info;
    info.packedType = 0x2FFFF;
    info.Read(&ar);
    CResObject* pResource = static_cast<CResObject*>(CreateResObjectByType(PackedKind(info.packedType)));
    if (!pResource->SetGeneralInfo(&info))
    {
        if (!BSAssertDialog(509, kResourceMgrCpp, "ResObj Data Loading Failed [%s]", strKey.c_str()))
            __debugbreak();
        DestroyResObject(pResource);
        return 0;
    }
    if (!pResource->ReadFromArchive(&ar, &header, static_cast<const int*>(pLoadAux)))
    {
        DestroyResObject(pResource);
        return 0;
    }
    m_resCache[strKey] = pResource;
    return pResource;
}

// 0xBEDBA0
int CResourceMgr::AcquireResObject(DWORD dwPackedType, const LString& strKey, void* pLoadAux, IResObject** ppOut)
{
    IResObject* pResource = FindResObject(PackedKind(dwPackedType), strKey);
    if (pResource || (pResource = LoadResObject(dwPackedType, strKey, pLoadAux)) != 0)
    {
        *ppOut = pResource;
        ++static_cast<CResObject*>(pResource)->m_nCacheRefCount;     // 0xBE7C50
        return 1;
    }
    if (PackedKind(dwPackedType) != 5)
        AssertLoadingFailed(strKey);
    *ppOut = 0;
    return 0;
}

// 0xBEBBD0
int CResourceMgr::ReleaseResObjectRef(IResObject* pResource)
{
    CResObject* pObject = static_cast<CResObject*>(pResource);
    int nRemaining = --pObject->m_nCacheRefCount;
    if (nRemaining)
        return nRemaining;

    // The cache entry of the object is dropped and the object destroyed. When its own key does not lead
    // to it, the entry is looked up by the object (and the object destroyed even without one).
    ResourceCache::iterator it = m_resCache.find(pObject->m_strCacheKey);
    if (it == m_resCache.end() || it->second != static_cast<void*>(pObject))
    {
        for (it = m_resCache.begin(); it != m_resCache.end(); ++it)
        {
            if (it->second == static_cast<void*>(pObject))
                break;
        }
    }
    if (it != m_resCache.end())
        m_resCache.erase(it);
    DestroyResObject(pResource);
    return nRemaining;
}

// ---------------------------------------------------------------------------------------------------------
// Compound objects
// ---------------------------------------------------------------------------------------------------------

// 0xBE92B0: high word 2 or 3 selects the switch; the low word picks character (0), building (2) or simple
// (the rest).
// For high word 3 the original compares the sign-extended low word unsigned (cmp eax,3 / ja 0xBE92F9), so
// any low word outside 0..3, negative included, also creates a simple compound (0xBE92F9: mov ecx,0x11139A0;
// jmp 0xBE8F70). For high word 2 an out-of-range low word returns 0 (eax cleared at 0xBE92B9).
CCompoundObj* CreateCompoundByPackedType(DWORD dwPackedType)
{
    WORD  wHigh = HIWORD(dwPackedType);
    short wLow  = PackedKind(dwPackedType);
    short wLast;
    if (wHigh == 2)
        wLast = 6;
    else if (wHigh == 3)
        wLast = 3;
    else
        return 0;

    if (wLow < 0 || wLow > wLast)
        return wHigh == 3 ? g_poolCompSimple.New() : 0;
    switch (wLow)
    {
        case 0:  return g_poolCompChar.New();
        case 2:  return g_poolCompBldg.New();
        default: return g_poolCompSimple.New();
    }
}

// 0xBEA580
void DestroyCompound(CCompoundObj* pCompound)
{
    switch (PackedKind(pCompound->m_generalInfo.packedType))
    {
        case 0:  g_poolCompChar.Delete(static_cast<CCompChar*>(pCompound));            break;
        case 2:  g_poolCompBldg.Delete(static_cast<CCompBldg*>(pCompound));            break;
        default: g_poolCompSimple.Delete(static_cast<CCompSimple*>(pCompound));        break;
    }
}

// 0xBEBC60
CCompoundObj* LoadCompoundFile(const LString& strKey, const int* pnLod)
{
    CJArchiveFm ar;
    IFileManager* pFileManager = g_GlobalObj.GetFileManager(0);
    if (!pFileManager->OpenArchive(&ar, strKey.c_str(), GENERIC_READ, 0))
        return 0;

    SCompoundFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.szSignature, "JMXVCPD 0101", sizeof(header.szSignature));
    if (!ReadAndValidateCompoundHeader(ar, header))
        return 0;

    ObjGeneralInfo info;
    info.packedType = 0x2FFFF;
    info.Read(&ar);
    CCompoundObj* pCompound = CreateCompoundByPackedType(info.packedType);
    if (!pCompound->ApplyGeneralInfo(&info))
    {
        if (!BSAssertDialog(583, kResourceMgrCpp, "CompoundObject Data Loading Failed. [%s]", strKey.c_str()))
            __debugbreak();
        DestroyCompound(pCompound);
        return 0;
    }
    int nLod = pnLod ? *pnLod : 0;
    if (!pCompound->LoadCompoundArchive(&ar, nLod, &header))
    {
        DestroyCompound(pCompound);
        return 0;
    }
    return pCompound;
}

// 0xBEC690
int AcquireCompoundByType(DWORD dwPackedType, const LString& strKey, const int* pnLod, CCompoundObj** ppOut)
{
    CCompoundObj* pCompound = LoadCompoundFile(strKey, pnLod);
    if (pCompound)
    {
        *ppOut = pCompound;
        return 1;
    }
    if (PackedKind(dwPackedType) != 5)
        AssertLoadingFailed(strKey);
    *ppOut = 0;
    return 0;
}

// ---------------------------------------------------------------------------------------------------------
// Dungeon objects
// ---------------------------------------------------------------------------------------------------------

// 0xBEBEE0
CDungeonObj* LoadDungeonFile(const LString& strKey)
{
    CJArchiveFm ar;
    IFileManager* pFileManager = g_GlobalObj.GetFileManager(0);
    if (!pFileManager->OpenArchive(&ar, strKey.c_str(), GENERIC_READ, 0))
        return 0;

    SDunFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.szSignature, "JMXVDOF 0101", sizeof(header.szSignature));
    if (!ReadAndValidateDofHeader(ar, header))
        return 0;

    ObjGeneralInfo info;
    info.packedType = 0x2FFFF;
    info.Read(&ar);
    CDungeonObj* pDungeon = g_poolDungeonObj.New();         // 0xBE8FE0
    if (!pDungeon->InitializeGeneralInfo(&info))
    {
        if (!BSAssertDialog(638, kResourceMgrCpp, "Dungeon Object Data Loading Failed. [%s]", strKey.c_str()))
            __debugbreak();
        g_poolDungeonObj.Delete(pDungeon);                  // 0xBEA0E0
        return 0;
    }
    if (!pDungeon->LoadArchive(ar, &header))
    {
        g_poolDungeonObj.Delete(pDungeon);
        return 0;
    }
    return pDungeon;
}

// 0xBEC720
int AcquireDungeonByType(DWORD dwPackedType, const LString& strKey, CDungeonObj** ppOut)
{
    CDungeonObj* pDungeon = LoadDungeonFile(strKey);
    if (pDungeon)
    {
        *ppOut = pDungeon;
        return 1;
    }
    if (PackedKind(dwPackedType) != 5)
        AssertLoadingFailed(strKey);
    *ppOut = 0;
    return 0;
}

// ---------------------------------------------------------------------------------------------------------
// Path helpers
// ---------------------------------------------------------------------------------------------------------

// 0xBEAFD0
// Not in the original (fix): a name without a '\\' is its own file name; the original gives an empty one.
void ExtractFileName(const LString& strPath, LString& strOut)
{
    LString::size_type nPos = strPath.rfind('\\');
    if (nPos == LString::npos)
    {
        strOut = strPath;
        return;
    }
    strOut = strPath.substr(nPos + 1, strPath.size() - nPos - 1);
}

// 0xBEB090
void ExtractDirectory(const LString& strPath, LString& strOut)
{
    LString::size_type nPos = strPath.rfind('\\');
    if (nPos == LString::npos)
    {
        strOut.clear();
        return;
    }
    strOut = strPath.substr(0, nPos + 1);
}

// ---------------------------------------------------------------------------------------------------------
// vtable slot 0: create a compound object from a resource object.
// ---------------------------------------------------------------------------------------------------------

// 0xBEC340: build an ObjGeneralInfo on the stack (from the resource's +8 virtual when a resource is given,
// else a default type 0x30003), allocate the compound through the factory, initialise it (+0xA4), and for a
// resource attach it (+0x10C) / update (+0x6C). The resource's +8 virtual returns its own ObjGeneralInfo
// (packedType, name, and the two trailing dwords, same layout), so the fields copy across directly and the
// name copies through the real string assignment. The local's destructor frees the name on every path.
void* CResourceMgr::CreateCompoundFromResource(void* pResource, int nOption)
{
    // The original inlines the ObjGeneralInfo constructor (vptr, empty name, packedType 0x2FFFF, both
    // trailing dwords -1); a real local reproduces it exactly and destroys the name at scope exit.
    ObjGeneralInfo og;

    IResObject* pSource = static_cast<IResObject*>(pResource);
    DWORD dwType;
    if (pSource)
    {
        const ObjGeneralInfo* pInfo = pSource->GetGeneralInfo();
        og.packedType = pInfo->packedType;
        og.name       = pInfo->name;
        og.fieldA     = pInfo->fieldA;
        og.fieldB     = pInfo->fieldB;
        dwType = (WORD)static_cast<CResObject*>(pSource)->m_generalInfo.packedType | 0x30000;
    }
    else
    {
        dwType = 0x30003;
    }
    og.packedType = dwType;

    CCompoundObj* pCompound = CreateCompoundByPackedType(dwType);
    if (!pCompound->ApplyGeneralInfo(&og))
    {
        DestroyCompound(pCompound);
        return 0;
    }
    if (pSource)
    {
        if (!pCompound->AddResource(reinterpret_cast<CResObject*>(pSource), nOption, 0))
        {
            DestroyCompound(pCompound);
            return 0;
        }
        pCompound->RefreshGeometryAndAnimation();
    }
    return pCompound;
}

// ---------------------------------------------------------------------------------------------------------
// vtable slots 1..23 (the receiver is ignored in most; kept as thiscall members as the vtable has them).
// ---------------------------------------------------------------------------------------------------------

// 1  0xBEA830: release a dungeon object back to its pool.
int CResourceMgr::DestroyDungeonObject(void* pDungeon)
{
    g_poolDungeonObj.Delete(static_cast<CDungeonObj*>(pDungeon));
    return 0;
}

// 2  0xBEC7B0
int CResourceMgr::ReleaseResourceObject(void* pResource)
{
    return ReleaseResObjectRef(static_cast<IResObject*>(pResource));
}

// 3  0xBEC820: the key is an LString (the interface takes it untyped).
int CResourceMgr::AcquireDungeonObject(void* pszKey, int /*nContext*/, void** ppOut)
{
    CDungeonObj* pDungeon = 0;
    int result = AcquireDungeonByType(0x4FFFF, *static_cast<const LString*>(pszKey), &pDungeon);
    *ppOut = pDungeon;
    return result;
}

// 4  0xBEDC40
int CResourceMgr::AcquireResourceObject(void* pszKey, void* pLoadAux, void** ppOut)
{
    IResObject* pResource = 0;
    int result = AcquireResObject(0x2FFFF, *static_cast<const LString*>(pszKey), pLoadAux, &pResource);
    *ppOut = pResource;
    return result;
}

// 5  0xBEC7F0
int CResourceMgr::AcquireCompoundObject(void* pszKey, const int* pnLod, void** ppOut)
{
    CCompoundObj* pCompound = 0;
    int result = AcquireCompoundByType(0x3FFFF, *static_cast<const LString*>(pszKey), pnLod, &pCompound);
    *ppOut = pCompound;
    return result;
}

// 6  0xBEDC70: acquire animation primitive (kind 3) through the global manager, optionally prepare it.
void* CResourceMgr::AcquireAnimation(void* pszKey, int bInitialize)
{
    BYTE byLoadContext;     // the original's empty constructor (0xBC49B0) leaves it unset
    CPrim* pPrim = 0;
    if (!g_GlobalObj.GetResourceManager()->AcquirePrimitive(3, *static_cast<const LString*>(pszKey),
                                                            &byLoadContext, &pPrim))
        return 0;
    if (!pPrim)
        return 0;
    CPrimAnimation* pAnimation = static_cast<CPrimAnimation*>(pPrim);
    if (bInitialize)
        pAnimation->IsResourceReady();
    return pAnimation;
}

// 7  0xBEC7D0
int CResourceMgr::ReleasePrimitive(void* pPrim)
{
    return ReleasePrimitiveRef(static_cast<CPrim*>(pPrim));
}

// 8  0xBE9330
void* CResourceMgr::CreateCompoundByType(int nPackedType)
{
    return CreateCompoundByPackedType(static_cast<DWORD>(nPackedType));
}

// 9  0xBE9340: the sound primitive's secondary interface (IPrimSound at +0x38).
void* CResourceMgr::CreateSoundInterface()
{
    CPrimSound* pSound = static_cast<CPrimSound*>(CreatePrimitiveByKind(5));
    return pSound ? static_cast<IPrimSound*>(pSound) : 0;
}

// 10 0xBEA610: back from the sound interface to its primitive and release it (a NULL interface is
// dereferenced, as in the original).
int CResourceMgr::DestroySoundInterface(void* pInterface)
{
    DestroyPrimitive(static_cast<CPrimSound*>(static_cast<IPrimSound*>(pInterface)));
    return 0;
}

// 11 0xBE7CC0
void* CResourceMgr::CreateDxSound()
{
    return new CDxSound;
}

// 12 0xBE7D30
int CResourceMgr::DestroyDxSound(void* pDxSound)
{
    delete static_cast<CDxSound*>(pDxSound);
    return 0;
}

// 13 0xBE7D50
void* CResourceMgr::CreateFrustum()
{
    return new CFrustum;
}

// 14 0xBE7DC0
int CResourceMgr::DestroyFrustum(void* pFrustum)
{
    delete static_cast<CFrustum*>(pFrustum);
    return 0;
}

// 15 0xBE7DE0: allocate a CVBDynamic and create it (slot 2) on the skinning mode's device; the IVBDynamic
// interface on success. A failed creation destroys the object (the original leaks it).
void* CResourceMgr::CreateDynamicVertexBuffer(int nDesc, int nCountOption, int nFormat)
{
    CVBDynamic* pBuffer = new CVBDynamic;
    if (!pBuffer->InitializeDescriptor(&nDesc, nCountOption, &nFormat, g_GlobalObj.IsSoftwareSkinning()))
    {
        delete pBuffer;
        return 0;
    }
    return static_cast<IVBDynamic*>(pBuffer);
}

// 16 0xBE7F40
int CResourceMgr::DestroyDynamicVertexBuffer(void* pInterface)
{
    delete static_cast<CVBDynamic*>(static_cast<IVBDynamic*>(pInterface));
    return 0;
}

// 17 0xBE7E90: as slot 15 for a CVBStatic.
void* CResourceMgr::CreateStaticVertexBuffer(int nDesc, int nCountOption, int nFormat)
{
    CVBStatic* pBuffer = new CVBStatic;
    if (!pBuffer->InitializeDescriptor(&nDesc, nCountOption, &nFormat, g_GlobalObj.IsSoftwareSkinning()))
    {
        delete pBuffer;
        return 0;
    }
    return static_cast<IVBStatic*>(pBuffer);
}

// 18 0xBE7F60
int CResourceMgr::DestroyStaticVertexBuffer(void* pInterface)
{
    delete static_cast<CVBStatic*>(static_cast<IVBStatic*>(pInterface));
    return 0;
}

// 19 0xBE7F80: allocate a CIBDynamicW wrapper, get the device, initialise; return the wrapper or 0.
// A failed initialisation destroys the wrapper (the original leaks it).
void* CResourceMgr::CreateDynamicIndexBuffer(const UINT* pnCount)
{
    CIBDynamicW* pBuffer = new CIBDynamicW;
    int nMode = g_GlobalObj.IsSoftwareSkinning();
    if (pBuffer->InitializeBuffer(pnCount, nMode))
        return pBuffer;
    delete pBuffer;
    return 0;
}

// 20 0xBE8720
int CResourceMgr::DestroyDynamicIndexBuffer(void* pWrapper)
{
    if ( pWrapper )
    {
        delete static_cast<CIBDynamicW*>(pWrapper);
    }
    return 0;
}

// 21 0xBE8020: a CIBStaticW for *pnCount indices (the caller passes the count's address). As slot
// 19, a failed initialisation destroys the wrapper.
void* CResourceMgr::CreateStaticIndexBuffer(const UINT* pnCount)
{
    CIBStaticW* pBuffer = new CIBStaticW;
    int nMode = g_GlobalObj.IsSoftwareSkinning();
    if (pBuffer->InitializeBuffer(pnCount, nMode))
        return pBuffer;
    delete pBuffer;
    return 0;
}

// 22 0xBE8740
int CResourceMgr::DestroyStaticIndexBuffer(void* pWrapper)
{
    if ( pWrapper )
    {
        delete static_cast<CIBStaticW*>(pWrapper);
    }
    return 0;
}

// 23 0xBEA640
int CResourceMgr::DestroyCompoundObject(void* pCompound)
{
    DestroyCompound(static_cast<CCompoundObj*>(pCompound));
    return 0;
}
