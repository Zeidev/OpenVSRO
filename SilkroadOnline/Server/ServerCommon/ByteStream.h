#pragma once

#include <string.h>

#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/WireCheck.h"

// The bounded byte stream the instance records are written to / read from (the ByteStream_*
// functions of the analysis). Reject incomplete fields before touching the buffer.
class CByteStream
{
    void RequireRead(int nSize) const
    {
        if (!m_pBuffer || nSize < 0 || m_nReadPos < 0 || m_nReadPos > m_nWritePos
            || m_nWritePos > m_nCapacity || nSize > m_nWritePos - m_nReadPos)
            BSAssertFailAndThrow();
    }

    void RequireWrite(int nSize) const
    {
        if (!m_pBuffer || m_nWritePos < 0 || m_nWritePos > m_nCapacity
            || nSize < 0 || nSize > m_nCapacity - m_nWritePos)
            BSAssertFailAndThrow();
    }

public:
    // 0x445af0 (BYTE), 0x653d30 (WORD), 0x445b40 (DWORD), 0x532c10 (__int64)
    template <class T>
    CByteStream& Write(T value)
    {
        BS_WIRE_TYPE(T);
        RequireWrite((int)sizeof(T));
        *(T*)(m_pBuffer + m_nWritePos) = value;
        m_nWritePos += sizeof(T);
        return *this;
    }

    // 0x445ed0
    CByteStream& WriteBytes(const void* pData, WORD wSize)
    {
        RequireWrite(wSize);
        memcpy(m_pBuffer + m_nWritePos, pData, wSize);
        m_nWritePos += wSize;
        return *this;
    }

#ifdef OPENVSRO_WIRE_CHECK
    template <class T> CByteStream& WriteBytes(const T* pData, WORD wSize)
    {
        BS_WIRE_TYPE(T);
        return WriteBytes((const void*)pData, wSize);
    }
#endif

    // 0x445ea0: WORD length (lstrlenA), then the characters.
    CByteStream& WriteString(const char* psz)
    {
        int nLength = lstrlenA(psz);
        if (nLength > 0xFFFF)
            BSAssertFailAndThrow();
        RequireWrite(2 + nLength);
        WORD wLength = (WORD)nLength;
        Write<WORD>(wLength);
        if (wLength >= 1)
            WriteBytes(psz, wLength);
        return *this;
    }

    template <class T>
    CByteStream& Read(T& value)
    {
        BS_WIRE_TYPE(T);
        RequireRead((int)sizeof(T));
        value = *(T*)(m_pBuffer + m_nReadPos);
        m_nReadPos += sizeof(T);
        return *this;
    }

    // A read whose value is not used.
    CByteStream& Skip(int nSize)
    {
        RequireRead(nSize);
        m_nReadPos += nSize;
        return *this;
    }

    // 0x61b6e0: WORD length, then the characters.
    CByteStream& ReadString16(std::string& str)
    {
        RequireRead(2);
        WORD wLength = *(WORD*)(m_pBuffer + m_nReadPos);
        RequireRead(2 + wLength);
        str.assign((const char*)m_pBuffer + m_nReadPos + 2, wLength);
        m_nReadPos += 2 + wLength;
        return *this;
    }

public:
    int     m_nReadPos;     // +0
    int     m_nWritePos;    // +4  end of the data
    DWORD   m_dw08;         // +8
    int     m_nCapacity;    // +C
    BYTE*   m_pBuffer;      // +10

public:
    // Former free functions (R4b, CByteStream placeholders): the address of each body,
    // "rewrite helper" where the original has no function of its own.
    // sub_436EE0 (string in eax, stream in ecx; CGObjStruct::vf294): WORD length (lstrlenA), then the
    // characters; returns the stream.
    CByteStream* WriteStdString(const std::string& str);    // 0x436EE0
};

C_ASSERT(sizeof(CByteStream) == 0x14);
