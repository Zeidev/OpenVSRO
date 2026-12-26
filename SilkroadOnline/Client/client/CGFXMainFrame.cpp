#include "CGFXMainFrame.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include "CProcess.h"
#include "CGWnd.h"
#include "SGWndRuntimeClass.h"
#include "CControler.h"
#include "GFXFileManager/FileManager.h"           // IFileManager (CreatePackFileManager)
#include "CGFXVideo3d.h"                        // g_pCamera / g_pd3dDevice / g_d3dCaps (defined here with the other gfxmainframe globals)
#include "CNGFontCharManager.h"                 // SNGFont (the m_fonts element)
#include "gfx/gfxmainframe/FrameTime.h"         // the per-frame time globals ProcessFrame publishes
#include "gfx/gfxmainframe/LVIDEO.h"            // g_LVideo (software render path)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DDevice9, D3DSURFACE_DESC
#include <stdlib.h>                             // free, _splitpath_s, _makepath_s
#include <string.h>                             // strlen
#include <new>                                  // placement new
#include <intrin.h>                             // __debugbreak
#include <strsafe.h>                            // StringCchCopyA (last: it deprecates the unsafe CRT names)

// 0x0110F9A0 (registered at 0xD78F40): "CGFXMainFrame", sizeof 0x490, base CObjChild.
SGWndRuntimeClass g_CGFXMainFrameRuntimeClass("CGFXMainFrame", CGFXMainFrame::CreateObject, CGFXMainFrame::DestroyObject,
                                              &g_CObjChildRuntimeClass, sizeof(CGFXMainFrame), 0);



CGFXMainFrame*  g_pMainFrame = NULL;     // 0x0110F7D0
CControler*     g_pControler = NULL;     // 0x0110F7D4
void*           g_pFrameBits = NULL;     // 0x0110F7C4
int             g_nFramePitch = 0;       // 0x0110F7C8
D3DSURFACE_DESC g_d3dsdBackBuffer;       // 0x0110F670 the back buffer description (GFXMSG_DEVICE_RESET)
D3DCAPS9        g_d3dCaps;               // 0x0110F690 the device caps (CD3DApplication::Initialize3DEnvironment)
IDirect3DDevice9* g_pd3dDevice = NULL;   // 0x0110F7CC the device (CD3DApplication::Initialize3DEnvironment)
CGFXVideo3d*    g_pCamera = NULL;        // 0x0110F7EC the video object (CGFXVideo3d ctor / CGame::InitializeGame)

DWORD CGFXMainFrame::s_dwLastFrameUpdateTick = 0;   // 0x0110F998
DWORD CGFXMainFrame::s_dwSavedFocusWindowId = 0;    // 0x0110F99C



namespace
{
    const char kSourceFile[] = ".\\gfxmainframe.cpp";
}

// 0xBA5A50
CGFXMainFrame::CGFXMainFrame()   // : CObjChild(), CMsgHandler(); both font lists start empty
    : m_pProcess(NULL)           // +0x24..+0x30 are not written by the original ctor: the only
    , m_pNextProcess(NULL)       // instance is the static CGame object (zero-initialised)
    , m_pPrevProcessClass(NULL)
    , m_blDrawing(0)
{
    // m_FrameTimer, m_RenderTimer (CETime ctor 0xBA9CC0) and m_Camera (0xBAE0A0) are constructed here.
    g_pMainFrame = this;

    void* pBlock = ::operator new(sizeof(CControler));   // plain operator new (malloc), not the factory
    g_pControler = pBlock ? new (pBlock) CControler() : NULL;

    m_hWnd = NULL;
    m_szProgramDir[0] = '\0';
    m_szExeName[0] = '\0';
    m_hGfxDll = NULL;
    m_bHardwareRender = 0;
    m_bShowDebugInfo = 0;
    m_bAllowProcessSwitch = 1;
    RequestFrameUpdate(0, FALSE);

    m_Camera.dwMode = 6;
    m_Camera.bPerspective = 1;
    m_Camera.fPitch = 0.0f;
    m_Camera.fYaw = 0.0f;
    m_Camera.fRoll = 0.0f;
    m_Camera.fDistance = 30.0f;

    m_bInFrameUpdate = 0;
    m_bFrameUpdateAlways = 0;
    m_FrameTimer.EnableSmoothing(2000, 200);
}

