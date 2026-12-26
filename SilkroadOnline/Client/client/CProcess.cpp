#include "CProcess.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): SetNextProcess, CreateFullscreenWindow
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <intrin.h>                             // __debugbreak

// 0x0110FA70 (registered at 0xD78FA0): "CProcess", sizeof 0xB0, base CGWnd.
SGWndRuntimeClass g_CProcessRuntimeClass("CProcess", CProcess::CreateObject, CProcess::DestroyObject,
                                         &g_CGWndRuntimeClass, sizeof(CProcess), 0);


// 0xBA9780
CProcess::CProcess()   // : CGWnd() runs first; m_sThreadList and m_handlers are constructed empty
{
    m_fElapsedTime = 0.0f;
    m_nFrameCount = 0;
    m_blProcessRunTerminate = FALSE;
    m_blRun = FALSE;
    m_pProcessChild = NULL;
    m_handlers.insert(this);   // the process is its own first message handler
}

// 0xBA9890
CProcess* CProcess::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CProcess));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CProcess();
}

// 0xBA7B50
void CProcess::DestroyObject(CProcess* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CProcess();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0xBA9660). The handler set and the thread list are destroyed (the
// inlined member destructors), then ~CGWnd.
CProcess::~CProcess()
{
    if ( m_sThreadList.size() != 0 && !BSAssertDialog(27, ".\\process.cpp", "m_sThreadList.size() == 0") )
        __debugbreak();
}

// slot 0 (0xBA9750)
void* CProcess::GetClassMetadataAddress()
{
    return &g_CProcessRuntimeClass;
}

// slot 1 (0xBA9760): the dword at record+0x0C (0x0110FA7C).
INT_PTR CProcess::GetClassMetadataValue()
{
    return (INT_PTR)g_CProcessRuntimeClass.pParent;
}

// slot 10 (0x84A150; shared stub of the CPS vtables)
char CProcess::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 11 (0x84A160; shared stub)
char CProcess::OnDestroy()
{
    return 1;
}

// slot 12 (0xBA9770)
void CProcess::UpdateChildrenAndOrder()
{
    // Empty hook (single `retn`).
}

// slot 13 (0x84A170; shared stub)
int CProcess::DispatchEnabledPhases()
{
    // Empty hook (single `retn`); EAX is left untouched by the original.
    return 0;
}

// slot 17 (0x84A180; shared stub of many window vtables)
char CProcess::DispatchInputTree(MSG* /*pMsg*/)
{
    return 1;
}

// slot 38 (0x84A190; shared stub)
int CProcess::OnRun()
{
    // Empty hook (single `retn`); EAX is left untouched by the original.
    return 0;
}

// slot 39 (0x84A1A0; shared stub of many window vtables)
int CProcess::OnInputEvent(MSG* /*pEvent*/)
{
    return 1;
}

// 0xBA75F0: `mov ecx, [0x0110F7D0]; jmp [vptr+0x28]` - the receiver is replaced by the main frame and
// the class record argument is forwarded to its SetNextProcess.
void CProcess::ChangeProcess(SGWndRuntimeClass* pClass)
{
    g_pMainFrame->SetNextProcess(pClass);   // slot 10
}

// 0xBA7600
DWORD CProcess::WaitProcess(CProcess* pProcess, DWORD /*dwMilliseconds*/)
{
    return pProcess->m_blProcessRunTerminate ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}

// 0xBA7620
int CProcess::RunProcess(CProcess* pProcess)
{
    if ( !pProcess && !BSAssertDialog(59, ".\\process.cpp", "pProcess") )
        __debugbreak();
    if ( m_blRun && !BSAssertDialog(60, ".\\process.cpp", "m_blRun == FALSE") )
        __debugbreak();
    if ( pProcess->m_blProcessRunTerminate
         && !BSAssertDialog(62, ".\\process.cpp", "pProcess->m_blProcessRunTerminate == FALSE") )
        __debugbreak();

    m_blRun = TRUE;
    int nResult = pProcess->OnRun();   // slot 38
    m_blRun = FALSE;
    pProcess->m_blProcessRunTerminate = TRUE;
    return nResult;
}

// 0xBA7B90
CProcess* CProcess::CreateChildProcess(SGWndRuntimeClass* pClass, BOOL bRun)
{
    if ( m_pProcessChild && !BSAssertDialog(40, ".\\process.cpp", "!m_pProcessChild") )
        __debugbreak();
    m_pProcessChild = CGFXMainFrame::CreateFullscreenWindow(pClass);
    if ( bRun )
        RunProcess(m_pProcessChild);
    return m_pProcessChild;
}

// 0xBA8E70
int CProcess::RegisterHandler(CObjChild* pHandler, int /*nUnused*/)
{
    if ( m_handlers.find(pHandler) != m_handlers.end() )
        return 0;
    m_handlers.insert(pHandler);
    return 1;
}

// 0xBA8ED0
int CProcess::UnregisterHandler(CObjChild* pHandler)
{
    LSet<CObjChild*>::Type::iterator it = m_handlers.find(pHandler);
    if ( it == m_handlers.end() )
        return 0;
    m_handlers.erase(it);
    return 1;
}

// 0xBA8F70
int CProcess::DispatchToHandlers(void* pMsg)
{
    for ( LSet<CObjChild*>::Type::iterator it = m_handlers.begin(); it != m_handlers.end(); ++it )
    {
        if ( (*it)->ReturnZeroForArgument(pMsg) == 1 )   // slot 6: the handler's message entry
            return 1;
    }
    return 0;
}
