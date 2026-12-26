#include "ModDataMtrl.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)

// The SModDataArchive the slots receive is the IModData view of a CJArchiveFm (shared +0x20 cursor /
// +0x24 end). Reinterpret to the real reader so the per-field moves are its ReadValue/WriteValue and
// the block moves go through the real Read/Write, exactly as the engine does. The inlined per-field
// Flush/Refill paths (both the sub_40EEC0/sub_40EBA0 COMDAT copies and the fully-inlined buffer-grow
// branch the decompiler shows) are CJArchiveFm::WriteValue/ReadValue, so they collapse into those.
static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// 0xC09A40: seed the inherited header/payload and all material fields. The two LVector members are
// default-constructed empty (the original zeroes their first/last/end here); the ctor assigns every
// scalar directly, matching the original constructor.
ModDataMtrl::ModDataMtrl()
{
    // Base IModData header + payload (written directly by the original ctor).
    m_header = 0xFFFFFFFF;
    m_value  = 0.5f;          // ds:flt_E1B7E0
    m_word1  = 1;
    m_word2  = 0x110;
    m_word3  = 0xFFFFFFFF;
    m_word4  = 1;
    m_word5  = 0;
    m_byte1  = 0;
    m_byte2  = 0;
    m_byte3  = 0;
    m_byte4  = 0;

    // Material header words.
    m_dw24  = 1000;
    m_flags = 2;
    m_dw2C  = 1;

    // Scalar words.
    m_dw50 = 0;
    m_dw54 = 0;
    m_dw58 = 0;
    m_dw5C = 0;

    // Render/sampler-state defaults (+0x60).
    m_renderState.m_srcBlend   = 5;
    m_renderState.m_dstBlend   = 6;
    m_renderState.m_blendOp    = 5;
    m_renderState.m_colorWrite = 0;
    m_renderState.m_addrU      = 2;
    m_renderState.m_addrV      = 2;
    m_renderState.m_minFilter  = 2;
    m_renderState.m_magFilter  = 2;
    m_renderState.m_alphaRef   = 0x80;
    m_renderState.m_mipFilter  = 7;
    m_renderState.m_stateA     = 100;
    m_renderState.m_stateB     = 200;
    m_renderState.m_mipLodBias = 1.0f;

    m_dw70 = 0;
}

// 0xC09E70 (member dtor; 0xC09F20 is the scalar-deleting thunk): the original body is the inlined
// teardown of the two pooled vectors (destroy range + pool-free) and the base vptr reset, all emitted
// by the compiler for the LVector members and the base, so the body is empty.
ModDataMtrl::~ModDataMtrl()
{
}

// 0xC625D0 (vslot 1)
void ModDataMtrl::OnSlot1()
{
    MtrlLayer first;
    first.m_slot = 0;
    first.m_data[0] = 0.58f;
    first.m_data[1] = 0.58f;
    first.m_data[2] = 0.58f;
    first.m_data[3] = 1.0f;
    MtrlLayer last = first;
    last.m_slot = 1000;
    m_layers.reserve(2);    // 0xC616A0
    m_layers.push_back(first);   // 0xC62160
    m_layers.push_back(last);

    MtrlTexFrame firstFrame;
    firstFrame.m_index = 0;
    firstFrame.m_value = 10.0f;
    MtrlTexFrame lastFrame;
    lastFrame.m_index = 1000;
    lastFrame.m_value = 10.0f;
    m_texFrames.reserve(2);   // 0xC617F0
    m_texFrames.push_back(firstFrame);   // 0xC62220
    m_texFrames.push_back(lastFrame);
}

