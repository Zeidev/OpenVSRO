#include "NavMesh_new/RegionManagerBody.h"         // g_pRegionManager (winsock2.h before windows.h)
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIF_NPCTalk.h"
#include "CNIFBattleArenaRuleWnd.h"
#include "CNIFBattleArenaGuildWnd.h"
#include "CIF_NPCWindow.h"
#include "SNPCTalkOption.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "CIFMessageBox.h"                   // g_CIFMessageBoxRuntimeClass
#include "CIFInventory.h"
#include "GachaInventory.h"                  // HasGachaCoinInInventory (0x745AB0)
#include "CIFStorageRoom.h"
#include "CGInterface.h"                     // g_pCGInterface
#include "CMessageBoxManager.h"
#include "CICPlayer.h"                       // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CICharactor.h"
#include "CITeleportGate.h"                  // g_CITeleportGateRuntimeClass
#include "CICNPC.h"                          // g_CICNPCRuntimeClass
#include "CCharacterDependentData.h"         // g_charDependentData
#include "CGlobalDataManager.h"              // g_GlobalDataManager
#include "CTextStringManager.h"              // g_TextStringManager
#include "CNInterfaceResource.h"             // g_NInterfaceResource
#include "CNIFWnd.h"
#include "CGame.h"                           // BeginNetRequest / SendNetMessage, CGame::m_pStringCheck
#include "CGFXMainFrame.h"                   // g_pMainFrame
#include "MsgStreamBuffer.h"                 // CMsgStreamBuffer
#include "CInterfaceNetSender.h"         // g_InterfaceNetSender
#include "Landscape/MapEngine/SWorld.h"      // g_World.m_pDungeon: the current dungeon object
#include "CDungeonObj.h"                    // IDungeonObj / CRTDunBlock
#include "SNavCellView.h"
#include "CPSMission.h"                      // g_pGameProcess
#include "SGuildRecord.h"
#include "SGuildInfo.h"
#include "SAllianceGuild.h"
#include "SGuildVote.h"
#include "STrainingCampInfo.h"
#include "SSiegeBlessBuff.h"
#include "SSiegeFortressRecord.h"
#include "SSiegeFortressReward.h"
#include "SSiegeItemForgeRecord.h"
#include "StringConvert.h"                   // MultiToLWString / WideToLString
#include "CQuestData.h"
#include "TeleportLink.h"
#include "Data/TeleportData.h"
#include "Data/NPCChatData.h"           // SNPCChatRecord (GetMessageTipData)
#include "Data/CTeleportBuilding.h"
#include "Data/CItemData.h"
#include "Data/CSkillData.h"
#include "Data/GameWorldData.h"
#include "Data/CRefShopGroupData.h"
#include "Data/CRefShopdata.h"
#include "Data/CRefShopTabGroupData.h"
#include "Data/SObjectDefinition.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                          // BSAssertDialog, BSDebugOutput
#include "EngineCommon/MemPoolManager.h"            // MemCacheAlloc / MemCacheFree
#include <stdio.h>                                  // swprintf_s
#include <stdlib.h>                                 // free
#include <wchar.h>                                  // wcslen
#include <new>                                      // placement new

// --- runtime-class record ---
// 0x00EEB19C (registered at 0xD6E5B0): "CIF_NPCTalk", sizeof 0x8E8, base CIFFrame.
SGWndRuntimeClass g_CIF_NPCTalkRuntimeClass("CIF_NPCTalk", CIF_NPCTalk::CreateObject,
                                            CIF_NPCTalk::DestroyObject, &g_CIFFrameRuntimeClass,
                                            sizeof(CIF_NPCTalk), 0);

// 0xDAC85C: the CIF_NPCTalk message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIF_NPCTalk, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806D, 10, 10, MSGSIG_V_MESSAGE_HWND, CIF_NPCTalk::OnTalkListSelected)    // 0x703F10
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIF_NPCTalk::OnInputMsgBoxResult)    // 0x6FA250
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIF_NPCTalk::OnSimpleMsgBoxResult)   // 0x6F79C0
END_MSGMAP()

// 0x00EEB198: the fortress of the last fortress option (HandleFortressOption).
DWORD g_dwNpcTalkFortressId = 0;
// 0x00EE75D0: AddFlagWarOption: 1 when the join line was offered, 0 for the cancel line.
DWORD g_dwFlagWarJoinOffered = 0;

// --- unported callees ---
class CIFMainPopup;
class CStringCheck;
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters
#include "WStringFormat.h"               // FormatWString (0x653A20)
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
#include "CIFFortressMap.h"

namespace
{
    const char* const s_szLayout     = "resinfo\\if_npctalk.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IF_NPCTalk.cpp";

    // The line colours.
    const DWORD COLOR_WHITE      = 0xFFFFFFFF;
    const DWORD COLOR_OPTION     = 0xFFEFDAA4;   // a selectable line
    const DWORD COLOR_HOVER      = 0xFFFF8A00;   // its hover / selected colour
    const DWORD COLOR_DISABLED   = 0xFFFF4A4A;   // a line the player may not use (red)
    const DWORD COLOR_GREY       = 0xFF969696;   // a closed tomb gate
    const DWORD COLOR_INFO       = 0xFFD6FF7E;   // the information lines (tax, gate users)
    const DWORD COLOR_QUEST_LOW  = 0xFF65AFA2;   // a quest 10 levels or more below the player
    const DWORD COLOR_SYSTEM_MSG = 0xFFDBC99B;   // CGInterface::ShowSystemMessage

    // The request opcodes sent from the panel.
    const WORD OPCODE_NPC_SELECT      = 0x7046;   // {npc, function}
    const WORD OPCODE_STORAGE_OPEN    = 0x703C;   // {npc, 0}
    const WORD OPCODE_SCRIPT_ANSWER   = 0x30D4;   // {answer}
    const WORD OPCODE_RUNTIME_TELEPORT= 0x705A;   // {npc, 3, value}
    const WORD OPCODE_GACHA_OPERATOR  = 0x7119;   // {npc}
    const WORD OPCODE_SOLDIER_ABILITY = 0x7259;   // {npc, ability bit}
    const WORD OPCODE_FLAG_WAR_JOIN   = 0x74B2;   // {}
    const WORD OPCODE_ARENA_CANCEL    = 0x74D3;   // {2}

    // The kinds of the 0x7046 request (the NPC function the player opens).
    const BYTE SELECT_SHOP            = 1;
    const BYTE SELECT_TALK            = 2;
    const BYTE SELECT_STORAGE         = 3;
    const BYTE SELECT_WITHDRAW_SKILL  = 10;
    const BYTE SELECT_SPECIAL_SHOP    = 12;
    const BYTE SELECT_GUILD_STORAGE   = 15;
    const BYTE SELECT_GACHA_MACHINE   = 17;
    const BYTE SELECT_MAGIC_OPTION    = 32;
    const BYTE SELECT_OPEN_MARKET     = 35;

    // The simple message box types (CreateSimpleMsgBoxByType, "simple_msgbox_type").
    const BYTE BOX_MASTER_LEAVE        = 1;
    const BYTE BOX_MASTER_RELEASE      = 2;
    const BYTE BOX_GUILD_WAR_COMPENSATION = 3;
    const BYTE BOX_JOB_JOIN            = 4;
    const BYTE BOX_JOB_WITHDRAW        = 5;
    const BYTE BOX_TRAINING_CAMP_OPEN  = 6;
    const BYTE BOX_COUPON              = 7;
    const BYTE BOX_EMPLOY_BATTLEAIDE   = 8;
    const BYTE BOX_EMPLOY_SMITH        = 9;
    const BYTE BOX_EMPLOY_TRAINER      = 10;
    const BYTE BOX_BLESS_BUFF          = 11;
    const BYTE BOX_DUNGEON_CREATE      = 12;

    // The interface request types of the fortress options (m_request.byType).
    const BYTE UIEVENT_TAX_MANAGEMENT  = 0;
    const BYTE UIEVENT_NPC_EMPLOY      = 3;
    const BYTE UIEVENT_EMPLOY          = 4;
    const BYTE UIEVENT_SERVICE         = 5;
    const BYTE UIEVENT_WAR_APPLY       = 6;
    const BYTE UIEVENT_SMITH_PRODUCT   = 13;
    const BYTE UIEVENT_TRAINING        = 17;
    const BYTE UIEVENT_STRUCTURE       = 21;
    const BYTE UIEVENT_BATTLEAIDE      = 24;
    const BYTE UIEVENT_GUILD_INTRODUCE = 25;
    const BYTE UIEVENT_GP_HISTORY      = 27;
    const BYTE UIEVENT_BLESS_BUFF      = 28;
    const BYTE UIEVENT_DUNGEON         = 29;
    const BYTE UIEVENT_DUNGEON_CREATE  = 30;
    const BYTE UIEVENT_DUNGEON_ENTER   = 31;
    const BYTE UIEVENT_DUNGEON_EXIT    = 32;

    const int  TRAINING_CAMP_OPEN_GOLD = 100000;
    const int  EMPLOY_FEE_GOLD         = 30000;
    const int  EMPLOY_FEE_DAYS         = 3000;
    const int  WND_GUILD_LEVEL_UP_49   = 49;
    const int  NIF_ARENA_GUILD_USER    = 160;
    const int  WND_STORAGE             = 19;      // CIFStorageRoom
    const DWORD AREA_DEFAULT           = 0x10001;   // CICPlayer::m_dwAreaId outside every special area

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // The inventory through the main popup.
    CIFInventory* MainInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // A request {dwNpcId, byKind} (the NPC function the player opens).
    void SendNpcRequest(WORD wOpcode, DWORD dwNpcId, BYTE byKind)
    {
        if ( !BeginNetRequest(wOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(wOpcode);
        msg.BeginWrite();
        msg << dwNpcId;
        msg << byKind;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
}

// 0x703DD0
CIF_NPCTalk::CIF_NPCTalk()   // : CIFFrame() (0x8151E0)
    : m_pTalkList(NULL),
      m_pScroll(NULL),
      m_pSimpleMsgBox(NULL),
      m_dwSimpleMsgBoxId(0),
      m_dw7D0(0),
      m_bRequestSent(0),
      m_bAppendEndLine(0),
      m_wGateUsersHunterSide(0),
      m_wGateUsersThiefSide(0),
      m_byShrineEntranceCurrent(0),
      m_byShrineEntranceNext(0)
{
    // m_request: SUIEventInfo() (0x565EC0). The set is emptied once more and the text cleared again
    // by the original constructor (both already empty). m_dw7CC is left as it is.
}

// 0x701FB0 (scalar deleting 0x703EF0, CTextBoard thunk): the request block, the text and the set
// (compiler-emitted member destruction); then ~CIFFrame (0x815210).
CIF_NPCTalk::~CIF_NPCTalk()
{
}

// 0x703F20
CIF_NPCTalk* CIF_NPCTalk::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIF_NPCTalk));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIF_NPCTalk();
}

// 0x6F7280
void CIF_NPCTalk::DestroyObject(CIF_NPCTalk* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIF_NPCTalk();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x702090)
void* CIF_NPCTalk::GetClassMetadataAddress()
{
    return &g_CIF_NPCTalkRuntimeClass;
}

// slot 1 (0x7020B0): the dword at record+0x0C (0xEEB1A8).
INT_PTR CIF_NPCTalk::GetClassMetadataValue()
{
    return (INT_PTR)g_CIF_NPCTalkRuntimeClass.pParent;
}

// slot 3 (0x6F7330)
void* CIF_NPCTalk::GetSharedDispatchMetadata()
{
    return &g_CIF_NPCTalkMessageMap;
}

// slot 10 (0x6FA110)
char CIF_NPCTalk::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.FindValueByKey(CONTROL_11, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_12, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_12, true)->FontTexture().SetMaskSlot(5, 3);
    m_pTalkList = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TALK_LIST, true));
    m_pScroll   = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScroll->Initialize(320, 0, 0, 1);
    m_pTalkList->SetRowHeight(18);
    m_pTalkList->m_nMaxItems       = 100;
    m_pTalkList->m_nMaxVisibleRows = 19;
    m_pTalkList->SetTrackHover(1);
    m_pTalkList->SetTextFlag(1);
    m_pTalkList->SetScrollBar(m_pScroll);
    return 1;
}

// slot 19 (0x6F7340)
void CIF_NPCTalk::OnWndMessage(const MSG* /*pMsg*/)
{
}

// slot 36 (0x6F7350)
int CIF_NPCTalk::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScroll->ScrollBy(0);
    return 1;
}

CIF_NPCWindow* CIF_NPCTalk::GetNpcWindow() const
{
    return static_cast<CIF_NPCWindow*>(GetParent());
}

// 0x6F73C0 (inlined)
SNPCTalkOption* CIF_NPCTalk::GetSelectedOption()
{
    SIFListItem* pItem = m_pTalkList->GetSelectedItem();
    return pItem ? reinterpret_cast<SNPCTalkOption*>(pItem->dwData) : NULL;
}

// 0x5B9180
BOOL CIF_NPCTalk::HasFunction(BYTE byFunction)
{
    return m_setNpcFunctions.find(byFunction) != m_setNpcFunctions.end();
}

// 0x703D70
void CIF_NPCTalk::SetRequest(SUIEventInfo info)
{
    m_request = info;   // operator= 0x644790
}

// 0x6F7470
void CIF_NPCTalk::OpenFortressMap()
{
    g_pCGInterface->ToggleFortressMapWnd(1);
    static_cast<CIFFortressMap*>(g_pCGInterface->GetWnd301())->OnFortressInfoReceived(&m_request);
}

// --- the simple message boxes ---------------------------------------------------------------------

// 0x6F73D0
void CIF_NPCTalk::CloseSimpleMsgBox()
{
    if ( m_dwSimpleMsgBoxId )
    {
        if ( g_pCGInterface->GetSimpleMsgBox(m_dwSimpleMsgBoxId) != m_pSimpleMsgBox
             && !BSAssertDialog(2946, s_szSourceFile, "pSimpleMsgBox == m_pMsgBox") )
            __debugbreak();
        g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxId);
        m_dwSimpleMsgBoxId = 0;
        m_pSimpleMsgBox = NULL;
    }
    else if ( m_pSimpleMsgBox )
    {
        // The input box this panel created itself.
        CGWnd::ScheduleWindowDelete(m_pSimpleMsgBox);
        m_pSimpleMsgBox = NULL;
    }
}

// 0x6F77C0
void CIF_NPCTalk::OpenInputMsgBox(BYTE byInputType)
{
    if ( m_pSimpleMsgBox )
        CloseSimpleMsgBox();
    RECT rcBox = { 0, 0, 280, 144 };
    m_pSimpleMsgBox = static_cast<CIFMessageBox*>(CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, 100, 0));
    m_pSimpleMsgBox->SwitchBoxType(CIFMessageBox::LAYOUT_INSERT_MSG);
    if ( byInputType == CIFMessageBox::INPUTBOX_GUILD_NAME )
        m_pSimpleMsgBox->SetInputBoxLayout(CIFMessageBox::INPUTBOX_GUILD_NAME);
    else if ( byInputType == CIFMessageBox::INPUTBOX_MENTOR_ID )
        m_pSimpleMsgBox->SetInputBoxLayout(CIFMessageBox::INPUTBOX_MENTOR_ID);
    m_pSimpleMsgBox->SetVisible(1);
    m_pSimpleMsgBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pSimpleMsgBox, 0);
}

