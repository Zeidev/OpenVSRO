#include "CIFGuildSummonReq.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9A88 (registered at 0xD6BB50): "CIFGuildSummonReq", sizeof 0x83C, base CIFFrame.
SGWndRuntimeClass g_CIFGuildSummonReqRuntimeClass("CIFGuildSummonReq", CIFGuildSummonReq::CreateObject,
                                                  CIFGuildSummonReq::DestroyObject, &g_CIFFrameRuntimeClass,
                                                  sizeof(CIFGuildSummonReq), 0);

// 0xDA08C4: the CIFGuildSummonReq message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFGuildSummonReq, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 252, 252, MSGSIG_V, CIFGuildSummonReq::OnAcceptButton)   // 0x65FDD0
    MSGMAP_ENTRY(0x1, 0x0, 253, 253, MSGSIG_V, CIFGuildSummonReq::OnRefuseButton)   // 0x65FE20
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifmessagebox.txt";
    const DWORD REQUEST_TIMEOUT     = 180000;       // ms
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 11;
    const int   TITLE_HEIGHT        = 12;
    const int   BODY_WIDTH          = 330;
    const int   BODY_HEIGHT         = 110;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x660130
CIFGuildSummonReq::CIFGuildSummonReq()   // : CIFFrame() (0x8151E0); m_request: 0x6600A0
    : m_pTitle(NULL)
    , m_pDragArea(NULL)
    , m_dwRequesterId(0)
    , m_dwGuildId(0)
{
}

// 0x65FF00: m_request's member record (0x65FE90), then ~CIFFrame (0x815210).
CIFGuildSummonReq::~CIFGuildSummonReq()
{
}

// 0x6601B0
CIFGuildSummonReq* CIFGuildSummonReq::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildSummonReq));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildSummonReq();
}

// 0x65FD70
void CIFGuildSummonReq::DestroyObject(CIFGuildSummonReq* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildSummonReq();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65FF30)
void* CIFGuildSummonReq::GetClassMetadataAddress()
{
    return &g_CIFGuildSummonReqRuntimeClass;
}

// slot 1 (0x65FF50): the dword at record+0x0C (0xEE9A94).
INT_PTR CIFGuildSummonReq::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildSummonReqRuntimeClass.pParent;
}

// slot 3 (0x65FD90)
void* CIFGuildSummonReq::GetSharedDispatchMetadata()
{
    return &g_CIFGuildSummonReqMessageMap;
}

// slot 5 (0x65FE60)
void CIFGuildSummonReq::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_TIMEOUT )
    {
        KillTimer(TIMER_TIMEOUT);
        g_pCGInterface->ToggleGuildSummonReqWnd(0);
    }
}

// slot 10 (0x660220)
char CIFGuildSummonReq::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("MsgBoxSimple"), this);

    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);

    // The title line and the drag area share one rectangle over the frame's head (x, y, cx, cy).
    const RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));

    m_pBody = m_resource.FindValueByKey(CONTROL_BODY, true);
    m_pBody->SetExtentAlias(BODY_WIDTH, BODY_HEIGHT);
    m_resource.FindValueByKey(CONTROL_ACCEPT, true)->MoveTo(92, 116);
    m_resource.FindValueByKey(CONTROL_REFUSE, true)->MoveTo(192, 116);
    m_pTitle->SetText(Text(L"UIIT_STT_AGREEMENT_BOX"));   // 0xD938D0

    m_resource.FindValueByKey(CONTROL_TEXT, true)->MoveTo(60, 56);
    m_resource.FindValueByKey(CONTROL_TEXT, true)->SetText(Text(L"UIIT_MSG_GUILD_RECALL_ANSWER"));
    AddTimer(TIMER_TIMEOUT, REQUEST_TIMEOUT);
    return 1;
}

// 0x65FDA0
void CIFGuildSummonReq::SetSummonRequest(DWORD dwRequesterId, DWORD dwGuildId, DWORD dwWaitTime)
{
    m_dwRequesterId = dwRequesterId;
    m_dwGuildId     = dwGuildId;
    m_dwWaitTime    = dwWaitTime;
}

// 0x65FDD0 (control 252)
void CIFGuildSummonReq::OnAcceptButton()
{
    if ( m_dwRequesterId && m_dwGuildId )
    {
        KillTimer(TIMER_TIMEOUT);
        g_InterfaceNetSender.SendRequest7031(m_dwRequesterId, m_dwGuildId, ANSWER_ACCEPT);
        SetVisible(0);
    }
}

// 0x65FE20 (control 253)
void CIFGuildSummonReq::OnRefuseButton()
{
    KillTimer(TIMER_TIMEOUT);
    g_InterfaceNetSender.SendRequest7031(m_dwRequesterId, m_dwGuildId, ANSWER_REFUSE);
    g_pCGInterface->ToggleGuildSummonReqWnd(0);
}
