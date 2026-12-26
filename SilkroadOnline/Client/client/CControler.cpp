#include "CControler.h"
#include "CIFEdit.h"                            // UpdateImeLayoutInfo (WM_INPUTLANGCHANGE)
#include "BSLib/BSDebug.h"   // BSDebugOutput (0x49D640)
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (module handle, window, program directory)
#include "CGFXVideo3d.h"                        // g_pd3dDevice
#include "JpegFile.h"                           // SaveJpegWithMetadata (0xBAABF0)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>
#include <d3dx9tex.h>                           // D3DXLoadSurfaceFromSurface (lib:d3dx 0xAA9E39)
#include <stdlib.h>                             // rand, free
#include <string.h>                             // memset
#include <new>                                  // placement new

// 0x0110FA50 (registered at 0xD78F70): "CControler", sizeof 0x25C, base CObjChild.
SGWndRuntimeClass g_CControlerRuntimeClass("CControler", CControler::CreateObject, CControler::DestroyObject,
                                           &g_CObjChildRuntimeClass, sizeof(CControler), 0);

// Diagnostics (free): the BSTrace logger.

BOOL g_bAppActive = TRUE;               // 0x00ED7CB4
char g_szScreenShotTag[128];            // 0x0110F9D0
int  g_nScreenShotJpegQuality = 80;     // 0x00ED7DE0

// 0xBA6960
CControler::CControler()   // : CObjChild(), m_eventQueue() (list, then InitializeCriticalSection)
{
    m_nMouseX = 0;
    m_nMouseY = 0;
    memset(m_keyDown, 0, sizeof(m_keyDown));
    memset(m_keyState2, 0, sizeof(m_keyState2));
    m_mouseButtonDown[MOUSE_LEFT] = 0;
    m_mouseButtonDown[MOUSE_MIDDLE] = 0;
    m_mouseButtonDown[MOUSE_RIGHT] = 0;
    m_nCursorResourceId = -1;
    m_hCursor = NULL;
    m_bShowCursor = 1;
    g_szScreenShotTag[0] = '\0';
}

// slot 2 real destructor body (0xBA6880): the queue (critical section, then the list), ~CObjChild.
CControler::~CControler()
{
}

// 0xBA6A20
CControler* CControler::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CControler));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CControler();
}

// 0xBA6550
void CControler::DestroyObject(CControler* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CControler();
        MemCacheFree(pObject);
    }
}

// slot 0 (0xBA68D0)
void* CControler::GetClassMetadataAddress()
{
    return &g_CControlerRuntimeClass;
}

// slot 1 (0xBA68E0): the dword at record+0x0C (0x0110FA5C).
INT_PTR CControler::GetClassMetadataValue()
{
    return (INT_PTR)g_CControlerRuntimeClass.pParent;
}

// 0xBA61E0
void CControler::ShowCursor(bool bShow)
{
    if ( bShow == (m_bShowCursor != 0) )
        return;
    m_bShowCursor = bShow;
    SetCursor(bShow ? m_hCursor : NULL);
}

// 0xBA6260
void CControler::SetCursorResource(int nResourceId)
{
    m_nCursorResourceId = nResourceId;
    m_hCursor = LoadCursorA(g_pMainFrame->GetInstance(), MAKEINTRESOURCEA(nResourceId));
    if ( m_bShowCursor )
        SetCursor(m_hCursor);
}

// 0xBA67C0
void CControler::ClearEventQueue()
{
    m_eventQueue.Clear();
}

