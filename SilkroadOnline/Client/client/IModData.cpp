#include "IModData.h"
#include "GFXFileManager/JArchiveFm.h"

// The serialize/deserialize slots walk a CJArchiveFm (now ported): SModDataArchive is the IModData view
// of its write/read cursor (m_pCur +0x20) and buffer end (m_pEnd +0x24). The two archive helpers the
// original called at 0x40EEC0 / 0x40EBA0 are the out-of-line COMDAT copies of CJArchiveFm::Flush (grow
// the buffer before a store) and CJArchiveFm::Refill (fill the buffer by the missing deficit on a read),
// so they resolve to those real member symbols. The archive pointer is reinterpreted to CJArchiveFm (the
// layouts share +0x20/+0x24); Refill's receiver, lost when it was modelled as a bare free function, is
// restored here.
static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// 0xC02B30 (base destructor body; scalar deleting thunk is compiler-emitted for vftable slot 0)
IModData::~IModData()
{
    // vptr reset only; no fields freed, no base.
}

// vftable slot 1 (0xC02B40): empty hook.
void IModData::OnSlot1()
{
}

// 0xC5ACE0 (vslot 2)
char IModData::CopyPayload(const IModData* src)
{
    m_value = src->m_value;
    m_word1 = src->m_word1;
    m_word2 = src->m_word2;
    m_word3 = src->m_word3;
    m_word4 = src->m_word4;
    m_word5 = src->m_word5;
    m_byte1 = src->m_byte1;
    m_byte2 = src->m_byte2;
    m_byte3 = src->m_byte3;
    m_byte4 = src->m_byte4;
    return (char)m_byte4;   // original returns the last byte it copied
}

// 0xC5C130 (vslot 3): append the header then the 28-byte payload, growing the buffer before each store.
int IModData::Serialize(SModDataArchive* ar)
{
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *ar->cursor = (int)m_header;              ar->cursor += 1;
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *(float*)ar->cursor = m_value;            ar->cursor += 1;
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *ar->cursor = (int)m_word1;               ar->cursor += 1;
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *ar->cursor = (int)m_word2;               ar->cursor += 1;
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *ar->cursor = (int)m_word3;               ar->cursor += 1;
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *ar->cursor = (int)m_word4;               ar->cursor += 1;
    if ( (UINT_PTR)(ar->cursor + 1) > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
    *ar->cursor = (int)m_word5;               ar->cursor += 1;

    // The four bytes one at a time, each after its own buffer check (0xC5C1F8..0xC5C28B).
    const unsigned char abBytes[4] = { (unsigned char)m_byte1, (unsigned char)m_byte2,
                                       (unsigned char)m_byte3, (unsigned char)m_byte4 };
    for ( int i = 0; i < 4; ++i )
    {
        if ( (UINT_PTR)ar->cursor + 1 > (UINT_PTR)ar->end ) AsArchive(ar)->Flush();
        unsigned char* p = (unsigned char*)ar->cursor;
        *p = abBytes[i];
        ar->cursor = (int*)(p + 1);
    }
    return (int)(INT_PTR)ar;
}

// 0xC5C2A0 (vslot 4): read the payload back (header is consumed by the caller, not here).
int IModData::DeserializePayload(SModDataArchive* ar)
{
    CJArchiveFm* archive = AsArchive(ar);
    if (!archive->EnsureBuffered(28))
        return 0;
    archive->ReadValue(m_value);
    archive->ReadValue(m_word1);
    archive->ReadValue(m_word2);
    archive->ReadValue(m_word3);
    archive->ReadValue(m_word4);
    archive->ReadValue(m_word5);

    unsigned char* bytes = (unsigned char*)ar->cursor;
    m_byte1 = bytes[0];
    m_byte2 = bytes[1];
    m_byte3 = bytes[2];
    m_byte4 = bytes[3];
    ar->cursor = (int*)(bytes + 4);
    return (int)(INT_PTR)ar;
}
