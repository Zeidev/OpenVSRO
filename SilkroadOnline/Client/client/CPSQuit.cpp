#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "CPSQuit.h"
#include <new>                                  // placement new
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // the main frame / CGame: Shutdown, the game window
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "CEntityManager.h"                     // g_pEntityManager
#include "client/ClientNet.h"                 // g_pClientNet
#include "CGWorld.h"                            // g_pGWorld (the world loader)
#include "CGEffSoundBody.h"                     // g_pSoundBody: the music
#include "Landscape/MapEngine/SWorld.h"                         // g_World: the caches
#include "CStreamingMusicPlayer.h"              // DestroyGlobalAudioStream

// 0x00EED894 (registered at 0xD74630): "CPSQuit", sizeof 0xE4, base CPSilkroad.
SGWndRuntimeClass g_CPSQuitRuntimeClass("CPSQuit", CPSQuit::CreateObject, CPSQuit::DestroyObject,
                                        &g_CPSilkroadRuntimeClass, sizeof(CPSQuit), 0);


// 0x84CBA0
CPSQuit::CPSQuit()   // : CPSilkroad()
{
    m_bQuitIssued = 0;
}

// 0x84CD10
CPSQuit* CPSQuit::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSQuit));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSQuit();
}

// 0x84CB80
void CPSQuit::DestroyObject(CPSQuit* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSQuit();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x84CBD0): ~CPSilkroad only.
CPSQuit::~CPSQuit()
{
}

// slot 0 (0x84CBC0)
void* CPSQuit::GetClassMetadataAddress()
{
    return &g_CPSQuitRuntimeClass;
}

// slot 1 (0x84CD00): the dword at record+0x0C (0x00EED8A0).
INT_PTR CPSQuit::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSQuitRuntimeClass.pParent;
}

// slot 10 (0x84CBE0)
char CPSQuit::OnCreate(int nParam)
{
    BSDebugOutput("CPSQuit::OnCreate (%d)", nParam);
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot6();
    if ( g_pEntityManager )
        g_pEntityManager->Clear();   // 0xBA3A30: release every entity and reset the manager
    if ( g_pGWorld )
    {
        g_pGWorld->UnloadRegions();   // slot 8
        // The global is re-read but not cleared here (the CGWorld destructor clears it).
        if ( g_pGWorld )
            delete g_pGWorld;         // scalar deleting destructor (slot 2), flags 1
    }
    g_pSoundBody->StopMusic();   // slot 19
    DestroyGlobalAudioStream();
    g_pRegionManager->Clear();
    // The original ends with a stripped trace call (nullsub "CPSQuit(OnCreate)").
    return 1;
}

// slot 11 (0x84CC70)
char CPSQuit::OnDestroy()
{
    return 1;
}

// slot 12 (0x84CC80)
void CPSQuit::UpdateChildrenAndOrder()
{
    if ( m_bQuitIssued )
        return;
    m_bQuitIssued = 1;

    if ( g_pClientNet )
    {
        g_pClientNet->Shutdown();
        g_pClientNet = NULL;
    }
    g_World.ResetWorldCaches();
    g_pRegionManager->Clear();
    g_pMainFrame->Shutdown();
    PostMessageA(g_pMainFrame->GetHWnd(), WM_DESTROY, 0, 0);
}

// slot 13 (0x84CCF0)
int CPSQuit::DispatchEnabledPhases()
{
    return 0;   // the original is a single `retn` (EAX untouched)
}
