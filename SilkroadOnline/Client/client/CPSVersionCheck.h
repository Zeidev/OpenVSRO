#pragma once

#include <windows.h>          // BYTE
#include <stddef.h>           // offsetof
#include "CPSOuterInterface.h"

// CPSVersionCheck (RTTI .?AVCPSVersionCheck@@, vftable 0xDD9384, 41 slots, sizeof 0x110 -- the factory
// CreateObject 0x86D190 allocates 272 bytes). Direct base CPSOuterInterface at +0 (nonvirtual). The
// first outer screen: a 400x148 centred game window with a random loading picture
// (interface\loading\start_loading_01..10.ddj) while the client connects to the gateway and the
// gateway answers the version check. The 5th frame loads the game data (CGame::LoadGameData). When the
// gateway accepts (result 1) the pre-logo screen CPSLogo is created as the child process and run at
// once; once both are done the window mode is applied and CPSLogo becomes the current process.
// Version / service-time / connect errors show a MessageBox and switch to CPSQuit.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x86D130 GetClassMetadataAddress      1 0x86D180 GetClassMetadataValue    2 0x86D200 ~CPSVersionCheck
//  [3, 4 CObjChild]  [5 CPSOuterInterface::OnTimer]
//   6 0x86D2A0 ReturnZeroForArgument (ProcessPacket: the gateway connection result)
//  [7..9 CGWndBase]
//  10 0x86D370 OnCreate                    11 0x86D150 OnDestroy (cursor 149)
//  12 0x86D220 UpdateChildrenAndOrder (Update: no base call)
//  [13 CPSOuterInterface::DispatchEnabledPhases]  [14..37 CGWnd / CProcess / CGWndBase]
//  [38, 39 CProcess]  [40 CPSOuterInterface::ShowQuitDialog]
class CPSVersionCheck : public CPSOuterInterface
{
public:
    // slot 0 (0x86D130): return the CPSVersionCheck runtime-class record (0x00EEDBE4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x86D180): return the record's +0x0C dword (0x00EEDBF0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x86D140 (only the base destructor); scalar deleting thunk 0x86D200
    // is compiler-emitted and frees through MemCacheFree.
    virtual ~CPSVersionCheck();

    // slot 6 (0x86D2A0): ProcessPacket. Only the network layer's connection result (MSG_CONNECT_RESULT):
    // result 1 runs the CPSLogo child process (returns 0); 2 / 3 / 4 show the version / service time /
    // connect error and switch to CPSQuit; NOTICE_RESULT shows the server notice. Returns 1 for every
    // handled result except 1, 0 for other messages.
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x86D370): connect to the gateway (failure: CPSQuit, returns 0); the debug flag from
    // "jmxdebug._m_"; the 400x148 centred game window; the full-screen loading picture.
    virtual char OnCreate(int nParam);
    // slot 11 (0x86D150): the controller's cursor resource 149; 1.
    virtual char OnDestroy();
    // slot 12 (0x86D220): Update. Frame 5 loads the game data once; afterwards, as soon as the child
    // process (CPSLogo) finished its run, hide this screen, apply the window mode and make the child
    // the next process.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x86D110: CPSOuterInterface ctor, m_bGameDataLoaded 0, and the outer-screen flag 0x00EED310 = 0.
    CPSVersionCheck();

    // 0x86D190: factory create entry: MemCacheAlloc(0x110) + ctor; NULL when the allocation fails.
    static CPSVersionCheck* CreateObject();
    // 0x86D0F0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSVersionCheck* pObject);

    enum
    {
        MSG_CONNECT_RESULT       = 0x0FF1,   // network-layer notification: dword result, dword detail
        NOTICE_RESULT            = 0x0FFC,   // result code: a server notice (HandleDisconnect)
        RESULT_OK                = 1,
        RESULT_VERSION_MISMATCH  = 2,
        RESULT_NOT_SERVICE_TIME  = 3,
        RESULT_CONNECT_FAILED    = 4,

        LOAD_GAME_DATA_FRAME     = 5,        // m_nFrameCount at which the game data is loaded
        CHILD_WAIT_MS            = 50,
        WINDOW_WIDTH             = 400,      // the game window while connecting
        WINDOW_HEIGHT            = 148,
        LOADING_PICTURE_COUNT    = 10,       // start_loading_01 .. _10
        LOADING_WINDOW_ID        = 1,
        CURSOR_RESOURCE_ID       = 149,      // 0x95
    };

public:
    BYTE m_bGameDataLoaded;   // +0x10C  CGame::LoadGameData ran (frame 5)

private:
    CPSVersionCheck(const CPSVersionCheck&);              // not defined
    CPSVersionCheck& operator=(const CPSVersionCheck&);   // not defined
};

// 0x00EEDBE4: the CPSVersionCheck runtime-class record (registered at 0xD75AB0: "CPSVersionCheck",
// sizeof 0x110, base CPSOuterInterface; defined in CPSVersionCheck.cpp).
extern SGWndRuntimeClass g_CPSVersionCheckRuntimeClass;

C_ASSERT(sizeof(CPSVersionCheck) == 0x110);
C_ASSERT(offsetof(CPSVersionCheck, m_bGameDataLoaded) == 0x10C);
