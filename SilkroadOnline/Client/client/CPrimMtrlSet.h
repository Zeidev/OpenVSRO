#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CPrim.h"    // base: CPrim : public IPrim (sizeof 0x38, LString m_name, LVector<INT_PTR> m_elements)

class CPrimMtrl;   // the materials of the set (CPrimMtrl.h)

// CPrimMtrlSet (RTTI .?AVCPrimMtrlSet@@, vftable 0x00E0BFC8) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimMtrlSet.cpp".
// A material-set primitive: the ".bmt" container (magic "JMXVBMT 0102") listing the materials used by a
// mesh. It adds NO data members of its own; it reuses the base CPrim storage:
//   - CPrim::m_name     (+0x0C)  the source file path, stored by CPrim::OnQueryName.
//   - CPrim::m_elements (+0x28)  LVector<INT_PTR>: the owned child-material handles (one CPrimMtrl* per entry).
// sizeof is therefore 0x38 (identical to CPrim). It is pooled through
// CMemPool<"S00064", CPrimMtrlSet, 1000, 1> (ResourceMgr.cpp); the ctor runs from the pool's New().
class CPrimMtrlSet : public CPrim
{
public:
    // 0xBF82C0: install the CPrimMtrlSet vftable (base CPrim::CPrim already ran) and set the base
    // m_formatType to 0 ("JMXVBMT" selector) so CheckFileSignature validates against the .bmt magic.
    CPrimMtrlSet();

    // vtable slot 0 (dtor 0xBF82E0; scalar-deleting thunk 0xBF8500, compiler re-emitted): release the
    // child materials (CPrim::ClearElements) and run the base destructor. No members of its own to free.
    virtual ~CPrimMtrlSet();

    // vtable slot 1 (0xBF9950) — overrides CPrim::OnQueryName: store the source path into m_name (base),
    // then open the .bmt archive named by pNamePath, verify the header, read the material count and load
    // each child material into m_elements. Returns 1 on success, 0 on failure.
    virtual int OnQueryName(void* pNamePath, INT_PTR nContext);

    // 0xBF8D60: linear search of m_elements for the material whose name (its resource info string)
    // case-insensitively equals pszName. Returns the 0-based index, or -1 when absent. Non-virtual.
    int FindMaterialIndex(const char* pszName);

    // 0xBC4F80: the number of materials in the set.
    int GetMaterialCount() const   { return static_cast<int>(m_elements.size()); }

    // 0xBF8610: material nIndex (NULL when out of range).
    CPrimMtrl* GetMaterial(int nIndex) const
    {
        if (nIndex < 0 || nIndex >= GetMaterialCount())
            return NULL;
        return reinterpret_cast<CPrimMtrl*>(m_elements[nIndex]);   // the handle vector stores the pointers
    }

    // 0xBF8AD0: write the material set back to its .bmt file (header + count + one record per material).
    // DEAD in retail (no callers); retained for completeness. Returns 1 on success, 0 on open failure.
    int Save();
};

C_ASSERT(sizeof(CPrimMtrlSet) == 0x38);
