#include "CIFCameraDataMainWnd.h"
#include "CCameraScenario.h"
#include "CCamerWorkingObject.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE77F8 (registered at 0xD65710): "CIFCameraDataMainWnd", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFCameraDataMainWndRuntimeClass("CIFCameraDataMainWnd",
                                                     CIFCameraDataMainWnd::CreateObject,
                                                     CIFCameraDataMainWnd::DestroyObject,
                                                     &g_CIFWndRuntimeClass,
                                                     sizeof(CIFCameraDataMainWnd), 0);

// 0xD87278: the CIFCameraDataMainWnd message map (static data of the original).
BEGIN_MSGMAP(CIFCameraDataMainWnd, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1000, 1000, MSGSIG_V, CIFCameraDataMainWnd::OnNextClicked)       // 0x535A80
    MSGMAP_ENTRY(0x1, 0x0, 1001, 1001, MSGSIG_V, CIFCameraDataMainWnd::OnPreviousClicked)   // 0x535AA0
    MSGMAP_ENTRY(0x1, 0x0, 1002, 1002, MSGSIG_V, CIFCameraDataMainWnd::OnDeleteClicked)     // 0x535AC0
    MSGMAP_ENTRY(0x1, 0x0, 1003, 1003, MSGSIG_V, CIFCameraDataMainWnd::OnDrawClicked)       // 0x535AE0
END_MSGMAP()


namespace
{
    const char* const s_szLayout   = "resinfo\\ifcameradatamainwnd.txt";
    const int         RIGHT_OFFSET  = 160;   // OnCreate: the window's distance from the screen's right
    const int         BOTTOM_OFFSET = 400;   // ... and bottom edges
}

// 0x535A10
CIFCameraDataMainWnd::CIFCameraDataMainWnd()   // : CIFWnd() (0x654520)
{
    m_pCameraObject = NULL;
}

// 0x535A50 (scalar deleting 0x535B80)
CIFCameraDataMainWnd::~CIFCameraDataMainWnd()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x535B10
CIFCameraDataMainWnd* CIFCameraDataMainWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCameraDataMainWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCameraDataMainWnd();
}

// 0x5359E0
void CIFCameraDataMainWnd::DestroyObject(CIFCameraDataMainWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCameraDataMainWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x535A40)
void* CIFCameraDataMainWnd::GetClassMetadataAddress()
{
    return &g_CIFCameraDataMainWndRuntimeClass;
}

// slot 1 (0x535B00): the dword at record+0x0C (0xEE7804).
INT_PTR CIFCameraDataMainWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCameraDataMainWndRuntimeClass.pParent;
}

// slot 3 (0x535A00)
void* CIFCameraDataMainWnd::GetSharedDispatchMetadata()
{
    return &g_CIFCameraDataMainWndMessageMap;
}

// slot 10 (0x535BA0)
char CIFCameraDataMainWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.FindValueByKey(CONTROL_NEXT, true)->SetText(L"Next");
    m_resource.FindValueByKey(CONTROL_PREVIOUS, true)->SetText(L"Previous");
    m_resource.FindValueByKey(CONTROL_DELETE, true)->SetText(L"Delete");
    m_resource.FindValueByKey(CONTROL_DRAW, true)->SetText(L"Draw");
    MoveTo(GetCurrentDisplayConfig()->nScreenWidth - RIGHT_OFFSET,
           GetCurrentDisplayConfig()->nScreenHeight - BOTTOM_OFFSET);
    return 1;
}

// 0x535A80
void CIFCameraDataMainWnd::OnNextClicked()
{
    if ( m_pCameraObject )
        m_pCameraObject->GetScenario()->SelectNextEntry();
}

// 0x535AA0
void CIFCameraDataMainWnd::OnPreviousClicked()
{
    if ( m_pCameraObject )
        m_pCameraObject->GetScenario()->SelectPrevEntry();
}

// 0x535AC0
void CIFCameraDataMainWnd::OnDeleteClicked()
{
    if ( m_pCameraObject )
        m_pCameraObject->GetScenario()->RemoveCurrentEntry();
}

// 0x535AE0
void CIFCameraDataMainWnd::OnDrawClicked()
{
    CCamerWorkingObject* pObject = m_pCameraObject;
    if ( pObject && pObject->m_pIndexBuffer && pObject->m_pVertexBuffer )
        pObject->m_bDrawPath = !pObject->m_bDrawPath;
}
