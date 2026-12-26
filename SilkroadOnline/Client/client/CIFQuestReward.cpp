#include "client/ClientNet.h"                 // winsock2.h before windows.h (CInterfaceNetSender.h)
#include "CIFQuestReward.h"
#include "CIFPML.h"
#include "CIFVerticalScroll.h"
#include "CIFMessageBox.h"
#include "CGInterface.h"                        // g_pCGInterface: the simple message boxes
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the quests
#include "CQuestData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAEB4 (registration call 0xD6D620): "CIFQuestReward", sizeof 0x390, base CIFWnd.
SGWndRuntimeClass g_CIFQuestRewardRuntimeClass("CIFQuestReward", CIFQuestReward::CreateObject,
                                               CIFQuestReward::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFQuestReward), 0);

// 0xDA9E78: the CIFQuestReward message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFQuestReward, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CIFQuestReward::OnActionClick)                         // 0x6E4EC0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFQuestReward::Close)                                 // 0x6E4A70
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFQuestReward::OnConfirmationResult)   // 0x6E4A80
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifquestreward.txt";
    const char* const s_szScrollUp      = "interface\\guide\\gd_scroll_up.ddj";
    const char* const s_szScrollDown    = "interface\\guide\\gd_scroll_down.ddj";
    const char* const s_szScrollButton  = "interface\\guide\\gd_scroll_button.ddj";
    const char* const s_szScrollLine    = "interface\\quest\\qst_scroll_line.ddj";
    const char* const s_szSourceFile    = "D:\\vss-od\\Silkroad\\Client\\client\\IFQuestReward.cpp";

    const short SCROLL_TRACK_LENGTH     = 206;
    const int   ANSWER_YES              = 1;
    const BYTE  CONFIRM_BUTTONS         = 1;
    const wchar_t* const s_szConfirmTitle = L"UIIT_STT_AGREEMENT_BOX";   // 0xD938D0
}

// 0x6E4940
CIFQuestReward::CIFQuestReward()   // : CIFWnd() (0x654520)
{
    m_byMode           = 0;
    m_bOpen            = 0;
    m_bSpecialGiveUp   = 0;
    m_dwSimpleMsgBoxID = 0;
}

// 0x6E4990 (scalar deleting 0x6E4BC0, CTextBoard thunk 0x6E4B30)
CIFQuestReward::~CIFQuestReward()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x6E4B50
CIFQuestReward* CIFQuestReward::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestReward));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestReward();
}

// 0x6E4910
void CIFQuestReward::DestroyObject(CIFQuestReward* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestReward();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E4980)
void* CIFQuestReward::GetClassMetadataAddress()
{
    return &g_CIFQuestRewardRuntimeClass;
}

// slot 1 (0x6E4B40): the dword at record+0x0C (0xEEAEC0).
INT_PTR CIFQuestReward::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestRewardRuntimeClass.pParent;
}

// slot 3 (0x6E4930)
void* CIFQuestReward::GetSharedDispatchMetadata()
{
    return &g_CIFQuestRewardMessageMap;
}

// slot 10 (0x6E4F20)
char CIFQuestReward::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pText  = static_cast<CIFPML*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pTitle->m_fontTexture.AddMaskSlot(5, 2);
    m_pAction = m_resource.FindValueByKey(CONTROL_ACTION, true);
    m_pScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScroll->SetPrimaryTextureName(LString(""), 0, 0);
    m_pScroll->SetTrackImages(LString(s_szScrollUp), LString(s_szScrollDown), LString(s_szScrollButton));
    m_pScroll->Initialize(SCROLL_TRACK_LENGTH, 0, 0, 0);
    m_pScroll->SetPrimaryTextureName(LString(s_szScrollLine), 0, 0);
    m_pText->SetQuotedMarkupUnescaping(1);
    m_bOpen = 1;
    return 1;
}

// slot 23 (0x6E49F0)
int CIFQuestReward::SetVisible(unsigned char bVisible)
{
    int nResult = CIFWnd::SetVisible(bVisible);
    m_bOpen = 1;
    if ( !bVisible )
    {
        m_bOpen = 0;
        nResult = CGWnd::ScheduleWindowDelete(this);
    }
    return nResult;
}

