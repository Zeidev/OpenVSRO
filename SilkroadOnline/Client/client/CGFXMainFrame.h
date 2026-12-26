#pragma once

#include <windows.h>
#include <stddef.h>                         // offsetof
#include "BSLib/PoolStl.h"                  // LVector
#include "gfx/gfxmainframe/ETime.h"         // CETime
#include "CObjChild.h"
#include "CMsgHandler.h"
#include "SGFXCamera.h"
#include "SFontResource.h"
#include "SGFXMessage.h"

class CProcess;
class IFileManager;
struct SGWndRuntimeClass;
struct SNGFont;
class CControler;

// CGFXMainFrame (RTTI .?AVCGFXMainFrame@@, primary vftable 0xE09194, 18 slots; secondary vftable
// 0xE09188 for the CMsgHandler sub-object at +0x20; sizeof 0x490 -- the factory CreateObject 0xBA6020
// allocates 1168 bytes). Bases CObjChild (+0, 0x20) and CMsgHandler (+0x20, a bare vptr). Source
// gfxmainframe.cpp (asserts). The one instance is the CGame object (global 0x00EECE80, CGame derives
// from this class and adds its members from +0x490); g_pMainFrame (0x0110F7D0) points at it.
//
// The application core of the client: it owns the current "process" (the full-screen top-level window
// of one client screen, see CProcess) and switches processes at frame start, drives the frame (input
// pump, timers, update, render) from the idle loop of WinMain, creates the input controller, keeps the
// frame clocks, the game camera, the registered font files / font faces and the program directory.
//
// Vtable (slot: address name), [inherited], (CGame override):
//   0 0xBA5BC0 GetClassMetadataAddress     1 0xBA5BD0 GetClassMetadataValue    2 0xBA6090 ~CGFXMainFrame
//  [3..6 CObjChild 0xB924F0 / 0x46FDA0 / 0x46FD90 OnTimer / 0x46FD80]
//   7 0xBA4F00 Initialize            (CGame 0x841A60 InitializeGame)
//   8 0xBA3C00 Shutdown              (CGame 0x844180 ShutdownGame)
//   9 0xBA4020 ProcessFrame
//  10 0xBA3F40 SetNextProcess        (CGame 0x834FA0 StopGame)
//  11 0xBA5600 UpdateProcess         (CGame 0x8432D0 UpdateGame)
//  12 0xBA5690 RenderProcess
//  13 0xBA4450 ProcessInputEvents
//  14 0xBA3C10 AssertNotDrawing
//  15 0xBA5BF0 OnGraphicsMessage     (CGame 0x842B60 OnRenderEvent)
//  16 0xBA5BE0 OnInputEvent          (CGame 0x835480)
//  17 0xBA5C00 ReapplyDisplayOptions (CGame 0x840730)
// Secondary (CMsgHandler) slot 0: 0xBA5800 HandleMessage.
class CGFXMainFrame : public CObjChild, public CMsgHandler
{
public:
    // Graphics messages (SGFXMessage::nMsg) the main frame sends to slot 15 and broadcasts to the
    // windows. 0x801 / 0x802 come in from the video object through HandleMessage.
    enum
    {
        GFXMSG_DEVICE_RESET    = 0x802,   // back buffer changed: HandleMessage refreshes g_d3dsdBackBuffer
        GFXMSG_PROCESS_CHANGED = 0x804,   // a new process became current (ProcessFrame)
        GFXMSG_PRE_RENDER      = 0x805,   // before BeginScene (hardware path)
        GFXMSG_RENDER_3D       = 0x806,   // scene begun / frame buffer locked: the process's 3D pass follows
        GFXMSG_RENDER_2D       = 0x807,   // the process's 2D pass and the root windows follow
        GFXMSG_POST_RENDER     = 0x808    // before EndScene / unlock
    };

public:
    // slot 0 (0xBA5BC0): return the CGFXMainFrame runtime-class record (0x0110F9A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xBA5BD0): return the record's +0x0C dword (0x0110F9AC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0xBA5C10; scalar deleting thunk 0xBA6090 frees through MemCacheFree.
    virtual ~CGFXMainFrame();

