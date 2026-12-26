#include "CNIFQuestReward.h"
#include "CNIFQuestReward_ConfirmWnd.h"
#include "CNIFQuestReward_GoldWnd.h"
#include "CNIFQuestReward_ItemWnd.h"
#include "CNIFEdit.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGame.h"                              // BeginNetRequest
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CQuestRewardData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE91D8 (registered at 0xD697E0): "CNIFQuestReward", sizeof 0x7AC, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFQuestRewardRuntimeClass("CNIFQuestReward", CNIFQuestReward::CreateObject,
                                                CNIFQuestReward::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                                sizeof(CNIFQuestReward), 0);

// 0xD9770C: the CNIFQuestReward message map (OnCreate 0x600CF0), walked by
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFQuestReward, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFQuestReward::OnCreate)   // 0x600CF0
    MSGMAP_ENTRY(0x1, 0x0, 38, 38, MSGSIG_V, CNIFQuestReward::OnOkClicked)               // 0x602050
END_MSGMAP()

namespace
{
    enum
    {
        OPCODE_NPC_CLOSE = 0x7046,   // CGInterface::SendNpcCloseRequest
        // The {kind, value} pairs of the talk packet (SetQuestRewards).
        VALUE_GOLD       = 1,
        VALUE_EXP        = 2,
        VALUE_SP_EXP     = 3,
        VALUE_SP         = 4,
    };

    const char* const kConfirmFile = "res_ui\\corfim.2dt";
}

// 0x600960
CNIFQuestReward::CNIFQuestReward()   // : CNIFMainFrame() (0x4799C0)
    : m_pConfirmWnd(NULL),
      m_pItemWnd(NULL),
      m_pTalkEdit(NULL),
      m_dwRewardId(0)
{
    // m_pGoldWnd is set by OnCreate (the original leaves it as allocated).
}

// 0x6009B0: ~CNIFMainFrame (0x479A30).
CNIFQuestReward::~CNIFQuestReward()
{
}

// 0x600C60
CNIFQuestReward* CNIFQuestReward::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFQuestReward));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFQuestReward();
}

// 0x6008D0
void CNIFQuestReward::DestroyObject(CNIFQuestReward* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFQuestReward();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6009A0)
void* CNIFQuestReward::GetClassMetadataAddress()
{
    return &g_CNIFQuestRewardRuntimeClass;
}

// slot 1 (0x600C50): the dword at record+0x0C (0xEE91E4).
INT_PTR CNIFQuestReward::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFQuestRewardRuntimeClass.pParent;
}

// slot 3 (0x600950)
void* CNIFQuestReward::GetSharedDispatchMetadata()
{
    return &g_CNIFQuestRewardMessageMap;
}

// slot 43 (0x6009F0)
char CNIFQuestReward::CloseWindow()
{
    if ( m_pConfirmWnd )
        return 0;
    // (The original first reads an interface field through the inline getter 0x7787D0, unused.)
    if ( !BeginNetRequest(OPCODE_NPC_CLOSE, FALSE) )
        return 0;
    g_pCGInterface->SendNpcCloseRequest();
    SetVisible(0);
    g_pCGInterface->ToggleQuestReWnd(0);
    return 1;
}

// 0x6009D0 (inlined)
void CNIFQuestReward::ShowGoldWnd(bool bShow)
{
    m_pGoldWnd->SetVisible(bShow);
}

// 0x6009E0 (inlined)
void CNIFQuestReward::ShowItemWnd(bool bShow)
{
    m_pItemWnd->SetVisible(bShow);
}

// 0x600CF0
int CNIFQuestReward::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pTalkEdit = static_cast<CNIFEdit*>(FindChildById(CONTROL_TALK_TEXT));
    m_pTalkEdit->AddEditStyle(TALK_EDIT_STYLE);
    m_pTalkEdit->ShowScrollBar(0);
    RECT rc;
    m_pTalkEdit->GetRect(&rc);   // {x, y, cx, cy}
    m_pTalkEdit->SetWidth(rc.right);
    m_pTalkEdit->SetScrollPositionAndCaret(0);
    m_pItemWnd = static_cast<CNIFQuestReward_ItemWnd*>(FindChildById(CONTROL_ITEM_WND));
    m_pGoldWnd = static_cast<CNIFQuestReward_GoldWnd*>(FindChildById(CONTROL_GOLD_WND));
    ShowGoldWnd(false);
    ShowItemWnd(false);
    return 0;
}