// slot 36 (0x6E49B0)
int CIFQuestReward::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScroll->ScrollBy(0);
    return 1;
}

// slot 38 (0x6E4A20)
void CIFQuestReward::MoveTo(int x, int y)
{
    CIFWnd::MoveTo(x, y);
    POINT pt;
    GetPosition(&pt);
    g_pCGInterface->SetScreenCoordinates(pt.x, pt.y);
}

// slot 39 (0x6E4BE0)
void CIFQuestReward::MoveToAlias(int x, int y)
{
    CIFQuestReward::MoveTo(x, y);
}

// 0x6E4A70
void CIFQuestReward::Close()
{
    CloseWindow();
}

// 0x6E4C00
void CIFQuestReward::SetQuest(DWORD dwQuestId, BYTE byMode)
{
    CQuestData* pQuest = g_GlobalDataManager.FindQuest(dwQuestId);
    m_dwQuestId = dwQuestId;
    m_pTitle->SetText(g_TextStringManager.GetText(pQuest->m_str2)->c_str());
    m_pText->SetText(g_TextStringManager.GetText(pQuest->m_str3)->c_str());
    m_pText->SetScrollBar(m_pScroll);
    m_byMode = byMode;
    if ( byMode == MODE_GIVE_UP || byMode == MODE_GIVE_UP_7 || byMode == MODE_GIVE_UP_8 )
        m_pAction->SetText(g_TextStringManager.GetText(L"UIIT_STT_QUEST_GIVEUP")->c_str());
    else if ( byMode == MODE_REWARD )
        m_pAction->SetText(g_TextStringManager.GetText(L"UIIT_STT_QUEST_REWARD")->c_str());
    m_bSpecialGiveUp = pQuest->m_byFlagB;
}

// 0x6E4D10
void CIFQuestReward::ShowAbandonConfirmation(int nType)
{
    if ( m_dwSimpleMsgBoxID )
    {
        g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxID);
        m_dwSimpleMsgBoxID = 0;
    }
    // The original leaves the text unset for another type.
    wchar_t szText[512] = { 0 };
    if ( nType == CONFIRM_GIVE_UP )
        swprintf_s(szText, 512, L"%s", g_TextStringManager.GetText(L"UIIT_MSG_QUEST_GIVEUP_WINDOW_1")->c_str());
    else if ( nType == CONFIRM_GIVE_UP_SPECIAL )
        swprintf_s(szText, 512, L"%s", g_TextStringManager.GetText(L"UIIT_MSG_QUEST_GIVEUP_WINDOW_2")->c_str());

    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(this, LWString(szText), LWString(s_szConfirmTitle),
                                                             CONFIRM_BUTTONS, this);
    pBox->SetParam("type", nType);
    m_dwSimpleMsgBoxID = pBox->m_dwPayloadWndId;
}

// 0x6E4EC0
void CIFQuestReward::OnActionClick()
{
    if ( m_byMode == MODE_GIVE_UP || m_byMode == MODE_GIVE_UP_7 || m_byMode == MODE_GIVE_UP_8 )
    {
        ShowAbandonConfirmation(m_bSpecialGiveUp ? CONFIRM_GIVE_UP_SPECIAL : CONFIRM_GIVE_UP);
    }
    else if ( m_byMode == MODE_REWARD )
    {
        g_InterfaceNetSender.SendRequest70D8(m_dwQuestId);
        SetVisible(0);
    }
}

// 0x6E4A80
int CIFQuestReward::OnConfirmationResult(DWORD dwBoxId, int nAnswer)
{
    if ( m_dwSimpleMsgBoxID != dwBoxId && !BSAssertDialog(220, s_szSourceFile, "m_dwSimpleMsgBoxID == wParam") )
        __debugbreak();
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    const DWORD dwType = (DWORD)pBox->GetParam("type");
    if ( (dwType == CONFIRM_GIVE_UP || dwType == CONFIRM_GIVE_UP_SPECIAL) && nAnswer == ANSWER_YES )
    {
        g_InterfaceNetSender.SendRequest70D9(m_dwQuestId);
        SetVisible(0);
    }
    g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
    m_dwSimpleMsgBoxID = 0;
    return 1;
}