// 0xBA6F10
LRESULT CControler::WindowProc(HWND hWnd, UINT nMsg, WPARAM wParam, LPARAM lParam)
{
    // The queued copy: time is never filled; pt is filled for the keyboard / mouse / WM_CLOSE messages
    // (left uninitialised by the original otherwise).
    MSG msg;
    msg.hwnd = hWnd;
    msg.message = nMsg;
    msg.wParam = wParam;
    msg.lParam = lParam;
    msg.time = 0;
    msg.pt.x = 0;
    msg.pt.y = 0;

    switch ( nMsg )
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_ACTIVATE:
        PushEvent(msg);
        if ( LOWORD(wParam) )
        {
            g_bAppActive = TRUE;
            BSDebugOutput("<Window Activate>");
        }
        else
        {
            g_bAppActive = FALSE;
            BSDebugOutput("<Window De-Activate>");
        }
        return 0;

    case WM_SETCURSOR:
        SetCursor(m_bShowCursor ? m_hCursor : NULL);
        return 0;

    case WM_INPUTLANGCHANGE:
        UpdateImeLayoutInfo((HKL)lParam);   // the IME language / code page globals (CIFEdit.h)
        return DefWindowProcA(hWnd, nMsg, wParam, lParam);

    case WM_COMMAND:
        if ( HIWORD(wParam) == EN_CHANGE )
        {
            // Forward an edit control's change notification to the control itself.
            SendMessageA((HWND)lParam, WM_COMMAND, wParam, lParam);
        }
        else if ( LOWORD(wParam) == 0xFFFF )
        {
            g_pMainFrame->ReapplyDisplayOptions(0);   // main-frame slot 17
            return 0;
        }
        return DefWindowProcA(hWnd, WM_COMMAND, wParam, lParam);

    case WM_MOUSEWHEEL:
        // The wheel position arrives in screen coordinates.
        msg.pt.x = (short)LOWORD(lParam);
        msg.pt.y = (short)HIWORD(lParam);
        ScreenToClient(g_pMainFrame->GetHWnd(), &msg.pt);
        PushEvent(msg);
        return 0;

    case WM_CLOSE:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_CHAR:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        msg.pt.x = (short)LOWORD(lParam);
        msg.pt.y = (short)HIWORD(lParam);
        PushEvent(msg);
        return 0;

    default:
        return DefWindowProcA(hWnd, nMsg, wParam, lParam);
    }
}

