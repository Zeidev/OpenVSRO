#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSRestart.h"
#include <new>                                  // placement new
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): the next process
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "client/ClientNet.h"                 // g_pClientNet: the reconnect

// 0x00EED994 (registered at 0xD75130): "CPSRestart", sizeof 0x10C, base CPSOuterInterface.
SGWndRuntimeClass g_CPSRestartRuntimeClass("CPSRestart", CPSRestart::CreateObject, CPSRestart::DestroyObject,
                                           &g_CPSOuterInterfaceRuntimeClass, sizeof(CPSRestart), 0);

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;              // 0x00EED894
extern SGWndRuntimeClass g_CPSCharacterSelectRuntimeClass;   // 0x00EED914

namespace
{
    const DWORD kFirstConnectError = 2;   // MSG_CONNECT_RESULT results 2..4: version / service time /
    const DWORD kLastConnectError  = 4;   // connect failure (see CPSVersionCheck)
    const DWORD kReconnectAccepted = 1;
}

// 0x864420
CPSRestart::CPSRestart()   // : CPSOuterInterface()
{
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot6();
    if ( !g_pClientNet->Reconnect() )
        ChangeProcess(&g_CPSQuitRuntimeClass);
    Sleep(RECONNECT_WAIT_MS);
}

// 0x864550
CPSRestart* CPSRestart::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSRestart));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSRestart();
}

// 0x864400
void CPSRestart::DestroyObject(CPSRestart* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSRestart();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x8644C0): ~CPSOuterInterface only.
CPSRestart::~CPSRestart()
{
}

// slot 0 (0x8644B0)
void* CPSRestart::GetClassMetadataAddress()
{
    return &g_CPSRestartRuntimeClass;
}

// slot 1 (0x864540): the dword at record+0x0C (0x00EED9A0).
INT_PTR CPSRestart::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSRestartRuntimeClass.pParent;
}

// slot 6 (0x8645E0)
int CPSRestart::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    DWORD dwResult;
    DWORD dwDetail;
    switch ( pMsg->m_wMsgID )
    {
    case MSG_CONNECT_RESULT:
        pMsg->ReadBytes(&dwResult, sizeof(dwResult));
        pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));
        if ( dwResult >= kFirstConnectError && dwResult <= kLastConnectError )
            ChangeProcess(&g_CPSQuitRuntimeClass);
        break;
    case MSG_NOTIFY_FF2:
        pMsg->ReadBytes(&dwResult, sizeof(dwResult));
        pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));
        break;
    case MSG_RECONNECT_RESULT:
        pMsg->ReadBytes(&dwResult, sizeof(dwResult));
        pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));
        if ( dwDetail == kReconnectAccepted )
        {
            ChangeProcess(&g_CPSCharacterSelectRuntimeClass);
            static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 0;
        }
        else
        {
            ChangeProcess(&g_CPSQuitRuntimeClass);
        }
        break;
    case MSG_SERVER_NOTICE:
        pMsg->ReadBytes(&dwResult, sizeof(dwResult));
        pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));
        HandleDisconnect(pMsg);
        break;
    default:
        pMsg->m_nRead = pMsg->m_nWritten;   // skip the body
        break;
    }
    return 0;
}

// slot 10 (0x8644D0)
char CPSRestart::OnCreate(int nParam)
{
    BSDebugOutput("CPSRestart::OnCreate (%d)", nParam);
    g_nOuterScreenFlag = 1;   // setter 0x849C50
    return 1;
}

// slot 11 (0x864500)
char CPSRestart::OnDestroy()
{
    return 1;
}

// slot 12 (0x864510)
void CPSRestart::UpdateChildrenAndOrder()
{
    CPSOuterInterface::UpdateChildrenAndOrder();
}

// slot 13 (0x864520)
int CPSRestart::DispatchEnabledPhases()
{
    return 0;   // the original is a single `retn` (EAX untouched)
}

// slot 17 (0x864530)
char CPSRestart::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}
