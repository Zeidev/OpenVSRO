#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "CProcess.h"
#include "CInterfaceResource.h"

// CPSilkroad (RTTI .?AVCPSilkroad@@, vftable 0xDD41D4, 41 slots, sizeof 0xE0 -- the factory
// CreateObject 0x84A1C0 allocates 224 bytes). Direct base CProcess at +0 (nonvirtual); chain
// CPSilkroad(+0) -> CProcess -> CGWnd -> CGWndBase -> CObjChild -> CObj. The common base of every
// Silkroad client process (screen): CPSOuterInterface (the login / lobby screens), CPSMission (the
// game), CPSQuit, ... It adds the screen's layout record (child interface windows by control id) and
// a 1-second timer (id 20000) that rebuilds the camera distance index of every GID object.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x849BA0 GetClassMetadataAddress      1 0x84A1B0 GetClassMetadataValue    2 0x849C30 ~CPSilkroad
//  [3, 4, 6 CObjChild]                      5 0x84A610 OnTimer
//  [7..11 CGWndBase / CProcess]            12 0x849C60 UpdateChildrenAndOrder (empty)
//  [13..39 CProcess / CGWnd]               40 0x849C20 ShowQuitDialog (new slot, empty)
class CPSilkroad : public CProcess
{
public:
    // slot 0 (0x849BA0): return the CPSilkroad runtime-class record (0x00EED84C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x84A1B0): return the record's +0x0C dword (0x00EED858, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x849BB0; scalar deleting thunk 0x849C30 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CPSilkroad();

    // slot 5 (0x84A610): timer TIMER_DISTANCE_INDEX (not on the game process CPSMission): rebuild the
    // camera distance index over every GID object and refresh the renderer's crowd flag. Other ids are
    // ignored. Derived screens call it as their base timer handler.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 12 (0x849C60, single `retn`): per-frame update hook. Empty (CPSOuterInterface::
    // UpdateChildrenAndOrder calls it non-virtually as its base).
    virtual void UpdateChildrenAndOrder();

    // --- new CPSilkroad virtual slot 40 ---
    // slot 40 (0x849C20, single `retn`): quit request of the screen (CPSOuterInterface shows the quit
    // confirmation). Empty by default.
    virtual void ShowQuitDialog();

public:
    // 0x849B30: CProcess ctor, the layout record, then timer TIMER_DISTANCE_INDEX every 1000 ms.
    CPSilkroad();

    // 0x84A1C0: factory create entry: MemCacheAlloc(0xE0) + ctor; NULL when the allocation fails.
    static CPSilkroad* CreateObject();
    // 0x849B00: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSilkroad* pObject);

    enum
    {
        TIMER_DISTANCE_INDEX          = 20000,   // OnTimer: rebuild the camera distance index
        DISTANCE_INDEX_INTERVAL_MS    = 1000,
    };

public:
    CInterfaceResource m_resource;   // +0xB0  layout record: the screen's child windows by control id

private:
    CPSilkroad(const CPSilkroad&);              // not defined
    CPSilkroad& operator=(const CPSilkroad&);   // not defined
};

// 0x00EED84C: the CPSilkroad runtime-class record (defined in CPSilkroad.cpp).
extern SGWndRuntimeClass g_CPSilkroadRuntimeClass;

C_ASSERT(sizeof(CPSilkroad) == 0xE0);
C_ASSERT(offsetof(CPSilkroad, m_resource) == 0xB0);

class CIFWnd;

// 0x849C70 (a free function of the screen code): move and size pWnd from the 1024 x 768 layout to the
// screen (g_fScreenScaleX / Y, rounded); bKeepAspect: the width becomes 4/3 of the height, centred on
// the scaled rect.
void ScaleInterfaceToViewport(CIFWnd* pWnd, int bKeepAspect);

// 0x00EED310 (the inlined setter 0x849C50) is g_Game.m_bPumpMessages (0x00EECE80 + 0x490): the processes
// switch the network message pump of CGame::PumpClientMessages on and off with it (1 while the outer
// screens and the game take messages, 0 on the logo and until the version check has loaded the data).
// A reference to that member, defined in CGame.cpp.
extern DWORD& g_nOuterScreenFlag;
