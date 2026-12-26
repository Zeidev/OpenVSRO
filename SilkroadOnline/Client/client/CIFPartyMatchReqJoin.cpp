#include "CIFPartyMatchReqJoin.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // CCharacterData / SCharacterRecord
#include "Data/MasteryData.h"                   // CMasteryData / SMasteryRecord
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // MultiToLWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB92C: "CIFPartyMatchReqJoin", sizeof 0x834, base CIFFrame (deleter 0x73FB40, factory 0x73FE60).
SGWndRuntimeClass g_CIFPartyMatchReqJoinRuntimeClass("CIFPartyMatchReqJoin", CIFPartyMatchReqJoin::CreateObject,
                                                     CIFPartyMatchReqJoin::DestroyObject, &g_CIFFrameRuntimeClass,
                                                     sizeof(CIFPartyMatchReqJoin), 0);

// 0xDB40E4: the CIFPartyMatchReqJoin message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPartyMatchReqJoin, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 45, 45, MSGSIG_V, CIFPartyMatchReqJoin::OnAcceptButton)   // 0x73FC40
    MSGMAP_ENTRY(0x1, 0x0, 46, 46, MSGSIG_V, CIFPartyMatchReqJoin::OnRefuseButton)   // 0x73FC90
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\ifpartymatchreqjoin.txt";
    const DWORD STYLE_TOOLTIP_HOVER = 0x80;
    const DWORD REQUEST_TIMEOUT     = 10000;        // ms
    const BYTE  COUNTRY_CHINESE     = 0;
    const BYTE  COUNTRY_EUROPEAN    = 1;
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 11;
    const int   TITLE_HEIGHT        = 12;
    const int   DRAG_AREA_HEIGHT    = 34;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x73FDE0
CIFPartyMatchReqJoin::CIFPartyMatchReqJoin()   // : CIFFrame() (0x8151E0)
    : m_pTitle(NULL)
    , m_pDragArea(NULL)
    , m_dwRequestA(0)
    , m_dwRequestB(0)
{
}

// 0x73FD60 (scalar deleting 0x73FDC0): the request's member record, then ~CIFFrame (0x815210).
CIFPartyMatchReqJoin::~CIFPartyMatchReqJoin()
{
}

// 0x73FE60
CIFPartyMatchReqJoin* CIFPartyMatchReqJoin::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartyMatchReqJoin));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartyMatchReqJoin();
}

// 0x73FB40
void CIFPartyMatchReqJoin::DestroyObject(CIFPartyMatchReqJoin* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartyMatchReqJoin();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x73FD90)
void* CIFPartyMatchReqJoin::GetClassMetadataAddress()
{
    return &g_CIFPartyMatchReqJoinRuntimeClass;
}

// slot 1 (0x73FDB0): the dword at record+0x0C (0xEEB938).
INT_PTR CIFPartyMatchReqJoin::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartyMatchReqJoinRuntimeClass.pParent;
}

// slot 3 (0x73FB60)
void* CIFPartyMatchReqJoin::GetSharedDispatchMetadata()
{
    return &g_CIFPartyMatchReqJoinMessageMap;
}

// slot 5 (0x73FB70)
void CIFPartyMatchReqJoin::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_TIMEOUT )
        SendAnswer(ANSWER_TIMEOUT);
}

// slot 10 (0x7400C0)
char CIFPartyMatchReqJoin::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pTitle->SetText(Text(L"UIIT_PAG_PARTYMATCH_JOINREQUEST"));

    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    m_request.Reset();
    m_resource.FindValueByKey(CONTROL_MASTERY1, true)->AddStyle(STYLE_TOOLTIP_HOVER);
    m_resource.FindValueByKey(CONTROL_MASTERY2, true)->AddStyle(STYLE_TOOLTIP_HOVER);
    return 1;
}

// slot 21 (0x73FCD0)
int CIFPartyMatchReqJoin::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    return LayoutHeader();
}

// 0x73FBC0
int CIFPartyMatchReqJoin::LayoutHeader()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int cxHeader = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(cxHeader, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    return m_pDragArea->SetExtentAlias(cxHeader, DRAG_AREA_HEIGHT);
}