// 0x6F8CB0
CIFMessageBox* CIF_NPCTalk::CreateSimpleMsgBoxByType(BYTE byType)
{
    LWString strText;
    if ( m_pSimpleMsgBox )
        CloseSimpleMsgBox();

    const LWString strTitle(L"UIIT_STT_CONFIRM_BOX");
    switch ( byType )
    {
    case BOX_MASTER_LEAVE:
    case BOX_GUILD_WAR_COMPENSATION:
        // The texts are added by the caller.
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, LWString(L""), strTitle, 1, NULL);
        break;
    case BOX_MASTER_RELEASE:
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, *g_TextStringManager.GetText(L"UIIT_MSG_MRELEASE_CONFIRM"),
                                                             strTitle, 1, NULL);
        break;
    case BOX_JOB_JOIN:
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, *g_TextStringManager.GetText(L"UIIT_STT_JOBGUILD_JOIN_WINDOW"),
                                                             strTitle, 1, NULL);
        break;
    case BOX_JOB_WITHDRAW:
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, *g_TextStringManager.GetText(L"UIIT_STT_JOBGUILD_WITHD_WINDOW"),
                                                             strTitle, 1, NULL);
        break;
    case BOX_TRAINING_CAMP_OPEN:
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, *g_TextStringManager.GetText(L"UIIT_MSG_TC_TRAININGCAMP_OPEN"),
                                                             strTitle, 1, NULL);
        break;
    case BOX_COUPON:
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, *g_TextStringManager.GetText(L"UIIT_STT_COUPON_IMPOSSIBLE_INPUT"),
                                                             strTitle, 1, NULL);
        break;
    case BOX_EMPLOY_BATTLEAIDE:
    case BOX_EMPLOY_SMITH:
    case BOX_EMPLOY_TRAINER:
    {
        // "Employ <NPC>?" with the name of the fortress NPC.
        const wchar_t* pszNpcName =
            byType == BOX_EMPLOY_BATTLEAIDE ? Text(L"SN_FORTRESS_MANAGER_NPC_NAME_BATTLEAID")
          : byType == BOX_EMPLOY_SMITH      ? Text(L"SN_FORTRESS_MANAGER_NPC_NAME_SMITH")
          :                                   Text(L"SN_FORTRESS_MANAGER_NPC_NAME_TRAINER");
        LWString strFormatted;
        FormatWString(&strFormatted, Text(L"UIIT_MSG_FORT_MANAGER_EMPLOY_WINDOW"), pszNpcName);
        strText.assign(strFormatted, 0, LWString::npos);
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, strTitle, 1, NULL);
        m_pSimpleMsgBox->SetTextBoxLayout(0, 1);
        break;
    }
    case BOX_BLESS_BUFF:
    case BOX_DUNGEON_CREATE:
        // The text is added by the caller.
        strText.assign(L"");
        m_pSimpleMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, strTitle, 1, NULL);
        m_pSimpleMsgBox->SetTextBoxLayout(0, 1);
        break;
    default:
        break;
    }

    if ( m_pSimpleMsgBox )
    {
        m_pSimpleMsgBox->SetParam("simple_msgbox_type", byType);
        m_dwSimpleMsgBoxId = m_pSimpleMsgBox->m_dwPayloadWndId;
    }
    return m_pSimpleMsgBox;
}

// 0x6F79C0 (message 0x8077)
int CIF_NPCTalk::OnSimpleMsgBoxResult(DWORD dwBoxId, int nResult)
{
    if ( dwBoxId != m_dwSimpleMsgBoxId
         && !BSAssertDialog(3055, s_szSourceFile, "wParam == m_dwSimpleMsgBoxID") )
        __debugbreak();
    if ( g_pCGInterface->GetSimpleMsgBox(dwBoxId) != m_pSimpleMsgBox
         && !BSAssertDialog(3057, s_szSourceFile, "pMsgBox == m_pMsgBox") )
        __debugbreak();

    if ( nResult == 1 )
    {
        const DWORD dwType  = (DWORD)m_pSimpleMsgBox->GetParam("simple_msgbox_type");
        const DWORD dwNpcId = GetNpcWindow()->GetNpcUniqueId();
        switch ( dwType )
        {
        case BOX_MASTER_LEAVE:
            g_InterfaceNetSender.SendGuildMasterRelease(dwNpcId, (DWORD)m_pSimpleMsgBox->GetParam("guild_master_id"));
            break;
        case BOX_MASTER_RELEASE:
            g_InterfaceNetSender.SendGuildMasterLeave(dwNpcId);
            break;
        case BOX_GUILD_WAR_COMPENSATION:
            g_InterfaceNetSender.SendGuildWarCompensationAccept(dwNpcId);
            break;
        case BOX_JOB_JOIN:
            g_InterfaceNetSender.SendJobJoin(dwNpcId, (BYTE)m_pSimpleMsgBox->GetParam("tri_job_type"));
            break;
        case BOX_JOB_WITHDRAW:
            g_InterfaceNetSender.SendJobWithdraw(dwNpcId);
            break;
        case BOX_TRAINING_CAMP_OPEN:
            if ( MainInventory()->m_n64Gold >= TRAINING_CAMP_OPEN_GOLD )
                g_InterfaceNetSender.SendTrainingCampOpen(dwNpcId);
            else
                g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_TC_ERROR_OPEN_GOLD"));
            break;
        case BOX_EMPLOY_BATTLEAIDE:
        case BOX_EMPLOY_SMITH:
        case BOX_EMPLOY_TRAINER:
        case BOX_BLESS_BUFF:
        case BOX_DUNGEON_CREATE:
            // The request block the fortress option prepared.
            g_InterfaceNetSender.SendUIEvent(&m_request);
            break;
        default:
            break;
        }
    }
    CloseSimpleMsgBox();
    return 1;
}

// 0x6FA250 (message 0x8075)
int CIF_NPCTalk::OnInputMsgBoxResult(CIFMessageBox* pBox, int nResult)
{
    if ( pBox->m_byLayout == CIFMessageBox::LAYOUT_INSERT_MSG && pBox->m_byInputBoxType == CIFMessageBox::INPUTBOX_GUILD_NAME )
        return OnGuildNameEntered(pBox, nResult);
    CloseSimpleMsgBox();
    return 1;
}

