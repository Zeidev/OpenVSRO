#include "ModDataTexAni.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)

#include <string.h>   // memset

static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// 0xC04330: seed the inherited header/payload and the animation fields.
ModDataTexAni::ModDataTexAni()
{
    // Base IModData header + payload, written directly by the original constructor.
    m_header = 0xFFFFFFFF;
    m_value  = 0.5f;
    m_word1  = 1;
    m_word2  = 0x110;
    m_word3  = 0xFFFFFFFF;
    m_word4  = 1;
    m_word5  = 0;
    m_byte1  = 0;
    m_byte2  = 0;
    m_byte3  = 0;
    m_byte4  = 0;

    // Derived scalars.
    m_animParam0 = 0.0f;
    m_animParam1 = 1;
    m_animParam2 = 1;
    m_animParam3 = 1;
    m_animParam4 = 1;

    // The original zeroes the matrix, writes an identity diagonal, then zeroes the same
    // 64 bytes again - so the identity is a dead store. Zero is the right default: the fields are scroll
    // velocities (CRTModTexAni::ScrollMatrix 0xC82830 adds them times the elapsed time).
    memset(m_texMatrix, 0, sizeof(m_texMatrix));
    m_texMatrix[15] = 1.0f;
    m_texMatrix[10] = 1.0f;
    m_texMatrix[5]  = 1.0f;
    m_texMatrix[0]  = 1.0f;
    memset(m_texMatrix, 0, sizeof(m_texMatrix));
}

// 0xC043C0: empty body - no members to free, the base vptr reset is compiler-emitted.
ModDataTexAni::~ModDataTexAni()
{
}

// 0xC5D480 (vslot 3)
int ModDataTexAni::Serialize(SModDataArchive* ar)
{
    if ( !IModData::Serialize(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->WriteValue(m_animParam0);   // +0x24
    fm->WriteValue(m_animParam1);   // +0x28
    fm->WriteValue(m_animParam2);   // +0x2C
    fm->WriteValue(m_animParam3);   // +0x30
    fm->WriteValue(m_animParam4);   // +0x34
    fm->WriteRaw(m_texMatrix, sizeof(m_texMatrix));   // +0x38, 64 bytes
    return 1;
}

// 0xC5C5A0 (vslot 4)
int ModDataTexAni::DeserializePayload(SModDataArchive* ar)
{
    if ( !IModData::DeserializePayload(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->ReadValue(m_animParam0);   // +0x24
    fm->ReadValue(m_animParam1);   // +0x28
    fm->ReadValue(m_animParam2);   // +0x2C
    fm->ReadValue(m_animParam3);   // +0x30
    fm->ReadValue(m_animParam4);   // +0x34
    fm->ReadRaw(m_texMatrix, sizeof(m_texMatrix));   // +0x38, 64 bytes
    return 1;
}
