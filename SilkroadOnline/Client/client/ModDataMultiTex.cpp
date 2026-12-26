#include "ModDataMultiTex.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)

// The SModDataArchive the slots receive is the IModData view of a CJArchiveFm (shared +0x20 cursor /
// +0x24 end). Reinterpret to the real reader so the per-field moves are its ReadValue/WriteValue and
// the name goes through the real Write / read-string helper, exactly as the engine does.
static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

extern "C" size_t __cdecl _mbstrlen(const char* s);   // 0xCC8378 (CRT multibyte string length)


// 0xC06FF0: the decompiled body is the inlined LString teardown (pool-free when the name spilled to
// the heap, reset to the empty SSO state) plus the base vptr reset - both emitted by the compiler for
// the member destructor and the base, so the body is empty.
ModDataMultiTex::~ModDataMultiTex()
{
}

// 0xC5EB20 (vslot 3)
int ModDataMultiTex::Serialize(SModDataArchive* ar)
{
    if ( !IModData::Serialize(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->WriteValue(m_texIndex);   // +0x24

    // Write the name's mbcs length (4 bytes) then its bytes. The original first materializes a
    // throwaway std::string copy of the name; that copy is behaviourally inert, so it is dropped.
    const char* name = m_name.c_str();
    UINT length = static_cast<UINT>(_mbstrlen(name));   // 4 bytes in the file
    fm->WriteRaw(&length, 4);
    fm->Write(name, length);

    fm->WriteValue(m_option);     // +0x44
    return 1;
}

// 0xC613B0 (vslot 4)
int ModDataMultiTex::DeserializePayload(SModDataArchive* ar)
{
    if ( !IModData::DeserializePayload(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->ReadValue(m_texIndex);    // +0x24
    fm->ReadString(m_name);       // the length-prefixed name (0xA09210)
    fm->ReadValue(m_option);      // +0x44
    return 1;
}