// 0x6011F0
void CNIFQuestReward::SetQuestRewards(CMsgStreamBuffer* pMsg, DWORD dwRewardId, LWString strTextKey,
                                      BYTE byValueCount)
{
    RECT rc;
    g_pCGInterface->GetNpcWindow()->GetRect(&rc);
    MoveTo(rc.left, rc.top);

    m_dwRewardId = dwRewardId;
    m_pTalkEdit->SetText(g_TextStringManager.GetText(strTextKey)->c_str());
    if ( m_pTalkEdit->GetScrollMaximum() > 0 )
    {
        m_pTalkEdit->ShowScrollBar(1);
        m_pTalkEdit->SetScrollPositionAndCaret(0);
    }

    CQuestRewardData* pReward = g_GlobalDataManager.FindQuestReward(m_dwRewardId);
    if ( !pReward )
        return;
    SQuestRewardPayload* pPayload = pReward->GetRewardPayload();

    if ( !pPayload->bHasReward )
    {
        // No reward part: the frame, the title and the text grow into its place.
        const int aControls[] = { CONTROL_FRAME, CONTROL_TITLE, CONTROL_TALK_TEXT };
        for ( int i = 0; i < 3; ++i )
        {
            RECT rcControl;
            static_cast<CGWnd*>(FindChildById(aControls[i]))->GetRect(&rcControl);
            static_cast<CNIFWnd*>(FindChildById(aControls[i]))->SetExtentAlias(rcControl.right,
                                                                                rcControl.bottom + NO_REWARD_EXTRA_CY);
        }
        return;
    }

    if ( pPayload->pParams )
    {
        ShowGoldWnd(true);
        if ( byValueCount )
        {
            // The values of this talk come with the packet as {kind, value} pairs.
            SQuestRewardParams* pValues = new SQuestRewardParams();
            for ( BYTE n = byValueCount; n != 0; --n )
            {
                BYTE  byKind  = 0;
                DWORD dwValue = 0;
                pMsg->ReadBytes(&byKind, 1);
                switch ( byKind )
                {
                case VALUE_GOLD:    pMsg->ReadBytes(&dwValue, 4); pValues->dwParam0 = dwValue; break;
                case VALUE_EXP:     pMsg->ReadBytes(&dwValue, 4); pValues->dwParam1 = dwValue; break;
                case VALUE_SP_EXP:  pMsg->ReadBytes(&dwValue, 4); pValues->dwParam2 = dwValue; break;
                case VALUE_SP:      pMsg->ReadBytes(&dwValue, 4); pValues->dwParam3 = dwValue; break;
                }
                m_pGoldWnd->AddRewardValues(pValues);
            }
            // The block is freed once after the loop (the original frees it inside the loop, after the
            // first pair, and keeps writing to and reading the freed block).
            delete pValues;
        }
        else
        {
            m_pGoldWnd->AddRewardValues(pPayload->pParams);
        }
    }

    if ( pPayload->pItemList )
    {
        if ( !pPayload->pParams )
        {
            // No value part: the item part moves up into its place.
            RECT rcItems;
            m_pItemWnd->GetRect(&rcItems);
            m_pItemWnd->MoveTo(rcItems.left, rcItems.top - ITEM_WND_RAISE);
        }
        ShowItemWnd(true);
        m_pItemWnd->SetRewardList(pPayload->pItemList);
    }
}

// 0x601E40
void CNIFQuestReward::ShowConfirmation(bool bShow)
{
    CNIFWnd* pOpen = g_NInterfaceResource.GetInterface(NIF_CONFIRM);
    if ( bShow )
    {
        if ( pOpen )
            return;
        m_pConfirmWnd = NULL;
        m_pConfirmWnd = static_cast<CNIFQuestReward_ConfirmWnd*>(
            g_NInterfaceResource.LoadInterfaceFile(kConfirmFile, this, false));
        m_pConfirmWnd->SetRewards(m_pItemWnd->ValidateSelection());
        CGInterface::CenterNifWndOnScreen(m_pConfirmWnd);
    }
    else if ( pOpen )
    {
        g_NInterfaceResource.RemoveInterface(NIF_CONFIRM);
        m_pConfirmWnd = NULL;
    }
}

// 0x6020A0
void CNIFQuestReward::AcceptRewards()
{
    g_InterfaceNetSender.SendQuestRewardSelection(m_pItemWnd->ValidateSelection(), m_dwRewardId);
    ShowConfirmation(false);
    SetVisible(0);
    g_pCGInterface->ToggleQuestReWnd(0);
}

// 0x602050
void CNIFQuestReward::OnOkClicked()
{
    if ( m_pItemWnd->m_byChoiceCount > 0 )
    {
        if ( m_pItemWnd->ValidateSelection() )
            ShowConfirmation(true);
        return;
    }
    g_InterfaceNetSender.SendQuestRewardSelection(m_pItemWnd->ValidateSelection(), m_dwRewardId);
    CloseWindow();
}
