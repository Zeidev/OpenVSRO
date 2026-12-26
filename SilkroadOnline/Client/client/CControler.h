#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CObjChild.h"
#include "CLockedQueue.h"
#include "SGWndRuntimeClass.h"

// CControler (RTTI .?AVCControler@@, vftable 0xE09204, 7 slots; base CObjChild at +0; sizeof 0x25C --
// the factory CreateObject 0xBA6A20 allocates 604 bytes). The input controller of the client. The main
// frame creates the only instance (g_pControler, 0x0110F7D4) in its constructor and destroys it in its
// destructor. The game window procedure hands every message to WindowProc, which queues the input
// messages; CGFXMainFrame::ProcessInputEvents drains the queue once per frame through PollEvent, which
// keeps the key / mouse-button / mouse-position state and takes the screenshots (Print Screen). It also
// owns the mouse cursor (resource id, handle, shown flag).
//
// Vtable: slot 0 0xBA68D0 GetClassMetadataAddress, slot 1 0xBA68E0 GetClassMetadataValue,
// slot 2 0xBA6910 scalar deleting dtor (body 0xBA6880); slots 3..6 inherited from CObjChild.
class CControler : public CObjChild
{
public:
    enum EMouseButton
    {
        MOUSE_LEFT   = 0,
        MOUSE_MIDDLE = 1,
        MOUSE_RIGHT  = 2,
    };

public:
    // slot 0 (0xBA68D0): the CControler runtime-class record (0x0110FA50).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xBA68E0): the record's +0x0C dword (0x0110FA5C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0xBA6880; scalar deleting thunk 0xBA6910 frees through MemCacheFree.
    virtual ~CControler();

public:
    // 0xBA6960: empty queue, zero key / button / mouse state, cursor shown with no resource; clears the
    // screenshot tag.
    CControler();

    // 0xBA6A20: factory create entry: MemCacheAlloc(0x25C) + ctor; NULL when the allocation fails.
    static CControler* CreateObject();
    // 0xBA6550: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CControler* pObject);

    // 0xBA61E0: show or hide the cursor (SetCursor of the loaded cursor, or NULL) when the state changes.
    void ShowCursor(bool bShow);
    // 0xBA6260: load cursor resource nResourceId from the main frame's module; apply it when shown.
    void SetCursorResource(int nResourceId);

    // Inlined by the callers (0xBA6210): the WM_KEYDOWN / WM_KEYUP state of virtual key byVirtualKey.
    BYTE IsKeyDown(BYTE byVirtualKey) { return m_keyDown[byVirtualKey]; }
    // 0xBA6240 (index name ReadKeyboardStateByte): the state of mouse button nButton (EMouseButton).
    BYTE IsMouseButtonDown(int nButton) { return m_mouseButtonDown[nButton]; }

    // 0xBA67C0: drop every queued input message (the main frame calls it at a process switch).
    void ClearEventQueue();
    // Inlined (0xBA6F00): queue one input message.
    void PushEvent(const MSG& msg) { m_eventQueue.Push(msg); }
    // Inlined by CGFXMainFrame::ProcessInputEvents: at least one input message is queued.
    bool HasQueuedEvents() { return !m_eventQueue.IsEmpty(); }

    // 0xBA6F10: the game window's message handling (called from the WinMain window procedure 0x8311C0
    // and from the IME / edit-control subclasses 0x47E150, 0x636CD0). Queues the keyboard, mouse,
    // WM_CLOSE and WM_ACTIVATE messages; WM_ACTIVATE also sets g_bAppActive.
    LRESULT WindowProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam);

    // 0xBA7240: take the oldest queued message into *pOut (all zero when the queue is empty), update the
    // key / button / mouse state from it and save a screenshot on the Print Screen key-up. Returns pOut.
    MSG* PollEvent(MSG* pOut);

public:
    BYTE                 m_bShowCursor;          // +0x020 cursor shown (ctor 1)
    int                  m_nCursorResourceId;    // +0x024 last SetCursorResource id (ctor -1)
    HCURSOR              m_hCursor;              // +0x028 the loaded cursor (ctor NULL)
    CLockedQueue<MSG>    m_eventQueue;           // +0x02C queued window input messages (36-byte nodes)
    int                  m_nMouseX;              // +0x050 last WM_MOUSEMOVE position (client coordinates)
    int                  m_nMouseY;              // +0x054
    BYTE                 m_keyDown[256];         // +0x058 by virtual key: 1 after WM_KEYDOWN, 0 after WM_KEYUP
    BYTE                 m_keyState2[256];       // +0x158 zeroed by the ctor; no writer found (the only
                                                 //        reader 0xBA6220 is unreferenced)
    BYTE                 m_mouseButtonDown[3];   // +0x258 by EMouseButton

private:
    CControler(const CControler&);              // not defined
    CControler& operator=(const CControler&);   // not defined
};

C_ASSERT(sizeof(CLockedQueue<MSG>) == 0x24);
C_ASSERT(offsetof(CControler, m_bShowCursor)       == 0x020);
C_ASSERT(offsetof(CControler, m_nCursorResourceId) == 0x024);
C_ASSERT(offsetof(CControler, m_hCursor)           == 0x028);
C_ASSERT(offsetof(CControler, m_eventQueue)        == 0x02C);
C_ASSERT(offsetof(CControler, m_nMouseX)           == 0x050);
C_ASSERT(offsetof(CControler, m_nMouseY)           == 0x054);
C_ASSERT(offsetof(CControler, m_keyDown)           == 0x058);
C_ASSERT(offsetof(CControler, m_keyState2)         == 0x158);
C_ASSERT(offsetof(CControler, m_mouseButtonDown)   == 0x258);
C_ASSERT(sizeof(CControler) == 0x25C);

// 0x0110FA50: the CControler runtime-class record (defined in CControler.cpp).
extern SGWndRuntimeClass g_CControlerRuntimeClass;
// 0x0110F7D4: the input controller the main frame owns (defined in CGFXMainFrame.cpp).
extern CControler* g_pControler;
// 0x00ED7CB4: the game window is active (WindowProc on WM_ACTIVATE; initially TRUE).
extern BOOL g_bAppActive;
// 0x0110F9D0: "<server>:<character>" written by the title / character-select screens; the screenshot
// comment. Cleared by the CControler ctor.
extern char g_szScreenShotTag[128];
// 0x00ED7DE0: the JPEG quality of the screenshots (80; the console changes it).
extern int g_nScreenShotJpegQuality;

// 0xBA62D0 (a free function of the controller module): the virtual key ('0'..'9', 'A'..'Z') of a
// DirectInput scan code of the digit or letter rows; 0 for any other code.
int DirectInputScanToVirtualKey(int nScanCode);