    // --- new virtual slots 7-17 ---
    // slot 7 (0xBA4F00): start-up: fill the program directory and executable name. 1.
    virtual char Initialize(int nParam);
    // slot 8 (0xBA3C00, `mov al, 1; retn`): shut-down hook. 1.
    virtual char Shutdown();
    // slot 9 (0xBA4020): one frame: switch to the queued process, pump the input, advance the frame
    // clock, update and render the current process. Called from WinMain's idle loop.
    virtual void ProcessFrame();
    // slot 10 (0xBA3F40): drop a queued next process; create the process window of pClass into
    // m_pNextProcess (made current by the next ProcessFrame); with NULL destroy the current process
    // at once.
    virtual void SetNextProcess(SGWndRuntimeClass* pClass);
    // slot 11 (0xBA5600): per-frame update of the current process and the root windows, then the hover
    // window under the cursor. 1.
    virtual char UpdateProcess();
    // slot 12 (0xBA5690): render the current process (hardware: inside BeginScene / EndScene / Present;
    // software: into the locked 2D frame buffer). 0 when nothing could be drawn.
    virtual char RenderProcess();
    // slot 13 (0xBA4450): drain the controller's input queue into the main frame, the process and the
    // capture / focus / drag windows. 1.
    virtual char ProcessInputEvents();
    // slot 14 (0xBA3C10): debug check "!m_blDrawing".
    virtual void AssertNotDrawing();
    // slot 15 (0xBA5BF0, `xor al, al; retn 4`): graphics message hook. 0.
    virtual char OnGraphicsMessage(SGFXMessage* pMsg);
    // slot 16 (0xBA5BE0, `mov eax, 1; retn 4`): raw input hook, offered every queued message first;
    // 0 passes it on to the process (slot 39). 1.
    virtual int OnInputEvent(MSG* pMsg);
    // slot 17 (0xBA5C00, `xor al, al; retn 4`): display options hook. 0.
    virtual char ReapplyDisplayOptions(int nParam);

    // --- CMsgHandler ---
    // 0xBA5800 (secondary vftable slot 0): a graphics message from the video object. For
    // GFXMSG_DEVICE_RESET re-read the back-buffer description (0 when the render target is not
    // available); then offer it to slot 15 and broadcast it to every root window and the current
    // process. 1.
    virtual char HandleMessage(int nMsg, int wParam, int lParam);

public:
    // 0xBA5A50: bases, the empty font lists, both frame clocks, the camera; publishes g_pMainFrame,
    // creates the input controller g_pControler; game camera mode 6 at distance 30; smoothing of the
    // frame clock (2000 ms window, 200 ms carry).
    CGFXMainFrame();

    // 0xBA6020: factory create entry: MemCacheAlloc(0x490) + ctor; NULL when the allocation fails.
    static CGFXMainFrame* CreateObject();
    // 0xBA3F00: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGFXMainFrame* pObject);

    // 0xBA3C40 (stdcall free function of gfxmainframe.cpp): when pClass derives from CProcess, create
    // its window top-level and full screen (CGWnd::CreateWnd((CGWnd*)-1, pClass, {0, 0, 100000,
    // 100000}, 0, 0)); else NULL. CreateWnd does not call OnCreate for a process window.
    static CProcess* CreateFullscreenWindow(SGWndRuntimeClass* pClass);