// 0xBA6020
CGFXMainFrame* CGFXMainFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGFXMainFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGFXMainFrame();
}

// 0xBA3F00
void CGFXMainFrame::DestroyObject(CGFXMainFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CGFXMainFrame();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0xBA5C10). Then the member destructors: the two frame clocks' smoother
// lists, the font vectors' storage, ~CObjChild.
CGFXMainFrame::~CGFXMainFrame()
{
    if ( m_pProcess )
    {
        CGWnd::ScheduleWindowDelete(m_pProcess);
        m_pProcess = NULL;
    }
    if ( m_pNextProcess )
    {
        CGWnd::ScheduleWindowDelete(m_pNextProcess);
        m_pNextProcess = NULL;
    }
    g_pMainFrame = NULL;

    // The controller: destructor only (flags 0), then the block is freed (operator new = malloc).
    if ( g_pControler )
    {
        g_pControler->~CControler();
        free(g_pControler);
    }
    g_pControler = NULL;

    for ( LVector<SNGFont*>::Type::iterator it = m_fonts.begin(); it != m_fonts.end(); ++it )
    {
        SNGFont* pFont = *it;
        pFont->ReleaseFonts();         // called before the null test, as in the original
        if ( pFont )
        {
            pFont->name.~LString();
            free(pFont);               // the face was allocated with ::operator new (malloc)
        }
    }
    for ( LVector<SFontResource>::Type::iterator it = m_fontResources.begin(); it != m_fontResources.end(); ++it )
        RemoveFontResourceA(it->szPath);
    m_fontResources.clear();
    m_fonts.clear();

    if ( m_hGfxDll )
    {
        FreeLibrary(m_hGfxDll);
        m_hGfxDll = NULL;
    }
}

// slot 0 (0xBA5BC0)
void* CGFXMainFrame::GetClassMetadataAddress()
{
    return &g_CGFXMainFrameRuntimeClass;
}

// slot 1 (0xBA5BD0): the dword at record+0x0C (0x0110F9AC).
INT_PTR CGFXMainFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CGFXMainFrameRuntimeClass.pParent;
}

// slot 7 (0xBA4F00)
char CGFXMainFrame::Initialize(int /*nParam*/)
{
    ParseExecutablePath();
    return 1;
}

// slot 8 (0xBA3C00)
char CGFXMainFrame::Shutdown()
{
    return 1;
}

// slot 9 (0xBA4020)
void CGFXMainFrame::ProcessFrame()
{
    // A queued process replaces the current one: remember the old one's class and destroy it.
    if ( m_pNextProcess )
    {
        if ( m_pProcess )
        {
            m_pPrevProcessClass = m_pProcess->GetClassMetadataAddress();
            CGWnd::ScheduleWindowDelete(m_pProcess);
            m_pProcess = NULL;
        }
        else
        {
            m_pPrevProcessClass = NULL;
        }
    }
    CGWnd::DestroyScheduledWindows();

    if ( m_pNextProcess )
    {
        m_pProcess = m_pNextProcess;
        m_pNextProcess = NULL;
        m_pProcess->OnCreate(0);   // the process builds its screen now (CreateWnd did not call it)
        SendGraphicsMessage(GFXMSG_PROCESS_CHANGED, 0, 0);
        g_pControler->ClearEventQueue();
        m_FrameTimer.Update();     // restart both clocks from now (results discarded)
        m_RenderTimer.Update();
    }

    if ( !m_pProcess )
        return;

    ProcessInputEvents();   // slot 13

    if ( m_FrameTimer.Update() )
    {
        DWORD dwTime = m_FrameTimer.m_dwTime;
        DWORD dwPrevTick = g_dwFrameTick;
        g_dwFrameTick = dwTime / 50;
        g_dwFrameTime = dwTime;
        g_nFrameTickDelta = (int)(g_dwFrameTick - dwPrevTick);
        if ( g_nFrameTickDelta > 60 )
            g_nFrameTickDelta = 60;
        g_dwElapsedTime = m_FrameTimer.m_nElapsedTime;
        if ( (int)g_dwElapsedTime > 3000 )
            g_dwElapsedTime = 3000;
        g_fElapsedTime = m_FrameTimer.m_fElapsedTime;
        if ( g_fElapsedTime > 3.0f )
            g_fElapsedTime = 3.0f;

        m_pProcess->m_fElapsedTime += g_fElapsedTime;
        CObjChild::UpdateAllObjectTimers();
        UpdateProcess();   // slot 11
    }

    if ( m_RenderTimer.Update() )
        RenderProcess();   // slot 12
}