namespace
{
    // Inlined in PollEvent: Print Screen saves the back buffer as
    // "<program dir>ScreenShot\SRO[yyyy-mm-dd hh-mm-ss]_nn.jpg" (nn random) with the comment
    // "[<server>:<character>] yyyy".
    void SaveScreenShot()
    {
        SetCurrentDirectoryA(g_pMainFrame->m_szProgramDir);
        CreateDirectoryA("ScreenShot", NULL);

        SYSTEMTIME st;
        GetLocalTime(&st);

        char szPath[512];
        wsprintfA(szPath, "%s%s\\SRO[%04d-%02d-%02d %02d-%02d-%02d]_%02d.jpg",
                  g_pMainFrame->m_szProgramDir, "ScreenShot",
                  st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, rand() % 100);
        char szComment[256];
        // The format only uses the year; the original passes the other time fields as well.
        wsprintfA(szComment, "[%s] %04d", g_szScreenShotTag,
                  st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

        if ( !g_pd3dDevice )
            return;

        IDirect3DSurface9* pRenderTarget = NULL;
        if ( g_pd3dDevice->GetRenderTarget(0, &pRenderTarget) != D3D_OK )
            return;

        D3DSURFACE_DESC desc;
        pRenderTarget->GetDesc(&desc);
        const int nWidth = desc.Width;
        const int nHeight = desc.Height;

        IDirect3DTexture9* pTexture = NULL;
        g_pd3dDevice->CreateTexture(nWidth, nHeight, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &pTexture, NULL);
        if ( pTexture )
        {
            IDirect3DSurface9* pSurface = NULL;
            pTexture->GetSurfaceLevel(0, &pSurface);
            D3DXLoadSurfaceFromSurface(pSurface, NULL, NULL, pRenderTarget, NULL, NULL,
                                       D3DX_FILTER_POINT | D3DX_FILTER_MIRROR, 0);

            D3DLOCKED_RECT locked;
            if ( pTexture->LockRect(0, &locked, NULL, 0) == D3D_OK )
            {
                // A8R8G8B8 (bytes B, G, R, A) -> packed R, G, B.
                BYTE* pRgb = (BYTE*)operator new(3 * nWidth * nHeight);
                BYTE* pOut = pRgb;
                for ( int y = 0; y < nHeight; ++y )
                {
                    const BYTE* pIn = (const BYTE*)locked.pBits + y * locked.Pitch;
                    for ( int x = 0; x < nWidth; ++x )
                    {
                        pOut[0] = pIn[2];
                        pOut[1] = pIn[1];
                        pOut[2] = pIn[0];
                        pOut += 3;
                        pIn += 4;
                    }
                }
                pTexture->UnlockRect(0);
                SaveJpegWithMetadata(szPath, pRgb, nWidth, nHeight, 1, g_nScreenShotJpegQuality, szComment);
                free(pRgb);   // operator new is malloc in this CRT
            }
            pSurface->Release();
            pTexture->Release();
        }
        pRenderTarget->Release();
    }
}

// 0xBA7240
MSG* CControler::PollEvent(MSG* pOut)
{
    if ( m_eventQueue.IsEmpty() )
    {
        memset(pOut, 0, sizeof(MSG));
        return pOut;
    }

    *pOut = m_eventQueue.Pop();
    switch ( pOut->message )
    {
    case WM_KEYDOWN:
        m_keyDown[(BYTE)pOut->wParam] = 1;
        break;
    case WM_KEYUP:
        m_keyDown[(BYTE)pOut->wParam] = 0;
        if ( pOut->wParam == VK_SNAPSHOT )
            SaveScreenShot();
        break;
    case WM_MOUSEMOVE:
        m_nMouseX = pOut->pt.x;
        m_nMouseY = pOut->pt.y;
        break;
    case WM_LBUTTONDOWN:
        m_mouseButtonDown[MOUSE_LEFT] = 1;
        break;
    case WM_LBUTTONUP:
        m_mouseButtonDown[MOUSE_LEFT] = 0;
        break;
    case WM_RBUTTONDOWN:
        m_mouseButtonDown[MOUSE_RIGHT] = 1;
        break;
    case WM_RBUTTONUP:
        m_mouseButtonDown[MOUSE_RIGHT] = 0;
        break;
    case WM_MBUTTONDOWN:
        m_mouseButtonDown[MOUSE_MIDDLE] = 1;
        break;
    case WM_MBUTTONUP:
        m_mouseButtonDown[MOUSE_MIDDLE] = 0;
        break;
    }
    return pOut;
}

// 0xBA62D0
int DirectInputScanToVirtualKey(int nScanCode)
{
    switch (nScanCode)
    {
    // The digit row (DIK_1 .. DIK_0).
    case 0x02: return '1';
    case 0x03: return '2';
    case 0x04: return '3';
    case 0x05: return '4';
    case 0x06: return '5';
    case 0x07: return '6';
    case 0x08: return '7';
    case 0x09: return '8';
    case 0x0A: return '9';
    case 0x0B: return '0';
    // The top letter row (DIK_Q .. DIK_P).
    case 0x10: return 'Q';
    case 0x11: return 'W';
    case 0x12: return 'E';
    case 0x13: return 'R';
    case 0x14: return 'T';
    case 0x15: return 'Y';
    case 0x16: return 'U';
    case 0x17: return 'I';
    case 0x18: return 'O';
    case 0x19: return 'P';
    // The middle letter row (DIK_A .. DIK_L).
    case 0x1E: return 'A';
    case 0x1F: return 'S';
    case 0x20: return 'D';
    case 0x21: return 'F';
    case 0x22: return 'G';
    case 0x23: return 'H';
    case 0x24: return 'J';
    case 0x25: return 'K';
    case 0x26: return 'L';
    // The bottom letter row (DIK_Z .. DIK_M).
    case 0x2C: return 'Z';
    case 0x2D: return 'X';
    case 0x2E: return 'C';
    case 0x2F: return 'V';
    case 0x30: return 'B';
    case 0x31: return 'N';
    case 0x32: return 'M';
    default:   return 0;
    }
}
