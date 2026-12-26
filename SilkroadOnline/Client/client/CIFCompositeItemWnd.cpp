#include "CIFCompositeItemWnd.h"
#include "CIFButton.h"
#include "CIFMagicStateBoard.h"
#include "SMagicSkillState.h"
#include "CIFMessageBox.h"
#include "CMessageBoxManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"                     // SItemRecord (wTypeBits)
#include "CICPlayer.h"                          // g_pLocalPlayer / g_dwLocalPlayerGID
#include "CCOSDataMgr.h"
#include "SCOSInfo.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (the current process)
#include "CProcess.h"                           // CProcess::DispatchToHandlers
#include "CPSMission.h"                         // g_pGameProcess
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFDelayGaugeBoard.h"
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC188 (registered at 0xD71A00): "CIFCompositeItemWnd", sizeof 0x7DC, base CIFMainFrame.
SGWndRuntimeClass g_CIFCompositeItemWndRuntimeClass("CIFCompositeItemWnd", CIFCompositeItemWnd::CreateObject,
                                                    CIFCompositeItemWnd::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                    sizeof(CIFCompositeItemWnd), 0);

// 0xDBC938: the CIFCompositeItemWnd message map (data; its entry is built by the dynamic initializer).
BEGIN_MSGMAP(CIFCompositeItemWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V, CIFCompositeItemWnd::OnChoiceControlClicked)        // 0x7B03E0
END_MSGMAP()

namespace
{
    const char* const s_szLayout   = "resinfo\\ifcompositeitemwnd.txt";
    const char* const s_szButton   = "interface\\system\\sys_button.ddj";

    const int   CONTROL_MAGIC_STATE_BOARD = 22;     // CGInterface panel (0x799860)
    const int   CONTROL_DELAY_GAUGE_BOARD = 40;     // CGInterface panel (0x7994D0)

    // The buttons: 150 x 25, stacked 34 pixels apart from (31, 58); each one grows the frame by 34,
    // the window by 36 and the body by 20.
    const int   CHOICE_LEFT         = 31;
    const int   CHOICE_TOP          = 58;
    const int   CHOICE_CX           = 150;
    const int   CHOICE_CY           = 25;
    const int   CHOICE_STEP         = 34;
    const int   FRAME_CY_BASE       = 15;
    const int   WINDOW_CY_BASE      = 70;
    const int   WINDOW_CY_STEP      = 36;
    const int   BODY_CY_STEP        = 20;

    // The client-side error message: 0xB04C {byte 2, WORD text id}.
    const WORD  MSG_CLIENT_ERROR    = 0xB04C;
    const WORD  ERROR_RIDING_COS    = 6238;
    const WORD  ERROR_MURDERER      = 6261;
    const WORD  ERROR_STILL_ALIVE   = 6279;
    const WORD  ERROR_ITEM_STATE    = 6281;     // the character state forbids it

    const WORD  STATE_ALIVE_BIT     = 0x0001;   // CICharactor::m_wActiveStates, state 0
    const BYTE  PK_STATE_MURDERER   = 2;        // CICharactor::m_byPkState
    const BYTE  COS_TYPE_RIDING     = 1;        // SCOSInfo::byType
    const int   MSGBOX_REVERSE_RETURN = 36;
    const BYTE  DELAY_KIND_SCROLL   = 0;
    const int   GAME_STATE_WAITING  = 2;        // CPSMission::SetState

    CIFMagicStateBoard* MagicStateBoard()
    {
        return static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true));
    }

    // Post the client error message wTextId (0xB04C) to the current process's handlers.
    void PostClientError(WORD wTextId)
    {
        CMsgStreamBuffer msg(MSG_CLIENT_ERROR);
        msg.BeginWrite();
        BYTE byType = 2;
        msg.WriteBytes(&byType, 1);
        msg.WriteBytes(&wTextId, 2);
        msg.BeginRead();
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    // The item TypeID tests (SObjectDefinition::wTypeBits: not bionic, TID1 3, TID2 3, then TID3 /
    // TID4).
    bool IsItemTid(WORD wTypeBits, BYTE byTid3, BYTE byTid4)
    {
        return !(wTypeBits & 2) && ((wTypeBits >> 2) & 7) == 3 && ((wTypeBits >> 5) & 3) == 3
            && ((wTypeBits >> 7) & 0xF) == byTid3 && ((wTypeBits >> 11) & 0x1F) == byTid4;
    }
    // 0x78E870 (inline): the teleport scroll that picks its destination (3/3/3/3).
    bool IsTeleportScroll(WORD wTypeBits) { return IsItemTid(wTypeBits, 3, 3); }
    // 0x7AF6B0 (inline): the return scroll (3/3/3/1).
    bool IsReturnScroll(WORD wTypeBits)   { return IsItemTid(wTypeBits, 3, 1); }
    // The resurrection scroll (3/3/13/6), refused while alive.
    bool IsResurrectionScroll(WORD wTypeBits) { return IsItemTid(wTypeBits, 13, 6); }

    // The character may use a return scroll; otherwise the reason is posted.
    bool CanUseReturnScroll()
    {
        if ( !(g_pLocalPlayer->m_wActiveStates & STATE_ALIVE_BIT) )
        {
            PostClientError(ERROR_ITEM_STATE);
            return false;
        }
        CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
        SCOSInfo* pCos = pCosMgr->FindCos(pCosMgr->m_dwCurrentCosId);
        if ( pCos && pCos->byType == COS_TYPE_RIDING )
        {
            PostClientError(ERROR_RIDING_COS);
            return false;
        }
        if ( g_pLocalPlayer->m_byPkState == PK_STATE_MURDERER )
        {
            PostClientError(ERROR_MURDERER);
            return false;
        }
        return true;
    }
}