// 0x73FC40 (control 45)
void CIFPartyMatchReqJoin::OnAcceptButton()
{
    if ( m_dwRequestA && m_dwRequestB )
        SendAnswer(ANSWER_ACCEPT);
}

// 0x73FC90 (control 46)
void CIFPartyMatchReqJoin::OnRefuseButton()
{
    SendAnswer(ANSWER_REFUSE);
}

// The shared tail of 0x73FB70 / 0x73FC40 / 0x73FC90.
void CIFPartyMatchReqJoin::SendAnswer(BYTE byAnswer)
{
    KillTimer(TIMER_TIMEOUT);
    g_InterfaceNetSender.SendPartyMatchJoinAnswer(m_dwRequestA, m_dwRequestB, byAnswer);
    g_pCGInterface->TogglePartyMatchReqJoinWnd(0);
}

// 0x7403F0
void CIFPartyMatchReqJoin::SetRequest(DWORD dwRequestA, DWORD dwRequestB, SPartyJoinRequest request)
{
    m_dwRequestA = dwRequestA;
    m_dwRequestB = dwRequestB;
    m_request = request;
    const SPartyMemberPacket& applicant = m_request.member;

    m_resource.FindValueByKey(CONTROL_REQUEST_TEXT, true)->SetText(
        FormatToStaticWString(Text(L"UIIT_STT_PARTYMATCH_JOIN_REQUEST"), MultiToLWString(applicant.strName).c_str()));
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(FormatToStaticWString(L"%d", applicant.byLevel));

    // The race (other countries: the text stays).
    const BYTE byCountry = g_GlobalDataManager.FindCharacterDataOnDemand(applicant.dwModelId)->GetRecord()->byCountry;
    if ( byCountry == COUNTRY_CHINESE )
        m_resource.FindValueByKey(CONTROL_RACE, true)->SetText(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_CH"));
    else if ( byCountry == COUNTRY_EUROPEAN )
        m_resource.FindValueByKey(CONTROL_RACE, true)->SetText(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_EU"));

    ShowMasteries(m_request.dwMastery1, m_request.dwMastery2);
    m_resource.FindValueByKey(CONTROL_REGION, true)->SetText(GetRegionNameText(applicant.wRegionId).c_str());
    if ( m_request.byObjectKind == SPartyJoinRequest::OBJECT_KIND_DEFAULT )
        m_resource.FindValueByKey(CONTROL_GUILD, true)->SetText(MultiToLWString(applicant.strGuildName).c_str());
    else
        m_resource.FindValueByKey(CONTROL_GUILD, true)->SetText(L"");
    AddTimer(TIMER_TIMEOUT, REQUEST_TIMEOUT);
}

// 0x740030
LWString CIFPartyMatchReqJoin::GetRegionNameText(int nRegionId)
{
    wchar_t szKey[256];
    swprintf_s(szKey, 256, L"%d", nRegionId);
    LWString strName;
    strName.assign(*g_TextStringManager.GetText(szKey), 0, LWString::npos);
    return strName;
}

// 0x73FED0
void CIFPartyMatchReqJoin::ShowMasteries(DWORD dwMastery1, DWORD dwMastery2)
{
    CMasteryData* pMastery1 = g_GlobalDataManager.FindMasteryData(dwMastery1);
    CMasteryData* pMastery2 = g_GlobalDataManager.FindMasteryData(dwMastery2);
    if ( pMastery1 )
    {
        m_resource.FindValueByKey(CONTROL_MASTERY1, true)->SetPrimaryTextureName(pMastery1->GetData()->strIcon, 0, 0);
        const LWString* pName = g_TextStringManager.GetText(pMastery1->GetData()->strNameCode.c_str());
        m_resource.FindValueByKey(CONTROL_MASTERY1, true)->SetTooltipText(pName);
    }
    if ( pMastery2 )
    {
        m_resource.FindValueByKey(CONTROL_MASTERY2, true)->SetPrimaryTextureName(pMastery2->GetData()->strIcon, 0, 0);
        const LWString* pName = g_TextStringManager.GetText(pMastery2->GetData()->strNameCode.c_str());
        m_resource.FindValueByKey(CONTROL_MASTERY2, true)->SetTooltipText(pName);
    }
}
