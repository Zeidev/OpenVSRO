#include "CPrimBranch.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include <string.h>   // memset, memcpy
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive slot 10)
#include "client/CPrimNode.h"            // CPrimNode::SetBoneData (the bone / dummy children)
#include "client/BoneData.h"             // BoneData (the promoted bone record; this TU keeps the CPrimBranchNode alias)
#include "EngineCommon/MemPool.h"        // CMemPool (the bone record pool)

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU compiles into the
// client lib only. CPrim base members (CPrim::OnQueryName / WriteToArchive / ReadFromArchive /
// CheckFileSignature / CreatePrimByFormat / ReleaseElement / ClearElements / ~CPrim) are the already-ported
// real symbols and are called directly.

// -- resource / archive ----------------------------------------------------------------------------------
// The archive reader is the ported CJArchiveFm (Write/ReadValue/Refill/Flush/dtor), opened through the
// real IFileManager::OpenArchive; no local stack image or method externs.

// -- CRT / library ---------------------------------------------------------------------------------------
extern "C" size_t __cdecl _mbstrlen(const char* s);               // 0xCC8378

// Bone record built by AllocBoneRecord (BoneData::BoneData) and filled by ReadBoneRecord. Promoted to its own
// header as BoneData (so CPrimNode can reference it by type); this TU keeps the historical spelling.
typedef BoneData CPrimBranchNode;

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBFB0C0
CPrimBranch::CPrimBranch()
{
    // CPrim::CPrim already ran. m_pairs / m_triples / m_meshName default-construct empty (their proxy words
    // are left untouched, as the original). Set the two scalars and the physics tuning block.
    m_dw74      = 0;
    m_axis[0]   = 0.0f;
    m_axis[1]   = 0.0f;
    m_axis[2]   = 1.0f;
    m_gravity   = 9.8f;
    m_formatType = 2;   // skeleton ("JMXVBSK"/KSB) format selector
}

// 0xBFB170 (scalar-deleting thunk 0xBFB260, compiler re-emitted)
CPrimBranch::~CPrimBranch()
{
    // The original reinstalls the CPrimBranch vftable, runs CPrim::ClearElements, frees the mesh-name heap
    // buffer and both payload vectors, then CPrim::~CPrim. m_pairs / m_triples / m_meshName are freed by
    // their implicit destructors; ClearElements releases the base child handles.
    CPrim::ClearElements();
}

// ------------------------------------------------------------------------------------------------
// Load (vtable slot 1) - 0xBFB580
// ------------------------------------------------------------------------------------------------

int CPrimBranch::OnQueryName(void* pNamePath, INT_PTR nContext)
{
    // Base stores pNamePath into CPrim::m_name.
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    int loaded = 0;

    CJArchiveFm ar;

    IFileManager* fm = g_GlobalObj.GetFileManager(0);
    const char* path = ((LString*)pNamePath)->c_str();

    if (fm->OpenArchive(&ar, path, 0x80000000 /*GENERIC_READ*/, 0) && CheckFileSignature(&ar))
    {
        int count = 0;
        ar.ReadValue(count);                              // one 4-byte bone-record count
        m_elements.resize(count, 0);                      // 0xBF9880: one element slot per bone record

        for (int i = 0; i < count; ++i)
        {
            CPrimBranchNode* record = AllocBoneRecord();
            ReadBoneRecord(ar, record);

            // Format byte selects the child primitive kind (0 -> format 1, 1 -> format 2).
            void* child;
            if (record->flag == 0)
                child = (void*)CPrim::CreatePrimByFormat(1, 0);
            else if (record->flag == 1)
                child = (void*)CPrim::CreatePrimByFormat(2, 0);
            else
                child = 0;

            // child->OnQueryName(archive, this) (vtable slot 1).
            typedef int (__thiscall* FnChildLoad)(void*, void*, void*);
            if (!((FnChildLoad)(*(void***)child)[1])(child, &ar, this))
            {
                CPrim::ReleaseElement((INT_PTR)child);
                goto done;
            }

            static_cast<CPrimNode*>(static_cast<CSubPrim*>(child))->SetBoneData(record);
            m_elements[i] = (INT_PTR)child;
        }

        // Link the hierarchy starting from the first child element.
        if (!m_elements.empty())
            LinkHierarchy(static_cast<CPrimNode*>(reinterpret_cast<CSubPrim*>(m_elements[0])));

        // The original then reads two trailing "nCount == 0" sections and pops a dev BSAssertDialog on a
        // non-zero count (PrimSkeleton.cpp lines 328/337); those asserts are suppressed in retail.
        loaded = 1;
    }

done:
    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return loaded;
}

// ------------------------------------------------------------------------------------------------
// Serialize name (vtable slot 3) - 0xBFA0F0
// ------------------------------------------------------------------------------------------------

