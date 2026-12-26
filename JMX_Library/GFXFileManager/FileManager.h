#pragma once

#include <winsock2.h>
#include <windows.h>

class CJArchiveFm;

// FileManager.h: IFileManager, the file manager interface of GFXFileManager.dll (RTTI
// .?AVIFileManager@@, vftable 0x1003B3BC, 55 slots; implementations CPFileManager = the pack
// files (vftable 0x1003BB84) and CWFileManager = the plain file system (vftable 0x1003BC7C), both
// with a 56th slot of their own). Slots 47, 48, 51 and 52 have bodies in the interface itself
// (the same function in both implementations); the others are pure. The DLL creates and releases
// the objects (GFXFileManager.h); the games and tools only call through the vtable.
//
// Names: the Korean error texts of the DLL name CreateWriteFile, DeleteFile, CreateDirectory,
// RemoveDirectory, SetCurrentDirectory and the directory LOCK / UNLOCK; GetVersion / CheckVersion
// come from "Dll Version(%x) Necessary Version(%x)" / "Invalid Version(GFXFileManager.dll(Check
// Version))". The other names are ours, from what the two implementations do (addresses: CP / CW
// slot functions). Handles: the DLL returns its own file numbers (-1 on a failure); the original
// callers compare them with INVALID_HANDLE_VALUE (server assert texts "hSrc(%s) !=
// INVALID_HANDLE_VALUE"), so they are HANDLEs here. Several Win32 names (DeleteFile,
// CreateDirectory ...) are A/W macros: with windows.h included first the slots become the ...A
// names in every translation unit alike.

// The find records of FindFirstFile / FindNextFile / FindClose (the handle record is 0x390 bytes,
// the data record 0x1C0 bytes with a WIN32_FIND_DATAA at +0x80 in the plain file system; layouts in
// gfx/GFXFileManager/FM_FIND_HANDLE.h / FM_FIND_DATA.h).
struct FM_FIND_HANDLE;
struct FM_FIND_DATA;
// The parameter block of ShowFileDialog (owner window at +0, the chosen directory path / file
// name copied to the buffers at +0C / +10; layout in gfx/GFXFileManager/FM_FILE_DIALOG.h).
struct FM_FILE_DIALOG;

// Message / progress callback (slot 41): nType 1 = an error text (nonzero result: no message
// box), 2 / 3 / 4 = import progress (directory, file, done). __cdecl.
typedef int (__cdecl* PFN_FM_CALLBACK)(int nType, const char* pszText, const char* pszCaption);
// Callback of TraverseDirectory (slot 48): nEvent 0 = start, 1 = entering a directory (pData),
// 2 = leaving it, 3 = a file (pData).
typedef void (__cdecl* PFN_FM_TRAVERSE)(int nEvent, FM_FIND_DATA* pData, void* pUser);