// 0x6F91B0
int CIF_NPCTalk::OnGuildNameEntered(CIFMessageBox* pBox, int nResult)
{
    if ( nResult == 1 )
    {
        // The "string" parameter holds the address of the typed name.
        const LWString strName(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
        const int nLength = (int)WideToLString(strName).size();
        if ( nLength < 2 || nLength > 12 )
        {
            g_pCGInterface->ShowSystemMessage(16, 19480, COLOR_SYSTEM_MSG, 0, 1);
            return 0;   // the box stays open
        }
        CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
        if ( pFilter->IsAllowedGuildName(strName) )
            g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(reinterpret_cast<CGWnd*>(g_pCGInterface),
                                                                     CIFMessageBox::MSGBOX_GUILD_NAME_CONFIRM, 0,
                                                                     g_dwLocalPlayerGID, strName);
        else
            g_pCGInterface->ShowSystemMessage(16, 19481, COLOR_SYSTEM_MSG, 0, 1);
    }
    CloseSimpleMsgBox();
    return 1;
}

// 0x6F9370
void CIF_NPCTalk::ShowGuildMasterLeaveConfirmation(DWORD dwMasterId, LWString strName)
{
    if ( g_charDependentData.IsGuildMaster(strName) )
    {
        CloseSimpleMsgBox();
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_MLEAVEERR_USERNOTEXIST"));
        return;
    }
    if ( CIFMessageBox* pBox = CreateSimpleMsgBoxByType(BOX_MASTER_LEAVE) )
    {
        wchar_t szName[128];
        swprintf_s(szName, 128, L"[%s]", strName.c_str());
        pBox->SetMessageText(LWString(szName), COLOR_OPTION, 1);
        pBox->SetMessageText(*g_TextStringManager.GetText(L"UIIT_MSG_MLEAVE_CONFIRM"), COLOR_WHITE, 1);
        pBox->SetParam("guild_master_id", dwMasterId);
    }
}

// 0x6F9510
void CIF_NPCTalk::ShowGuildWarCompensation(int nGold)
{
    CIFMessageBox* pBox = CreateSimpleMsgBoxByType(BOX_GUILD_WAR_COMPENSATION);
    if ( !pBox )
        return;
    wchar_t szText[512];
    swprintf_s(szText, 512, Text(L"UIIT_CTL_GUILDWAR_COMPENSATION_01"), nGold);
    pBox->SetMessageText(LWString(szText), COLOR_WHITE, 1);
    pBox->SetMessageText(LWString(Text(L"UIIT_CTL_GUILDWAR_COMPENSATION_02")), COLOR_WHITE, 1);
}

// --- the text list --------------------------------------------------------------------------------

// 0x6FAA70
void CIF_NPCTalk::ClearRowOption(SNPCTalkOption* pOption)
{
    LList<SIFListItem>::Type* pItems = m_pTalkList->GetItems();
    for ( LList<SIFListItem>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it )
    {
        if ( it->dwData == (DWORD_PTR)pOption )
            it->dwData = 0;
    }
}

// 0x6FABC0
void CIF_NPCTalk::ClearTalkLines()
{
    LList<SIFListItem>::Type* pItems = m_pTalkList->GetItems();
    for ( LList<SIFListItem>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it )
    {
        if ( SNPCTalkOption* pOption = reinterpret_cast<SNPCTalkOption*>(it->dwData) )
        {
            // Allocated with operator new, which is malloc in this CRT.
            free(pOption);
            it->dwData = 0;
            ClearRowOption(pOption);   // the other rows of the wrapped line
        }
    }
    m_pTalkList->DeleteAllItems();
}

// 0x6FB530
void CIF_NPCTalk::SetDialogText(const LWString& strText)
{
    const LWString strBlank(L"  ");
    ClearTalkLines();
    m_pTalkList->m_nMaxItems = 1024;
    m_strDialogText.assign(strText, 0, LWString::npos);
    m_pTalkList->AddTextW(m_strDialogText, 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
    m_pTalkList->AddTextW(strBlank, 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
}

// 0x6F7FC0
void CIF_NPCTalk::AddScriptAnswer(int* pIndex, BYTE byValue, LWString strText, DWORD dwColor)
{
    SNPCTalkOption* pOption = new SNPCTalkOption;
    pOption->dwValue = byValue;
    pOption->dwKind  = 0;
    pOption->dwType  = OPTION_SCRIPT_ANSWER;
    ++*pIndex;
    m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, dwColor, COLOR_HOVER, COLOR_HOVER, 0, 1);
}

// 0x6F8080
void CIF_NPCTalk::AddScriptEnd(int* pIndex, LWString strText, DWORD dwColor)
{
    SNPCTalkOption* pOption = new SNPCTalkOption;
    pOption->dwType = OPTION_END_TALK;
    ++*pIndex;
    m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, dwColor, COLOR_HOVER, COLOR_HOVER, 0, 1);
}

// 0x6F84D0
DWORD CIF_NPCTalk::GetQuestColor(LWString strCodeName)
{
    CQuestData* pQuest = g_GlobalDataManager.FindQuestByCodeName(LWString(strCodeName));
    if ( !pQuest )
        return COLOR_OPTION;
    // CQuestData::GetData (0x97E460) +0x20: the quest level (m_byType).
    const int nLevelDiff = (int)g_pLocalPlayer->m_byLevel - (int)pQuest->m_byType;
    if ( nLevelDiff >= 10 )
        return COLOR_QUEST_LOW;
    return nLevelDiff < 0 ? COLOR_DISABLED : COLOR_OPTION;
}

// 0x6FC1C0
void CIF_NPCTalk::SetupTalkMenu(const LWString* pTextKey, BYTE byKind, LList<LWString>::Type* pQuests,
                                const LWString* pItemCodeName, int /*nUnused*/)
{
    m_bRequestSent = 0;
    int nIndex = 1;
    LWString strText;
    if ( byKind == 5 )
    {
        // The text names the item *pItemCodeName.
        CItemData* pItem = g_GlobalDataManager.FindItemDataByWideName(pItemCodeName->c_str());
        const LWString* pItemName = g_TextStringManager.GetText(pItem->GetRecord()->strNameStrID);
        LWString strFormatted;
        FormatWString(&strFormatted, g_TextStringManager.GetText(*pTextKey)->c_str(), pItemName->c_str());
        strText.assign(strFormatted, 0, LWString::npos);
    }
    else
    {
        strText.assign(*g_TextStringManager.GetText(*pTextKey), 0, LWString::npos);
    }
    SetDialogText(strText);

    wchar_t szLine[2048];
    switch ( byKind )
    {
    case 1:
        swprintf_s(szLine, 2048, L"%d. %s", 1, Text(L"UIIT_STT_CONFIRM"));
        AddScriptAnswer(&nIndex, 1, LWString(szLine), COLOR_OPTION);
        break;
    case 2:
        // "(the next message has to change)" - a placeholder answer of the original.
        swprintf_s(szLine, 2048, L"%d. (\xB2E4\xC74C \xBA54\xC2DC\xC9C0 \xBC14\xAFD4\xC57C\xD568)", 1);
        AddScriptAnswer(&nIndex, 4, LWString(szLine), COLOR_OPTION);
        break;
    case 3:
        swprintf_s(szLine, 2048, L"%d. %s", 1, Text(L"UIIT_STT_YES"));
        AddScriptAnswer(&nIndex, 2, LWString(szLine), COLOR_OPTION);
        swprintf_s(szLine, 2048, L"%d. %s", nIndex, Text(L"UIIT_STT_NO"));
        AddScriptAnswer(&nIndex, 3, LWString(szLine), COLOR_OPTION);
        break;
    case 4:
    case 5:
    {
        // The quests: a text key each; a "SN_" key is a quest code name coloured by its level.
        int nQuest = 0;
        for ( LList<LWString>::Type::iterator it = pQuests->begin(); it != pQuests->end(); ++it, ++nQuest )
        {
            DWORD dwColor = COLOR_OPTION;
            if ( it->substr(0, 3) == L"SN_" )
                dwColor = GetQuestColor(LWString(it->begin(), it->end()));
            const LWString strName(Text(it->c_str()));
            swprintf_s(szLine, 2048, L"%d. %s", nIndex, strName.c_str());
            if ( *it == L"SN_TALK_COMMON_MAXQUEST" )
            {
                // The "too many quests" line ends the list.
                AddScriptEnd(&nIndex, LWString(szLine), dwColor);
                break;
            }
            AddScriptAnswer(&nIndex, (BYTE)(nQuest + 5), LWString(szLine), dwColor);
        }
        break;
    }
    default:
        break;
    }
    m_pScroll->SetPos(0);   // inlined 0x6F73B0
}

// --- the menu builders ----------------------------------------------------------------------------

// 0x6FCD60
int CIF_NPCTalk::AddMenuOption(int nIndex, DWORD dwOption, BYTE bySub)
{
    SNPCTalkOption* pOption = new SNPCTalkOption;
    wchar_t szNumber[256];
    swprintf_s(szNumber, 256, L"%d. ", nIndex);
    LWString strLine(szNumber);
    pOption->dwType = dwOption;
    pOption->bySub  = bySub;
    pOption->dwKind = 0;

    const wchar_t* pszKey = NULL;      // the text key appended to the number
    switch ( dwOption )
    {
    case OPTION_END_TALK:
        pszKey = HasFunction(FUNC_FORTRESS_STRUCT) ? L"UIIT_STT_NPC_CHATTING_WND_TALKEND2"
                                                   : L"UIIT_STT_NPC_CHATTING_WND_TALKEND";
        break;
    case OPTION_SHOP:
        // The shop tabs are lines of their own; this line stays empty (not added).
        AddShopEntries(&nIndex);
        strLine.assign(L"");
        break;
    case OPTION_BLANK:
        strLine.assign(L"");
        break;
    case OPTION_STORAGE:                pszKey = L"UIIT_STT_NPC_CHATTING_WND_STOREHOUSE"; break;
    case OPTION_TALK:                   pszKey = L"UIIT_STT_NPC_CHATTING_WND_TALKSTART"; break;
    case OPTION_QUEST:                  strLine.append(L"\xD018\xC2A4\xD2B8"); break;            // "quest"
    case OPTION_GAMBLE:                 strLine.append(L"\xB3C4\xBC15"); break;                  // "gamble"
    case OPTION_HIRE:                   strLine.append(L"\xACE0\xC6A9"); break;                  // "hire"
    case OPTION_TUTORIAL:               strLine.append(L"\xD29C\xD1A0\xB9AC\xC5BC"); break;      // "tutorial"
    case OPTION_RECALL_POSITION:        pszKey = L"UIIT_CTL_RECALL_POSITION"; break;
    case OPTION_TELEPORT:               pszKey = L"UIIT_CTL_TELEPORT_TARGET"; break;
    case OPTION_SKILL_RECOVER:          pszKey = L"UIIT_STT_NPC_CHATTING_SKILL_RECOVER"; break;
    case OPTION_STAT_RECOVER:           pszKey = L"UIIT_STT_NPC_CHATTING_STAT_RECOVER"; break;
    case OPTION_RESURRECT_POSITION:     pszKey = L"UIIT_CTL_TELEPORT_TO_RESURRECT_POS"; break;
    case OPTION_GUILD_CREATE:           pszKey = L"UIIT_CTL_GUILD_CREATE"; break;
    case OPTION_GUILD_BREAK:            pszKey = L"UIIT_CTL_GUILD_BREAK"; break;
    case OPTION_XMAS_EVENT_CHANGE:      pszKey = L"UIIT_MSG_XMAS_EVENT_CHANGE"; break;
    case OPTION_WITHDRAW_SKILL:         pszKey = L"UIIT_MSG_CIRCULATION_WITHDRAW_SKILL"; break;
    case OPTION_GUILD_LEVEL_UP:         pszKey = L"UIIT_MSG_GUILD_LEVEL_UP"; break;
    case OPTION_MASTER_LEAVE:           pszKey = L"UIIT_CTL_MASTERLEAVE"; break;
    case OPTION_MASTER_RELEASE:         pszKey = L"UIIT_CTL_MASTERRELEASE"; break;
    case OPTION_MASTER_RELEASE_VOTE:    pszKey = L"UIIT_CTL_MRELEASE_VOTE"; break;
    case OPTION_GUILD_COMPENSATION:     pszKey = L"UIIT_CTL_GUILD_COMPENSATION"; break;
    case OPTION_GUILD_SECESSION:        pszKey = L"UIIT_CTL_GUILD_SECESSION"; break;
    case OPTION_GUILD_WAREHOUSE:
        // The guild storage needs guild level 2; a lower guild gets the line in red.
        strLine.append(Text(L"UIIT_CTL_GUILD_WAREHOUSE"));
        if ( g_charDependentData.GetGuild()->byLevel < 2 && !strLine.empty() )
        {
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, COLOR_DISABLED, COLOR_HOVER, COLOR_HOVER, 0, 1);
            return nIndex + 1;
        }
        break;
    case OPTION_JOB_JOIN:
        pszKey = bySub == 1 ? L"UIIT_STT_NPC_CHATTING_TRADERMENU_JOIN"
               : bySub == 2 ? L"UIIT_STT_NPC_CHATTING_THIEFMENU_JOIN"
               : bySub == 3 ? L"UIIT_STT_NPC_CHATTING_HUNTERMENU_JOIN" : NULL;
        break;
    case OPTION_JOB_WITHDRAW:
        pszKey = bySub == 1 ? L"UIIT_STT_NPC_CHATTING_TRADERMENU_WITHD"
               : bySub == 2 ? L"UIIT_STT_NPC_CHATTING_THIEFMENU_WITHD"
               : bySub == 3 ? L"UIIT_STT_NPC_CHATTING_HUNTERMENU_WITHD" : NULL;
        break;
    case OPTION_JOB_ALIAS_CREATE:
        pszKey = bySub == 1 ? L"UIIT_STT_NPC_CHATTING_TRADERMENU_ALIASCREATE"
               : bySub == 2 ? L"UIIT_STT_NPC_CHATTING_THIEFMENU_ALIASCREATE"
               : bySub == 3 ? L"UIIT_STT_NPC_CHATTING_HUNTERMENU_ALIASCREATE" : NULL;
        break;
    case OPTION_JOB_ALIAS_MODIFY:
        pszKey = bySub == 1 ? L"UIIT_STT_NPC_CHATTING_TRADERMENU_ALIASMODIFY"
               : bySub == 2 ? L"UIIT_STT_NPC_CHATTING_THIEFMENU_ALIASMODIFY"
               : bySub == 3 ? L"UIIT_STT_NPC_CHATTING_HUNTERMENU_ALIASMODIFY" : NULL;
        break;
    case OPTION_JOB_RANK:
        pszKey = bySub == 1 ? L"UIIT_STT_NPC_CHATTING_TRADERMENU_JOBRANK"
               : bySub == 2 ? L"UIIT_STT_NPC_CHATTING_THIEFMENU_JOBRANK"
               : bySub == 3 ? L"UIIT_STT_NPC_CHATTING_HUNTERMENU_JOBRANK" : NULL;
        break;
    case OPTION_JOB_CONTRIBUTION_RANK:
        pszKey = bySub == 1                ? L"UIIT_STT_NPC_CHATTING_TRADERMENU_DONATIONRANK"
               : bySub == 2 || bySub == 3  ? L"UIIT_STT_NPC_CHATTING_HUNTERMENU_CONTRIBUTERANK" : NULL;
        break;
    case OPTION_JOB_OUTCOME_HUNTER:
        if ( bySub == 2 || bySub == 3 )
            pszKey = L"UIIT_STT_NPC_CHATTING_HUNTERMENU_OUTCOME";
        break;
    case OPTION_JOB_OUTCOME:            pszKey = L"UIIT_STT_NPC_CHATTING_HUNTERMENU_OUTCOME"; break;
    case OPTION_JOB_INFO_OLD:           pszKey = L"UIIT_STT_NPC_CHATTING_JOBINFO_OLD"; break;
    case OPTION_GACHA_MACHINE:          pszKey = L"SN_TALK_CH_GACHA_MACHINE_2"; break;
    case OPTION_GACHA_OPERATOR:         pszKey = L"SN_TALK_CH_GACHA_OPERATOR_2"; break;
    case OPTION_GUILD_SOLDIER:
        // The guild soldier menu needs guild level 4 (then the line opens the ability menu, kind 0);
        // a lower guild gets the line in red.
        strLine.append(Text(L"UIIT_CTL_GUILD_SOLDIER"));
        if ( g_charDependentData.GetGuild()->byLevel >= 4 )
        {
            pOption->dwType = OPTION_GUILD_SOLDIER;
            pOption->dwKind = 0;
            break;
        }
        if ( !strLine.empty() )
        {
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, COLOR_DISABLED, COLOR_HOVER, COLOR_HOVER, 0, 1);
            return nIndex + 1;
        }
        return nIndex + 1;
    case OPTION_TRAINING_CAMP_OPEN:     pszKey = L"UIIT_STT_TC_OPEN"; break;
    case OPTION_TRAINING_CAMP_RANKING:  pszKey = L"UIIT_STT_TC_HONOR_RANKING"; break;
    case OPTION_MAGIC_OPTION_ENCHANT:   pszKey = L"UIIT_STT_AVATAR_MAGICOPTION_ENCHANT_MAGIC_PARAM"; break;
    case OPTION_SPECIAL_PRICE_INFO:     pszKey = L"UIIT_PAG_SPECIAL_PRICE_CONDITION_INFO"; break;
    case OPTION_SHRINE_REPUTATION:      pszKey = L"UIIT_PAG_EGYPT_SHRINE_REPUTATION"; break;
    case OPTION_PARTY_SUMMON:           pszKey = L"UIIT_PAG_PARTY_SUMMON"; break;
    case OPTION_DUNGEON_EXIT:           pszKey = L"UIIT_STT_DUNGEON_EXIT"; break;
    case OPTION_OPEN_MARKET:            pszKey = L"SN_NPC_OPEN_MARKET_START"; break;
    case OPTION_GUILD_GP_HISTORY:       pszKey = L"UIIT_STT_GUILD_GP_HISTORY"; break;
    default:
        // The other options have no text here (their lines are built elsewhere).
        break;
    }
    if ( pszKey )
        strLine.append(Text(pszKey));

    // A line that is only its number ("1. ") is not added (the option is not freed).
    if ( strLine.size() > 3 )
        m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
    if ( dwOption == OPTION_RUNTIME_TELEPORT )
        return nIndex;
    return nIndex + 1;
}

// 0x6FB630
void CIF_NPCTalk::AddShopEntries(int* pIndex)
{
    CRefShopGroupData* pGroup = g_GlobalDataManager.FindShopGroupByNpcId(GetNpcWindow()->GetNpcRefObjId());
    if ( !pGroup )
        return;
    LVector<CRefShopdata*>::Type* pShops = pGroup->GetShops();
    bool bFirstTab = true;
    for ( LVector<CRefShopdata*>::Type::iterator itShop = pShops->begin(); itShop != pShops->end(); ++itShop )
    {
        LVector<CRefShopTabGroupData*>::Type* pTabGroups = (*itShop)->GetTabGroups();
        for ( LVector<CRefShopTabGroupData*>::Type::iterator itTab = pTabGroups->begin(); itTab != pTabGroups->end();
              ++itTab )
        {
            const DWORD dwTabGroupId = (*itTab)->GetData()->nID;
            SNPCTalkOption* pOption = new SNPCTalkOption;
            // The first tab keeps the number the caller gave, every later one counts on (the original
            // counts per shop, so the first tab of the next shop repeats the last number).
            if ( !bFirstTab )
                ++*pIndex;
            bFirstTab = false;
            wchar_t szLine[128];
            swprintf_s(szLine, 128, L"%d. ", *pIndex);
            LWString strLine(szLine);
            pOption->dwType  = OPTION_SHOP;
            pOption->dwValue = pGroup->GetData()->dwNpcID;
            pOption->dwParam = dwTabGroupId;
            pOption->dwKind  = 0;
            // The tab name is used as a format text (no arguments).
            swprintf_s(szLine, 128, g_TextStringManager.GetText(
                g_GlobalDataManager.FindShopTabGroupData(dwTabGroupId)->strNameStrID)->c_str());
            strLine.append(szLine, wcslen(szLine));

            // The guild shop needs guild level 3; the storage shop of a fortress the guild master /
            // the members with role 1 or 4.
            DWORD dwColor = COLOR_OPTION;
            if ( HasFunction(FUNC_GUILD) && g_charDependentData.GetGuild()->byLevel < 3 )
                dwColor = COLOR_DISABLED;
            else if ( HasFunction(FUNC_FORTRESS_AIDE) )
            {
                const LWString strPlayer = g_pLocalPlayer->GetCharName();
                if ( !g_charDependentData.IsGuildMemberWithRole1(strPlayer)
                     && !g_charDependentData.IsGuildMemberWithRole4(g_pLocalPlayer->GetCharName()) )
                    dwColor = COLOR_DISABLED;
            }
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, dwColor, COLOR_HOVER, COLOR_HOVER, 0, 1);
        }
    }
}

// 0x6FD3E0
void CIF_NPCTalk::ShowTeleportList(int* pIndex)
{
    SetDialogText(m_strDialogText);
    const DWORD dwNpcRefObjId = GetNpcWindow()->GetNpcRefObjId();
    CTeleportData* pTeleport = g_GlobalDataManager.FindTeleportData(
        g_GlobalDataManager.FindTeleportIdByObjectId(dwNpcRefObjId));
    CTeleportBuilding* pBuilding = g_GlobalDataManager.FindTeleportBuilding(dwNpcRefObjId);
    const DWORD dwLinkCount = pTeleport->GetLinkCount();
    LMap<DWORD, DWORD>::Type* pTargets = pTeleport->GetLinkTargets();
    const bool bTombGate = pBuilding && pBuilding->GetRecord()->strCodeName == L"STORE_TOMB_GATE_IN";

    for ( DWORD dwLink = 0; dwLink < dwLinkCount; ++dwLink )
    {
        const DWORD dwTarget = pTargets->find(dwLink)->second;
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwValue = dwTarget;
        pOption->dwKind  = 1;
        pOption->dwType  = OPTION_TELEPORT;

        CTeleportLink* pLink = g_GlobalDataManager.FindTeleportLink(pTeleport->GetLinkKey((int)dwLink));
        CTeleportData* pTargetData = g_GlobalDataManager.FindTeleportData(dwTarget);
        g_GlobalDataManager.FindObjectRecordById(pTargetData->GetData()->nAssocRefObjID);   // not used
        const wchar_t* pszZone = Text(pTargetData->GetData()->strZoneName.c_str());

        wchar_t szFormat[128];
        wchar_t szTarget[128];
        if ( pLink->GetData()->nFee )
        {
            // The fee with the fortress tax.
            const __int64 n64Fee = GetDiscountedPrice((unsigned int)pLink->GetData()->nFee, true);
            swprintf_s(szFormat, 128, L"%s", Text(L"UIIT_CTL_TELEPORT_RESULT"));
            swprintf_s(szTarget, 128, szFormat, pszZone, n64Fee);
        }
        else
        {
            swprintf_s(szFormat, 128, L"%s", Text(L"UIIT_CTL_TELEPORT_FREE_RESULT"));
            swprintf_s(szTarget, 128, szFormat, pszZone);
            // A tomb gate line needs the entrance number of its position.
            if ( bTombGate )
                pOption->byMinEntrance = (BYTE)*pIndex;
        }
        wchar_t szLine[512];
        swprintf_s(szLine, 512, L"%d. %s", *pIndex, szTarget);
        const LWString strLine(szLine);
        if ( bTombGate )
        {
            const BYTE byEntrance = g_pLocalPlayer->m_aDungeon[0].byUnknown0;
            if ( !byEntrance || byEntrance < pOption->byMinEntrance )
                pOption->bEnabled = 0;
        }
        if ( pOption->bEnabled )
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        else
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, COLOR_GREY, COLOR_GREY, COLOR_GREY, 0, 1);
        ++*pIndex;
    }
    AddMenuOption(*pIndex, OPTION_END_TALK, 0);
    m_pScroll->SetPos(0);
}

