#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CNIFWnd.h"

class CIFPML;

struct SGWndRuntimeClass;

// CIFPMLEx (RTTI .?AVCIFPMLEx@@): the NIF host of a CIFPML text page - a CNIFWnd that creates one
// CIFPML child (control 10) over its own extent at (0,0), so NIF windows can embed the CIF text widget.
// sizeof 0x34C (the factory CreateObject 0x55DB20 allocates 844 bytes). Runtime-class record 0xEE7980
// (registered at 0xD65B50, deleter 0x55DA30), base CNIFWnd.
//
// Primary vtable (CNIFWnd's layout); overrides:
//   0 0x55DA90 GetClassMetadataAddress   1 0x55DB10 GetClassMetadataValue   2 0x55DB90 ~CIFPMLEx
//   3 0x55DA50 GetSharedDispatchMetadata 10 0x55DAC0 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x55DB00).
class CIFPMLEx : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x55DA90): the CIFPMLEx runtime-class record (0xEE7980).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55DB10): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55DAA0 (scalar deleting 0x55DB90 frees through MemCacheFree).
    virtual ~CIFPMLEx();
    // slot 3 (0x55DA50): the message map 0xD89780.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x55DAC0): create the hosted CIFPML (control 10) over the window's own extent at (0,0); accept.
    virtual char OnCreate(int nParam);

public:
    // 0x55DA60
    CIFPMLEx();

    // 0x55DB20: factory create entry of the runtime-class record: MemCacheAlloc(0x34C) + ctor; NULL
    // when the allocation fails.
    static CIFPMLEx* CreateObject();
    // 0x55DA30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPMLEx* pObject);

    enum { CONTROL_PML = 10 };   // control id of the hosted page

public:
    CIFPML* m_pPML;   // +0x348 the hosted text page (OnCreate; ctor NULL)

private:
    CIFPMLEx(const CIFPMLEx&);            // not defined
    CIFPMLEx& operator=(const CIFPMLEx&); // not defined
};

C_ASSERT(sizeof(CIFPMLEx) == 0x34C);
C_ASSERT(offsetof(CIFPMLEx, m_pPML) == 0x348);

// 0xEE7980: the CIFPMLEx runtime-class record (defined in CIFPMLEx.cpp).
extern SGWndRuntimeClass g_CIFPMLExRuntimeClass;