// 0x7B0600
CIFCompositeItemWnd::CIFCompositeItemWnd()   // : CIFMainFrame() (0x816F20)
    : m_ppChoices(NULL)
    , m_pBody(NULL)
    , m_pFrame(NULL)
    , m_byChoiceCount(0)
    , m_dwCategory(0)
{
}

// 0x7B0520 (scalar deleting 0x7B06A0): the button table (CRT free in the original), the set, then
// ~CIFMainFrame (0x816F60).
CIFCompositeItemWnd::~CIFCompositeItemWnd()
{
    delete[] m_ppChoices;
    m_ppChoices = NULL;
}

// 0x7B06C0
CIFCompositeItemWnd* CIFCompositeItemWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCompositeItemWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCompositeItemWnd();
}

// 0x7AF630
void CIFCompositeItemWnd::DestroyObject(CIFCompositeItemWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCompositeItemWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B05D0)
void* CIFCompositeItemWnd::GetClassMetadataAddress()
{
    return &g_CIFCompositeItemWndRuntimeClass;
}

// slot 1 (0x7B05F0): the dword at record+0x0C (0xEEC194).
INT_PTR CIFCompositeItemWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCompositeItemWndRuntimeClass.pParent;
}

// slot 3 (0x7AF650)
void* CIFCompositeItemWnd::GetSharedDispatchMetadata()
{
    return &g_CIFCompositeItemWndMessageMap;
}

// slot 10 (0x7AF730)
char CIFCompositeItemWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_ppChoices = new CIFButton*[MagicStateBoard()->GetSkillStateMap()->size() + 1];
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pFrame = m_resource.FindValueByKey(CONTROL_FRAME, true);
    m_pBody = m_resource.FindValueByKey(CONTROL_BODY, true);
    m_dwCategory = 0;
    return 1;
}

// slot 43 (0x7AF660)
char CIFCompositeItemWnd::CloseWindow()
{
    CIFMainFrame::CloseWindow();
    g_pCGInterface->ToggleCompositeItemWnd(0, 0);
    return 0;
}

// 0x7AF830
void CIFCompositeItemWnd::PopulateCompositeChoices(DWORD dwCategory)
{
    m_dwCategory = dwCategory;
    RECT rcWindow;   // {x, y, cx, cy}; also the buttons' creation rect
    GetRect(&rcWindow);
    const int x = rcWindow.left + CHOICE_LEFT;
    int y = rcWindow.top + CHOICE_TOP;
    SIZE sizeBody, sizeFrame, sizeWindow;
    m_pBody->GetSize(&sizeBody);
    m_pFrame->GetSize(&sizeFrame);
    GetSize(&sizeWindow);

    CIFMagicStateBoard::SkillStateMap* pStates = MagicStateBoard()->GetSkillStateMap();
    for ( CIFMagicStateBoard::SkillStateMap::iterator it = pStates->begin(); it != pStates->end(); ++it )
    {
        if ( it->second->dwValue == m_dwCategory )
            ++m_byChoiceCount;
    }

    // The buttons (the states and the cancel button); the window grows with them.
    sizeFrame.cy = FRAME_CY_BASE;
    sizeWindow.cy = WINDOW_CY_BASE;
    sizeBody.cy = 0;
    for ( int i = 0; i < m_byChoiceCount + 1; ++i )
    {
        CIFButton* pButton = static_cast<CIFButton*>(
            CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rcWindow, CONTROL_CHOICE_FIRST + i, 0));
        m_ppChoices[i] = pButton;
        pButton->SetPrimaryTextureName(LString(s_szButton), 0, 0);
        pButton->SetExtentAlias(CHOICE_CX, CHOICE_CY);
        pButton->MoveToAlias(x, y);
        pButton->SetVisible(1);
        sizeFrame.cy += CHOICE_STEP;
        sizeWindow.cy += WINDOW_CY_STEP;
        sizeBody.cy += BODY_CY_STEP;
        y += CHOICE_STEP;
    }

    int nButton = 0;
    for ( CIFMagicStateBoard::SkillStateMap::iterator it = pStates->begin(); it != pStates->end(); ++it )
    {
        const SMagicSkillState* pState = it->second;
        if ( pState->dwValue != m_dwCategory )
            continue;
        const SItemRecord* pItem = g_GlobalDataManager.GetItemData(pState->dwKey);
        wchar_t szText[128];
        swprintf_s(szText, 128, L"%s(%d)", g_TextStringManager.GetText(pItem->strNameStrID)->c_str(), pState->byCount);
        m_ppChoices[nButton]->SetText(szText);
        if ( !pState->byCount )
            m_ppChoices[nButton]->SetEnabled(false);
        ++nButton;
    }
    m_ppChoices[nButton]->SetText(g_TextStringManager.GetText(L"UIIT_CTL_CANCEL")->c_str());
    m_pBody->SetExtentAlias(sizeBody.cx, sizeBody.cy);
    m_pFrame->SetExtentAlias(sizeFrame.cx, sizeFrame.cy);
    SetExtentAlias(sizeWindow.cx, sizeWindow.cy);
}