// slot 10 (0xBA3F40)
void CGFXMainFrame::SetNextProcess(SGWndRuntimeClass* pClass)
{
    if ( m_pNextProcess )
    {
        CGWnd::ScheduleWindowDelete(m_pNextProcess);
        m_pNextProcess = NULL;
    }
    if ( pClass )
    {
        m_pNextProcess = CreateFullscreenWindow(pClass);
    }
    else
    {
        // (debug trace "SetNextProcess NULL" compiled out)
        CGWnd::DestroyWnd(m_pProcess);
        m_pProcess = NULL;
    }
}

// slot 11 (0xBA5600)
char CGFXMainFrame::UpdateProcess()
{
    m_pProcess->CGWndBase::UpdateChildrenAndOrder();   // the tree walker: the process and its windows
    ++m_pProcess->m_nFrameCount;

    for ( LList<CGWnd*>::Type::iterator it = CGWnd::s_rootWindows.begin(); it != CGWnd::s_rootWindows.end(); ++it )
        (*it)->CGWnd::UpdateChildrenAndOrder();      // the empty per-window hook, called directly

    // The hover window: the topmost window under the cursor that accepts it, or one of its ancestors.
    CGWnd* pHover = static_cast<CGWnd*>(m_pProcess->FindTopWindowAtPoint(g_pControler->m_nMouseX,
                                                                         g_pControler->m_nMouseY));
    while ( pHover && pHover->DefaultAccept() != 1 )   // slot 27
        pHover = pHover->GetParent();
    CGWnd::SetHoverWindow(pHover);
    return 1;
}

// slot 12 (0xBA5690)
char CGFXMainFrame::RenderProcess()
{
    if ( !m_bHardwareRender )
    {
        // 2D path: draw the process into the locked frame buffer, then present it.
        if ( !g_LVideo.Lock() )
            return 0;
        SVideoLock* pLock = g_LVideo.GetMemoryPtr();
        g_pFrameBits = pLock->pBits;
        g_nFramePitch = pLock->nPitch;
        SendGraphicsMessage(GFXMSG_RENDER_3D, 0, 0);
        m_pProcess->DispatchEnabledPhases();          // process slot 13
        SendGraphicsMessage(GFXMSG_POST_RENDER, 0, 0);
        g_pFrameBits = NULL;
        g_nFramePitch = 0;
        g_LVideo.Unlock();
        g_LVideo.Present();
        return 1;
    }

    if ( !g_pCamera )
        return 0;
    if ( !g_bAppActive )
    {
        Sleep(20);   // inactive window: do not render, do not spin
        return 1;
    }

    SendGraphicsMessage(GFXMSG_PRE_RENDER, 0, 0);
    if ( !g_pCamera->BeginScene() )                   // video slot 25
        return 1;
    SendGraphicsMessage(GFXMSG_RENDER_3D, 0, 0);
    m_pProcess->DispatchEnabledPhases();              // process slot 13: the 3D pass
    SendGraphicsMessage(GFXMSG_RENDER_2D, 0, 0);
    m_pProcess->OnPhaseMiddle();                      // process slot 14: the 2D pass
    for ( LList<CGWnd*>::Type::iterator it = CGWnd::s_rootWindows.begin(); it != CGWnd::s_rootWindows.end(); ++it )
        (*it)->CGWnd::DispatchEnabledPhasesAlias();   // draw each root window
    SendGraphicsMessage(GFXMSG_POST_RENDER, 0, 0);
    g_pCamera->EndScene();                            // video slot 26
    g_pCamera->Present(NULL, NULL, NULL, NULL);       // video slot 27
    return 1;
}

