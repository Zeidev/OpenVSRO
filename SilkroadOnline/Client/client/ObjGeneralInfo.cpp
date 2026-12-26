#include "ObjGeneralInfo.h"

#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm: WriteValue / Write / ReadValue / ReadString

#include <stdlib.h>     // _mbstrlen

// 0xBD47C0: the name member default-constructs empty (the inlined empty-string init the original showed);
// the body sets only the scalar fields.
ObjGeneralInfo::ObjGeneralInfo()
{
    packedType = 0x0002FFFF;  // this+0x04
    fieldA     = -1;          // this+0x24
    fieldB     = -1;          // this+0x28
}

// 0xBD48E0: non-virtual destructor; the name member's destructor frees its heap buffer implicitly (the
// original's explicit sized free was that inlined string destructor).
ObjGeneralInfo::~ObjGeneralInfo()
{
}

// 0xBD47F0 (vftable slot 0): packedType, the name (a DWORD multibyte character count, then the
// characters), fieldA, fieldB.
int ObjGeneralInfo::Write(CJArchiveFm* archive)
{
    const char* nameChars = name.c_str();
    archive->WriteValue(packedType);
    UINT nameLen = static_cast<UINT>(_mbstrlen(nameChars));
    archive->WriteRaw(&nameLen, sizeof(nameLen));
    archive->Write(nameChars, nameLen);
    archive->WriteValue(fieldA);
    archive->WriteValue(fieldB);
    return 1;
}

// 0xBD8B80 (vftable slot 1): the same fields back (the name through ReadString, 0xA09210).
int ObjGeneralInfo::Read(CJArchiveFm* archive)
{
    archive->ReadValue(packedType);
    archive->ReadString(name).ReadValue(fieldA).ReadValue(fieldB);
    return 1;
}
