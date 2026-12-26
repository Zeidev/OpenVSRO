#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSVersionCheck.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include <strsafe.h>                            // StringCchPrintfA
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "BSLib/PoolStl.h"                      // LString
#include "GFXFileManager/FileManager.h"         // IFileManager::Access
#include "SGWndRuntimeClass.h"
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CIFWnd.h"                             // the loading picture window (CTextBoard primary texture)
#include "CGFXMainFrame.h"                      // the main frame / CGame (0x0110F7D0 / 0x00EECE80)
#include "CControler.h"                         // g_pControler: the cursor
#include "CGame.h"                              // g_Game: the debug flag, the media pack, LoadGameData / ApplyWindowMode

// 0x00EEDBE4 (registered at 0xD75AB0): "CPSVersionCheck", sizeof 0x110, base CPSOuterInterface.
SGWndRuntimeClass g_CPSVersionCheckRuntimeClass("CPSVersionCheck", CPSVersionCheck::CreateObject, CPSVersionCheck::DestroyObject,
                                                &g_CPSOuterInterfaceRuntimeClass, sizeof(CPSVersionCheck), 0);

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CIFWndRuntimeClass;     // 0x00EE9808
extern SGWndRuntimeClass g_CPSLogoRuntimeClass;    // 0x00EED934
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;    // 0x00EED894

// 0x00EB6A48 (initially 1): a plain left click on a pick-up window makes it the drag window.
extern int g_bClickToDrag;

namespace
{
    const char kDebugMarkerFile[] = "jmxdebug._m_";
    const char kLoadingPictureFormat[] = "interface\\loading\\start_loading_%02d.ddj";
    const int  kLoadingPictureWidth  = 1024;
    const int  kLoadingPictureHeight = 768;
}

// 0x86D110
CPSVersionCheck::CPSVersionCheck()   // : CPSOuterInterface()
{
    m_bGameDataLoaded = 0;
    g_nOuterScreenFlag = 0;
}

// 0x86D190
CPSVersionCheck* CPSVersionCheck::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSVersionCheck));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSVersionCheck();
}

// 0x86D0F0
void CPSVersionCheck::DestroyObject(CPSVersionCheck* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSVersionCheck();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x86D140): ~CPSOuterInterface only.
CPSVersionCheck::~CPSVersionCheck()
{
}

// slot 0 (0x86D130)
void* CPSVersionCheck::GetClassMetadataAddress()
{
    return &g_CPSVersionCheckRuntimeClass;
}

// slot 1 (0x86D180): the dword at record+0x0C (0x00EEDBF0).
INT_PTR CPSVersionCheck::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSVersionCheckRuntimeClass.pParent;
}

// slot 6 (0x86D2A0)
int CPSVersionCheck::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    if ( pMsg->m_wMsgID != MSG_CONNECT_RESULT )
        return 0;

    DWORD dwResult;
    DWORD dwDetail;
    pMsg->ReadBytes(&dwResult, sizeof(dwResult));
    pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));

    switch ( dwResult )
    {
    case RESULT_OK:
        g_nOuterScreenFlag = 0;
        CreateChildProcess(&g_CPSLogoRuntimeClass, TRUE);
        return 0;
    case RESULT_VERSION_MISMATCH:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_VERSION");
        break;
    case RESULT_NOT_SERVICE_TIME:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_NOT_SERVICE_TIME");
        break;
    case RESULT_CONNECT_FAILED:
        ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", L'C', dwResult);
        break;
    case NOTICE_RESULT:
        HandleDisconnect(pMsg);
        return 1;
    default:
        return 1;
    }
    ChangeProcess(&g_CPSQuitRuntimeClass);
    return 1;
}

// slot 10 (0x86D370)
char CPSVersionCheck::OnCreate(int nParam)
{
    BSDebugOutput("CPSVersionCheck::OnCreate (%d)", nParam);
    if ( !InitializeGatewayConnection() )
    {
        ChangeProcess(&g_CPSQuitRuntimeClass);
        return 0;
    }

    if ( g_Game.m_pMediaFM->Access(kDebugMarkerFile, 0) == 0 )
        g_Game.m_settings.bLodDebug = 1;

    // The game window: a WINDOW_WIDTH x WINDOW_HEIGHT client area centred on the desktop.
    HWND hWnd = g_pMainFrame->GetHWnd();
    RECT rcWindow;
    rcWindow.left = 0;
    rcWindow.top = 0;
    rcWindow.right = WINDOW_WIDTH;
    rcWindow.bottom = WINDOW_HEIGHT;
    AdjustWindowRect(&rcWindow, GetWindowLongA(hWnd, GWL_STYLE), FALSE);
    RECT rcDesktop;
    GetClientRect(GetDesktopWindow(), &rcDesktop);
    // The outer size of the adjusted rectangle (the original takes right / bottom, a client area smaller
    // than 400x148 by the border and caption).
    int cx = rcWindow.right - rcWindow.left;
    int cy = rcWindow.bottom - rcWindow.top;
    int x = (rcDesktop.right - cx) / 2;
    int y = (rcDesktop.bottom - cy) / 2;
    SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, cx, cy, SWP_SHOWWINDOW);
    ShowWindow(hWnd, SW_SHOWNORMAL);
    UpdateWindow(hWnd);

    // The loading picture (the CIFWnd is 1024x768 whatever the window size).
    RECT rcPicture;   // {x, y, cx, cy}
    rcPicture.left = 0;
    rcPicture.top = 0;
    rcPicture.right = kLoadingPictureWidth;
    rcPicture.bottom = kLoadingPictureHeight;
    CIFWnd* pPicture = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFWndRuntimeClass, &rcPicture,
                                                             LOADING_WINDOW_ID, 0));
    char szTexture[256];
    StringCchPrintfA(szTexture, sizeof(szTexture), kLoadingPictureFormat, rand() % LOADING_PICTURE_COUNT + 1);
    pPicture->SetPrimaryTextureName(LString(szTexture), 0, 0);

    g_bClickToDrag = 0;
    return 1;
}

// slot 11 (0x86D150)
char CPSVersionCheck::OnDestroy()
{
    g_pControler->SetCursorResource(CURSOR_RESOURCE_ID);
    return 1;
}

// slot 12 (0x86D220)
void CPSVersionCheck::UpdateChildrenAndOrder()
{
    if ( m_nFrameCount == LOAD_GAME_DATA_FRAME )
    {
        if ( !m_bGameDataLoaded )
        {
            m_bGameDataLoaded = 1;
            g_Game.LoadGameData();
        }
        g_nOuterScreenFlag = 1;
    }

    if ( m_bGameDataLoaded && m_pProcessChild )
    {
        if ( WaitProcess(m_pProcessChild, CHILD_WAIT_MS) != WAIT_TIMEOUT )
        {
            SetVisible(0);
            g_Game.ApplyWindowMode();
            g_pMainFrame->QueueNextProcess(m_pProcessChild);
        }
    }
}