// slot 13 (0xBA4450)
char CGFXMainFrame::ProcessInputEvents()
{
    while ( g_pControler->HasQueuedEvents() )
    {
        MSG msg;
        g_pControler->PollEvent(&msg);

        if ( !OnInputEvent(&msg) && m_pProcess )
            m_pProcess->OnInputEvent(&msg);           // process slot 39
        CGWndBase::s_nInputConsumed = 0;

        if ( msg.message == WM_CLOSE )
        {
            m_pProcess->DispatchInputTree(&msg);       // process slot 17 only
            continue;
        }
        if ( msg.message == WM_ACTIVATE )
        {
            if ( LOWORD(msg.wParam) != WA_INACTIVE )
            {
                // Re-activated: give the focus back to the window that had it.
                if ( s_dwSavedFocusWindowId )
                {
                    CGWnd* pWnd = CGWnd::GetWindowById(s_dwSavedFocusWindowId);
                    if ( pWnd )
                        pWnd->SetFocusWindow();
                }
            }
            else
            {
                // Deactivated: park the focus on the process and remember the focus window.
                CGWnd* pFocus = CGWnd::GetFocusWindow();
                if ( pFocus )
                {
                    g_pMainFrame->m_pProcess->SetFocusWindow();
                    s_dwSavedFocusWindowId = pFocus->GetWindowId();
                }
                else
                {
                    s_dwSavedFocusWindowId = 0;
                }
            }
        }

        // The drag window, then the capture window, then the focus window may take the message; a
        // window that sets CGWndBase::s_nInputConsumed also ends the chain. Else the process's window
        // tree gets it.
        if ( CGWnd::s_pDragWindow
             && (CGWnd::s_pDragWindow->RejectMessageArgument(&msg) || CGWndBase::s_nInputConsumed) )   // slot 18
            continue;
        if ( CGWnd::GetCaptureWindow()
             && (CGWnd::GetCaptureWindow()->DispatchInputTree(&msg) || CGWndBase::s_nInputConsumed) )  // slot 17
            continue;
        if ( CGWnd::GetFocusWindow()
             && (CGWnd::GetFocusWindow()->DispatchInputTree(&msg) || CGWndBase::s_nInputConsumed) )    // slot 17
            continue;
        m_pProcess->CGWndBase::DispatchInputTree(&msg);   // the tree walker
    }
    return 1;
}

// slot 14 (0xBA3C10)
void CGFXMainFrame::AssertNotDrawing()
{
    if ( m_blDrawing && !BSAssertDialog(203, kSourceFile, "!m_blDrawing") )
        __debugbreak();
}

// slot 15 (0xBA5BF0)
char CGFXMainFrame::OnGraphicsMessage(SGFXMessage* /*pMsg*/)
{
    return 0;
}

// slot 16 (0xBA5BE0)
int CGFXMainFrame::OnInputEvent(MSG* /*pMsg*/)
{
    return 1;
}

// slot 17 (0xBA5C00)
char CGFXMainFrame::ReapplyDisplayOptions(int /*nParam*/)
{
    return 0;
}

