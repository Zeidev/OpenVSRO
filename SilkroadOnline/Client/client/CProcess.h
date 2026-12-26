#pragma once

#include <windows.h>          // MSG, DWORD, BOOL
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap / LSet
#include "CGWnd.h"

struct SGWndRuntimeClass;

// CProcess (RTTI .?AVCProcess@@, vftable 0xE09354, 40 slots, sizeof 0xB0 -- the factory CreateObject
// 0xBA9890 allocates 176 bytes). Direct base CGWnd at +0 (nonvirtual); chain CProcess(+0) -> CGWnd(+0)
// -> CGWndBase(+0) -> CObjChild(+0) -> CObj(+0). Source process.cpp (asserts).
//
// The process framework: a "process" is one full-screen top-level window that owns a whole client
// screen (title/login, character select, character create, game, quit, ...). The main frame
// (CGFXMainFrame, global 0x0110F7D0) holds the current process (+0x24) and the queued next one (+0x28);
// a process switches the screen with ChangeProcess(&record) (see the .cpp). CGWnd::CreateWnd makes
// every window whose class derives from CProcess top-level with m_pTopLevelWindows =
// &CGWndBase::s_topLevelWindows, and does NOT call OnCreate for it: the main frame calls OnCreate(0)
// when the process becomes current.
//
// A process also keeps a set of message handlers (itself first): DispatchToHandlers offers a message
// to each one's slot 6 until one accepts it. A process can run a child process synchronously
// (CreateChildProcess / RunProcess, slot 38).
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0xBA9750 GetClassMetadataAddress      1 0xBA9760 GetClassMetadataValue    2 0xBA9870 ~CProcess
//  [3..6 CObjChild 0xB924F0 / 0x46FDA0 / 0x46FD90 OnTimer / 0x46FD80 (message handler, slot 6)]
//  [7..9 CGWndBase child references]
//  10 0x84A150 OnCreate (1)                11 0x84A160 OnDestroy (1)
//  12 0xBA9770 UpdateChildrenAndOrder (per-frame update hook, empty)
//  13 0x84A170 DispatchEnabledPhases (3D render hook, empty)
//  [14..16 CGWnd phases]                    17 0x84A180 DispatchInputTree (input hook, 1)
//  [18..37 CGWndBase / CGWnd]
//  38 0x84A190 OnRun (empty)               39 0x84A1A0 OnInputEvent (1)
class CProcess : public CGWnd
{
public:
    // slot 0 (0xBA9750): return the CProcess runtime-class record (0x0110FA70).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xBA9760): return the record's +0x0C dword (0x0110FA7C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0xBA9660; scalar deleting thunk 0xBA9870 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CProcess();

    // --- overrides of CGWndBase / CGWnd slots ---
    // slot 10 (0x84A150, `mov al, 1; retn 4`): creation hook, called by the main frame with 0 when the
    // process becomes current. Default: accept.
    virtual char OnCreate(int nParam);
    // slot 11 (0x84A160, `mov al, 1; retn`): destruction hook. Default: AL=1.
    virtual char OnDestroy();
    // slot 12 (0xBA9770, single `retn`): per-frame update hook of the process. Empty.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x84A170, single `retn`): render hook of the process (the main frame calls it inside
    // BeginScene before the 2D phase). Empty; EAX untouched.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x84A180, `mov al, 1; retn 4`): per-window input hook. Default: handled.
    virtual char DispatchInputTree(MSG* pMsg);

    // --- new CProcess virtual slots 38-39 ---
    // slot 38 (0x84A190, single `retn`): the body RunProcess runs synchronously for a child process.
    // Empty by default; EAX untouched (RunProcess returns it).
    virtual int OnRun();
    // slot 39 (0x84A1A0, `mov eax, 1; retn 4`): raw controller input event the main frame did not
    // consume itself. Default: 1.
    virtual int OnInputEvent(MSG* pEvent);

public:
    // 0xBA9780: CGWnd ctor, the empty thread and handler sets, every scalar 0, then registers the
    // process itself as its first message handler.
    CProcess();