// 0x7AFBF0
void CIFCompositeItemWnd::OnCompositeChoiceClicked(int /*nChoice*/)
{
    // The original matches the sender against every button again (nChoice is not read).
    const int nSenderId = CGWnd::GetMessageSenderId();
    CIFMagicStateBoard::SkillStateMap* pStates = MagicStateBoard()->GetSkillStateMap();
    for ( int nButton = 0; nButton < m_byChoiceCount + 1; ++nButton )
    {
        if ( (int)m_ppChoices[nButton]->GetWindowId() != nSenderId )
            continue;
        int nMatch = 0;
        for ( CIFMagicStateBoard::SkillStateMap::iterator it = pStates->begin(); it != pStates->end(); ++it )
        {
            SMagicSkillState* pState = it->second;
            if ( pState->dwValue != m_dwCategory )
                continue;
            if ( nButton != nMatch++ )
                continue;
            if ( !pState->byCount )
                return;
            const WORD wTypeBits = g_GlobalDataManager.GetItemData(pState->dwKey)->wTypeBits;
            if ( IsTeleportScroll(wTypeBits) )
            {
                // The destination is chosen in the reverse-return box.
                if ( !CanUseReturnScroll() )
                    return;
                CIFMessageBox* pBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
                    g_pCGInterface, MSGBOX_REVERSE_RETURN, 2, g_dwLocalPlayerGID, LWString(L""));
                if ( pBox )
                {
                    pBox->SetParam("1", pState->dwValue);
                    pBox->SetParam("2", pState->dwKey);
                }
                CloseWindow();
                return;
            }
            if ( IsReturnScroll(wTypeBits) && !CanUseReturnScroll() )
                return;
            if ( IsResurrectionScroll(wTypeBits) && (g_pLocalPlayer->m_wActiveStates & STATE_ALIVE_BIT) )
            {
                PostClientError(ERROR_STILL_ALIVE);
                return;
            }
            CloseWindow();
            g_InterfaceNetSender.SendReverseReturn(pState->dwValue, pState->dwKey, 0);
        }
        if ( nButton == m_byChoiceCount )   // the cancel button
            CloseWindow();
    }
}

// 0x7B03E0
void CIFCompositeItemWnd::OnChoiceControlClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    for ( int nButton = 0; nButton < m_byChoiceCount + 1; ++nButton )
    {
        if ( (int)m_ppChoices[nButton]->GetWindowId() == nSenderId )
        {
            OnCompositeChoiceClicked(nButton);
            return;
        }
    }
}

// 0x7B0440
void CIFCompositeItemWnd::StartDelayForItem(DWORD dwItemId)
{
    CIFMagicStateBoard::SkillStateMap* pStates = MagicStateBoard()->GetSkillStateMap();
    CIFMagicStateBoard::SkillStateMap::iterator it = pStates->find(dwItemId);
    if ( it == pStates->end() || it->second->dwKey != dwItemId )
        return;
    const WORD wTypeBits = g_GlobalDataManager.GetItemData(it->second->dwKey)->wTypeBits;
    if ( !IsReturnScroll(wTypeBits) && !IsTeleportScroll(wTypeBits) )
        return;
    static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true))->AddDelay(DELAY_KIND_SCROLL, it->second->dwKey, 0, 0);
    g_pGameProcess->SetState(GAME_STATE_WAITING);   // inlined 0x84AB10
}