// 0x6FDD40
void CIF_NPCTalk::ShowJobOutcome(int* pIndex, int nValue)
{
    const LWString strAmount = FormatInt(nValue, 3, 0);
    LWString strText;
    FormatWString(&strText, Text(L"UIIT_STT_OUTCOME_WINDOW"), g_pLocalPlayer->m_strName.c_str(), strAmount.c_str());
    SetDialogText(strText);
    GetNpcWindow()->GetNpcRefObjId();   // read, not used
    if ( nValue )
        *pIndex = AddMenuOption(*pIndex, OPTION_JOB_OUTCOME, 0);
    *pIndex = AddMenuOption(*pIndex, OPTION_END_TALK, 0);
    m_pScroll->SetPos(0);
}

// 0x6FDEB0
int CIF_NPCTalk::AddJobMenuOptions(int nIndex, BYTE byJobType)
{
    const BYTE byPlayerJob = g_pLocalPlayer->GetJobType();
    if ( !byPlayerJob )
    {
        nIndex = AddMenuOption(nIndex, OPTION_JOB_JOIN, byJobType);
    }
    else if ( byPlayerJob == byJobType )
    {
        nIndex = AddMenuOption(nIndex, OPTION_JOB_WITHDRAW, byJobType);
        const bool bNoAlias = g_pLocalPlayer->GetJobAlias().empty();
        nIndex = AddMenuOption(nIndex, bNoAlias ? OPTION_JOB_ALIAS_CREATE : OPTION_JOB_ALIAS_MODIFY, byJobType);
        if ( byJobType == 3 || byJobType == 2 )
            nIndex = AddMenuOption(nIndex, OPTION_JOB_OUTCOME_HUNTER, byJobType);
    }
    nIndex = AddMenuOption(nIndex, OPTION_JOB_CONTRIBUTION_RANK, byJobType);
    nIndex = AddMenuOption(nIndex, OPTION_JOB_RANK, byJobType);
    nIndex = AddMenuOption(nIndex, OPTION_JOB_INFO_OLD, 0);

    // The job area NPCs of the Silk Road also offer the shrine reputation.
    CICharactor* pNpc = static_cast<CICharactor*>(
        CIGIDObject::GetGidObjectChecked(GetNpcWindow()->GetNpcUniqueId(), s_szSourceFile, 3354));
    const LWString& strCode = pNpc->GetEffectiveReferenceData()->strCodeName;
    if ( strCode == L"NPC_SD_M_AREA_MERCHANT" || strCode == L"NPC_SD_M_AREA_HUNTER" || strCode == L"NPC_SD_T_AREA_THIEF" )
        return AddMenuOption(nIndex, OPTION_SHRINE_REPUTATION, byJobType);
    return nIndex;
}

