#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFFade (RTTI .?AVCIFFade@@): a screen-cover window that fills its client area with one flat colour
// (m_dwColor, opaque black from OnCreate) whose alpha follows the text board's fade factor: a fade to /
// from black. sizeof 0x370 (the factory CreateObject 0x80C740 allocates 880 bytes). Runtime-class record
// 0xEECA34 (registered at 0xD73F80, deleter 0x80C6A0), base CIFWnd.
//
// Primary vtable 0xDD1304 (CIFWnd's 49 slots); overrides:
//   0 0x80C6E0 GetClassMetadataAddress   1 0x80C730 GetClassMetadataValue   2 0x80C7B0 ~CIFFade
//  10 0x80C710 OnCreate                 13 0x80C7D0 DispatchEnabledPhases
// Secondary (CTextBoard): only the destructor thunk.
class CIFFade : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x80C6E0): the CIFFade runtime-class record (0xEECA34).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x80C730): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x80C6F0 (scalar deleting 0x80C7B0 frees through MemCacheFree).
    virtual ~CIFFade();
    // slot 10 (0x80C710): the fill colour opaque black; accept. (CIFWnd::OnCreate is not called.)
    virtual char OnCreate(int nParam);
    // slot 13 (0x80C7D0): the client area drawn as one vertex-coloured quad (no texture, no depth test) whose alpha is the colour's modulated by the text board's texture factor; the stage-0 colour op back to the texture afterwards.
    virtual int DispatchEnabledPhases();

public:
    // 0x80C6C0
    CIFFade();

    // 0x80C740: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFFade* CreateObject();
    // 0x80C6A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFade* pObject);

public:
    DWORD m_dwColor;   // +0x36C the fill colour (OnCreate: 0xFF000000)

private:
    CIFFade(const CIFFade&);            // not defined
    CIFFade& operator=(const CIFFade&); // not defined
};

C_ASSERT(sizeof(CIFFade) == 0x370);
C_ASSERT(offsetof(CIFFade, m_dwColor) == 0x36C);

// 0xEECA34: the CIFFade runtime-class record (defined in CIFFade.cpp).
extern SGWndRuntimeClass g_CIFFadeRuntimeClass;
