#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "CPSOuterInterface.h"

// CPSLogo (RTTI .?AVCPSLogo@@, vftable 0xDD823C, 41 slots, sizeof 0x110 -- the factory CreateObject
// 0x860A50 allocates 272 bytes). Direct base CPSOuterInterface at +0 (nonvirtual). The pre-logo
// screen: CPSVersionCheck creates it as its CHILD process and runs it at once (slot 38 OnRun loads the
// world region behind the title screen), then makes it current. On services with the pre-logo
// (client settings mode 1) it shows interface\outer\pre_logo.ddj full screen for 3 seconds; otherwise
// it leaves at the first frame. Next screen: CPSTitle (entry mode 0).
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x860A00 GetClassMetadataAddress      1 0x860A40 GetClassMetadataValue    2 0x860AC0 ~CPSLogo
//  [3, 4, 6 CObjChild]  [5 CPSOuterInterface::OnTimer]  [7..9 CGWndBase]
//  10 0x860B80 OnCreate                    11 0x860A20 OnDestroy (1)
//  12 0x860B20 UpdateChildrenAndOrder (Update: no base call)
//  13 0x860A30 DispatchEnabledPhases (Render: empty -- no entity render)
//  [14..16 CGWnd]  [17 CProcess]  [18..37 CGWndBase / CGWnd]
//  38 0x860AE0 OnRun (prepare the title-screen world region)
//  [39 CProcess]  [40 CPSOuterInterface::ShowQuitDialog]
class CPSLogo : public CPSOuterInterface
{
public:
    // slot 0 (0x860A00): return the CPSLogo runtime-class record (0x00EED934).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x860A40): return the record's +0x0C dword (0x00EED940, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x860A10 (only the base destructor); scalar deleting thunk 0x860AC0
    // is compiler-emitted and frees through MemCacheFree.
    virtual ~CPSLogo();

    // slot 10 (0x860B80): reset the timer; with the pre-logo language (1) create the full-screen logo
    // window, otherwise mark the timer expired so the first Update leaves.
    virtual char OnCreate(int nParam);
    // slot 11 (0x860A20): nothing to release; 1.
    virtual char OnDestroy();
    // slot 12 (0x860B20): Update. Clear colour black; count the frame time up to LOGO_DURATION_MS,
    // then switch to CPSTitle (entry mode 0).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x860A30, single `retn`): Render. Empty (EAX untouched in the original).
    virtual int DispatchEnabledPhases();
    // slot 38 (0x860AE0): OnRun, run synchronously by CProcess::CreateChildProcess(.., TRUE) from
    // CPSVersionCheck: prepare the world area around the title-screen region. Returns the world call's
    // EAX in the original (unused).
    virtual int OnRun();

public:
    // 0x8609E0: CPSOuterInterface ctor (m_dwElapsedMs stays unset until OnCreate).
    CPSLogo();

    // 0x860A50: factory create entry: MemCacheAlloc(0x110) + ctor; NULL when the allocation fails.
    static CPSLogo* CreateObject();
    // 0x8609C0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSLogo* pObject);

    enum
    {
        LOGO_DURATION_MS = 3000,            // the logo stays this long (0xBB8)
        TITLE_REGION_ID  = 0x694E,          // the world region behind the title screen
    };

public:
    DWORD m_dwElapsedMs;   // +0x10C  ms the logo has been shown; 0xFFFFFFFF = no logo (leave at once)

private:
    CPSLogo(const CPSLogo&);              // not defined
    CPSLogo& operator=(const CPSLogo&);   // not defined
};

// 0x00EED934: the CPSLogo runtime-class record (registered at 0xD750A0: "CPSLogo", sizeof 0x110, base
// CPSOuterInterface; defined in CPSLogo.cpp).
extern SGWndRuntimeClass g_CPSLogoRuntimeClass;

C_ASSERT(sizeof(CPSLogo) == 0x110);
C_ASSERT(offsetof(CPSLogo, m_dwElapsedMs) == 0x10C);