// 0x6F8560
int CIF_NPCTalk::AddFlagWarOption(int nIndex, int /*nUnused*/, BYTE byKind)
{
    SNPCTalkOption* pOption = new SNPCTalkOption;
    pOption->dwType = OPTION_FLAG_WAR;
    pOption->dwKind = 0;
    LWString strName;
    wchar_t szLine[256];
    if ( byKind == 1 )
    {
        strName.assign(*g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_JOIN_REQ"), 0, LWString::npos);
        pOption->bySub = 1;
        swprintf_s(szLine, 256, L"%d. %s", nIndex, strName.c_str());
        m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        g_dwFlagWarJoinOffered = 1;
        return nIndex + 1;
    }
    if ( byKind == 2 )
    {
        strName.assign(*g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_JOIN_REQ_CANCEL"), 0, LWString::npos);
        pOption->bySub = 2;
        swprintf_s(szLine, 256, L"%d. %s", nIndex, strName.c_str());
        m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        g_dwFlagWarJoinOffered = 0;
        return nIndex + 1;
    }
    return nIndex;   // (the option is not freed)
}

// 0x6F87B0
int CIF_NPCTalk::AddArenaOption(int nIndex, DWORD dwOption, short wArena)
{
    const wchar_t* pszKey;
    BYTE byArena;
    if ( wArena < 0 )
    {
        // Registered: the cancel line.
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwType = dwOption;
        pOption->dwKind = 4;
        pOption->bySub  = 0;
        wchar_t szLine[256];
        swprintf_s(szLine, 256, L"%d. %s", nIndex, Text(L"UIIT_STT_ARENA_NPC_CANCEL"));
        m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        return nIndex + 1;
    }
    switch ( wArena & 0xF )
    {
    case 0: pszKey = L"UIIT_STT_ARENA_RANDOMMATCH"; byArena = 0; break;
    case 1: pszKey = L"UIIT_STT_ARENA_PARTY";       byArena = 1; break;
    case 2: pszKey = L"UIIT_STT_ARENA_GUILD";       byArena = 2; break;
    case 3: pszKey = L"UIIT_STT_ARENA_JOB";         byArena = 3; break;
    default:
        return nIndex;
    }
    SNPCTalkOption* pOption = new SNPCTalkOption;
    pOption->dwType  = dwOption;
    pOption->dwKind  = byArena;
    pOption->bySub   = byArena;
    pOption->dwParam = wArena & 0xF0;   // the rule mask
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%d. %s", nIndex, Text(pszKey));
    m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
    return nIndex + 1;
}

// 0x6F98D0
void CIF_NPCTalk::AddReversePortalOptions(int* pIndex)
{
    wchar_t szLine[511];

    SNPCTalkOption* pReturn = new SNPCTalkOption;
    pReturn->dwValue = 1;
    pReturn->dwType  = OPTION_REVERSE_PORTAL;
    swprintf_s(szLine, 511, L"%d. %s", *pIndex, Text(L"UIIT_MSG_ITEM_USE_REVERSE_PORTAL_RETRUN_TO_LAST_RETURN"));
    m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pReturn, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
    ++*pIndex;

    SNPCTalkOption* pDeath = new SNPCTalkOption;
    pDeath->dwValue = 2;
    pDeath->dwType  = OPTION_REVERSE_PORTAL;
    swprintf_s(szLine, 511, L"%d. %s", *pIndex, Text(L"UIIT_MSG_ITEM_USE_REVERSE_PORTAL_RETRUN_TO_LAST_DEATH"));
    m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pDeath, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
    ++*pIndex;
}

// --- the fortress menus ---------------------------------------------------------------------------
//
// The fortress NPCs keep their state in the request block m_request (filled by the server packets):
//   dwField00     the NPC's unique id (set before each request)
//   byType        the request type (UIEVENT_*)
//   dwSenderId    the fortress (+0x800)
//   wField0C      the tax percent of the fortress shops / teleports (+0x804, GetDiscountedPrice)
//   nValue18      low byte: the NPC kind to employ (1 battle aide, 2 smith, 4 trainer; +0x810)
//   wFieldC2      the structure state (0 closed, 2 open; +0x8BA)
//   abyFieldC4    [0] the fortress dungeon's used count, [1] its entrance count, [2] 1 when it is
//                 created, [3] 1 when entering is free (+0x8BC..+0x8BF)
//   dwFieldE4     the bless buff to buy (+0x8DC)

// 0x6FE030
void CIF_NPCTalk::AddFortressOptions(int* pIndex, int nOption, BYTE bySub)
{
    LWString strText;
    const DWORD dwFortressId = g_pLocalPlayer->QuerySiegeFortress();
    SGuildRecord* pGuild = g_pLocalPlayer->GetGuild();
    const LWString strOwner = g_GlobalDataManager.GetFortressGuildName(dwFortressId);
    // The player's guild owns the fortress.
    const bool bOwner = pGuild && strOwner != L"" && pGuild->strName == strOwner;
    wchar_t szLine[512];

    switch ( nOption )
    {
    case OPTION_FORTRESS_BATTLEAIDE:
        if ( bOwner )
        {
            SNPCTalkOption* pOption = new SNPCTalkOption;
            pOption->dwValue = 2;
            pOption->dwType  = OPTION_FORTRESS_BATTLEAIDE;
            strText.assign(Text(L"SN_FORTRESS_BATTLEAIDE_STRUCTURE"));
            swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
            strText.assign(szLine);
            m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
            ++*pIndex;
        }
        break;

    case OPTION_FORTRESS_MANAGER:
        switch ( bySub )
        {
        case 0:
        {
            // The fortress manager: the owner guild and its alliance.
            if ( !pGuild || strOwner == L"" )
                break;
            const bool bOwnGuild = pGuild->strName == strOwner;
            if ( !bOwnGuild && !g_charDependentData.IsAllianceGuildName(strOwner) )
                break;
            static const struct { DWORD dwValue; const wchar_t* pszKey; } s_aLines[] =
            {
                { 1, L"SN_FORTRESS_MANAGER_TAX" },
                { 3, L"SN_FORTRESS_MANAGER_NPC" },
                { 2, L"SN_FORTRESS_MANAGER_SERVICE" },
                { 4, L"UIIT_STT_FORTRESS_BUFF" },
                { 5, L"UIIT_PAG_GUILD_INTRODUCE" },
                { 6, L"UIIT_STT_GUILD_GP_HISTORY" },
                { 7, L"UIIT_STT_FORTRESS_DUNGEON" },
            };
            for ( int i = 0; i < (int)(sizeof(s_aLines) / sizeof(s_aLines[0])); ++i )
            {
                SNPCTalkOption* pOption = new SNPCTalkOption;
                pOption->dwValue = s_aLines[i].dwValue;
                pOption->dwType  = OPTION_FORTRESS_MANAGER;
                pOption->bySub   = bySub;
                strText.assign(Text(s_aLines[i].pszKey));
                swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
                strText.assign(szLine);
                // Only the owner guild employs the NPCs; the alliance sees the line in red.
                const DWORD dwColor = s_aLines[i].dwValue == 3 && !bOwnGuild ? COLOR_DISABLED : COLOR_OPTION;
                m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, dwColor, COLOR_HOVER, COLOR_HOVER, 0, 1);
                ++*pIndex;
            }
            break;
        }
        case 1:
        {
            // Employ the fortress NPCs (the battle aide; the smith / trainer when the fortress forge
            // has their items): 30000 gold for 3000 ...; red when employed or when the player may not.
            const DWORD dwEmployed = g_charDependentData.m_dw310;
            m_strDialogText.clear();
            m_strDialogText.assign(*g_TextStringManager.GetText(L"UIIT_STT_FORT_MANAGER_HIRE"), 0, LWString::npos);
            SetDialogText(m_strDialogText);

            struct SEmployLine { DWORD dwValue; DWORD dwBit; const wchar_t* pszKey; };
            static const SEmployLine s_aEmploy[] =
            {
                { 1, 1, L"SN_FORTRESS_MANAGER_EMPLOY_BATTLEAIDE" },
                { 2, 2, L"SN_FORTRESS_MANAGER_EMPLOY_SMITH" },
                { 3, 4, L"SN_FORTRESS_MANAGER_EMPLOY_TRAINER" },
            };
            SSiegeItemForgeRecord* pForge = g_GlobalDataManager.FindSiegeItemForge((BYTE)dwFortressId);
            for ( int i = 0; i < (int)(sizeof(s_aEmploy) / sizeof(s_aEmploy[0])); ++i )
            {
                if ( i == 1 && !(pForge && g_GlobalDataManager.FindSiegeItemForge((BYTE)dwFortressId)->vecItemIds.size()) )
                    continue;
                if ( i == 2 && !(pForge && g_GlobalDataManager.FindSiegeItemForge((BYTE)dwFortressId)->vecTypeId3332Ids.size()) )
                    continue;
                SNPCTalkOption* pOption = new SNPCTalkOption;
                pOption->bySub   = bySub;
                pOption->dwValue = s_aEmploy[i].dwValue;
                pOption->dwKind  = 1;
                pOption->dwType  = OPTION_FORTRESS_MANAGER;
                strText.assign(Text(s_aEmploy[i].pszKey));
                wchar_t szFee[128];
                swprintf_s(szFee, 128, Text(L"SN_FORTRESS_MANAGER_EMPLOY_FEE"), EMPLOY_FEE_GOLD, EMPLOY_FEE_DAYS);
                swprintf_s(szLine, 512, L"%d. %s %s", *pIndex, strText.c_str(), szFee);
                strText.assign(szLine);
                const bool bDisabled = (dwEmployed & s_aEmploy[i].dwBit) != 0
                                    || !g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->m_strName);
                m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, bDisabled ? COLOR_DISABLED : COLOR_OPTION,
                                      COLOR_HOVER, COLOR_HOVER, 0, 1);
                ++*pIndex;
            }
            AddMenuOption(*pIndex, OPTION_END_TALK, 0);
            break;
        }
        case 2:
        {
            // The bless buffs of the fortress.
            m_strDialogText.clear();
            m_strDialogText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_FORTRESS_BUFF_SELECT"), 0, LWString::npos);
            SetDialogText(m_strDialogText);
            if ( LVector<SSiegeBlessBuff*>::Type* pBuffs = g_GlobalDataManager.FindSiegeBlessBuffs(dwFortressId) )
            {
                for ( LVector<SSiegeBlessBuff*>::Type::iterator it = pBuffs->begin(); it != pBuffs->end(); ++it )
                {
                    SNPCTalkOption* pOption = new SNPCTalkOption;
                    pOption->dwValue = *pIndex;
                    pOption->dwKind  = 1;
                    pOption->dwType  = OPTION_FORTRESS_MANAGER;
                    pOption->bySub   = bySub;
                    SSkillRecord* pSkillData = g_GlobalDataManager.GetSkillData((*it)->dwValue08);
                    if ( !pSkillData && !BSAssertDialog(3854, s_szSourceFile, "pSkillData") )
                        __debugbreak();
                    const wchar_t* pszSkill = Text(pSkillData->strUISkillName.c_str());
                    LWString strName;
                    FormatWString(&strName, Text(L"UIIT_STT_FORTRESS_BUFF_NAME"), pszSkill, (*it)->dwValue0C,
                                  (*it)->dwValue10);
                    strText.assign(strName, 0, LWString::npos);
                    swprintf_s(szLine, 512, L"%d. %s", *pIndex, strText.c_str());
                    strText.assign(szLine);
                    m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
                    ++*pIndex;
                }
            }
            AddMenuOption(*pIndex, OPTION_END_TALK, 0);
            break;
        }
        case 3:
        {
            // The fortress dungeon: create it (the remaining creations) / enter it. Without the reward
            // record of the fortress only the end of the talk is offered (the original's checked
            // iterator fails).
            LMap<DWORD, SSiegeFortressReward*>::Type::iterator itReward =
                g_GlobalDataManager.m_mapSiegeFortressReward.find(dwFortressId);
            if ( itReward == g_GlobalDataManager.m_mapSiegeFortressReward.end() )
            {
                AddMenuOption(*pIndex, OPTION_END_TALK, 0);
                break;
            }
            SSiegeFortressReward* pReward = itReward->second;
            // nX of the reward place is the creation limit.
            const int nRemaining = pReward->nX - m_request.abyFieldC4[0];
            SGameWorldData* pGameWorldData = g_GlobalDataManager.FindGameWorldData(pReward->wRegionID);
            if ( !pGameWorldData && !BSAssertDialog(3894, s_szSourceFile, "pGameWorldData") )
                __debugbreak();
            const int nMaxUsers = pGameWorldData->wWorldMaxUserCount;
            DWORD dwCreateColor = 0;
            DWORD dwEnterColor  = 0;
            LWString strState;
            if ( m_request.abyFieldC4[2] == 0 )
            {
                dwCreateColor = COLOR_OPTION;
                dwEnterColor  = COLOR_DISABLED;
                LWString strFormatted;
                FormatWString(&strFormatted, Text(L"UIIT_MSG_FORTRESS_DUNGEON_INTRODUCE_NOT_CREATED"), nMaxUsers);
                strState.assign(strFormatted, 0, LWString::npos);
            }
            else if ( m_request.abyFieldC4[2] == 1 )
            {
                dwCreateColor = COLOR_DISABLED;
                dwEnterColor  = COLOR_OPTION;
                LWString strFormatted;
                FormatWString(&strFormatted, Text(L"UIIT_MSG_FORTRESS_DUNGEON_INTRODUCE_CREATED"), nMaxUsers);
                strState.assign(strFormatted, 0, LWString::npos);
            }
            m_strDialogText.clear();
            {
                LWString strFormatted;
                FormatWString(&strFormatted, Text(L"UIIT_MSG_FORTRESS_DUNGEON_INTRODUCE"), nRemaining, strState.c_str());
                m_strDialogText.assign(strFormatted, 0, LWString::npos);
            }
            SetDialogText(m_strDialogText);

            SNPCTalkOption* pCreate = new SNPCTalkOption;
            pCreate->dwValue = *pIndex;
            pCreate->dwKind  = 1;
            pCreate->dwType  = OPTION_FORTRESS_MANAGER;
            pCreate->bySub   = bySub;
            {
                LWString strFormatted;
                FormatWString(&strFormatted, Text(L"UIIT_STT_FORTRESS_DUNGEON_CREATE"), nRemaining);
                strText.assign(strFormatted, 0, LWString::npos);
            }
            swprintf_s(szLine, 512, L"%d. %s", *pIndex, strText.c_str());
            strText.assign(szLine);
            m_pTalkList->AddTextW(strText, (DWORD_PTR)pCreate, nRemaining ? dwCreateColor : COLOR_DISABLED,
                                  COLOR_HOVER, COLOR_HOVER, 0, 1);
            ++*pIndex;

            SNPCTalkOption* pEnter = new SNPCTalkOption;
            pEnter->dwValue = *pIndex;
            pEnter->dwKind  = 1;
            pEnter->dwType  = OPTION_FORTRESS_MANAGER;
            pEnter->bySub   = bySub;
            {
                LWString strFormatted;
                FormatWString(&strFormatted, Text(L"UIIT_STT_FORTRESS_DUNGEON_ENTER"), m_request.abyFieldC4[1]);
                strText.assign(strFormatted, 0, LWString::npos);
            }
            swprintf_s(szLine, 512, L"%d. %s", *pIndex, strText.c_str());
            strText.assign(szLine);
            m_pTalkList->AddTextW(strText, (DWORD_PTR)pEnter, dwEnterColor, COLOR_HOVER, COLOR_HOVER, 0, 1);
            AddMenuOption(++*pIndex, OPTION_END_TALK, 0);
            break;
        }
        default:
            break;
        }
        break;

    case OPTION_FORTRESS_OFFICIAL:
    {
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwValue = 1;
        pOption->dwType  = OPTION_FORTRESS_OFFICIAL;
        strText.assign(Text(L"SN_FORTRESS_OFFICIAL_WARAPPLY"));
        swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
        strText.assign(szLine);
        m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        ++*pIndex;
        break;
    }

    case OPTION_FORTRESS_STRUCTURE:
    {
        if ( !bOwner )
            break;
        const LWString& strPlayer = g_pLocalPlayer->m_strName;
        DWORD dwColor = COLOR_DISABLED;
        if ( g_charDependentData.IsGuildMemberWithRole1(strPlayer) || g_charDependentData.IsGuildMemberWithRole2(strPlayer)
             || g_charDependentData.IsGuildMemberWithRole4(strPlayer) )
            dwColor = COLOR_OPTION;
        // Open the closed structure / close the open one.
        DWORD dwValue;
        const wchar_t* pszKey;
        if ( m_request.wFieldC2 == 0 )
        {
            dwValue = 2;
            pszKey  = L"SN_FORTRESS_STRUCTURE_OPERATE_OPEN";
        }
        else if ( m_request.wFieldC2 == 2 )
        {
            dwValue = 0;
            pszKey  = L"SN_FORTRESS_STRUCTURE_OPERATE_CLOSE";
        }
        else
        {
            break;
        }
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwValue = dwValue;
        pOption->dwType  = OPTION_FORTRESS_STRUCTURE;
        strText.assign(Text(pszKey));
        swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
        strText.assign(szLine);
        m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, dwColor, COLOR_HOVER, COLOR_HOVER, 0, 1);
        ++*pIndex;
        break;
    }

    case OPTION_FORTRESS_SMITH:
    {
        if ( !bOwner )
            break;
        SNPCTalkOption* pProduct = new SNPCTalkOption;
        pProduct->dwValue = 1;
        pProduct->dwType  = OPTION_FORTRESS_SMITH;
        strText.assign(Text(L"SN_FORTRESS_SMITH_PRODUCT"));
        swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
        strText.assign(szLine);
        m_pTalkList->AddTextW(strText, (DWORD_PTR)pProduct, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        ++*pIndex;

        SNPCTalkOption* pRepair = new SNPCTalkOption;
        pRepair->dwValue = 2;
        pRepair->dwType  = OPTION_FORTRESS_SMITH;
        strText.assign(Text(L"SN_FORTRESS_SMITH_REPAIR"));
        swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
        strText.assign(szLine);
        m_pTalkList->AddTextW(strText, (DWORD_PTR)pRepair, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        ++*pIndex;
        break;
    }

    case OPTION_FORTRESS_TRAINING:
    case OPTION_FORTRESS_DUNGEON_EXIT:
    {
        if ( nOption == OPTION_FORTRESS_TRAINING && !bOwner )
            break;
        // (the original writes the type through a NULL pointer when operator new fails)
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwType = nOption;
        if ( nOption == OPTION_FORTRESS_DUNGEON_EXIT )
            pOption->bySub = bySub;
        pOption->dwValue = 1;
        strText.assign(Text(nOption == OPTION_FORTRESS_TRAINING ? L"UIIT_STT_FORT_ETC_TRAINING"
                                                                : L"UIIT_STT_FORTRESS_DUNGEON_EXIT"));
        swprintf_s(szLine, 511, L"%d. %s", *pIndex, strText.c_str());
        strText.assign(szLine);
        m_pTalkList->AddTextW(strText, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        ++*pIndex;
        break;
    }

    default:
        break;
    }
    m_pScroll->SetPos(0);
}

// 0x6FF8D0
BOOL CIF_NPCTalk::HandleFortressOption(const SNPCTalkOption* pOption)
{
    const DWORD dwNpcId = GetNpcWindow()->GetNpcUniqueId();
    if ( !g_pLocalPlayer )
        return FALSE;
    DWORD dwFortressId = g_pLocalPlayer->QuerySiegeFortress();
    const LWString strOwner = g_GlobalDataManager.GetFortressGuildName(dwFortressId);
    SGuildRecord* pGuild = g_pLocalPlayer->GetGuild();
    if ( pOption->dwType == OPTION_FORTRESS_OFFICIAL )
    {
        // The war application: the fortress of the official NPC (its code name names it).
        CIGIDObject* pObject = CIGIDObject::GetGidObjectChecked(dwNpcId, s_szSourceFile, 4140);
        if ( pObject )
        {
            if ( SObjectDefinition* pRecord = static_cast<CICharactor*>(pObject)->GetEffectiveReferenceData() )
            {
                // An official NPC that names no fortress has none (the original reads through NULL).
                SSiegeFortressRecord* pFortress =
                    g_GlobalDataManager.FindSiegeFortressByText20(LWString(pRecord->strCodeName));
                dwFortressId = pFortress ? pFortress->dwID : 0;
            }
        }
    }
    if ( !dwFortressId )
        return FALSE;

    m_request.Reset();
    g_dwNpcTalkFortressId  = dwFortressId;
    m_request.dwField00    = dwNpcId;
    m_request.dwSenderId   = dwFortressId;

    switch ( pOption->dwType )
    {
    case OPTION_FORTRESS_BATTLEAIDE:
        if ( pOption->dwValue == 2 )
        {
            m_request.byType = UIEVENT_BATTLEAIDE;
            g_InterfaceNetSender.SendUIEvent(&m_request);
        }
        return TRUE;

    case OPTION_FORTRESS_MANAGER:
        if ( pOption->dwKind == 0 )
        {
            switch ( pOption->dwValue )
            {
            case 1:
                m_request.byType = UIEVENT_TAX_MANAGEMENT;
                g_InterfaceNetSender.SendUIEvent(&m_request);
                g_pCGInterface->ToggleTaxManagementWnd(1);
                return TRUE;
            case 2:
                m_request.byType = UIEVENT_SERVICE;
                g_InterfaceNetSender.SendUIEvent(&m_request);
                return TRUE;
            case 3:
            {
                // The NPC employment: only the owner guild.
                if ( !(pGuild->strName == strOwner) )
                    return TRUE;
                m_request.byType = UIEVENT_NPC_EMPLOY;
                g_InterfaceNetSender.SendUIEvent(&m_request);
                int nIndex = 1;
                AddFortressOptions(&nIndex, OPTION_FORTRESS_MANAGER, 1);
                return TRUE;
            }
            case 4:
            {
                // The bless buffs: the list first (the request goes with the buff box).
                m_request.byType = UIEVENT_BLESS_BUFF;
                int nIndex = 1;
                AddFortressOptions(&nIndex, OPTION_FORTRESS_MANAGER, 2);
                return TRUE;
            }
            case 5:
                m_request.byType = UIEVENT_GUILD_INTRODUCE;
                g_InterfaceNetSender.SendUIEvent(&m_request);
                return TRUE;
            case 6:
                m_request.byType = UIEVENT_GP_HISTORY;
                g_InterfaceNetSender.SendUIEvent(&m_request);
                return TRUE;
            case 7:
                m_request.byType = UIEVENT_DUNGEON;
                g_InterfaceNetSender.SendUIEvent(&m_request);
                return TRUE;
            default:
                return TRUE;
            }
        }
        if ( pOption->dwKind != 1 )
            return TRUE;
        if ( pOption->bySub == 1 )
        {
            // Employ an NPC: the guild master only, an NPC not employed yet; the confirmation box.
            if ( !g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->m_strName) )
                return TRUE;
            const DWORD dwEmployed = g_charDependentData.m_dw310;
            BYTE byBit;
            BYTE byBox;
            switch ( pOption->dwValue )
            {
            case 1: byBit = 1; byBox = BOX_EMPLOY_BATTLEAIDE; break;
            case 2: byBit = 2; byBox = BOX_EMPLOY_SMITH;      break;
            case 3: byBit = 4; byBox = BOX_EMPLOY_TRAINER;    break;
            default:
                return TRUE;
            }
            if ( dwEmployed & byBit )
                return TRUE;
            m_request.byType = UIEVENT_EMPLOY;
            *reinterpret_cast<BYTE*>(&m_request.nValue18) = byBit;   // the low byte (+0x810)
            CreateSimpleMsgBoxByType(byBox);
            return TRUE;
        }
        if ( pOption->bySub == 2 )
        {
            // Buy the bless buff of the line (its value is the line number).
            if ( !g_GlobalDataManager.FindSiegeBlessBuffs(dwFortressId) )
                return TRUE;
            SSiegeBlessBuff* pBuff = g_GlobalDataManager.FindSiegeBlessBuffs(dwFortressId)->at(pOption->dwValue - 1);
            SSkillRecord* pSkillData = g_GlobalDataManager.GetSkillData(pBuff->dwValue08);
            if ( !pSkillData && !BSAssertDialog(4312, s_szSourceFile, "pSkillData") )
                __debugbreak();
            LWString strText;
            FormatWString(&strText, Text(L"UIIT_STT_FORTRESS_BUFF_NAME"), Text(pSkillData->strUISkillName.c_str()),
                          pBuff->dwValue0C, pBuff->dwValue10);
            m_request.byType     = UIEVENT_BLESS_BUFF;
            m_request.dwFieldE4  = g_GlobalDataManager.FindSiegeBlessBuffs(dwFortressId)->at(pOption->dwValue - 1)->dwID;
            m_pSimpleMsgBox = CreateSimpleMsgBoxByType(BOX_BLESS_BUFF);
            m_pSimpleMsgBox->SetMessageText(strText, COLOR_WHITE, 1);
            return TRUE;
        }
        if ( pOption->bySub == 3 )
        {
            if ( pOption->dwValue == 1 )
            {
                // Create the fortress dungeon (not created yet).
                if ( !m_request.abyFieldC4[2] )
                {
                    m_request.byType = UIEVENT_DUNGEON_CREATE;
                    g_InterfaceNetSender.SendUIEvent(&m_request);
                }
                return TRUE;
            }
            if ( pOption->dwValue != 2 || m_request.abyFieldC4[2] != 1 )
                return TRUE;
            // Enter the created dungeon; unless it is free, the GP / gold it costs is confirmed first.
            m_request.byType = UIEVENT_DUNGEON_ENTER;
            LMap<DWORD, SSiegeFortressReward*>::Type::iterator itReward =
                g_GlobalDataManager.m_mapSiegeFortressReward.find(dwFortressId);
            if ( itReward == g_GlobalDataManager.m_mapSiegeFortressReward.end() )
                return TRUE;
            if ( !m_request.abyFieldC4[3] )
            {
                LWString strText;
                FormatWString(&strText, Text(L"UIIT_STT_GUILD_DUNGEON_CREATE_GP_GOLD_CONSUME"),
                              itReward->second->nY, itReward->second->nZ);
                m_pSimpleMsgBox = CreateSimpleMsgBoxByType(BOX_DUNGEON_CREATE);
                m_pSimpleMsgBox->SetMessageText(strText, COLOR_WHITE, 1);
                return TRUE;
            }
            g_InterfaceNetSender.SendUIEvent(&m_request);
            return TRUE;
        }
        return TRUE;

    case OPTION_FORTRESS_OFFICIAL:
        if ( pOption->dwValue == 1 )
        {
            m_request.byType = UIEVENT_WAR_APPLY;
            g_InterfaceNetSender.SendUIEvent(&m_request);
        }
        return TRUE;

    case OPTION_FORTRESS_STRUCTURE:
    {
        const LWString& strPlayer = g_pLocalPlayer->m_strName;
        if ( !g_charDependentData.IsGuildMemberWithRole1(strPlayer) && !g_charDependentData.IsGuildMemberWithRole2(strPlayer)
             && !g_charDependentData.IsGuildMemberWithRole4(strPlayer) )
            return TRUE;
        m_request.wFieldC2 = (WORD)pOption->dwValue;
        m_request.byType   = UIEVENT_STRUCTURE;
        g_InterfaceNetSender.SendUIEvent(&m_request);
        return TRUE;
    }

    case OPTION_FORTRESS_SMITH:
    {
        // The smith of the own guild's fortress only.
        const LWString strOwnFortressGuild =
            g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress());
        if ( !(g_charDependentData.GetGuild()->strName == strOwnFortressGuild) )
        {
            g_pCGInterface->ShowSystemMessage(16, 19486, COLOR_SYSTEM_MSG, 0, 1);
            return TRUE;
        }
        if ( pOption->dwValue == 1 )
        {
            m_request.byType = UIEVENT_SMITH_PRODUCT;
            g_InterfaceNetSender.SendUIEvent(&m_request);
        }
        else if ( pOption->dwValue == 2 )
        {
            // Repair everything (the store's repair-all box).
            if ( g_pCGInterface->GetWnd304() )
                g_pCGInterface->ToggleFortressMakeItemWnd(0, 0);
            g_pCGInterface->ShowInventoryPanel();
            const int nCost = g_pCGInterface->GetMainPopup()->GetEquipment()->SumEquipmentRepairCost()
                            + MainInventory()->SumRepairCost();
            if ( nCost )
            {
                CIFMessageBox* pBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
                    reinterpret_cast<CGWnd*>(g_pCGInterface), CIFMessageBox::MSGBOX_REPAIR_ALL, 0, g_dwLocalPlayerGID,
                    LWString(L""));
                if ( pBox )
                {
                    pBox->SetNumber(nCost);
                    pBox->AddToTopLevelList();
                }
            }
            else
            {
                g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_STRGERR_THERE_IS_NO_ITEM_TO_REPAIR"));
            }
        }
        return TRUE;
    }

    case OPTION_FORTRESS_TRAINING:
        if ( pOption->dwValue == 1 )
        {
            m_request.byType = UIEVENT_TRAINING;
            g_InterfaceNetSender.SendUIEvent(&m_request);
        }
        return TRUE;

    default:
        return FALSE;
    }
}

