#include "ModDataMultiTexRev.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)

static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

extern "C" size_t __cdecl _mbstrlen(const char* s);   // 0xCC8378 (CRT multibyte string length)


// 0xC07040: empty body - the member LString destructor and the base vptr reset are compiler-emitted.
ModDataMultiTexRev::~ModDataMultiTexRev()
{
}

// 0xC5ECC0 (vslot 3)
int ModDataMultiTexRev::Serialize(SModDataArchive* ar)
{
    if ( !IModData::Serialize(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->WriteValue(m_texIndex);   // +0x24

    // Length (4 bytes) then bytes; the original's throwaway std::string copy of the name is inert.
    const char* name = m_name.c_str();
    UINT length = static_cast<UINT>(_mbstrlen(name));   // 4 bytes in the file
    fm->WriteRaw(&length, 4);
    fm->Write(name, length);

    fm->WriteValue(m_option);     // +0x44
    return 1;
}

// 0xC61430 (vslot 4)
int ModDataMultiTexRev::DeserializePayload(SModDataArchive* ar)
{
    if ( !IModData::DeserializePayload(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->ReadValue(m_texIndex);    // +0x24
    fm->ReadString(m_name);       // the length-prefixed name (0xA09210)
    fm->ReadValue(m_option);      // +0x44
    return 1;
}
