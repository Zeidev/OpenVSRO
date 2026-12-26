#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFStatic.h"
#include "BSLib/PoolStl.h"    // LString

struct IDirect3DBaseTexture9;

struct SGWndRuntimeClass;

// CIFStaticWithPictureClip (RTTI .?AVCIFStaticWithPictureClip@@): a CIFStatic whose picture is drawn
// through a second texture: stage 0 takes the colour of the window's primary texture, stage 1 the
// alpha of the clip texture (m_pClipTexture), alpha-blended, over the window's quad (scaled by its extent
// multipliers). Text-board flag 1 is set by the constructor. sizeof 0x3A4 (the factory CreateObject
// 0x64DDF0 allocates 932 bytes). Runtime-class record 0xEE9740 (registered at 0xD6B010, deleter
// 0x64DC60), base CIFStatic.
//
// Primary vtable 0xD9E224 (CIFStatic's slots); overrides:
//   0 0x64DD40 GetClassMetadataAddress   1 0x64DD60 GetClassMetadataValue   2 0x64DE60 ~CIFStaticWithPictureClip
//  10 0x64DC80 OnCreate                 13 0x64DE80 DispatchEnabledPhases
// Secondary (CTextBoard): only the destructor thunk (0x64DD50).
class CIFStaticWithPictureClip : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x64DD40): the CIFStaticWithPictureClip runtime-class record (0xEE9740).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64DD60): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64DD70 (scalar deleting 0x64DE60 frees through MemCacheFree).
    virtual ~CIFStaticWithPictureClip();
    // slot 10 (0x64DC80): nothing to build; accept. (CIFStatic::OnCreate is not called.)
    virtual char OnCreate(int nParam);
    // slot 13 (0x64DE80): the picture through the clip texture (unless style 0x20 or no primary texture); the CIFStatic draw is not called.
    virtual int DispatchEnabledPhases();

public:
    // 0x64DCC0
    CIFStaticWithPictureClip();

    // 0x64DDF0: factory create entry of the runtime-class record: MemCacheAlloc(0x3A4) + ctor; NULL
    // when the allocation fails.
    static CIFStaticWithPictureClip* CreateObject();
    // 0x64DC60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStaticWithPictureClip* pObject);

public:
    IDirect3DBaseTexture9*  m_pClipTexture;     // +0x380 the stage-1 (alpha) texture (not set by the ctor)
    DWORD                   m_dwReserved384;    // +0x384 not used by the class
    LString                 m_strClipTexture;   // +0x388 (ctor empty; not read by the class)

private:
    CIFStaticWithPictureClip(const CIFStaticWithPictureClip&);            // not defined
    CIFStaticWithPictureClip& operator=(const CIFStaticWithPictureClip&); // not defined
};

C_ASSERT(sizeof(CIFStaticWithPictureClip) == 0x3A4);
C_ASSERT(offsetof(CIFStaticWithPictureClip, m_pClipTexture)   == 0x380);
C_ASSERT(offsetof(CIFStaticWithPictureClip, m_strClipTexture) == 0x388);

// 0xEE9740: the CIFStaticWithPictureClip runtime-class record (defined in CIFStaticWithPictureClip.cpp).
extern SGWndRuntimeClass g_CIFStaticWithPictureClipRuntimeClass;