// 0x700200
void CIF_NPCTalk::AddFortressMenuOptions(int* pIndex)
{
    if ( HasFunction(FUNC_FORTRESS_MANAGER) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_MANAGER, 0);
    if ( HasFunction(FUNC_FORTRESS_OFFICIAL) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_OFFICIAL, 0);
    if ( HasFunction(FUNC_FORTRESS_AIDE) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_BATTLEAIDE, 0);
    if ( HasFunction(FUNC_FORTRESS_SMITH) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_SMITH, 0);
    if ( HasFunction(FUNC_FORTRESS_TRAINING) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_TRAINING, 0);
    if ( HasFunction(FUNC_FORTRESS_STRUCT) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_STRUCTURE, 0);
    if ( HasFunction(FUNC_FORTRESS_DUNGEON) )
        AddFortressOptions(pIndex, OPTION_FORTRESS_DUNGEON_EXIT, 0);
}

// --- the NPC menu ---------------------------------------------------------------------------------

// 0x7001A0
void CIF_NPCTalk::FinishMenu(int nIndex)
{
    if ( m_bAppendEndLine )
    {
        AddMenuOption(nIndex, OPTION_END_TALK, 0);
        m_bAppendEndLine = 0;
    }
    if ( g_pLocalPlayer->GetAreaId() == AREA_DEFAULT || !m_setNpcFunctions.empty() )
    {
        GetParent()->SetVisible(1);
        m_pScroll->SetPos(0);
    }
}

