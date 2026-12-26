#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSLogo.h"
#include <new>                                  // placement new
#include <d3dx9math.h>                          // D3DXVECTOR3
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "BSLib/PoolStl.h"                      // LString
#include "SGWndRuntimeClass.h"
#include "CIFWnd.h"                             // the logo window (CTextBoard primary texture)
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): the next process
#include "CGFXVideo3d.h"                        // g_pCamera: the clear colour
#include "CD3DApplication.h"                    // g_nBackBufferWidth / g_nBackBufferHeight
#include "CGame.h"                              // g_Game: the language (pre-logo)
#include "Landscape/MapEngine/SWorld.h"                         // g_World: the title-screen region
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime

// 0x00EED934 (registered at 0xD750A0): "CPSLogo", sizeof 0x110, base CPSOuterInterface.
SGWndRuntimeClass g_CPSLogoRuntimeClass("CPSLogo", CPSLogo::CreateObject, CPSLogo::DestroyObject,
                                        &g_CPSOuterInterfaceRuntimeClass, sizeof(CPSLogo), 0);

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CIFWndRuntimeClass;     // 0x00EE9808
extern SGWndRuntimeClass g_CPSTitleRuntimeClass;   // 0x00EEDBC4

namespace
{
    const char  kPreLogoTexture[] = "interface\\outer\\pre_logo.ddj";
    const DWORD kPreLogoLanguage = 1;
    const float kTitleRegionExtent = 960.0f;   // 0xD87A0C: half a region on x and z
}

// 0x8609E0
CPSLogo::CPSLogo()   // : CPSOuterInterface()
{
}

// 0x860A50
CPSLogo* CPSLogo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSLogo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSLogo();
}

// 0x8609C0
void CPSLogo::DestroyObject(CPSLogo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSLogo();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x860A10): ~CPSOuterInterface only.
CPSLogo::~CPSLogo()
{
}

// slot 0 (0x860A00)
void* CPSLogo::GetClassMetadataAddress()
{
    return &g_CPSLogoRuntimeClass;
}

// slot 1 (0x860A40): the dword at record+0x0C (0x00EED940).
INT_PTR CPSLogo::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSLogoRuntimeClass.pParent;
}

// slot 10 (0x860B80)
char CPSLogo::OnCreate(int nParam)
{
    BSDebugOutput("CPSLogo::OnCreate (%d)", nParam);
    m_dwElapsedMs = 0;
    if ( g_Game.m_settings.dwLanguage == kPreLogoLanguage )
    {
        RECT rcLogo;   // {x, y, cx, cy}: the whole back buffer
        rcLogo.left = 0;
        rcLogo.top = 0;
        rcLogo.right = g_nBackBufferWidth;
        rcLogo.bottom = g_nBackBufferHeight;
        CIFWnd* pLogo = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFWndRuntimeClass, &rcLogo, 0, 0));
        pLogo->SetPrimaryTextureName(LString(kPreLogoTexture), 0, 0);
    }
    else
    {
        m_dwElapsedMs = 0xFFFFFFFF;   // past LOGO_DURATION_MS: the first Update leaves
    }
    return 1;
}

// slot 11 (0x860A20)
char CPSLogo::OnDestroy()
{
    return 1;
}

// slot 12 (0x860B20)
void CPSLogo::UpdateChildrenAndOrder()
{
    g_pCamera->SetClearColor(0);
    if ( m_dwElapsedMs <= LOGO_DURATION_MS )
    {
        m_dwElapsedMs += g_dwElapsedTime;
        return;
    }
    g_nOuterScreenFlag = 0;
    ChangeProcess(&g_CPSTitleRuntimeClass);
    static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 0;
}

// slot 13 (0x860A30)
int CPSLogo::DispatchEnabledPhases()
{
    return 0;   // the original is a single `retn` (EAX untouched)
}

// slot 38 (0x860AE0)
int CPSLogo::OnRun()
{
    const D3DXVECTOR3 vExtent(kTitleRegionExtent, 0.0f, kTitleRegionExtent);
    g_World.PrepareRegionArea(TITLE_REGION_ID, &vExtent);
    return 0;   // the original returns the world call's EAX
}
