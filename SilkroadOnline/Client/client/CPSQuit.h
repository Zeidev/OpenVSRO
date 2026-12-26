#pragma once

#include <windows.h>          // BYTE
#include <stddef.h>           // offsetof
#include "CPSilkroad.h"

// CPSQuit (RTTI .?AVCPSQuit@@, vftable 0xDD4944, 41 slots, sizeof 0xE4 -- the factory CreateObject
// 0x84CD10 allocates 228 bytes). Direct base CPSilkroad at +0 (nonvirtual; NOT an outer interface:
// no camera, no message output). The exit screen every other screen switches to on a fatal error or
// a quit: OnCreate releases the engine singletons (input hook, entities, world loader, music, audio
// stream, navigation), the first Update closes the network, drops the world caches, shuts the game
// down and posts WM_DESTROY to the game window. No next screen.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x84CBC0 GetClassMetadataAddress      1 0x84CD00 GetClassMetadataValue    2 0x84CD80 ~CPSQuit
//  [3, 4, 6 CObjChild]  [5 CPSilkroad::OnTimer]  [7..9 CGWndBase]
//  10 0x84CBE0 OnCreate                    11 0x84CC70 OnDestroy (1)
//  12 0x84CC80 UpdateChildrenAndOrder (Update: no base call)
//  13 0x84CCF0 DispatchEnabledPhases (Render: empty)
//  [14..37 CGWnd / CProcess / CGWndBase]  [38, 39 CProcess]  [40 CPSilkroad::ShowQuitDialog]
class CPSQuit : public CPSilkroad
{
public:
    // slot 0 (0x84CBC0): return the CPSQuit runtime-class record (0x00EED894).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x84CD00): return the record's +0x0C dword (0x00EED8A0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x84CBD0 (only the base destructor); scalar deleting thunk 0x84CD80
    // is compiler-emitted and frees through MemCacheFree.
    virtual ~CPSQuit();

    // slot 10 (0x84CBE0): release the engine singletons; 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x84CC70): 1.
    virtual char OnDestroy();
    // slot 12 (0x84CC80): Update. Once: close the network, drop the world caches and the navigation,
    // shut the game down and post WM_DESTROY to the game window.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x84CCF0, single `retn`): Render. Empty (EAX untouched in the original).
    virtual int DispatchEnabledPhases();

public:
    // 0x84CBA0: CPSilkroad ctor, m_bQuitIssued 0.
    CPSQuit();

    // 0x84CD10: factory create entry: MemCacheAlloc(0xE4) + ctor; NULL when the allocation fails.
    static CPSQuit* CreateObject();
    // 0x84CB80: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSQuit* pObject);

public:
    BYTE m_bQuitIssued;   // +0xE0  Update ran the shutdown

private:
    CPSQuit(const CPSQuit&);              // not defined
    CPSQuit& operator=(const CPSQuit&);   // not defined
};

// 0x00EED894: the CPSQuit runtime-class record (registered at 0xD74630: "CPSQuit", sizeof 0xE4, base
// CPSilkroad; defined in CPSQuit.cpp).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;

C_ASSERT(sizeof(CPSQuit) == 0xE4);
C_ASSERT(offsetof(CPSQuit, m_bQuitIssued) == 0xE0);