class IFileManager
{
public:
    // 1 = pack file manager (CP 0x100052B0), 2 = plain file system (CW 0x10011780).
    virtual int GetType() = 0;                                                  // 0
    // Key 1 (pack): block cache size (at least 1, the cache shrinks to it); key 2 (plain): lower
    // case path check flag. CP 0x100058F0 / CW 0x10011790.
    virtual BOOL SetConfig(int nKey, int nValue) = 0;                           // 1
    // Key 1 (pack): the cache size into *pnValue. CP 0x10005920 / CW 0x100117B0 (always 0).
    virtual BOOL GetConfig(int nKey, int* pnValue) = 0;                         // 2
    // A new pack file (closes the open one first). CP 0x10007D80 / CW 0x100117C0.
    virtual BOOL CreateContainer(const char* pszName, const char* pszKey) = 0;  // 3
    // Opens the container (pack file name, or the plain file system's root); nMode nonzero =
    // read / write (the DLL tests the byte; the callers push their int). CP 0x10007E50 /
    // CW 0x100117E0.
    virtual BOOL OpenContainer(const char* pszName, const char* pszKey, BYTE nMode) = 0; // 4
    // CP 0x10010730 / CW 0x10011800.
    virtual BOOL CloseContainer() = 0;                                          // 5
    // CP 0x10005950 / CW 0x10011830 (always 1).
    virtual BOOL IsOpen() = 0;                                                  // 6
    // Closes every open file (slot 17 on each). CP 0x1000B3B0 / CW 0x10014450.
    virtual BOOL CloseAllFiles() = 0;                                           // 7
    // The size of the open file list. CP 0x100097A0 / CW 0x10013240.
    virtual int GetOpenFileCount() = 0;                                         // 8
    // Opens the file a find record describes (pack only). CP 0x100107E0 / CW 0x10011840 (-1).
    virtual HANDLE OpenFindData(FM_FIND_DATA* pData) = 0;                       // 9
    // Opens the file for the archive (its manager, handle and buffer); FALSE on a failure.
    // CP 0x10011690 / CW 0x10013250.
    virtual BOOL OpenArchive(CJArchiveFm* pArchive, const char* pszName, DWORD dwAccess,
                             DWORD dwSize) = 0;                                 // 10
    // INVALID_HANDLE_VALUE on a failure. dwSize: the size to reserve when a pack file is opened
    // for writing (the plain file system ignores it). CP 0x100115D0 / CW 0x10017C70.
    virtual HANDLE Open(const char* pszName, DWORD dwAccess, DWORD dwSize) = 0; // 11
    // Stubs in both implementations: -1 / 0, no arguments. CP 0x10011460 / 0x10011470,
    // CW 0x10017330 / 0x10017340.
    virtual HANDLE OpenStub() = 0;                                              // 12
    virtual int QueryStub() = 0;                                                // 13
    // CreateWriteFile for the archive (write flag set). CP 0x100097B0 / CW 0x10013310.
    virtual BOOL CreateWriteArchive(CJArchiveFm* pArchive, const char* pszName,
                                    DWORD dwSize) = 0;                          // 14
    // A file opened for writing (an existing one is deleted first). CP 0x1000D170 /
    // CW 0x10016400.
    virtual HANDLE CreateWriteFile(const char* pszName, DWORD dwSize) = 0;      // 15
    // CP 0x1000B400 / CW 0x10011850 (0).
    virtual BOOL DeleteFile(const char* pszName) = 0;                           // 16
    // CP 0x1000BA00 / CW 0x10014890.
    virtual BOOL Close(HANDLE hFile) = 0;                                       // 17
    // CP 0x1000BB90 / CW 0x100149A0.
    virtual BOOL Read(HANDLE hFile, void* pBuffer, DWORD dwSize, DWORD* pdwRead) = 0; // 18
    // CP 0x1000BD50 / CW 0x10014AB0.
    virtual BOOL Write(HANDLE hFile, const void* pBuffer, DWORD dwSize,
                       DWORD* pdwWritten) = 0;                                  // 19
#ifdef OPENVSRO_WIRE_CHECK
    template <class T> BOOL Read(HANDLE hFile, T* pBuffer, DWORD dwSize, DWORD* pdwRead)
    {
        BS_WIRE_TYPE(T);
        return Read(hFile, (void*)pBuffer, dwSize, pdwRead);
    }
    template <class T> BOOL Write(HANDLE hFile, const T* pBuffer, DWORD dwSize, DWORD* pdwWritten)
    {
        BS_WIRE_TYPE(T);
        return Write(hFile, (const void*)pBuffer, dwSize, pdwWritten);
    }
#endif
    // Drive and directory of the program (from the command line). CP 0x10005960 /
    // CW 0x10011860.
    virtual const char* GetExeDirectory() = 0;                                  // 20
    // File name and extension of the program. CP 0x10005970 / CW 0x10011870.
    virtual const char* GetExeFileName() = 0;                                   // 21
    // The pack file position of the current directory block (the root is 256) into *pPos;
    // returns pPos. The DLL returns the 8 bytes through a hidden pointer (GFXFileManager.dll
    // 0x10004043: retn 4, *a2 = position, eax = a2), which a POD LARGE_INTEGER return value
    // would not do (MSVC returns it in edx:eax), so the hidden pointer is the explicit argument:
    // the same thiscall frame. CP 0x10005980 / CW 0x10011880 (0).
    virtual LARGE_INTEGER* GetCurrentDirectoryPos(LARGE_INTEGER* pPos) = 0;     // 22
    // CP 0x100059A0 / CW 0x100118A0 (0).
    virtual BOOL SetCurrentDirectoryPos(LARGE_INTEGER pos) = 0;                 // 23
    // CP 0x10010FC0 / CW 0x100118B0.
    virtual BOOL CreateDirectory(const char* pszName) = 0;                      // 24
    // CP 0x10007F40 / CW 0x100118D0.
    virtual BOOL RemoveDirectory(const char* pszName) = 0;                      // 25
    // Back to the root directory. CP 0x100059C0 / CW 0x100118F0.
    virtual BOOL ResetDirectory() = 0;                                          // 26
    // CP 0x10008240 / CW 0x100119A0.
    virtual BOOL SetCurrentDirectory(const char* pszName) = 0;                  // 27
    // The current directory into pszOut (cchOut characters); its length. CP 0x100059E0 /
    // CW 0x10011A70.
    virtual DWORD GetCurrentDirectory(DWORD cchOut, char* pszOut) = 0;          // 28
    // The base directory (CMapLoader::Initialize: the data path + "data\\" on its own plain
    // file system manager); eax is not read. CP 0x10005E50 / CW 0x10011AA0.
    virtual BOOL SetRootDirectory(const char* pszPath) = 0;                     // 29
    // The base directory into pszOut (MAX_PATH). CP 0x10005E80 / CW 0x10011AE0.
    virtual BOOL GetRootDirectory(char* pszOut) = 0;                            // 30
    // Returns pHandle (its first byte: something found). CP 0x10005F30 / CW 0x10011B70.
    virtual FM_FIND_HANDLE* FindFirstFile(FM_FIND_HANDLE* pHandle, const char* pszPattern,
                                          FM_FIND_DATA* pData) = 0;             // 31
    // CP 0x10008790 / CW 0x10011BE0.
    virtual BOOL FindNextFile(FM_FIND_HANDLE* pHandle, FM_FIND_DATA* pData) = 0; // 32
    // CP 0x10005FB0 / CW 0x10011C40.
    virtual BOOL FindClose(FM_FIND_HANDLE* pHandle) = 0;                        // 33
    // The name of the open file into pszOut (cchOut characters; CRTNavMeshDungeon::
    // CheckHeader). CP 0x1000BF80 / CW 0x10014BC0.
    virtual BOOL GetFileName(HANDLE hFile, char* pszOut, DWORD cchOut) = 0;     // 34
    // CP 0x1000C170 / CW 0x10014CD0.
    virtual DWORD GetFileSize(HANDLE hFile, DWORD* pdwSizeHigh) = 0;            // 35
    // CP 0x1000C260 / CW 0x10014DB0.
    virtual BOOL GetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite) = 0; // 36
    // CP 0x1000C3D0 / CW 0x10014EA0.
    virtual BOOL SetFileTime(HANDLE hFile, FILETIME* pftCreation, FILETIME* pftLastWrite) = 0; // 37
    // CP 0x1000C560 / CW 0x10014F90.
    virtual DWORD Seek(HANDLE hFile, LONG lDistance, DWORD dwMoveMethod) = 0;   // 38
    // The owner window of the message boxes. CP 0x10018EC0 / CW 0x10011CA0.
    virtual HWND GetHwnd() = 0;                                                 // 39
    // Returns hWnd. CP 0x10018ED0 / CW 0x10011CB0.
    virtual HWND SetHwnd(HWND hWnd) = 0;                                        // 40
    // Returns pfnCallback. Called with the creator's option right after creation when it is
    // not 0 (CAutoFileManager::CreateObject). CP 0x10018EE0 / CW 0x10011CC0.
    virtual PFN_FM_CALLBACK SetCallback(PFN_FM_CALLBACK pfnCallback) = 0;       // 41
    // Plain directory pszSrcDir\pszName (pszName "*.*": the directory itself) into the pack
    // directory pszDstDir, recursively; bOverwrite replaces existing entries. Pack only:
    // CP 0x10018EF0 / CW 0x10011CD0 (0).
    virtual BOOL ImportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                 const char* pszName, BYTE bOverwrite) = 0;     // 42
    // One plain file into the pack (name shorter than 0x58). CP 0x10019140 / CW 0x10011CE0 (0).
    virtual BOOL ImportFile(const char* pszSrcDir, const char* pszDstDir,
                            const char* pszFileName, BYTE bOverwrite) = 0;      // 43
    // Pack directory into a plain directory, recursively. CP 0x10019400 / CW 0x10011CF0 (0).
    virtual BOOL ExportDirectory(const char* pszSrcDir, const char* pszDstDir,
                                 const char* pszName, BYTE bOverwrite) = 0;     // 44
    // One pack file into a plain directory. CP 0x100195F0 / CW 0x10011D00 (0).
    virtual BOOL ExportFile(const char* pszSrcDir, const char* pszDstDir,
                            const char* pszFileName, BYTE bOverwrite) = 0;      // 45
    // _access: 0 when the file can be opened with nMode (0 / 2 read, 4 write, 6 both), else
    // -1. CP 0x10005FE0 / CW 0x10011D10.
    virtual int Access(const char* pszName, int nMode) = 0;                     // 46
    // The file browser dialog of the DLL (resource 0x65); TRUE when a file was chosen.
    // 0x100017C0 (interface body).
    virtual BOOL ShowFileDialog(FM_FILE_DIALOG* pDialog);                       // 47
    // Walks the current directory recursively (subdirectories, then the files matching
    // pszFilter). 0x10001AA0 (interface body).
    virtual BOOL TraverseDirectory(PFN_FM_TRAVERSE pfnTraverse, const char* pszFilter,
                                   void* pUser);                                // 48
    // Re-enters the current directory when no file is open (pack only). CP 0x10019820 /
    // CW 0x10011D80 (0).
    virtual BOOL RefreshCurrentDirectory() = 0;                                 // 49
    // Stub in both implementations (0). CP 0x100198B0 / CW 0x10011D90.
    virtual int OptionStub(DWORD dwOption) = 0;                                 // 50
    // 0x1007 (GFXDLL_INTERFACE_VERSION). 0x10001B00 (interface body).
    virtual DWORD GetVersion();                                                 // 51
    // TRUE when dwVersion is 0x1007, else a message box and FALSE. 0x10001B10 (interface body).
    virtual BOOL CheckVersion(DWORD dwVersion);                                 // 52
    // Directory lock of a read-only pack (directory tree cached). CP 0x1001AB70 /
    // CW 0x10011DA0 (0).
    virtual BOOL LockDirectory(DWORD dwParam) = 0;                              // 53
    // CP 0x1001A150 / CW 0x10011DB0 (0).
    virtual BOOL UnlockDirectory() = 0;                                         // 54
};
