#include "CModDataSet.h"
#include "ModDataFactory.h"                       // CreateModData / DestroyModData

#include <mbstring.h>                              // _mbstrlen
#include "BSLib/BSDebug.h"                         // BS_ASSERT
#include "GFXFileManager/JArchiveFm.h"             // CJArchiveFm (the real archive)



// 0xC0ACE0
CModDataSet::CModDataSet()
    : m_pendingFlag(0),   // not set by the original ctor; the caller fills it right after (0xC02D50)
      m_pContext(0),
      m_flags(0),
      m_dwKey(0xFFFFFFFF)
{
    // m_mods and m_name default-construct empty.
}

// 0xC0A0A0
CModDataSet::~CModDataSet()
{
    for ( ModMap::iterator it = m_mods.begin(); it != m_mods.end(); ++it )
        DestroyModData(it->second);
    // m_mods (tree nodes) and m_name (SSO buffer) then tear themselves down.
}

// 0xC060C0
BOOL CModDataSet::WriteToArchive(CJArchiveFm* ar)
{
    ar->WriteValue(m_flags);
    ar->WriteValue(m_dwKey);

    const char* name = m_name.c_str();
    // Not in the original (fix): the original measured the name with _mbstrlen (a multibyte CHARACTER
    // count) but then wrote that many BYTES, truncating names with DBCS characters; the byte length is
    // written (the same value for single-byte names).
    DWORD len = (DWORD)strlen(name);
    ar->WriteRaw(&len, sizeof(len));
    ar->Write(name, len);

    ar->WriteValue((DWORD)m_mods.size());
    for ( ModMap::iterator it = m_mods.begin(); it != m_mods.end(); ++it )
    {
        // The original passes m_pContext->m_dwFileVersion as a second argument (the stream version / type tag).
        // The ported IModData::Serialize is single-argument across the whole ModData family, so that tag
        // is not forwarded here; widening IModData::Serialize would be needed to carry it.
        it->second->Serialize(reinterpret_cast<SModDataArchive*>(ar));
    }
    return TRUE;
}

// 0xC06980
IModData* CModDataSet::FindModifier(int classId)
{
    ModMap::iterator it = m_mods.find(classId);
    if ( it == m_mods.end() )
        return 0;
    return it->second;
}

// 0xC0A200
BOOL CModDataSet::AddModifier(IModData* pMod)
{
    // The pending flag is stamped onto the modifier before the duplicate check (so even a rejected
    // modifier keeps it), matching the original.
    pMod->m_word4 = m_pendingFlag;

    if ( FindModifier((int)pMod->m_header) )
    {
        // Duplicate class id (ModPalette.cpp:78, original assert text "ClassID"); reject it.
        BS_ASSERT( !"CModDataSet::AddModifier: duplicate ClassID" );
        return FALSE;
    }

    m_mods[(int)pMod->m_header] = pMod;
    return TRUE;
}

// 0xC0B5A0
void CModDataSet::CloneModifiersFrom(const CModDataSet* pSource)
{
    for ( ModMap::const_iterator it = pSource->m_mods.begin(); it != pSource->m_mods.end(); ++it )
    {
        const int nClassId = it->first;
        IModData* pClone = CreateModData(nClassId);
        pClone->m_header = nClassId;
        pClone->CopyPayload(it->second);
        AddModifier(pClone);
    }
}

// 0xC0B640
BOOL CModDataSet::ReadFromArchive(CJArchiveFm* ar)
{
    ar->ReadValue(m_flags);
    ar->ReadValue(m_dwKey);
    ar->ReadString(m_name);   // 0xA09210

    int count = 0;
    ar->ReadValue(count);
    for ( int i = 0; i < count; ++i )
    {
        int nClassId = 0;
        ar->ReadValue(nClassId);
        IModData* pMod = CreateModData(nClassId);
        pMod->m_header = nClassId;
        // The original also passes m_pContext->m_dwFileVersion (the stream tag) to slot 4; the ported
        // IModData::DeserializePayload is single-argument across the ModData family (see WriteToArchive).
        pMod->DeserializePayload(reinterpret_cast<SModDataArchive*>(ar));
        IModData*& pSlot = m_mods[nClassId];
        if ( pSlot )
            DestroyModData(pSlot);   // a duplicate class id: the later modifier replaces the earlier
        pSlot = pMod;
    }
    return TRUE;
}

// 0xC02D50
void CModDataSet::SetContext(CResObject* pContext, DWORD pendingFlag)
{
    m_pContext    = pContext;
    m_pendingFlag = pendingFlag;
}