    // 0xBA9890: factory create entry: MemCacheAlloc(0xB0) + ctor; NULL when the allocation fails.
    static CProcess* CreateObject();
    // 0xBA7B50: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CProcess* pObject);

    // 0xBA75F0: switch the client screen. Ignores this and forwards to the main frame's SetNextProcess
    // (vtable slot 10): the main frame creates the next process window from pClass at once and makes
    // it current at the start of its next frame (the old one is destroyed then).
    void ChangeProcess(SGWndRuntimeClass* pClass);
    // 0xBA7600: WaitForSingleObject-style poll of a child process run (this unused): WAIT_OBJECT_0 once
    // pProcess finished its run, else WAIT_TIMEOUT. dwMilliseconds is ignored.
    DWORD WaitProcess(CProcess* pProcess, DWORD dwMilliseconds);
    // 0xBA7620: run pProcess synchronously: m_blRun while its slot 38 runs, then mark it terminated.
    // Returns slot 38's result.
    int RunProcess(CProcess* pProcess);
    // 0xBA7B90: create the child process window of class pClass (top-level, full screen) into
    // m_pProcessChild; with bRun set run it at once. Returns the child.
    CProcess* CreateChildProcess(SGWndRuntimeClass* pClass, BOOL bRun);

    // 0xBA8E70: add pHandler to the handler set. 1 when added, 0 when it was already there. The second
    // argument is unused (`retn 8`).
    int RegisterHandler(CObjChild* pHandler, int nUnused);
    // 0xBA8ED0: remove pHandler from the handler set. 1 when removed, 0 when it was not there.
    int UnregisterHandler(CObjChild* pHandler);
    // 0xBA8F70: offer pMsg to each handler (set order) through its slot 6; stop at the first one that
    // returns 1. Returns 1 when handled, else 0.
    int DispatchToHandlers(void* pMsg);

public:
    int          m_nFrameCount;              // +0x84  ++ by the main frame's UpdateProcess every frame
    // +0x88  thread list (the original's m_sThreadList, from the destructor assert). Only constructed,
    // asserted empty and destroyed in this binary; 24-byte nodes = an 8-byte element, types unproven.
    LMap<DWORD, DWORD>::Type m_sThreadList;
    float        m_fElapsedTime;             // +0x94  seconds since the process became current (main frame)
    BOOL         m_blProcessRunTerminate;    // +0x98  set when RunProcess finished this process
    BOOL         m_blRun;                    // +0x9C  RunProcess of a child is in progress
    CProcess*    m_pProcessChild;            // +0xA0  CreateChildProcess result
    // +0xA4  message handlers (20-byte nodes, pointer key); the process itself is inserted by the ctor.
    LSet<CObjChild*>::Type m_handlers;

private:
    CProcess(const CProcess&);              // not defined
    CProcess& operator=(const CProcess&);   // not defined
};

// 0x0110FA70: the CProcess runtime-class record (defined in CProcess.cpp).
extern SGWndRuntimeClass g_CProcessRuntimeClass;

C_ASSERT(sizeof(CProcess) == 0xB0);
C_ASSERT(offsetof(CProcess, m_nFrameCount)            == 0x84);
C_ASSERT(offsetof(CProcess, m_sThreadList)            == 0x88);
C_ASSERT(offsetof(CProcess, m_fElapsedTime)           == 0x94);
C_ASSERT(offsetof(CProcess, m_blProcessRunTerminate)  == 0x98);
C_ASSERT(offsetof(CProcess, m_blRun)                  == 0x9C);
C_ASSERT(offsetof(CProcess, m_pProcessChild)          == 0xA0);
C_ASSERT(offsetof(CProcess, m_handlers)               == 0xA4);