// 0xC62A80 (vslot 2): copy the base payload and every material field from another ModDataMtrl.
char ModDataMtrl::CopyPayload(const IModData* src)
{
    IModData::CopyPayload(src);
    const ModDataMtrl* m = static_cast<const ModDataMtrl*>(src);

    m_dw24  = m->m_dw24;
    m_flags = m->m_flags;
    m_dw2C  = m->m_dw2C;

    // Vector copy-assign collapses the original's reserve + resize + element-by-element copy.
    m_layers = m->m_layers;
    if ( (m->m_flags & 4) != 0 )
        m_texFrames = m->m_texFrames;

    m_dw50 = m->m_dw50;
    m_dw54 = m->m_dw54;
    m_dw58 = m->m_dw58;
    m_dw5C = m->m_dw5C;
    m_renderState = m->m_renderState;
    m_dw70 = m->m_dw70;

    // Original returns the source word at +0x68 (low byte in the char slot).
    return (char)m->m_renderState.m_alphaRef;
}

// 0xC5CEE0 (vslot 3): append the material fields after the base payload.
int ModDataMtrl::Serialize(SModDataArchive* ar)
{
    if ( !IModData::Serialize(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->WriteValue(m_dw24);    // +0x24
    fm->WriteValue(m_flags);   // +0x28

    // The original writes the Serialize caller's 2nd argument here (a type tag the loader reads to
    // dispatch the class, after which DeserializePayload skips this dword). The ported base Serialize
    // is single-arg, so the inert tag is written as 0; the reader discards it, so the stream round-trips.
    int typeTag = 0;
    fm->WriteValue(typeTag);

    int layerCount = (int)m_layers.size();
    fm->WriteValue(layerCount);
    for ( int i = 0; i < layerCount; ++i )
    {
        fm->WriteValue(m_layers[i].m_slot);                                     // +0x00
        fm->WriteRaw(m_layers[i].m_data, sizeof(m_layers[i].m_data)); // +0x04, 16 bytes
    }

    if ( (m_flags & 4) != 0 )
    {
        int frameCount = (int)m_texFrames.size();
        fm->WriteValue(frameCount);
        for ( int i = 0; i < frameCount; ++i )
        {
            fm->WriteValue(m_texFrames[i].m_index);   // +0x00
            fm->WriteValue(m_texFrames[i].m_value);   // +0x04
        }
    }

    fm->WriteValue(m_dw50);    // +0x50
    fm->WriteValue(m_dw54);    // +0x54
    fm->WriteValue(m_dw58);    // +0x58
    fm->WriteValue(m_dw5C);    // +0x5C
    fm->WriteRaw(&m_renderState, sizeof(m_renderState));   // +0x60, 16 bytes
    fm->WriteValue(m_dw70);    // +0x70
    return 1;
}

// 0xC626C0 (vslot 4): read the material fields back after the base payload.
int ModDataMtrl::DeserializePayload(SModDataArchive* ar)
{
    if ( !IModData::DeserializePayload(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->ReadValue(m_dw24);     // +0x24
    fm->ReadValue(m_flags);    // +0x28

    // The type-tag dword the serializer wrote is consumed and discarded here (the loader already used
    // it to pick this class); the original advances the cursor past it without storing it.
    int typeTag;
    fm->ReadValue(typeTag);
    (void)typeTag;

    int layerCount;
    fm->ReadValue(layerCount);
    m_layers.resize(layerCount);   // reserve + resize (the two inlined vector helpers)
    for ( int i = 0; i < layerCount; ++i )
    {
        fm->ReadValue(m_layers[i].m_slot);                                // +0x00
        fm->ReadRaw(m_layers[i].m_data, sizeof(m_layers[i].m_data));  // +0x04, 16 bytes
    }

    if ( (m_flags & 4) != 0 )
    {
        int frameCount;
        fm->ReadValue(frameCount);
        m_texFrames.resize(frameCount);
        for ( int i = 0; i < frameCount; ++i )
        {
            fm->ReadValue(m_texFrames[i].m_index);   // +0x00
            fm->ReadValue(m_texFrames[i].m_value);   // +0x04
        }
    }

    fm->ReadValue(m_dw50);     // +0x50
    fm->ReadValue(m_dw54);     // +0x54
    fm->ReadValue(m_dw58);     // +0x58
    fm->ReadValue(m_dw5C);     // +0x5C
    fm->ReadRaw(&m_renderState, sizeof(m_renderState));   // +0x60, 16 bytes
    fm->ReadValue(m_dw70);     // +0x70
    return 1;
}