// 0xBA5800 (CMsgHandler slot 0; the original works from the +0x20 sub-object)
char CGFXMainFrame::HandleMessage(int nMsg, int wParam, int lParam)
{
    if ( nMsg == GFXMSG_DEVICE_RESET )
    {
        IDirect3DSurface9* pRenderTarget = NULL;
        if ( g_pd3dDevice->GetRenderTarget(0, &pRenderTarget) != D3D_OK )
            return 0;
        pRenderTarget->GetDesc(&g_d3dsdBackBuffer);
        pRenderTarget->Release();
    }

    SGFXMessage msg;
    msg.nMsg = nMsg;
    msg.wParam = wParam;
    msg.lParam = lParam;
    OnGraphicsMessage(&msg);   // slot 15

    for ( LList<CGWnd*>::Type::iterator it = CGWnd::s_rootWindows.begin(); it != CGWnd::s_rootWindows.end(); ++it )
        (*it)->BroadcastMessage(nMsg, wParam, lParam);
    if ( m_pProcess )
        m_pProcess->BroadcastMessage(nMsg, wParam, lParam);
    return 1;
}

// 0xBA3C40
CProcess* CGFXMainFrame::CreateFullscreenWindow(SGWndRuntimeClass* pClass)
{
    if ( !pClass->IsBaseDerivedFrom(&g_CProcessRuntimeClass) )
        return NULL;
    RECT rcFull = { 0, 0, 100000, 100000 };
    return static_cast<CProcess*>(CGWnd::CreateWnd(reinterpret_cast<CGWnd*>(-1), pClass, &rcFull, 0, 0));
}

// 0xBA3CC0
char CGFXMainFrame::SendGraphicsMessage(int nMsg, int wParam, int lParam)
{
    SGFXMessage msg;
    msg.nMsg = nMsg;
    msg.wParam = wParam;
    msg.lParam = lParam;
    OnGraphicsMessage(&msg);   // slot 15
    return 1;
}

// 0xBA3CF0
char CGFXMainFrame::ReleaseGraphicsObject(void* pObject)
{
    if ( !m_hGfxDll || !pObject )
        return 0;
    typedef void (__stdcall* PFN_GFXDLLRELEASEOBJECT)(void* pObject);
    PFN_GFXDLLRELEASEOBJECT pfnRelease =
        reinterpret_cast<PFN_GFXDLLRELEASEOBJECT>(GetProcAddress(m_hGfxDll, "GFXDllReleaseObject"));
    pfnRelease(pObject);
    return 1;
}

// 0xBA47D0
IFileManager* CGFXMainFrame::CreatePackFileManager(const LString& strPath, const LString& strKey, int nObjectType)
{
    if ( !m_hGfxDll )
        return NULL;
    typedef void (__stdcall* PFN_GFXDLLCREATEOBJECT)(int nObjectType, IFileManager** ppObject, DWORD dwVersion);
    PFN_GFXDLLCREATEOBJECT pfnCreate =
        reinterpret_cast<PFN_GFXDLLCREATEOBJECT>(GetProcAddress(m_hGfxDll, "GFXDllCreateObject"));
    IFileManager* pFileManager = NULL;
    pfnCreate(nObjectType, &pFileManager, 0x1007);
    pFileManager->OpenContainer(strPath.c_str(), strKey.c_str(), 0);
    return pFileManager;
}

// 0xBA3FA0
void CGFXMainFrame::QueueNextProcess(CProcess* pProcess)
{
    m_pNextProcess = pProcess;
    m_dwFrameUpdateRequest = 0;
    m_bAllowProcessSwitch = 1;
}

// 0xBA3FC0
void CGFXMainFrame::RequestFrameUpdate(DWORD dwRequest, BOOL bForce)
{
    m_dwFrameUpdateRequest = dwRequest;
    if ( !dwRequest )
        return;

    m_bInFrameUpdate = 1;
    if ( m_pProcess && (m_pProcess->m_pProcessChild || m_bFrameUpdateAlways) )
    {
        DWORD dwNow = GetTickCount();
        if ( dwNow - s_dwLastFrameUpdateTick > 50 || bForce )
        {
            s_dwLastFrameUpdateTick = dwNow;
            ProcessFrame();   // slot 9
        }
    }
    m_bInFrameUpdate = 0;
}

