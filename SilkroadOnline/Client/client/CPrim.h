#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "IPrim.h"    // polymorphic root (vptr@+0x00, virtual ~IPrim)
#include "BSLib/PoolStl.h"   // LString / LVector : the client's pooled (allocator_nonthread) string / vector

class CJArchiveFm;

// CPrim (RTTI .?AVCPrim@@, vftable 0x00E0AF7C, 5 slots) : public IPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\Prim.cpp"
// (the file-version assert strings embedded in CheckFileSignature name it). CPrim is the base of the
// visual-primitive hierarchy (meshes/navmesh/etc.). It owns a VC8 narrow name string and a pooled
// std::vector<int, allocator_nonthread<int> > of child-primitive handles, and drives their creation
// and release through the free dispatch helpers below (ReleaseElement / CreatePrimByFormat).
//
// Exact byte layout (G901, all 25 obj-range seeds). sizeof is 0x38:
//   +0x00 vptr (IPrim base; the compiler installs it, the original stores &CPrim::vftable explicitly)
//   +0x04 m_nRefCount       reference count of the resource-manager cache, zeroed by ctor
//   +0x08 m_formatType      format selector read by CheckFileSignature (0=TMB,1=SMB,2=KSB,3=NAB); its
//                           low word is also the resource-manager cache kind (0..5)
//                           ctor stores 0xFFFF = "no format", so the base always passes the check
//   +0x0C name string: pooled LString (0x1C-byte VC2005 layout: proxy +0x0C, buffer +0x10)
//   +0x28 m_elements        pooled LVector<INT_PTR> (0x10-byte image: proxy +0x28, first/last/end +0x2C..+0x37)
//
// m_name and m_elements are the real pooled library types; their inlined construct/grow/free/clear is
// re-inlined by the compiler, as are the out-of-line std::vector<int> template instantiations the
// original compiler emitted into Prim.obj (0xBC55A0 .. 0xBC6980).
class CPrim : public IPrim
{
public:
    // 0xBC6A00: install vptr, set name capacity 15 / length 0 / empty buffer, zero the element vector,
    // set m_formatType = 0xFFFF and m_nRefCount = 0. The two proxy words are deliberately left untouched.
    CPrim();

    // vtable slot 0 (scalar deleting destructor 0xBC64A0; body 0xBC63F0): clear and free the element
    // vector, free the name heap buffer when its capacity is >= 0x10, reset both to empty, then the
    // base IPrim vptr is reinstalled. The scalar deleting thunk additionally frees `this` via j__free
    // when its flags bit 0 is set; the compiler re-emits that thunk from this declaration.
    virtual ~CPrim();

    // vtable slot 1 (0xBC65A0): default implementation clears the narrow string handed in and returns
    // true. Original source name unresolved; behaviour-faithful best-effort name.
    virtual int OnQueryName(void* pNarrowString, INT_PTR nContext);

    // vtable slot 2 (0xBC6320): release every child handle through ReleaseElement, then empty the
    // element vector (capacity retained). This is the virtual "clear children" entry.
    virtual void ClearElements();

    // vtable slot 3 (0xBC64C0): write the primitive to an archive (the base: the name, a length prefix
    // + bytes); nFlags is read by the overrides (CPrimMesh: write its serialized flag).
    // Original source name unresolved; behaviour-faithful best-effort name.
    virtual int WriteToArchive(CJArchiveFm* pAr, int nFlags);

    // vtable slot 4 (0xBC4A80): read the primitive back from an archive (the resource object's sections);
    // bKeepData is bit0 of the .bsr file flags. The base reads nothing and returns 1.
    virtual int ReadFromArchive(CJArchiveFm* pAr, BOOL bKeepData);

    // 0xBC5690: read the 12-byte header (signature + version) from the loader stream and verify it
    // against the magic/version pair selected by m_formatType. Returns true when the header is valid
    // (or when m_formatType is the base 0xFFFF default). Non-virtual.
    bool CheckFileSignature(void* pLoader);

    // ---- free dispatch helpers emitted into Prim.obj (index owner = CPrim) -----------------------

    // The inline accessors CResourceMgr uses on a cached primitive (out-of-line COMDAT copies):
    // 0xBC49D0 / 0xBC49E0: one more / one less cache reference; the new count.
    int AddRef()                    { return ++m_nRefCount; }
    int Release()                   { return --m_nRefCount; }
    // 0xBC4A00: the cache kind (the low word of m_formatType).
    short GetKind() const           { return static_cast<short>(m_formatType); }
    // 0xBC4A10: the name (the cache key; named GetKey here because IPrimSound has its own GetName).
    const LString& GetKey() const   { return m_name; }
    // 0xBC4A40 / 0xBC4A60: the file name / the directory (with its trailing '\') of the name.
    void GetFileName(LString& strOut) const;
    void GetDirectory(LString& strOut) const;

    // 0xBC60E0: release one child handle. Reads the node's +0x04 format word and returns it to the
    // matching per-format node pool (0..2), else invokes the node's virtual scalar-deleting destructor.
    static int ReleaseElement(INT_PTR hElement);

    // 0xBC5650: construct a primitive for the low-word format of `format` (0/1/2 dispatch); other
    // formats yield 0. Returns the new instance (or 0).
    static INT_PTR CreatePrimByFormat(int format, int nOwner);

    // 0xBC5BE0 / 0xBC5CE0 / 0xBC5DE0: three emitted copies of "return a node to its per-format pool":
    // run the node's non-deleting destructor, stamp the free-list marker 0xFEEDFEEE, push its header
    // onto the pool free list, and drop the pool's live count (freeing the whole pool at zero). Each
    // copy binds a different global node pool; ReleaseElement selects one by the node's format word.
    static int* ReturnToNodePool0(void* pPool, void*** pNode);
    static int* ReturnToNodePool1(void* pPool, void*** pNode);
    static int* ReturnToNodePool2(void* pPool, void*** pNode);

    // 0x446D50: byte-swap the 32-bit big-endian field at pHeader+0x08 into host order (used by the
    // version-mismatch assert path in CheckFileSignature).
    static int ReadBigEndianField(INT_PTR pHeader);

public:
    int   m_nRefCount;      // +0x04  cache references (CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef)
    DWORD m_formatType;     // +0x08
    LString m_name;         // +0x0C  pooled narrow name (proxy +0x0C, buffer +0x10); proxy untouched by ctor
    LVector<INT_PTR>::Type m_elements; // +0x28  owned child-handle vector (proxy +0x28, first/last/end)
};

C_ASSERT(sizeof(CPrim)                       == 0x38);
C_ASSERT(offsetof(CPrim, m_nRefCount)        == 0x04);
C_ASSERT(offsetof(CPrim, m_formatType)       == 0x08);
C_ASSERT(offsetof(CPrim, m_name)             == 0x0C);
C_ASSERT(offsetof(CPrim, m_elements)         == 0x28);