    // 0xBA3CC0: send graphics message nMsg to slot 15. 1. (Named so to avoid the Win32 DispatchMessage
    // macro; index name DispatchMessage.)
    char SendGraphicsMessage(int nMsg, int wParam, int lParam);
    // 0xBA3CF0: hand pObject back to the graphics DLL (its "GFXDllReleaseObject" export). 0 without
    // the DLL or the object.
    char ReleaseGraphicsObject(void* pObject);
    // 0xBA47D0 (index lib:crt): a file manager object of the graphics DLL ("GFXDllCreateObject" with
    // nObjectType and version 0x1007) with the pack file strPath opened under the key strKey (the
    // result of OpenContainer is not checked; the caller asks IsOpen). NULL without the DLL. The
    // original takes both strings by value.
    IFileManager* CreatePackFileManager(const LString& strPath, const LString& strKey, int nObjectType);
    // 0xBA3FA0: make pProcess the next process directly (a child process that already exists), stop
    // the frame-update request and allow process switching.
    void QueueNextProcess(CProcess* pProcess);
    // 0xBA3FC0: frame update request. Stores dwRequest; while non-zero and the current process runs a
    // child (or m_bFrameUpdateAlways), run one ProcessFrame from inside a long operation (a loading
    // loop) at most every 50 ms unless bForce.
    void RequestFrameUpdate(DWORD dwRequest, BOOL bForce);
    // 0xBA4A30: split the executable path of the command line into m_szProgramDir ("drive:\dir\") and
    // m_szExeName ("name.ext").
    void ParseExecutablePath();
    // 0xBA4F10: load "<program dir>GFXFileManager.dll" into m_hGfxDll. Nonzero when it loaded.
    char LoadGfxFileManagerDll();
    // 0xBA6140: create a font face (SNGFont, built by 0xBAA110 with the arguments passed through) and
    // append it to m_fonts. 0 (with an assert "CreateFont(%s)") when the faces cannot be created.
    char CreateFontFace(int nHeight, short nPointSize, const char* pszName, char cArg4, char cArg5, char cArg6);

    // 0xBA60B0: AddFontResourceA(pszPath) and remember the path for the destructor. 0 (with an assert)
    // when Windows refuses the font.
    char AddTrackedFontResource(const char* pszPath);
    // 0xBA5460: the font handle (the SNGFont* face record) at nIndex of m_fonts.
    INT_PTR GetFontHandle(UINT nIndex);

    // --- constant state getters of the battery / power display (CCountBox), compiled in the CGame range ---
    // 0x835620: the battery part of the window is available. 0.
    int IsBatteryPartAvailable();
    // 0x835630: a battery is in use. 0.
    int IsBatteryInUse();
    // 0x835640: the battery level in percent. 100.
    int GetBatteryLevelPercent();
    // 0x835660: the power indicator is available. 0.
    int IsPowerIndicatorAvailable();
    // 0x835670: the power value. -1.
    int GetPowerValue();

    // --- inline accessors (folded into their callers in the original) ---
    HWND      GetHWnd() const                       { return m_hWnd; }               // 0xBA3CA0
    HINSTANCE GetInstance() const                   { return m_hInstance; }          // 0xBA3CB0
    // 0xBA3EC0: runtime-class record of the process the last switch replaced (NULL if none).
    void*     GetPreviousProcessClass() const       { return m_pPrevProcessClass; }
    // 0xBA3F20
    BYTE      SetAllowProcessSwitch(BYTE bAllow)    { m_bAllowProcessSwitch = bAllow; return bAllow; }

public:
    CProcess*   m_pProcess;               // +0x024 current process (screen)
    CProcess*   m_pNextProcess;           // +0x028 queued process; made current by the next ProcessFrame
    void*       m_pPrevProcessClass;      // +0x02C runtime-class record of the replaced process
    BYTE        m_blDrawing;              // +0x030 checked by AssertNotDrawing; no writer in this class
    HWND        m_hWnd;                   // +0x034 the game window
    HINSTANCE   m_hInstance;              // +0x038 the module instance (cursor resources)
    HMODULE     m_hGfxDll;                // +0x03C graphics DLL; FreeLibrary in the destructor
    BYTE        m_bHardwareRender;        // +0x040 1 = Direct3D path (g_pCamera), 0 = 2D path (g_LVideo)
    BYTE        m_bAllowProcessSwitch;    // +0x041
    DWORD       m_dwFrameUpdateRequest;   // +0x044 RequestFrameUpdate argument
    BYTE        m_bInFrameUpdate;         // +0x048 RequestFrameUpdate in progress
    BYTE        m_bFrameUpdateAlways;     // +0x049 frame updates also without a child process
    BYTE        m_bShowDebugInfo;         // +0x04A the debug overlay of CGame::RenderOverlay (0 by the ctors)
    LVector<SFontResource>::Type m_fontResources;   // +0x04C registered font files
    LVector<SNGFont*>::Type      m_fonts;           // +0x05C font faces (filled by CGame); owned
    CETime      m_FrameTimer;             // +0x06C update clock
    CETime      m_RenderTimer;            // +0x0D0 render clock
    CHAR        m_szProgramDir[MAX_PATH]; // +0x134 directory of the executable, with the trailing '\'
    CHAR        m_szExeName[MAX_PATH];    // +0x238 file name of the executable
    SGFXCamera  m_Camera;                 // +0x33C the game camera

