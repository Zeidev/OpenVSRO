#pragma once

#include <windows.h>          // DWORD
#include "CPSOuterInterface.h"

// CPSRestart (RTTI .?AVCPSRestart@@, vftable 0xDD899C, 41 slots, sizeof 0x10C -- the factory
// CreateObject 0x864550 allocates 268 bytes; no own members). Direct base CPSOuterInterface at +0
// (nonvirtual). The "restart" screen the game switches to when the player goes back to the character
// list: the constructor reconnects the client network (failure: CPSQuit) and waits two seconds; the
// screen draws nothing and takes no window input, and the network layer's notifications decide where
// to go: back to CPSCharacterSelect (entry mode 0) when the agent server accepted the reconnect,
// CPSQuit otherwise. CPSOuterInterface::ShowQuitDialog does nothing on this screen.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x8644B0 GetClassMetadataAddress      1 0x864540 GetClassMetadataValue    2 0x8645C0 ~CPSRestart
//  [3, 4 CObjChild]  [5 CPSOuterInterface::OnTimer]
//   6 0x8645E0 ReturnZeroForArgument (ProcessPacket: the network layer's notifications)
//  [7..9 CGWndBase]
//  10 0x8644D0 OnCreate                    11 0x864500 OnDestroy (1)
//  12 0x864510 UpdateChildrenAndOrder (Update: the base update only)
//  13 0x864520 DispatchEnabledPhases (Render: empty)
//  [14..16 CGWnd]
//  17 0x864530 DispatchInputTree (window messages: none handled, 0)
//  [18..37 CGWndBase / CGWnd]  [38, 39 CProcess]  [40 CPSOuterInterface::ShowQuitDialog]
class CPSRestart : public CPSOuterInterface
{
public:
    // slot 0 (0x8644B0): return the CPSRestart runtime-class record (0x00EED994).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x864540): return the record's +0x0C dword (0x00EED9A0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x8644C0 (only the base destructor); scalar deleting thunk 0x8645C0
    // is compiler-emitted and frees through MemCacheFree.
    virtual ~CPSRestart();

    // slot 6 (0x8645E0): ProcessPacket. The network layer's notifications (dword result, dword detail):
    // a failed connect (results 2..4) or a refused reconnect -> CPSQuit; an accepted reconnect ->
    // CPSCharacterSelect; a server notice -> HandleDisconnect. Every other message is skipped unread.
    // Always 0.
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x8644D0): the outer-screen flag 0x00EED310 = 1; 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x864500): 1.
    virtual char OnDestroy();
    // slot 12 (0x864510, a tail jump): Update = CPSOuterInterface::UpdateChildrenAndOrder.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x864520, single `retn`): Render. Empty (EAX untouched in the original).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x864530): window messages: none handled (0).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x864420: CPSOuterInterface ctor; the input hook's slot 6; reconnect the client network (failure:
    // switch to CPSQuit); then Sleep(RECONNECT_WAIT_MS).
    CPSRestart();

    // 0x864550: factory create entry: MemCacheAlloc(0x10C) + ctor; NULL when the allocation fails.
    static CPSRestart* CreateObject();
    // 0x864400: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSRestart* pObject);

    enum
    {
        MSG_CONNECT_RESULT   = 0x0FF1,   // network-layer notifications: dword result, dword detail
        MSG_NOTIFY_FF2       = 0x0FF2,   // read and ignored
        MSG_RECONNECT_RESULT = 0x0FF3,   // detail 1: the agent server accepted the reconnect
        MSG_SERVER_NOTICE    = 0x0FFC,   // a server notice (HandleDisconnect)
        RECONNECT_WAIT_MS    = 2000,
    };

private:
    CPSRestart(const CPSRestart&);              // not defined
    CPSRestart& operator=(const CPSRestart&);   // not defined
};

// 0x00EED994: the CPSRestart runtime-class record (registered at 0xD75130: "CPSRestart", sizeof 0x10C, base
// CPSOuterInterface; defined in CPSRestart.cpp).
extern SGWndRuntimeClass g_CPSRestartRuntimeClass;

C_ASSERT(sizeof(CPSRestart) == 0x10C);
