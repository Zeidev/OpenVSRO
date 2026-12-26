#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LWString : the client's pooled (allocator_nonthread) std::wstring

class CMsgStreamBuffer;

// __SQuestContents (RTTI .?AU__SQuestContents@@, a global-scope struct; the leading double underscore
// is part of its name). vftable 0x00DDF1CC, one virtual slot (the scalar deleting destructor). No base.
// sizeof==0x48. It embeds two wide pooled strings (LWString, 0x1C-byte VC2005 layout) at +0x08 and
// +0x24, a byte flag, a byte entry count, and a raw ordinary-new allocation at +0x44 that is freed
// through CRT free (not the pool).

// The raw allocation at __SQuestContents+0x44: a 12-byte reserved header (3 words the code never
// initialises) followed by the entry DWORDs. It is an ordinary-new buffer freed with CRT free, NOT a
// pooled/STL container, so it is modelled as a typed header struct with a trailing flexible array rather
// than raw pointer arithmetic on a void*.
struct SQuestEntryBuffer
{
    DWORD_PTR reserved[3];   // +0x00  leading header, left uninitialised
    DWORD_PTR entries[1]; // +0x0C  m_entryCount40 entry DWORDs (flexible array)
};

struct __SQuestContents
{
public:
    // 0x008B7550: install the vftable, default-construct both strings empty, null the buffer, call
    // Clear, then set the flag to 1.
    __SQuestContents();
    // 0x008B75D0 (scalar deleting destructor 0x008B7760): Clear, then both strings' heaps are freed by
    // their implicit destructors (the second string before the first, matching reverse member order).
    virtual ~__SQuestContents();

    // 0x008B6E90: flag=0, assign empty to the first string, entry count=0, CRT-free the buffer if set.
    // The second string is deliberately left untouched (a proven reset asymmetry, preserved).
    void Clear();

    // 0x008B71D0 (retn 4): copy m_flag04, m_text1 and the entry buffer from src. m_text2 is NOT copied,
    // and the first 12 bytes of a freshly allocated buffer are left uninitialised (both preserved).
    void Assign(const __SQuestContents& src);

    // 0x008B6ED0 (retn 4): the quest-contents part of a quest-info packet record: the flag, the
    // objective text key (narrow on the wire, kept wide in m_text1), the entry count and the entry
    // DWORDs. With the flag set, each entry rebuilds the displayed objective text (m_text2) from the
    // key's text-table format; a changed text of an already known objective is shown as a notice.
    void ReadFromPacket(CMsgStreamBuffer* pMsg);

public:
    BYTE          m_flag04;         // +0x04  byte state: Clear sets 0, ctor sets 1 afterwards
    BYTE          m_pad05[3];       // +0x05  alignment padding
    LWString      m_text1;          // +0x08  first wide string  (ends at +0x23)
    LWString      m_text2;          // +0x24  second wide string (ends at +0x3F)
    BYTE          m_entryCount40;   // +0x40  unsigned buffer entry count
    BYTE          m_pad41[3];       // +0x41  alignment padding
    SQuestEntryBuffer* m_buffer44;  // +0x44  raw ordinary-new allocation, freed through CRT free
};

C_ASSERT(sizeof(__SQuestContents) == 0x48);
C_ASSERT(offsetof(__SQuestContents, m_flag04)       == 0x04);
C_ASSERT(offsetof(__SQuestContents, m_text1)        == 0x08);
C_ASSERT(offsetof(__SQuestContents, m_text2)        == 0x24);
C_ASSERT(offsetof(__SQuestContents, m_entryCount40) == 0x40);
C_ASSERT(offsetof(__SQuestContents, m_buffer44)     == 0x44);