int CPrimBranch::WriteToArchive(CJArchiveFm* pAr, int nFlags)
{
    // Write the base prim name first, then append the mesh-name string (length prefix + bytes).
    if (!CPrim::WriteToArchive(pAr, nFlags))
        return 0;

    const char* name = m_meshName.c_str();
    UINT length = static_cast<UINT>(_mbstrlen(name));   // 4 bytes in the file
    pAr->WriteRaw(&length, 4);
    pAr->Write(name, length);
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Read back (vtable slot 4) - 0xBFAD90
// ------------------------------------------------------------------------------------------------

int CPrimBranch::ReadFromArchive(CJArchiveFm* pAr, BOOL bKeepData)
{
    if (!CPrim::ReadFromArchive(pAr, bKeepData))
        return 0;
    pAr->ReadString(m_meshName);   // the mesh name WriteToArchive appended
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Bone-record build / read - 0xBFB430 / 0xBFB350 / 0xBFAE90 / 0xBF9FD0 / 0xBF9E60
// ------------------------------------------------------------------------------------------------

// 0x01113AC0: the bone record pool ("S00043").
CMemPool<0x5330303034330000ULL, BoneData, 1000, 1> g_boneDataPool_1113AC0;

// 0xBFB430 (0xBFB350 is the record's constructor, BoneData::BoneData)
BoneData* CPrimBranch::AllocBoneRecord()
{
    return g_boneDataPool_1113AC0.New();
}

// 0xBFAE90
CJArchiveFm& CPrimBranch::ReadBoneRecord(CJArchiveFm& ar, BoneData* pRecord)
{
    ar.ReadValue(pRecord->flag);
    ar.ReadString(pRecord->name1);
    ar.ReadString(pRecord->name2);
    ReadTransform(ar, pRecord->transform0);
    ReadTransform(ar, pRecord->transform1);
    ReadTransform(ar, pRecord->transform2);

    // A counted list of child bone names.
    int nChildren = 0;
    ar.ReadValue(nChildren);
    for (int i = nChildren; i > 0; --i)
    {
        LString strChild;
        ar.ReadString(strChild);
        pRecord->childNames.insert(strChild);
    }
    return ar;
}

// 0xBF9FD0: the quaternion (four floats, one by one) then the translation (one 12-byte read).
CJArchiveFm& CPrimBranch::ReadTransform(CJArchiveFm& ar, float* pTransform)
{
    for (int i = 0; i < 4; ++i)
        ar.ReadValue(pTransform[i]);
    ar.ReadRaw(&pTransform[4], 3 * sizeof(float));
    return ar;
}

// ------------------------------------------------------------------------------------------------
// Child lookup / hierarchy linking - 0xBFA720 / 0xBFAFD0
// ------------------------------------------------------------------------------------------------

// 0xBFA720
CPrimNode* CPrimBranch::FindChildByName(const LString& name) const
{
    for (LVector<INT_PTR>::Type::const_iterator it = m_elements.begin(); it != m_elements.end(); ++it)
    {
        CSubPrim* element = reinterpret_cast<CSubPrim*>(*it);
        if (!_stricmp(element->GetName()->c_str(), name.c_str()))   // slot 2; 0x402BF0 = c_str
            return static_cast<CPrimNode*>(element);
    }
    return NULL;
}

// 0xBFA7B0
int CPrimBranch::FindChildIndexByName(const LString& name) const
{
    int nIndex = 0;
    for (LVector<INT_PTR>::Type::const_iterator it = m_elements.begin(); it != m_elements.end(); ++it, ++nIndex)
    {
        CSubPrim* element = reinterpret_cast<CSubPrim*>(*it);
        if (element && !_stricmp(element->GetName()->c_str(), name.c_str()))   // slot 2
            return nIndex;
    }
    return -1;
}

// 0xBFAFD0
void CPrimBranch::LinkHierarchy(CPrimNode* pNode)
{
    const BoneData*    record = pNode->m_pBoneData;
    const CPrimBranch* owner  = reinterpret_cast<const CPrimBranch*>(pNode->m_field08);

    // The parent named by the record (name2), unless that name is empty.
    pNode->m_pParent = record->name2.empty() ? NULL : owner->FindChildByName(record->name2);

    // Each named child that resolves joins this node's child list (0xBFA9A0 _Buynode, 0xBFAC50 _Incsize:
    // the inlined push_back), then is linked in turn.
    for (LSet<LString>::Type::const_iterator it = record->childNames.begin(); it != record->childNames.end(); ++it)
    {
        CPrimNode* pChild = owner->FindChildByName(*it);
        if (pChild)
        {
            pNode->m_children.push_back(pChild);
            LinkHierarchy(pChild);
        }
    }
}

// ------------------------------------------------------------------------------------------------
// Misc emitted template bodies
// ------------------------------------------------------------------------------------------------

// 0xBFAE10 / 0xBFAE20 / 0xBFAE70 / 0xBFAE80 (four emitted copies: zero left/right/parent and return)
DWORD* CPrimBranch::InitTreeNodeA(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }
DWORD* CPrimBranch::InitTreeNodeB(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }
DWORD* CPrimBranch::InitTreeNodeC(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }
DWORD* CPrimBranch::InitTreeNodeD(DWORD* pNode) { pNode[1] = 0; pNode[2] = 0; pNode[3] = 0; return pNode; }

// 0xBF9EC0: checked std::vector<int>::operator[]
int CPrimBranch::VectorAt(DWORD* pVec, unsigned int index)
{
    int first = pVec[11];
    if (first && index < (unsigned int)((pVec[12] - first) >> 2))
        return *(int*)(INT_PTR)(first + 4 * index);
    // _invalid_parameter_noinfo() fires here in the original's checked build (dropped in retail).
    return *(int*)(INT_PTR)(pVec[11] + 4 * index);
}

// 0xBF9F80: iterator-image construct {0, a2} then overwrite [0] with a3 (invalid-arg checked).
DWORD* CPrimBranch::InitPairImage(DWORD* pImage, int nContainer, int nPtr)
{
    pImage[0] = 0;
    pImage[1] = nContainer;
    pImage[0] = nPtr;
    return pImage;
}

// 0xBFA0C0 / 0xBFA0E0 / 0xBF9F40 (trivial "return this" emitted template bodies)
void* CPrimBranch::IdentityA(void* p, int) { return p; }
void* CPrimBranch::IdentityB(void* p, int) { return p; }
void* CPrimBranch::IdentityC(void* p, int) { return p; }
