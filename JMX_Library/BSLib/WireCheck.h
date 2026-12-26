#pragma once

#include <stddef.h>

// The packet check of an x64 build (not in the originals; docs\MODERNIZE.md). With WIRE_CHECK=1
// (targets.py) every type that is written into or read from a message, a byte stream or a
// reference data row, or read from or written to a file, leaves a symbol with its name and its
// size in the .obj.
// tools\check_packets.py compares those symbols of an x86 and an x64 build: they have to be the
// same, as both builds have to read and write the same bytes. tools\check_layouts.py compares
// the fields of the structures among them. Other builds compile nothing here.
#if defined(OPENVSRO_WIRE_CHECK) && defined(__cplusplus)

template <class T, size_t nSize>
struct BSWireType
{
    static __declspec(noinline) void Mark()
    {
        static volatile long s_nMark;
        s_nMark = 1;
    }
};

#define BS_WIRE_TYPE(T) BSWireType<T, sizeof(T)>::Mark()

// For a raw "pointer, size" member: an overload that notes the type behind the pointer.
#define BS_WIRE_RAW_OVERLOADS(ret, WriteName, ReadName, size_type)                          \
    template <class T> ret WriteName(const T* pSrc, size_type nSize)                        \
    {                                                                                       \
        BS_WIRE_TYPE(T);                                                                    \
        return WriteName((const void*)pSrc, nSize);                                         \
    }                                                                                       \
    template <class T> ret ReadName(T* pDst, size_type nSize)                               \
    {                                                                                       \
        BS_WIRE_TYPE(T);                                                                    \
        return ReadName((void*)pDst, nSize);                                                \
    }

// The raw file functions of Windows and the C library: overloads that note the type of the buffer
// and pass the call on (a void* buffer takes the function itself). A WIRE_CHECK build
// force-includes this header (targets.py), so every call in every source goes through them.
#include <windows.h>
#include <io.h>
#include <stdio.h>

template <class T>
BOOL ReadFile(HANDLE hFile, T* pDst, DWORD nSize, LPDWORD pnRead, LPOVERLAPPED pOverlapped)
{
    BS_WIRE_TYPE(T);
    return ::ReadFile(hFile, (LPVOID)pDst, nSize, pnRead, pOverlapped);
}

template <class T>
BOOL WriteFile(HANDLE hFile, const T* pSrc, DWORD nSize, LPDWORD pnWritten,
               LPOVERLAPPED pOverlapped)
{
    BS_WIRE_TYPE(T);
    return ::WriteFile(hFile, (LPCVOID)pSrc, nSize, pnWritten, pOverlapped);
}

template <class T>
size_t BSWire_fread(T* pDst, size_t nSize, size_t nCount, FILE* pFile)
{
    BS_WIRE_TYPE(T);
    return ::fread((void*)pDst, nSize, nCount, pFile);
}

template <class T>
size_t BSWire_fwrite(const T* pSrc, size_t nSize, size_t nCount, FILE* pFile)
{
    BS_WIRE_TYPE(T);
    return ::fwrite((const void*)pSrc, nSize, nCount, pFile);
}

inline size_t BSWire_fread(void* pDst, size_t nSize, size_t nCount, FILE* pFile)
{
    return ::fread(pDst, nSize, nCount, pFile);
}

inline size_t BSWire_fwrite(const void* pSrc, size_t nSize, size_t nCount, FILE* pFile)
{
    return ::fwrite(pSrc, nSize, nCount, pFile);
}

template <class T>
int _read(int nFile, T* pDst, unsigned int nSize)
{
    BS_WIRE_TYPE(T);
    return ::_read(nFile, (void*)pDst, nSize);
}

template <class T>
int _write(int nFile, const T* pSrc, unsigned int nSize)
{
    BS_WIRE_TYPE(T);
    return ::_write(nFile, (const void*)pSrc, nSize);
}

// (macros with arguments: libvorbis takes the address of fread)
#define fread(pDst, nSize, nCount, pFile) BSWire_fread(pDst, nSize, nCount, pFile)
#define fwrite(pSrc, nSize, nCount, pFile) BSWire_fwrite(pSrc, nSize, nCount, pFile)

#else

#define BS_WIRE_TYPE(T) ((void)0)

#endif