// 0x700440
int CIF_NPCTalk::BuildNpcMenu()
{
    m_bRequestSent = 0;
    int nIndex = 1;
    const DWORD dwNpcRefObjId = GetNpcWindow()->GetNpcRefObjId();
    CIGIDObject* pSelected = CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());
    SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(dwNpcRefObjId);
    SNPCChatRecord* pChat = g_GlobalDataManager.GetMessageTipData(dwNpcRefObjId);

    // The dialog text: the NPC's message tip.
    if ( pChat && !pChat->strMsg1StrID.empty() )
    {
        const LWString strTip(*g_TextStringManager.GetText(pChat->strMsg1StrID));
        const LWString strTip2(*g_TextStringManager.GetText(pChat->strMsg2StrID));   // not shown
        SetDialogText(strTip);
    }
    else
    {
        SetDialogText(LWString(L""));
    }
    if ( m_setNpcFunctions.empty() && !pChat )
        return 1;

    const LWString strSpace(L" ");
    wchar_t szInfo[255];

    // A fortress shop: the tax of the fortress.
    if ( pRecord->strAssocFile1 != "xxx" && !pRecord->strAssocFile1.empty() && m_request.dwSenderId )
    {
        const LWString strFortress = g_GlobalDataManager.GetSiegeFortressName(m_request.dwSenderId);
        swprintf_s(szInfo, 255, Text(L"SN_FORTRESS_SHOP_TAX"), strFortress.c_str(), (int)(short)m_request.wField0C);
        m_pTalkList->AddTextW(LWString(szInfo), 0, COLOR_INFO, COLOR_INFO, COLOR_INFO, 0, 1);
        m_pTalkList->AddTextW(strSpace, 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
    }

    AddFortressMenuOptions(&nIndex);

    // A trader at the special price shop: the safe trade progress.
    if ( HasFunction(FUNC_SPECIAL_PRICE) && g_pLocalPlayer->GetJobType() == 1 )
    {
        const SDungeonState state = g_pLocalPlayer->m_dungeonState;
        if ( !state.byUnknown0 )
        {
            swprintf_s(szInfo, 255, Text(L"UIIT_MSG_SAFETRADE_PROGRESS_NUMBER"), state.byUnknown2, state.byUnknown1);
            m_pTalkList->AddTextW(LWString(szInfo), 0, COLOR_INFO, COLOR_INFO, COLOR_INFO, 0, 1);
            m_pTalkList->AddTextW(strSpace, 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
        }
    }
    if ( HasFunction(FUNC_XMAS_EVENT) )
        SetDialogText(*g_TextStringManager.GetText(L"UIIT_MSG_XMAS_EVENT_SO-OK"));
    if ( HasFunction(FUNC_TALK) )
        nIndex = AddMenuOption(nIndex, OPTION_TALK, 0);
    if ( HasFunction(FUNC_SHOP) )
    {
        // The guild shop needs the guild flag, the training camp shop the camp leader (the function
        // ids 24 / 25 are only looked up).
        bool bShop = true;
        if ( HasFunction(FUNC_GUILD) )
            bShop = g_charDependentData.IsGuildByte04Set();
        else if ( HasFunction(FUNC_STORAGE) )
            bShop = g_charDependentData.GetTrainingCamp()->strName == g_pLocalPlayer->GetCharName();   // inlined 0x989D20
        if ( bShop )
            nIndex = AddMenuOption(nIndex, OPTION_SHOP, 0);
    }
    if ( HasFunction(FUNC_STORAGE) )
    {
        nIndex = AddMenuOption(nIndex, OPTION_STORAGE, 0);
        if ( !g_charDependentData.GetTrainingCamp()->byValue20 && g_pLocalPlayer->m_byLevel >= 60 )
            nIndex = AddMenuOption(nIndex, OPTION_TRAINING_CAMP_OPEN, 0);
        nIndex = AddMenuOption(nIndex, OPTION_TRAINING_CAMP_RANKING, 0);
    }
    if ( HasFunction(FUNC_MAGIC_OPTION) )
        nIndex = AddMenuOption(nIndex, OPTION_MAGIC_OPTION_ENCHANT, 0);
    if ( HasFunction(FUNC_RECALL_POSITION) )
        nIndex = AddMenuOption(nIndex, OPTION_RECALL_POSITION, 0);
    if ( HasFunction(FUNC_RESURRECT_POS) )
        nIndex = AddMenuOption(nIndex, OPTION_RESURRECT_POSITION, 0);
    if ( HasFunction(FUNC_TELEPORT) )
    {
        // The desert gates show how the users are split between the two sides (30 users or more).
        if ( CTeleportBuilding* pBuilding = g_GlobalDataManager.FindTeleportBuilding(dwNpcRefObjId) )
        {
            const LWString& strCode = pBuilding->GetRecord()->strCodeName;
            if ( strCode == L"STORE_DESERT_MERCHANT_HUNTER_GATE" || strCode == L"STORE_DESERT_THIEF_GATE" )
            {
                const WORD wTotal = (WORD)(m_wGateUsersHunterSide + m_wGateUsersThiefSide);
                if ( wTotal >= 30 )
                {
                    const BYTE byHunterPercent =
                        (BYTE)(int)((float)m_wGateUsersHunterSide / (float)wTotal * 100.0f);
                    const BYTE byThiefPercent = (BYTE)(100 - byHunterPercent);
                    wchar_t szPercent[31];
                    LWString strLine = *g_TextStringManager.GetText(L"UIIT_PAG_COMPANY_MERCHANT") + L" / "
                                     + *g_TextStringManager.GetText(L"UIIT_PAG_COMPANY_HENTER");
                    swprintf_s(szPercent, 31, L" %d%%", byHunterPercent);
                    strLine.append(szPercent);
                    m_pTalkList->AddTextW(strLine, 0, COLOR_INFO, COLOR_INFO, COLOR_INFO, 0, 1);
                    strLine.assign(*g_TextStringManager.GetText(L"UIIT_PAG_COMPANY_THIEF"), 0, LWString::npos);
                    swprintf_s(szPercent, 31, L" %d%%", byThiefPercent);
                    strLine.append(szPercent);
                    m_pTalkList->AddTextW(strLine, 0, COLOR_INFO, COLOR_INFO, COLOR_INFO, 0, 1);
                    m_pTalkList->AddTextW(strSpace, 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
                }
            }
        }
        nIndex = AddMenuOption(nIndex, OPTION_TELEPORT, 0);
    }
    if ( HasFunction(FUNC_BLANK) )
        nIndex = AddMenuOption(nIndex, OPTION_BLANK, 0);
    if ( HasFunction(FUNC_REVERSE_PORTAL) && pSelected->IsKindOf(&g_CICNPCRuntimeClass) )
        AddReversePortalOptions(&nIndex);
    if ( HasFunction(FUNC_GUILD) )
    {
        if ( g_charDependentData.IsGuildByte04Set() )
        {
            if ( g_charDependentData.IsGuildMaster(g_pLocalPlayer->GetCharName()) )
            {
                nIndex = AddMenuOption(nIndex, OPTION_GUILD_LEVEL_UP, 0);
                nIndex = AddMenuOption(nIndex, OPTION_GUILD_BREAK, 0);
                nIndex = AddMenuOption(nIndex, OPTION_MASTER_LEAVE, 0);
                nIndex = AddMenuOption(nIndex, OPTION_GUILD_COMPENSATION, 0);
            }
            else
            {
                nIndex = AddMenuOption(nIndex, OPTION_GUILD_SECESSION, 0);
            }
            nIndex = AddMenuOption(nIndex, g_charDependentData.GetPendingVoteValue() ? OPTION_MASTER_RELEASE_VOTE
                                                                                    : OPTION_MASTER_RELEASE, 0);
            nIndex = AddMenuOption(nIndex, OPTION_GUILD_WAREHOUSE, 0);
            nIndex = AddMenuOption(nIndex, OPTION_GUILD_GP_HISTORY, 0);
        }
        else
        {
            nIndex = AddMenuOption(nIndex, OPTION_GUILD_CREATE, 0);
        }
    }
    if ( HasFunction(FUNC_XMAS_EVENT) )
        nIndex = AddMenuOption(nIndex, OPTION_XMAS_EVENT_CHANGE, 0);
    if ( HasFunction(FUNC_WITHDRAW_SKILL) )
        nIndex = AddMenuOption(nIndex, OPTION_WITHDRAW_SKILL, 0);
    if ( HasFunction(FUNC_JOB_TRADER) )
        nIndex = AddJobMenuOptions(nIndex, 1);
    if ( HasFunction(FUNC_JOB_HUNTER) )
        nIndex = AddJobMenuOptions(nIndex, 3);
    if ( HasFunction(FUNC_JOB_THIEF) )
        nIndex = AddJobMenuOptions(nIndex, 2);
    if ( HasFunction(FUNC_GACHA_MACHINE) )
        nIndex = AddMenuOption(nIndex, OPTION_GACHA_MACHINE, 0);
    if ( HasFunction(FUNC_GACHA_OPERATOR) )
        nIndex = AddMenuOption(nIndex, OPTION_GACHA_OPERATOR, 0);
    if ( HasFunction(FUNC_OPEN_MARKET) )
        nIndex = AddMenuOption(nIndex, OPTION_OPEN_MARKET, 0);
    if ( HasFunction(FUNC_SPECIAL_PRICE) )
        nIndex = AddMenuOption(nIndex, OPTION_SPECIAL_PRICE_INFO, 0);
    if ( HasFunction(FUNC_RUNTIME_TELEPORT) && pSelected->IsKindOf(&g_CITeleportGateRuntimeClass) )
        nIndex = AddMenuOption(nIndex, OPTION_RUNTIME_TELEPORT, 0);
    if ( HasFunction(FUNC_PARTY_SUMMON) )
        nIndex = AddMenuOption(nIndex, OPTION_PARTY_SUMMON, 0);
    if ( HasFunction(FUNC_DUNGEON_EXIT) )
        nIndex = AddMenuOption(nIndex, OPTION_DUNGEON_EXIT, 0);

    // The end line, unless the interface is in the busy state 2.
    if ( g_pCGInterface->m_set4FC.find(2) == g_pCGInterface->m_set4FC.end() )
        m_bAppendEndLine = 1;
    return nIndex;
}

// 0x701540
void CIF_NPCTalk::ShowNpcMenu()
{
    SetDialogText(m_strDialogText);
    FinishMenu(BuildNpcMenu());
}

// 0x701560
void CIF_NPCTalk::ShowGuildSoldierAbilityMenu(int* pIndex)
{
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    // The text names the abilities the guild soldiers have.
    const BYTE byAbilities = pGuild->bySoldierAbilities;
    static const struct { BYTE byBit; const wchar_t* pszKey; } s_aOwned[] =
    {
        { 0x01, L"UIIT_MSG_GUILD_SOLDIER_ABILITY_DEFENSE" },
        { 0x02, L"UIIT_MSG_GUILD_SOLDIER_ABILITY_ATTACK" },
        { 0x04, L"UIIT_MSG_GUILD_SOLDIER_ABILITY_HIT" },
        { 0x08, L"UIIT_MSG_GUILD_SOLDIER_ABILITY_HEALTH" },
        { 0x10, L"UIIT_MSG_GUILD_SOLDIER_ABILITY_TOLERANCE" },
    };
    LVector<LWString>::Type vecOwned;
    for ( int i = 0; i < (int)(sizeof(s_aOwned) / sizeof(s_aOwned[0])); ++i )
    {
        if ( byAbilities & s_aOwned[i].byBit )
            vecOwned.push_back(LWString(Text(s_aOwned[i].pszKey)));
    }
    LWString strText;
    wchar_t szText[255];
    switch ( vecOwned.size() )
    {
    case 0:
        strText.assign(Text(L"UIIT_MSG_GUILD_SOLDIER_ABILITY_ZERO"));
        break;
    case 1:
        swprintf_s(szText, 255, Text(L"UIIT_MSG_GUILD_SOLDIER_ABILITY_ONE"), vecOwned.at(0).c_str());
        strText.assign(szText);
        break;
    case 2:
        swprintf_s(szText, 255, Text(L"UIIT_MSG_GUILD_SOLDIER_ABILITY_TWO"), vecOwned.at(0).c_str(),
                   vecOwned.at(1).c_str());
        strText.assign(szText);
        break;
    default:
        break;
    }
    SetDialogText(strText);
    GetNpcWindow()->GetNpcRefObjId();   // read, not used

    static const struct { DWORD dwValue; const wchar_t* pszKey; } s_aLines[] =
    {
        { 1, L"UIIT_CTL_GUILD_SOLDIER_ABILITY_DEFENSE" },
        { 2, L"UIIT_CTL_GUILD_SOLDIER_ABILITY_ATTACK" },
        { 4, L"UIIT_CTL_GUILD_SOLDIER_ABILITY_HIT" },
        { 8, L"UIIT_CTL_GUILD_SOLDIER_ABILITY_HEALTH" },
        { 0, L"UIIT_CTL_GUILD_SOLDIER_ABILITY_INITIALIZE" },
    };
    for ( int i = 0; i < (int)(sizeof(s_aLines) / sizeof(s_aLines[0])); ++i )
    {
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwValue = s_aLines[i].dwValue;
        pOption->dwKind  = 1;
        pOption->dwType  = OPTION_GUILD_SOLDIER;
        const LWString strName(Text(s_aLines[i].pszKey));
        wchar_t szLine[511];
        swprintf_s(szLine, 511, L"%d. %s", *pIndex, strName.c_str());
        m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        if ( i + 1 < (int)(sizeof(s_aLines) / sizeof(s_aLines[0])) )
            ++*pIndex;
    }
    AddMenuOption(++*pIndex, OPTION_END_TALK, 0);
    m_pScroll->SetPos(0);
}

// --- prices ---------------------------------------------------------------------------------------

// 0x6FC910
__int64 CIF_NPCTalk::GetDiscountedPrice(__int64 n64Price, bool bIncrease)
{
    const DWORD dwNpcRefObjId = GetNpcWindow()->GetNpcRefObjId();
    CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());          // not used
    SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordById(dwNpcRefObjId);
    g_GlobalDataManager.GetMessageTipData(dwNpcRefObjId);                        // not used
    SGuildRecord* pGuild = g_pLocalPlayer->GetGuild();
    short& nPercent = reinterpret_cast<short&>(m_request.wField0C);
    if ( pGuild && pRecord )
    {
        // The NPC's fortress (its record's link id) is the guild's: no tax.
        if ( g_GlobalDataManager.FindFortressIdByGuildName(LWString(pGuild->strName)) == pRecord->dwLinkID )
        {
            if ( nPercent > 0 )
                nPercent = 0;
        }
        else
        {
            // The owner of the fortress is an alliance guild: no tax either.
            const LWString strOwner = g_GlobalDataManager.GetFortressGuildName(pRecord->dwLinkID);
            LMap<DWORD, SAllianceGuild*>::Type& mapAlliance = g_charDependentData.GetGuild()->mapAllianceGuilds;
            for ( LMap<DWORD, SAllianceGuild*>::Type::iterator it = mapAlliance.begin(); it != mapAlliance.end(); ++it )
            {
                if ( it->second->strName == strOwner && nPercent > 0 )
                    nPercent = 0;
            }
        }
    }
    const int nRate = nPercent;
    const __int64 n64Change = (__int64)(unsigned __int64)((double)nRate / 100.0 * (double)n64Price);
    return bIncrease ? n64Change + n64Price : n64Price - n64Change;
}

// --- the teleport list of a packet ----------------------------------------------------------------

// 0x6FAC20
int CIF_NPCTalk::AppendTeleportOptions(CMsgStreamBuffer* pMsg, int nIndex)
{
    CIF_NPCWindow* pWnd = GetNpcWindow();
    CIGIDObject* pNpc = CIGIDObject::GetGidObject(pWnd->GetNpcUniqueId());
    if ( pNpc->IsKindOf(&g_CITeleportGateRuntimeClass) && static_cast<CITeleportGate*>(pNpc)->HasRequiredItem() )
    {
        // The gate's tooltip; its last line in the information colour.
        LVector<LWString>::Type vecLines;
        static_cast<CITeleportGate*>(pNpc)->BuildTooltip(&vecLines);
        const int nLines = (int)vecLines.size();
        for ( int i = 0; i < nLines; ++i )
        {
            if ( i == nLines - 1 )
                m_pTalkList->AddTextW(vecLines.at(i), 0, COLOR_INFO, COLOR_INFO, COLOR_INFO, 0, 2);
            else
                m_pTalkList->AddTextW(vecLines.at(i), 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
        }
        m_pTalkList->AddTextW(LWString(L"  "), 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
    }

    // The Seth shrine gate: its entrance numbers.
    CTeleportBuilding* pBuilding = g_GlobalDataManager.FindTeleportBuilding(pWnd->GetNpcRefObjId());
    if ( pBuilding && pBuilding->GetRecord()->strCodeName == L"INS_TEMPLE_SETH_TELEPORT" )
    {
        const LWString strSpace(L" ");
        wchar_t szEntrance[63];
        swprintf_s(szEntrance, 63, Text(L"UIIT_STT_EGYPT_SHRINE_SETH_ENTRANCE_NUMBER"), m_byShrineEntranceCurrent,
                   m_byShrineEntranceNext);
        m_pTalkList->AddTextW(LWString(szEntrance), 0, COLOR_INFO, COLOR_INFO, COLOR_INFO, 0, 1);
        m_pTalkList->AddTextW(strSpace, 0, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, 0, 1);
    }

    BYTE byCount = 0;
    *pMsg >> byCount;
    for ( BYTE i = 0; i < byCount; ++i )
    {
        wchar_t szNumber[128];
        swprintf_s(szNumber, 128, L"%d. ", nIndex);
        LWString strLine(szNumber);
        BYTE byKind = 0;
        *pMsg >> byKind;
        if ( byKind == 0 )
        {
            strLine.append(*g_TextStringManager.GetText(L"SN_TALK_COMMON_INS_WADDUNGOT"));
        }
        else if ( byKind == 1 )
        {
            LString strKey;
            *pMsg >> strKey;
            strLine.append(*g_TextStringManager.GetText(MultiToLWString(strKey)));
        }
        else if ( byKind == 2 )
        {
            // A region (a dungeon when bit 15 is set) and the position in it.
            NavPlace place;
            place.dw00      = 0;
            place.dw04      = 0;
            place.wRegionID = 0;
            place.w0A       = 0;     // not set by the original (stack residue)
            pMsg->ReadBytes(&place.wRegionID, 2);
            int anPos[3] = { 0, 0, 0 };
            pMsg->ReadBytes(anPos, 12);
            place.x = (float)anPos[0];
            place.y = (float)anPos[1];
            place.z = (float)anPos[2];

            wchar_t szName[64];
            wchar_t szRegion[32];
            if ( (place.wRegionID & 0x8000) && g_pLocalPlayer->m_wRegionId == place.wRegionID )
            {
                // The dungeon the player is in: the name of the interior at the position.
                // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slot 11).
                if ( g_pRegionManager->ResolveCell(&place, NULL) )
                {
                    SNavCellView* pCell = reinterpret_cast<SNavCellView*>(place.dw00);
                    const int nInterior = pCell->vfptr->GetInteriorIndex(pCell, place.dw04);
                    IDungeonObj* pDungeon = g_World.m_pDungeon;   // 0x01103CC6
                    const int nName = pDungeon->GetBlock((unsigned)nInterior)->GetNameIndex();
                    LVector<LString>::Type* pNames = pDungeon->GetStringListA();   // the dungeon names
                    const LWString strCode = MultiToLWString(pNames->at(nName));
                    swprintf_s(szName, 64, L"%s", g_TextStringManager.GetText(strCode)->c_str());
                }
                else
                {
                    swprintf_s(szName, 64, L"%s", Text(L"UIIT_CTL_GUILD_DONOTKNOW"));
                }
            }
            else
            {
                // The region's own text key (its number).
                swprintf_s(szRegion, 32, L"%d", place.wRegionID);
                swprintf_s(szName, 64, L"%s", Text(szRegion));
            }
            wchar_t szText[128];
            swprintf_s(szText, 128, Text(L"UIIT_CTL_TELEPORT_FREE_RESULT"), szName);
            strLine.append(szText, wcslen(szText));
        }
        // Every line selects the instance teleport (value 0).
        SNPCTalkOption* pOption = new SNPCTalkOption;
        pOption->dwType = OPTION_RUNTIME_TELEPORT;
        pOption->bySub  = 0;
        pOption->dwKind = 0;
        m_pTalkList->AddTextW(strLine, (DWORD_PTR)pOption, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        ++nIndex;
    }
    return nIndex;
}

// --- the selected line ----------------------------------------------------------------------------

// 0x703F10 (control 10, notification 0x806D; `retn 8`)
char CIF_NPCTalk::OnTalkListSelected(int /*nParam1*/, int /*nParam2*/)
{
    return OnSelectOption();
}

// 0x7020C0
char CIF_NPCTalk::OnSelectOption()
{
    const DWORD dwNpcId = GetNpcWindow()->GetNpcUniqueId();
    SNPCTalkOption* pOption = GetSelectedOption();
    if ( !pOption )
        return 0;
    if ( HandleFortressOption(pOption) )
        return 1;

    switch ( pOption->dwType )
    {
    case OPTION_END_TALK:
        g_pCGInterface->SendNpcCloseRequest();
        break;

    case OPTION_SHOP:
    {
        // The guild shop needs guild level 3; the fortress aide shop the guild master or a member
        // with role 1 / 4.
        if ( HasFunction(FUNC_GUILD) && g_charDependentData.GetGuild()->byLevel < 3 )
        {
            const LWString strLimit(Text(L"UIIT_MSG_GUILD_STORE_LIMIT"));
            g_pCGInterface->ShowNotificationIfNonEmpty(&strLimit);
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_GUILD_STORE_LIMIT"));
            break;
        }
        if ( HasFunction(FUNC_FORTRESS_AIDE) )
        {
            if ( !g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName())
                 && !g_charDependentData.IsGuildMemberWithRole4(g_pLocalPlayer->GetCharName()) )
                break;
        }
        if ( pOption->dwKind == 0 && GetNpcWindow()->CloseWindow() )
        {
            g_pCGInterface->m_dw644 = 1;   // inlined 0x778C10
            SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, HasFunction(FUNC_SPECIAL_PRICE) ? SELECT_SPECIAL_SHOP : SELECT_SHOP);
        }
        break;
    }

    case OPTION_STORAGE:
        GetNpcWindow()->SetVisible(0);
        if ( static_cast<CIFStorageRoom*>(InterfaceWindow(WND_STORAGE))->IsActive() )
        {
            g_pCGInterface->m_dw644 = 2;   // inlined 0x778C10
            SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_STORAGE);
        }
        else
        {
            SendNpcRequest(OPCODE_STORAGE_OPEN, dwNpcId, 0);
        }
        break;

    case OPTION_TALK:
        SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_TALK);
        break;

    case OPTION_RECALL_POSITION:
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(reinterpret_cast<CGWnd*>(g_pCGInterface),
                                                                 CIFMessageBox::MSGBOX_SET_REBIRTH_POINT, 0, dwNpcId,
                                                                 LWString(L""));
        ShowNpcMenu();
        break;

    case OPTION_TELEPORT:
        if ( pOption->dwKind == 0 )
        {
            int nIndex = 1;
            ShowTeleportList(&nIndex);
        }
        else if ( pOption->dwKind == 1 )
        {
            // During a fortress war only the fortress of the own guild (when it holds the siege) may
            // be reached through the fortress gates.
            if ( SGuildInfo* pGuild = g_charDependentData.GetGuild() )
            {
                const DWORD dwGuildFortress = pGuild->dwFortressId;
                if ( g_GlobalDataManager.IsFortressWarActive(dwGuildFortress) )
                {
                    CTeleportData* pTeleport = g_GlobalDataManager.FindTeleportData(
                        g_GlobalDataManager.FindTeleportIdByObjectId(GetNpcWindow()->GetNpcRefObjId()));
                    if ( pTeleport )
                    {
                        SObjectDefinition* pGate =
                            g_GlobalDataManager.FindObjectRecordById(pTeleport->GetData()->nAssocRefObjID);
                        if ( pGate )
                        {
                            const DWORD dwGateFortress =
                                g_GlobalDataManager.FindMapCategoryIdByName(MultiToLWString(pGate->strAssocFile2));
                            if ( dwGateFortress )
                            {
                                if ( dwGateFortress != dwGuildFortress )
                                {
                                    g_pCGInterface->ShowSystemMessage(13, 7196, COLOR_SYSTEM_MSG, 0, 1);
                                    break;
                                }
                                const DWORD dwSiege = g_GlobalDataManager.GetMap5E4Value(dwGateFortress);
                                if ( !g_charDependentData.IsSiegeGuild(pGuild->dwGuildId) && dwSiege )
                                {
                                    g_pCGInterface->ShowSystemMessage(13, 7198, COLOR_SYSTEM_MSG, 0, 1);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if ( pOption->bEnabled )
            {
                g_InterfaceNetSender.SendTeleportRequest(dwNpcId, pOption->dwValue, 2);
                SetGateUserCounts(0, 0);
                SetShrineEntrance(0, 0);
            }
        }
        break;

    case OPTION_SKILL_RECOVER:
        if ( pOption->dwKind == 0 )
        {
            // The two recover lines (weapon / force skills).
            SetDialogText(m_strDialogText);
            SNPCTalkOption* pWeapon = new SNPCTalkOption;
            LWString strLine(L"1. ");
            strLine.append(*g_TextStringManager.GetText(L"UIIT_PAG_WEAPON_SKILL_RECOVER"));
            pWeapon->dwType  = OPTION_SKILL_RECOVER;
            pWeapon->dwKind  = 1;
            pWeapon->dwValue = 0;
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pWeapon, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
            strLine.assign(L"2. ");
            strLine.append(*g_TextStringManager.GetText(L"UIIT_PAG_FORCE_SKILL_RECOVER"));
            SNPCTalkOption* pForce = new SNPCTalkOption;
            pForce->dwType  = OPTION_SKILL_RECOVER;
            pForce->dwKind  = 1;
            pForce->dwValue = 1;
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pForce, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
            m_pScroll->SetPos(0);
        }
        break;

    case OPTION_SCRIPT_ANSWER:
        // One answer per question (until the next menu clears the flag).
        if ( !m_bRequestSent )
        {
            m_bRequestSent = 1;
            if ( BeginNetRequest(OPCODE_SCRIPT_ANSWER, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_SCRIPT_ANSWER);
                msg.BeginWrite();
                msg << (BYTE)pOption->dwValue;
                msg.BeginRead();
                SendNetMessage(&msg);
            }
        }
        break;

    case OPTION_RESURRECT_POSITION:
        g_InterfaceNetSender.SendTeleportRequest(dwNpcId, 0, 1);
        break;

    case OPTION_GUILD_CREATE:
        OpenInputMsgBox(CIFMessageBox::INPUTBOX_GUILD_NAME);
        break;

    case OPTION_GUILD_BREAK:
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(reinterpret_cast<CGWnd*>(g_pCGInterface),
                                                                 CIFMessageBox::MSGBOX_GUILD_BREAK, 0, dwNpcId,
                                                                 LWString(L""));
        ShowNpcMenu();
        break;

    case OPTION_XMAS_EVENT_CHANGE:
        g_InterfaceNetSender.RequestWinterEventExchange();
        break;

    case OPTION_WITHDRAW_SKILL:
        SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_WITHDRAW_SKILL);
        break;

    case OPTION_GUILD_LEVEL_UP:
        if ( !InterfaceWindow(WND_GUILD_LEVEL_UP_49) )   // inlined 0x7995D0
            g_pCGInterface->ToggleGuildLevelUpWnd(1);
        break;

    case OPTION_MASTER_LEAVE:
        g_pCGInterface->ToggleGuildMasterLeaveWnd(1);
        break;

    case OPTION_MASTER_RELEASE:
        CreateSimpleMsgBoxByType(BOX_MASTER_RELEASE);
        break;

    case OPTION_MASTER_RELEASE_VOTE:
        if ( SGuildVote* pVote = g_charDependentData.FindVoteByType(0) )
        {
            if ( pVote->byState )
                g_pCGInterface->ToggleGuildMasterElectionWnd(1, pVote->dwVoteId, pVote->dwValue0C);
            else
                g_InterfaceNetSender.SendGuildMasterReleaseVote(pVote->dwVoteId);
        }
        break;

    case OPTION_GUILD_COMPENSATION:
        g_InterfaceNetSender.SendGuildWarCompensation(dwNpcId);
        break;

    case OPTION_GUILD_SECESSION:
        if ( g_charDependentData.IsGuildByte04Set() )
        {
            g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(reinterpret_cast<CGWnd*>(g_pCGInterface),
                                                                     CIFMessageBox::MSGBOX_GUILD_SECESSION, 0, dwNpcId,
                                                                     LWString(L""));
            ShowNpcMenu();
        }
        break;

    case OPTION_GUILD_WAREHOUSE:
        GetNpcWindow()->SetVisible(0);
        SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_GUILD_STORAGE);
        break;

    case OPTION_JOB_JOIN:
        if ( !g_pLocalPlayer->GetJobType() )
        {
            if ( CIFMessageBox* pBox = CreateSimpleMsgBoxByType(BOX_JOB_JOIN) )
                pBox->SetParam("tri_job_type", pOption->bySub);
        }
        break;

    case OPTION_JOB_WITHDRAW:
        if ( g_pLocalPlayer->GetJobType() )
            CreateSimpleMsgBoxByType(BOX_JOB_WITHDRAW);
        break;

    case OPTION_JOB_ALIAS_CREATE:
        g_pCGInterface->ToggleJobAliasWnd(1, 0, dwNpcId);
        break;

    case OPTION_JOB_ALIAS_MODIFY:
        g_pCGInterface->ToggleJobAliasWnd(1, 1, dwNpcId);
        break;

    case OPTION_JOB_RANK:
        // The ranking rows are asked for once; afterwards the window shows the kept ones.
        if ( LList<SGInterfaceTextRowA>::Type* pRows = g_pCGInterface->GetTextRowListA(pOption->bySub) )
        {
            if ( pRows->empty() )
                g_InterfaceNetSender.SendJobRankRequest(dwNpcId, pOption->bySub, 0);
            else
                g_pCGInterface->ToggleJobActiveRankWnd(1, pOption->bySub);
        }
        break;

    case OPTION_JOB_CONTRIBUTION_RANK:
        if ( LList<SGInterfaceTextRowB>::Type* pRows = g_pCGInterface->GetTextRowListB(pOption->bySub) )
        {
            if ( !pRows->empty() )
                g_pCGInterface->ToggleJobContributionRankWnd(1, pOption->bySub);
            else
                g_InterfaceNetSender.SendJobRankRequest(dwNpcId, pOption->bySub, 1);
        }
        break;

    case OPTION_JOB_OUTCOME_HUNTER:
        g_InterfaceNetSender.SendJobOutcomeRequest(dwNpcId, 0);
        break;

    case OPTION_JOB_OUTCOME:
        g_InterfaceNetSender.SendJobOutcomeRequest(dwNpcId, 1);
        break;

    case OPTION_JOB_INFO_OLD:
        g_InterfaceNetSender.SendJobInfoOldRequest(dwNpcId);
        break;

    case OPTION_GACHA_MACHINE:
        g_pCGInterface->m_dwTalkNpcId = dwNpcId;   // inlined 0x7789E0
        SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_GACHA_MACHINE);
        break;

    case OPTION_GACHA_OPERATOR:
        if ( HasGachaCoinInInventory() )
        {
            // A gacha coin: the inventory opens and the operator takes it.
            g_pCGInterface->ShowInventoryPanel();
            if ( BeginNetRequest(OPCODE_GACHA_OPERATOR, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_GACHA_OPERATOR);
                msg.BeginWrite();
                msg << dwNpcId;
                msg.BeginRead();
                SendNetMessage(&msg);
            }
            GetNpcWindow()->CloseWindow();
        }
        else
        {
            // No coin: the operator says so; one confirm line.
            m_strDialogText.clear();
            m_strDialogText.assign(*g_TextStringManager.GetText(L"SN_TALK_CH_GACHA_OPERATOR_3"), 0, LWString::npos);
            SetDialogText(m_strDialogText);
            SNPCTalkOption* pConfirm = new SNPCTalkOption;
            LWString strLine(L"1. ");
            strLine.append(*g_TextStringManager.GetText(L"UIIT_CTL_CONFIRM"));
            pConfirm->dwType  = OPTION_END_TALK;
            pConfirm->dwKind  = 0;
            pConfirm->dwValue = 0;
            m_pTalkList->AddTextW(strLine, (DWORD_PTR)pConfirm, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        }
        break;

    case OPTION_GUILD_SOLDIER:
    {
        SGuildInfo* pGuild = g_charDependentData.GetGuild();
        if ( pOption->dwKind == 0 )
        {
            if ( pGuild->byLevel >= 4 )
            {
                int nIndex = 1;
                ShowGuildSoldierAbilityMenu(&nIndex);
            }
            else
            {
                g_pCGInterface->ShowSystemMessage(16, 19538, COLOR_SYSTEM_MSG, 0, 1);
            }
            break;
        }
        if ( pOption->dwKind != 1 )
            break;
        // Learn the ability bit dwValue (0: reset them): at most two, each once.
        const BYTE byAbilities = pGuild->bySoldierAbilities;
        const BYTE byWanted    = (BYTE)pOption->dwValue;
        if ( !byAbilities && !byWanted )
        {
            const LWString strError(Text(L"UIIT_MSG_GUILD_SOLDIER_ABILITY_INITIALIZE_ERROR"));
            g_pCGInterface->ShowNotificationIfNonEmpty(&strError);
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_GUILD_SOLDIER_ABILITY_INITIALIZE_ERROR"));
            break;
        }
        BYTE byOwned = 0;
        bool bAlreadyOwned = false;
        for ( BYTE byBit = 0x01; byBit <= 0x10; byBit <<= 1 )
        {
            if ( !(byAbilities & byBit) )
                continue;
            if ( byWanted == byBit )
            {
                bAlreadyOwned = true;
                break;
            }
            ++byOwned;
        }
        if ( bAlreadyOwned )
        {
            g_pCGInterface->ShowSystemMessage(16, 19540, COLOR_SYSTEM_MSG, 0, 1);
            break;
        }
        if ( byOwned >= 2 && byWanted )
        {
            g_pCGInterface->ShowSystemMessage(16, 19539, COLOR_SYSTEM_MSG, 0, 1);
            break;
        }
        SendNpcRequest(OPCODE_SOLDIER_ABILITY, dwNpcId, byWanted);
        break;
    }

    case OPTION_RUNTIME_TELEPORT:
        g_pCGInterface->SendNpcCloseRequest();
        BSDebugOutput("Runtime Teleport ( instance quest dungeon ): ");
        g_pGameProcess->SetState(2);   // inlined 0x84AB10
        if ( BeginNetRequest(OPCODE_RUNTIME_TELEPORT, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_RUNTIME_TELEPORT);
            const BYTE byMode  = 3;
            const BYTE byValue = (BYTE)pOption->dwValue;
            msg.BeginWrite();
            msg << dwNpcId;
            msg << byMode;
            msg << byValue;
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        break;

    case OPTION_REVERSE_PORTAL:
        if ( pOption->dwValue == 1 )
            g_InterfaceNetSender.SendTeleportRequest(dwNpcId, 2, 5);
        else if ( pOption->dwValue == 2 )
            g_InterfaceNetSender.SendTeleportRequest(dwNpcId, 3, 5);
        GetNpcWindow()->CloseWindow();
        break;

    case OPTION_TRAINING_CAMP_OPEN:
        CreateSimpleMsgBoxByType(BOX_TRAINING_CAMP_OPEN);
        break;

    case OPTION_TRAINING_CAMP_RANKING:
        g_InterfaceNetSender.SendTrainingCampRanking(dwNpcId);
        break;

    case OPTION_MAGIC_OPTION_ENCHANT:
        if ( GetNpcWindow()->CloseWindow() )
            SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_MAGIC_OPTION);
        break;

    case OPTION_FLAG_WAR:
        GetNpcWindow()->CloseWindow();
        if ( g_pLocalPlayer->m_byLevel >= 20 )
        {
            if ( BeginNetRequest(OPCODE_FLAG_WAR_JOIN, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_FLAG_WAR_JOIN);
                msg.BeginWrite();
                msg.BeginRead();
                SendNetMessage(&msg);
            }
        }
        else
        {
            g_pCGInterface->ShowNotificationIfNonEmpty42(g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GAME_JOIN_LEVEL_ERORR"));
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_FLAGWAR_GAME_JOIN_LEVEL_ERORR"));
        }
        break;

    case OPTION_SPECIAL_PRICE_INFO:
        g_pCGInterface->ToggleTradeInfoWnd(1);
        break;

    case OPTION_ARENA:
    {
        // The arena of the line: cancel the registration (kind 4), else the join menu.
        LWString strText;
        const wchar_t* pszKey = NULL;
        switch ( pOption->dwKind )
        {
        case 0: pszKey = L"SN_NPC_BATTLE_ARENA_MANAGER_RANDOMMATCH_BS"; break;
        case 1: pszKey = L"SN_NPC_BATTLE_ARENA_MANAGER_PARTY_BS";       break;
        case 2: pszKey = L"SN_NPC_BATTLE_ARENA_MANAGER_GUILD_BS";       break;
        case 3: pszKey = L"SN_NPC_BATTLE_ARENA_MANAGER_JOB_BS";         break;
        default: break;
        }
        if ( pszKey )
            strText.assign(*g_TextStringManager.GetText(pszKey), 0, LWString::npos);
        if ( pOption->dwKind == 4 )
        {
            if ( BeginNetRequest(OPCODE_ARENA_CANCEL, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_ARENA_CANCEL);
                const BYTE byCancel = 2;
                msg.BeginWrite();
                msg << byCancel;
                msg.BeginRead();
                SendNetMessage(&msg);
            }
            GetNpcWindow()->CloseWindow();
            break;
        }
        SNPCTalkOption* pJoin = new SNPCTalkOption;
        pJoin->dwType  = OPTION_ARENA_RULE;
        pJoin->dwKind  = 0;
        pJoin->bySub   = pOption->bySub;
        pJoin->dwParam = pOption->dwParam;
        // The NPC menu is built and replaced at once by the arena text and its join line.
        BuildNpcMenu();
        SetDialogText(strText);
        wchar_t szLine[256];
        swprintf_s(szLine, 256, L"%d. %s", 1, Text(L"UIIT_STT_ARENA_NPC_JOIN"));
        m_pTalkList->AddTextW(LWString(szLine), (DWORD_PTR)pJoin, COLOR_OPTION, COLOR_HOVER, COLOR_HOVER, 0, 1);
        FinishMenu(2);
        break;
    }

    case OPTION_ARENA_RULE:
        GetNpcWindow()->CloseWindow();
        if ( pOption->bySub == 2 )
        {
            // The guild arena: the member selection.
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\arena_guilduser_select.2dt",
                                                   reinterpret_cast<CGWnd*>(g_pCGInterface), 0);
            if ( g_NInterfaceResource.GetInterface(NIF_ARENA_GUILD_USER) )
            {
                g_NInterfaceResource.GetInterface(NIF_ARENA_GUILD_USER)->AddToTopLevelList();
                static_cast<CNIFBattleArenaGuildWnd*>(g_NInterfaceResource.GetInterface(NIF_ARENA_GUILD_USER))
                    ->SetArenaRuleMask((WORD)pOption->dwParam);
            }
        }
        else
        {
            CNIFWnd* pRules = g_NInterfaceResource.LoadInterfaceFile("res_ui\\arena_rule_select.2dt",
                                                                     reinterpret_cast<CGWnd*>(g_pCGInterface), 0);
            if ( pRules )
            {
                static_cast<CNIFBattleArenaRuleWnd*>(pRules)->PopulateAvailableRules((BYTE)pOption->dwParam);
                pRules->AddToTopLevelList();
                static_cast<CNIFBattleArenaRuleWnd*>(pRules)->SetArenaType(pOption->bySub);
            }
        }
        break;

    case OPTION_SHRINE_REPUTATION:
        g_InterfaceNetSender.SendOp74DF(0, dwNpcId);
        break;

    case OPTION_PARTY_SUMMON:
        g_InterfaceNetSender.SendPartySummonByNpc(dwNpcId);
        break;

    case OPTION_DUNGEON_EXIT:
        g_InterfaceNetSender.SendDungeonExit(dwNpcId);
        break;

    case OPTION_OPEN_MARKET:
        SendNpcRequest(OPCODE_NPC_SELECT, dwNpcId, SELECT_OPEN_MARKET);
        break;

    case OPTION_FORTRESS_DUNGEON_EXIT:
        if ( pOption->dwValue == 1 )
        {
            m_request.dwField00 = dwNpcId;
            m_request.byType    = UIEVENT_DUNGEON_EXIT;
            g_InterfaceNetSender.SendUIEvent(&m_request);
        }
        break;

    case OPTION_GUILD_GP_HISTORY:
        g_InterfaceNetSender.SendGuildGPHistoryRequest(dwNpcId);
        break;

    default:
        break;
    }
    return 1;
}
