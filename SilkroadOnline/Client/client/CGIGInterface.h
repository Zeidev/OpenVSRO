#pragma once

#include <windows.h>
#include <stddef.h>
#include "CGWnd.h"   // direct base CGWnd (ported), chain CGWnd -> CGWndBase -> CObjChild -> CObj

// CGIGInterface (RTTI .?AVCGIGInterface@@, vftable 0xDD4064, 38 slots). Direct nonvirtual base CGWnd at
// +0. It is the window wrapper around an external "GIGame" plugin DLL: its only own field is the loaded
// module handle at +0x84. Registered as a runtime class at static init (sizeof 0x88, parent = CGWnd's
// record, g_CGIGInterfaceRuntimeClass); the GIG/GIGInterface plugin glue is NOT part of this class.
//
// Six slots differ from CGWnd: the two metadata accessors, the destructor, two empty phase hooks
// (slots 12/13) and the input-tree reject (slot 17). All other slots are inherited unchanged.
class CGIGInterface : public CGWnd
{
public:
    // 0x8496A0: construct through CGWnd, then null the game-DLL handle. (The standalone ctor has no
    // callers in the image; the class factory 0x8498D0 inlines the identical body.)
    CGIGInterface();

    // 0x8498D0: the runtime-class factory (MemCacheAlloc of sizeof + the inlined constructor).
    static CGIGInterface* CreateObject();
    // 0x849680: the runtime-class deleter (virtual destruction + MemCacheFree).
    static void DestroyObject(CGIGInterface* pObject);

    // slot 2: real destructor body 0x8496D0. Releases and frees the loaded game DLL, then chains
    // ~CGWnd. The scalar deleting thunk 0x849780 is compiler-emitted (frees via MemCacheFree).
    virtual ~CGIGInterface();

    // slot 0 (0x8496C0): return the address of the CGIGInterface class-metadata record.
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x8498C0): return the CGIGInterface class-metadata value dword.
    virtual INT_PTR GetClassMetadataValue();

    // slot 12 (0x849750): empty override (base child-order update suppressed).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x849760): empty override. This breaks CGWnd's slot-13 self-recursion so only slot 14
    // does phase work. The original nullsub leaves EAX untouched; the return value is never consumed.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x849770): reject the input message (return 0, one argument).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    HMODULE m_hGameDll;   // +0x84 loaded "GIGame\\TestGame-d.dll" (0 until loaded; dtor frees it)
};

C_ASSERT(offsetof(CGIGInterface, m_hGameDll) == 0x84);
C_ASSERT(sizeof(CGIGInterface) == 0x88);