    static DWORD s_dwLastFrameUpdateTick;  // 0x0110F998 GetTickCount of the last requested frame
    static DWORD s_dwSavedFocusWindowId;   // 0x0110F99C focus window id saved on deactivation

private:
    CGFXMainFrame(const CGFXMainFrame&);              // not defined
    CGFXMainFrame& operator=(const CGFXMainFrame&);   // not defined
};

// 0x0110F9A0: the CGFXMainFrame runtime-class record (defined in CGFXMainFrame.cpp).
extern SGWndRuntimeClass g_CGFXMainFrameRuntimeClass;
// 0x0110F7D0: the main frame (the CGame object); set by the ctor, cleared by the dtor.
extern CGFXMainFrame* g_pMainFrame;
// 0x0110F7D4: the input controller the main frame owns.
extern CControler* g_pControler;
// 0x0110F7C4 / 0x0110F7C8: the locked 2D frame buffer while the software path renders (else 0).
extern void* g_pFrameBits;
extern int   g_nFramePitch;

C_ASSERT(sizeof(CGFXMainFrame) == 0x490);
C_ASSERT(offsetof(CGFXMainFrame, m_pProcess)             == 0x024);
C_ASSERT(offsetof(CGFXMainFrame, m_pNextProcess)         == 0x028);
C_ASSERT(offsetof(CGFXMainFrame, m_pPrevProcessClass)    == 0x02C);
C_ASSERT(offsetof(CGFXMainFrame, m_blDrawing)            == 0x030);
C_ASSERT(offsetof(CGFXMainFrame, m_hWnd)                 == 0x034);
C_ASSERT(offsetof(CGFXMainFrame, m_hInstance)            == 0x038);
C_ASSERT(offsetof(CGFXMainFrame, m_hGfxDll)              == 0x03C);
C_ASSERT(offsetof(CGFXMainFrame, m_bHardwareRender)      == 0x040);
C_ASSERT(offsetof(CGFXMainFrame, m_bAllowProcessSwitch)  == 0x041);
C_ASSERT(offsetof(CGFXMainFrame, m_dwFrameUpdateRequest) == 0x044);
C_ASSERT(offsetof(CGFXMainFrame, m_bInFrameUpdate)       == 0x048);
C_ASSERT(offsetof(CGFXMainFrame, m_bFrameUpdateAlways)   == 0x049);
C_ASSERT(offsetof(CGFXMainFrame, m_bShowDebugInfo)       == 0x04A);
C_ASSERT(offsetof(CGFXMainFrame, m_fontResources)        == 0x04C);
C_ASSERT(offsetof(CGFXMainFrame, m_fonts)                == 0x05C);
C_ASSERT(offsetof(CGFXMainFrame, m_FrameTimer)           == 0x06C);
C_ASSERT(offsetof(CGFXMainFrame, m_RenderTimer)          == 0x0D0);
C_ASSERT(offsetof(CGFXMainFrame, m_szProgramDir)         == 0x134);
C_ASSERT(offsetof(CGFXMainFrame, m_szExeName)            == 0x238);
C_ASSERT(offsetof(CGFXMainFrame, m_Camera)               == 0x33C);