// 0xBA4A30
void CGFXMainFrame::ParseExecutablePath()
{
    // The command line starts with the (possibly quoted) executable path.
    LString strPath(GetCommandLineA());
    if ( strPath[0] == '"' )
        strPath = strPath.substr(1, strPath.size());
    int nQuote = (int)strPath.find('"', 0);
    if ( nQuote >= 0 )
        strPath = strPath.substr(0, nQuote);
    int nExe = (int)strPath.rfind(".exe");
    if ( nExe >= 0 )
        strPath = strPath.substr(0, nExe + 4);

    CHAR szFullPath[MAX_PATH];
    CHAR szDrive[3];
    CHAR szDir[256];
    CHAR szFileName[256];
    CHAR szExt[256];
    StringCchCopyA(szFullPath, MAX_PATH, strPath.c_str());
    _splitpath_s(szFullPath, szDrive, 3, szDir, 256, szFileName, 256, szExt, 256);
    size_t nExtLen = strlen(szExt);
    if ( nExtLen && szExt[nExtLen - 1] == '"' )
        szExt[nExtLen - 1] = '\0';

    _makepath_s(m_szProgramDir, MAX_PATH, szDrive, szDir, "", "");
    _makepath_s(m_szExeName, MAX_PATH, "", "", szFileName, szExt);
}

// 0xBA4F10
char CGFXMainFrame::LoadGfxFileManagerDll()
{
    LString strPath(m_szProgramDir, strlen(m_szProgramDir));
    strPath.append("GFXFileManager.dll", 18);
    m_hGfxDll = LoadLibraryA(strPath.c_str());
    return m_hGfxDll ? 1 : 0;
}

// 0xBA6140
char CGFXMainFrame::CreateFontFace(int nHeight, short nPointSize, const char* pszName, char cArg4, char cArg5,
                                   char cArg6)
{
    // Plain operator new (malloc); like the original, the face is built even when the allocation
    // failed, and it is not freed when the build fails.
    SNGFont* pFont = new SNGFont;
    if ( pFont->CreateFaces(nHeight, nPointSize, pszName, cArg4, cArg5, cArg6) )
    {
        m_fonts.push_back(pFont);
        return 1;
    }
    if ( !BSAssertDialog(519, kSourceFile, "CreateFont(%s)", pszName) )
        __debugbreak();
    return 0;
}

// 0xBA60B0
char CGFXMainFrame::AddTrackedFontResource(const char* pszPath)

{
    SFontResource resource;   // byUnused stays uninitialised, as in the original
    StringCchCopyA(resource.szPath, MAX_PATH, pszPath);
    if ( AddFontResourceA(pszPath) )
    {
        m_fontResources.push_back(resource);
        return 1;
    }
    if ( !BSAssertDialog(507, kSourceFile, "AddFontResource(%s)", pszPath) )
        __debugbreak();
    return 0;
}

// 0xBA5460
INT_PTR CGFXMainFrame::GetFontHandle(UINT nIndex)
{
    // The client passes the face record around as an int "font handle" (CTextBoard, CIFWnd, ...).
    return reinterpret_cast<INT_PTR>(m_fonts[nIndex]);
}

// 0x835620
int CGFXMainFrame::IsBatteryPartAvailable()
{
    return 0;
}

// 0x835630
int CGFXMainFrame::IsBatteryInUse()
{
    return 0;
}

// 0x835640
int CGFXMainFrame::GetBatteryLevelPercent()
{
    return 100;
}

// 0x835660
int CGFXMainFrame::IsPowerIndicatorAvailable()
{
    return 0;
}

// 0x835670
int CGFXMainFrame::GetPowerValue()
{
    return -1;
}
