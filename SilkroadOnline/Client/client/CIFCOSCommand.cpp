#include "CIFCOSCommand.h"
#include "CIFSlotWithHelp.h"                    // the command icons, g_CIFSlotWithHelpRuntimeClass
#include "CNIFUnderMenuBar.h"                   // the bar is laid out from it; its skill shortcuts
#include "CGInterface.h"                        // g_pCGInterface
#include "CMessageBoxManager.h"
#include "CIFMessageBox.h"                      // MSGBOX_COS_CLEAN
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CICUser.h"
#include "CICCos.h"
#include "CICMonster.h"
#include "CICMonsterNPC.h"
#include "CICGuard.h"
#include "CCOSDataMgr.h"
#include "SCOSInfo.h"
#include "CCharacterDependentData.h"            // g_charDependentData: party, guild relations
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the character data, the fortress war
#include "Data/CCharacterData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _countof
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC068 (registered at 0xD71260): "CIFCOSCommand", sizeof 0x384, base CIFWnd.
SGWndRuntimeClass g_CIFCOSCommandRuntimeClass("CIFCOSCommand", CIFCOSCommand::CreateObject,
                                              CIFCOSCommand::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFCOSCommand), 0);

// 0xDBA274: the CIFCOSCommand message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFCOSCommand, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFCOSCommand::ToggleCommandsExpanded)   // 0x7A2330
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout        = "resinfo\\ifcoscommand.txt";
    const char* const s_szSectionCreate = "Create";
    const char* const s_szFrameEnd      = "interface\\animal\\am_ctrl_window_end.ddj";
    const char* const s_szFrameMiddle   = "interface\\animal\\am_ctrl_window_middle.ddj";
    const char* const s_szToggleClose   = "interface\\animal\\am_ctrl_close.ddj";
    const char* const s_szToggleOpen    = "interface\\animal\\am_ctrl_open.ddj";

    const WORD  OPCODE_COS_COMMAND      = 0x70C5;   // {dwCosId, byAction, [dwTarget]}
    const BYTE  COS_ACTION_ATTACK       = 2;
    const BYTE  COS_ACTION_FOLLOW       = 9;
    const BYTE  SETUP_AI_MODE           = 1;
    const BYTE  SETUP_SETTINGS          = 2;
    const DWORD SETTING_NO_PICKUP       = 0x80;     // SCOSInfo::dwField163A8
    const DWORD AI_MODE_DEFENSIVE       = 0;        // SCOSInfo::dwField163A8 of an attack pet
    const DWORD AI_MODE_AGGRESSIVE      = 1;
    const BYTE  AI_MODE_TOGGLE          = 0xFF;
    const WORD  STATE_BIT_COMMANDS_LOCKED = 0x0002; // CICharactor::m_wActiveStates, state 1: only the info
    const BYTE  ATTACK_LEVEL_MIN        = 20;
    const int   SYSMSG_ATTACK_LEVEL     = 12310;
    const DWORD SYSMSG_COLOR            = 0xFFDBC99B;
    const int   GUILD_RELATION_WAR_FIRST = 201;     // GetGuildRelationshipCode 201..204: may be attacked
    const int   GUILD_RELATION_WAR_LAST  = 204;
    const int   WND_COS                 = 120;      // CIFCOS (0x799350)
    const int   WND_TOOLTIP_BOARD       = 40;       // 0x7994D0

    // SCOSInfo::byType.
    const BYTE  COS_TYPE_HORSE          = 0;
    const BYTE  COS_TYPE_TRANSPORT      = 1;
    const BYTE  COS_TYPE_PICKUP         = 2;
    const BYTE  COS_TYPE_ATTACK         = 3;
    const BYTE  COS_TYPE_SPECIAL        = 4;

    // The hotkeys of the commands (CGInterface::m_adwPrimaryKeyBinding).
    const int   KEY_COS_INFO            = 14;
    const int   KEY_COS_MOUNT           = 15;
    const int   KEY_COS_UNSUMMON        = 16;
    const int   KEY_COS_FOLLOW          = 17;
    const int   KEY_COS_ATTACK          = 18;
    const int   KEY_COS_AI_MODE         = 19;
    const int   TOOLTIP_LENGTH          = 128;

    // The cell geometry (AddCommandButton / ArrangeCommandButtons).
    const int   CELL_CY                 = 36;
    const int   ICON_SIZE               = 28;
    const int   ICON_Y                  = 5;
    const int   BAR_RIGHT_OFFSET        = 653;      // from the under menu bar's left
    const int   BAR_CELL_STEP           = 31;
    const int   BAR_Y_OFFSET            = -28;

    SCOSInfo* FindCos(DWORD dwCosId)
    {
        return g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    }

    bool CommandsLocked()
    {
        return (g_pLocalPlayer->m_wActiveStates & STATE_BIT_COMMANDS_LOCKED) != 0;
    }

    // The COS can be ridden (its character data, byExt1D4).
    bool IsRideable(DWORD dwRefObjId)
    {
        CCharacterData* pCharData = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
        return pCharData && pCharData->GetRecord()->byExt1D4;
    }

    // The text of the text key pszFormatKey (one %s) with the caption of the hotkey nKey.
    LWString FormatHotkeyText(const wchar_t* pszFormatKey, int nKey)
    {
        const LWString strKey = VirtualKeyToText(g_pCGInterface->GetPrimaryKeyBindings()[nKey]);
        wchar_t szText[TOOLTIP_LENGTH + 2];
        swprintf_s(szText, TOOLTIP_LENGTH, g_TextStringManager.GetText(pszFormatKey)->c_str(), strKey.c_str());
        return LWString(szText);
    }

    // Request 0x70C5: the COS dwCosId does byAction.
    void SendCosAction(DWORD dwCosId, BYTE byAction)
    {
        if ( !BeginNetRequest(OPCODE_COS_COMMAND, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_COS_COMMAND);
        msg.BeginWrite();
        msg << dwCosId << byAction;
        msg.BeginRead();
        SendNetMessage(&msg);
    }

    // Request 0x70C5: the COS dwCosId attacks dwTargetId.
    void SendCosAttack(DWORD dwCosId, DWORD dwTargetId)
    {
        if ( !BeginNetRequest(OPCODE_COS_COMMAND, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_COS_COMMAND);
        msg.BeginWrite();
        msg << dwCosId << COS_ACTION_ATTACK << dwTargetId;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
}

// 0x7A2CF0
CIFCOSCommand::CIFCOSCommand()   // : CIFWnd() (0x654520)
    : m_bBarVisible(0)
    , m_bExpanded(0)
    , m_dwCosId(0)
    , m_nNextControlId(CONTROL_ID_FIRST)
{
}

// 0x7A2C20 (scalar deleting 0x7A2D90, CTextBoard thunk 0x7A2CD0): the cell map frees itself (the
// cells are child windows); then ~CIFWnd (0x653720).
CIFCOSCommand::~CIFCOSCommand()
{
}

// 0x7A2DB0
CIFCOSCommand* CIFCOSCommand::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOSCommand));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOSCommand();
}

// 0x7A00E0
void CIFCOSCommand::DestroyObject(CIFCOSCommand* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOSCommand();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A2CC0)
void* CIFCOSCommand::GetClassMetadataAddress()
{
    return &g_CIFCOSCommandRuntimeClass;
}

// slot 1 (0x7A2CE0): the dword at record+0x0C (0xEEC074).
INT_PTR CIFCOSCommand::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSCommandRuntimeClass.pParent;
}

// slot 3 (0x7A0110)
void* CIFCOSCommand::GetSharedDispatchMetadata()
{
    return &g_CIFCOSCommandMessageMap;
}

// slot 10 (0x7A2970)
char CIFCOSCommand::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    SetCommandBarVisible(0);
    SetCommandsExpanded(0);
    return 1;
}

// 0x7A0210
const char* CIFCOSCommand::GetCommandIconPath(DWORD dwCosId, DWORD dwCommand)
{
    SCOSInfo* pCos = FindCos(dwCosId);
    switch ( dwCommand )
    {
    case COMMAND_INFO:
        return pCos ? "icon\\action\\cos_cmd_coswindow.ddj" : "icon\\action\\cos_cmd_coswindow_disable.ddj";
    case COMMAND_MOUNT:
        if ( !CommandsLocked() && pCos && IsRideable(pCos->dwRefId) )
            return g_pLocalPlayer->m_dwUnknown2A4 ? "icon\\action\\cos_cmd_disembark.ddj"
                                                  : "icon\\action\\cos_cmd_embark.ddj";
        return "icon\\action\\cos_cmd_embark_disable.ddj";
    case COMMAND_ATTACK:
        if ( !CommandsLocked() && pCos && pCos->byType == COS_TYPE_ATTACK )     // inline 0x99DD70
            return "icon\\action\\cos_cmd_skill_page.ddj";
        return "icon\\action\\cos_cmd_skill_page_disable.ddj";
    case COMMAND_FOLLOW:
        if ( !CommandsLocked() && pCos && pCos->IsStateTwoOrThree() )
            return "icon\\action\\cos_cmd_follower.ddj";
        return "icon\\action\\cos_cmd_follower_disable.ddj";
    case COMMAND_UNSUMMON:
        if ( !CommandsLocked() && pCos && pCos->IsStateTwoOrThree() )
            return "icon\\action\\cos_cmd_unsummon.ddj";
        return "icon\\action\\cos_cmd_unsummon_disable.ddj";
    case COMMAND_RELEASE:
        if ( CommandsLocked() || !pCos || pCos->IsStateTwoOrThree() )
            return "icon\\action\\cos_cmd_ai_destruction_disable.ddj";
        return "icon\\action\\cos_cmd_ai_destruction.ddj";
    case COMMAND_AI_MODE:
        if ( !CommandsLocked() && pCos && pCos->byType == COS_TYPE_ATTACK )
        {
            if ( pCos->dwField163A8 == AI_MODE_AGGRESSIVE )
                return "icon\\action\\cos_cmd_aggressive.ddj";
            if ( pCos->dwField163A8 == AI_MODE_DEFENSIVE )
                return "icon\\action\\cos_cmd_defensive.ddj";
        }
        return "icon\\action\\cos_cmd_aggressive_disable.ddj";
    default:
        return NULL;
    }
}

// 0x7A0F90
LWString CIFCOSCommand::GetCommandTooltip(DWORD dwCosId, DWORD dwCommand)
{
    switch ( dwCommand )
    {
    case COMMAND_INFO:
        return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_INFO", KEY_COS_INFO);
    case COMMAND_MOUNT:
    {
        SCOSInfo* pCos = FindCos(dwCosId);
        if ( pCos && IsRideable(pCos->dwRefId) && g_pLocalPlayer->m_dwUnknown2A4 )
            return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_DISMOUNT", KEY_COS_MOUNT);
        return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_MOUNT", KEY_COS_MOUNT);
    }
    case COMMAND_ATTACK:
        return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_ATTACK", KEY_COS_ATTACK);
    case COMMAND_FOLLOW:
        return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_FOLLOW", KEY_COS_FOLLOW);
    case COMMAND_UNSUMMON:
        return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_UNSOMMON", KEY_COS_UNSUMMON);
    case COMMAND_RELEASE:
        return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_UNSUMMON", KEY_COS_UNSUMMON);
    case COMMAND_AI_MODE:
    {
        SCOSInfo* pCos = FindCos(dwCosId);
        if ( pCos && pCos->dwField163A8 == AI_MODE_AGGRESSIVE )
            return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_AI_ATTACKER", KEY_COS_AI_MODE);
        if ( pCos && pCos->dwField163A8 == AI_MODE_DEFENSIVE )
            return FormatHotkeyText(L"UIIT_STT_TOGGLE_CONTENTS_MENU_COS_AI_DEFENDER", KEY_COS_AI_MODE);
        return LWString(g_TextStringManager.GetText(L"UIIT_STT_COS_AGGRESSIVE")->c_str());
    }
    default:
        return LWString(L"");
    }
}

// 0x7A29D0
bool CIFCOSCommand::SetPet(DWORD dwCosId)
{
    if ( !g_pLocalPlayer )
        return false;
    SCOSInfo* pCos = FindCos(dwCosId);
    if ( !pCos )
        return false;
    m_dwCosId = dwCosId;
    switch ( pCos->byType )
    {
    case COS_TYPE_HORSE:
    case COS_TYPE_TRANSPORT:
        AddCommandButton(0, COMMAND_INFO,     PART_END);
        AddCommandButton(1, COMMAND_MOUNT,    PART_MIDDLE);
        AddCommandButton(2, COMMAND_RELEASE,  PART_MIDDLE_WIDE);
        break;
    case COS_TYPE_PICKUP:
        AddCommandButton(0, COMMAND_INFO,     PART_END);
        AddCommandButton(1, COMMAND_MOUNT,    PART_MIDDLE);
        AddCommandButton(2, COMMAND_UNSUMMON, PART_MIDDLE);
        AddCommandButton(3, COMMAND_FOLLOW,   PART_MIDDLE_WIDE);
        break;
    case COS_TYPE_ATTACK:
        AddCommandButton(0, COMMAND_INFO,     PART_END);
        AddCommandButton(1, COMMAND_MOUNT,    PART_MIDDLE);
        AddCommandButton(2, COMMAND_UNSUMMON, PART_MIDDLE);
        AddCommandButton(3, COMMAND_FOLLOW,   PART_MIDDLE);
        AddCommandButton(4, COMMAND_ATTACK,   PART_MIDDLE);
        AddCommandButton(5, COMMAND_AI_MODE,  PART_MIDDLE_WIDE);
        break;
    case COS_TYPE_SPECIAL:
        AddCommandButton(0, COMMAND_RELEASE,  PART_MIDDLE_WIDE);
        break;
    }
    return true;
}

// 0x7A0140
void CIFCOSCommand::SetPickupEnabled(BYTE bEnable)
{
    CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
    if ( !pCosMgr->m_mapCos.size() )
        return;
    SCOSInfo* pCos = pCosMgr->FindCos(pCosMgr->m_dwCurrentCosId);     // inline 0x99DE40
    if ( !pCos || pCos->byType != COS_TYPE_PICKUP )                     // inline 0x99DD80
        return;
    if ( bEnable == 0 )
        g_InterfaceNetSender.SendRequest7420(m_dwCosId, SETUP_SETTINGS,
                                             pCos->dwField163A8 | SETTING_NO_PICKUP);
    else if ( bEnable == 1 )
        g_InterfaceNetSender.SendRequest7420(m_dwCosId, SETUP_SETTINGS,
                                             pCos->dwField163A8 & ~SETTING_NO_PICKUP);
}

// 0x7A0980
void CIFCOSCommand::ExecuteCommand(BYTE byCommand, BYTE byAiMode)
{
    CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
    if ( !pCosMgr->m_mapCos.size() )
        return;
    const DWORD dwCosId = pCosMgr->m_dwCurrentCosId;                    // inline 0x99DE40
    SCOSInfo* pCos = pCosMgr->FindCos(dwCosId);
    if ( !pCos )
        return;
    if ( CommandsLocked() && byCommand != COMMAND_INFO )
        return;

    switch ( byCommand )
    {
    case COMMAND_INFO:
        if ( pCosMgr->IsCurrentCosType(COS_TYPE_SPECIAL) )
            return;
        if ( g_pCGInterface->m_windows.FindValueByKey(WND_COS, true) )
            g_pCGInterface->ToggleCOSWnd(0, 0, 0);
        else if ( pCos->byType == COS_TYPE_PICKUP || pCos->byType == COS_TYPE_TRANSPORT )   // 0x99DD80 / 0x99DDA0
            g_pCGInterface->ToggleCOSWnd(1, dwCosId, 1);
        else
            g_pCGInterface->ToggleCOSWnd(1, dwCosId, 0);
        return;

    case COMMAND_MOUNT:
    {
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwCosId);
        if ( !pObject || !pObject->IsKindOf(&g_CICharactorRuntimeClass) || !IsRideable(pObject->m_dwRefObjId) )
            return;
        g_InterfaceNetSender.SendRequest70CB(dwCosId, g_pLocalPlayer->GetRideObject() ? 0 : 1);
        return;
    }

    case COMMAND_ATTACK:
    {
        if ( pCos->byType != COS_TYPE_ATTACK )
            return;
        const int bAlt = GetKeyState(VK_MENU) & 0x8000;
        const DWORD dwTargetId = g_pCGInterface->GetSelectedObjectId();
        CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
        if ( !pTarget )
            return;
        bool bAttack = false;
        if ( pTarget->IsKindOf(&g_CICUserRuntimeClass) )
        {
            if ( g_charDependentData.HasPartyMemberNamed(pTarget->m_strName) )
                return;
            if ( !static_cast<CICharactor*>(pTarget)->CanAttack(bAlt) )
                return;
            if ( g_pLocalPlayer->m_byLevel < ATTACK_LEVEL_MIN )
            {
                g_pCGInterface->ShowSystemMessage(4, SYSMSG_ATTACK_LEVEL, SYSMSG_COLOR, 0, 1);
                return;
            }
            bAttack = true;
        }
        else if ( pTarget->IsKindOf(&g_CICCosRuntimeClass) )
        {
            if ( static_cast<CICCos*>(pTarget)->IsOwnerPartyMember() )
                return;
            if ( !static_cast<CICharactor*>(pTarget)->CanAttack(bAlt) )
                return;
            if ( g_pLocalPlayer->m_byLevel < ATTACK_LEVEL_MIN )
            {
                g_pCGInterface->ShowSystemMessage(4, SYSMSG_ATTACK_LEVEL, SYSMSG_COLOR, 0, 1);
                return;
            }
            bAttack = true;
        }
        else if ( pTarget->IsKindOf(&g_CICMonsterRuntimeClass) )
        {
            if ( pTarget->IsKindOf(&g_CICMonsterNPCRuntimeClass)
                 && !static_cast<CICMonster*>(pTarget)->IsSelectableForLocalJob() )
                return;
            bAttack = true;
        }
        else if ( pTarget->IsKindOf(&g_CICGuardRuntimeClass) )
        {
            if ( !g_GlobalDataManager.IsFortressWarActive(g_pLocalPlayer->QuerySiegeFortress()) )
                return;
            const int nRelation = g_charDependentData.GetGuildRelationshipCode(
                static_cast<CICGuard*>(pTarget)->GetGuildId());
            if ( nRelation < GUILD_RELATION_WAR_FIRST || nRelation > GUILD_RELATION_WAR_LAST )
                return;
            bAttack = true;
        }
        if ( !bAttack )
            return;
        SendCosAttack(dwCosId, dwTargetId);
        pCos->dwField163CC = dwTargetId;    // the target, also when the request was not sent
        return;
    }

    case COMMAND_FOLLOW:
        if ( !pCos->IsStateTwoOrThree() )
            return;
        SendCosAction(dwCosId, COS_ACTION_FOLLOW);
        pCos->dwField163CC = 0;
        return;

    case COMMAND_UNSUMMON:
        if ( pCos->byType == COS_TYPE_ATTACK || pCos->byType == COS_TYPE_PICKUP )
            g_InterfaceNetSender.SendRequest7116(dwCosId);
        return;

    case COMMAND_RELEASE:
        if ( pCosMgr->IsCurrentCosType(COS_TYPE_TRANSPORT) )
            g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, CIFMessageBox::MSGBOX_COS_CLEAN,
                                                                     dwCosId, g_dwLocalPlayerGID, LWString(L""));
        else if ( pCosMgr->IsCurrentCosType(COS_TYPE_HORSE) )
            g_InterfaceNetSender.SendCosClean(dwCosId);
        else if ( pCosMgr->IsCurrentCosType(COS_TYPE_SPECIAL) )
            g_InterfaceNetSender.SendRequest725A();
        return;

    case COMMAND_AI_MODE:
    {
        if ( pCos->byType != COS_TYPE_ATTACK )
            return;
        const DWORD dwMode = (byAiMode == AI_MODE_TOGGLE) ? (pCos->dwField163A8 != AI_MODE_AGGRESSIVE) : byAiMode;
        if ( dwMode != pCos->dwField163A8 )
            g_InterfaceNetSender.SendRequest7420(m_dwCosId, SETUP_AI_MODE, dwMode);
        return;
    }
    }
}

// 0x7A2560
void CIFCOSCommand::OnCommandButtonClicked(BYTE byIndex)
{
    LMap<BYTE, SCommandButton>::Type::iterator it = m_mapButtons.find(byIndex);
    if ( it != m_mapButtons.end() )
        ExecuteCommand(it->second.byCommand, AI_MODE_TOGGLE);
}

// 0x7A1DA0
void CIFCOSCommand::RefreshCommandButtons(BYTE byCommand)
{
    for ( LMap<BYTE, SCommandButton>::Type::iterator it = m_mapButtons.begin(); it != m_mapButtons.end(); ++it )
    {
        SCommandButton& button = it->second;
        if ( byCommand && byCommand != button.byCommand )
            continue;
        const char* pszIcon = GetCommandIconPath(m_dwCosId, button.byCommand);
        if ( *pszIcon )
            button.pSlot->SetPrimaryTextureName(LString(pszIcon), 0, 0);
        const LWString strTooltip = GetCommandTooltip(m_dwCosId, button.byCommand);
        button.pSlot->SetTooltipText(&strTooltip);
        g_pCGInterface->GetUnderMenuBar()->RefreshMatchingSkillShortcuts(byCommand);
        if ( byCommand )
            return;
    }
}

// 0x7A1F70
void CIFCOSCommand::RefreshCommandTooltips()
{
    for ( LMap<BYTE, SCommandButton>::Type::iterator it = m_mapButtons.begin(); it != m_mapButtons.end(); ++it )
    {
        const LWString strTooltip = GetCommandTooltip(m_dwCosId, it->second.byCommand);
        it->second.pSlot->SetTooltipText(&strTooltip);
    }
    g_pCGInterface->m_windows.FindValueByKey(WND_TOOLTIP_BOARD, true)->RequestHeadReorder();
}

// 0x7A20A0
void CIFCOSCommand::ArrangeCommandButtons()
{
    POINT ptBar;
    g_pCGInterface->GetUnderMenuBar()->GetPosition(&ptBar);
    int x = ptBar.x - BAR_CELL_STEP * (int)m_mapButtons.size() + BAR_RIGHT_OFFSET;
    const int y = ptBar.y + BAR_Y_OFFSET;
    m_resource.FindValueByKey(CONTROL_TOGGLE, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_BAR_END, true)->SetVisible(0);

    for ( LMap<BYTE, SCommandButton>::Type::iterator it = m_mapButtons.begin(); it != m_mapButtons.end(); ++it )
    {
        SCommandButton& button = it->second;
        button.pFrame->MoveTo(x, y);
        if ( button.byPart == PART_END )
        {
            button.pSlot->MoveTo(x + 4, y + ICON_Y);
            x += 33;
        }
        else if ( button.byPart == PART_MIDDLE )
        {
            button.pSlot->MoveTo(x + 2, y + ICON_Y);
            x += 31;
        }
        else if ( button.byPart == PART_MIDDLE_WIDE )
        {
            button.pSlot->MoveTo(x + 2, y + ICON_Y);
            x += 34;
        }
    }
    m_resource.FindValueByKey(CONTROL_BAR_END, true)->MoveTo(x, y + 11);
    m_resource.FindValueByKey(CONTROL_TOGGLE, true)->MoveTo(x + 5, y + 16);
}

// 0x7A2240
void CIFCOSCommand::SetCommandsExpanded(BYTE bExpanded)
{
    for ( LMap<BYTE, SCommandButton>::Type::iterator it = m_mapButtons.begin(); it != m_mapButtons.end(); ++it )
    {
        it->second.pFrame->SetVisible(bExpanded);
        it->second.pSlot->SetVisible(bExpanded);
    }
    m_bExpanded = bExpanded;
    m_resource.FindValueByKey(CONTROL_TOGGLE, true)->SetPrimaryTextureName(
        LString(bExpanded ? s_szToggleClose : s_szToggleOpen), 0, 0);
}

// 0x7A2330
void CIFCOSCommand::ToggleCommandsExpanded()
{
    SetCommandsExpanded(m_bExpanded == 0);
}

// 0x7A28E0
void CIFCOSCommand::SetCommandBarVisible(BYTE bVisible)
{
    m_bBarVisible = bVisible;
    SetCommandsExpanded(bVisible);
    SetVisible(m_bBarVisible);
    if ( m_bBarVisible )
        g_pCGInterface->GetUnderMenuBar()->RefreshSkillShortcuts();
}

// 0x7A25C0
void CIFCOSCommand::AddCommandButton(BYTE byIndex, BYTE byCommand, BYTE byPart)
{
    SCommandButton button;          // 0x7A0120: {NULL, NULL, 0xFF, 0}
    button.pFrame    = NULL;
    button.pSlot     = NULL;
    button.byCommand = byCommand;
    button.byPart    = 0;

    RECT rcFrame = { 0, 0, 0, 0 };              // {x, y, cx, cy}
    RECT rcIcon  = { 0, 0, ICON_SIZE, ICON_SIZE };
    LString strFrame;
    if ( byPart == PART_END )
    {
        rcFrame.right = 36;
        rcFrame.bottom = CELL_CY;
        rcIcon.left = 4;
        rcIcon.top = ICON_Y;
        strFrame = s_szFrameEnd;
    }
    else if ( byPart == PART_MIDDLE || byPart == PART_MIDDLE_WIDE )
    {
        rcFrame.right = (byPart == PART_MIDDLE) ? 32 : 34;
        rcFrame.bottom = CELL_CY;
        rcIcon.left = 2;
        rcIcon.top = ICON_Y;
        strFrame = s_szFrameMiddle;
    }

    CIFWnd* pFrame = static_cast<CIFWnd*>(
        CGWnd::CreateWnd(this, &g_CIFWndRuntimeClass, &rcFrame, ++m_nNextControlId, 0));
    button.pFrame = pFrame;
    pFrame->SetPrimaryTextureName(strFrame, 0, 0);
    ++m_nNextControlId;
    button.byPart = byPart;

    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(
        CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcIcon, m_nNextControlId, 0));
    pSlot->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_COS_COMMAND);
    pSlot->m_nSourceIndex = byIndex;            // inline 0x6667D0
    pSlot->SetHelpTarget(byCommand);
    pSlot->SetSlotObject(NULL);
    pSlot->AddStyle(CIFWnd::STYLE_TOOLTIP);
    pSlot->SetFlag64(1);
    const char* pszIcon = GetCommandIconPath(m_dwCosId, byCommand);
    if ( *pszIcon )
        pSlot->SetPrimaryTextureName(LString(pszIcon), 0, 0);
    const LWString strTooltip = GetCommandTooltip(m_dwCosId, byCommand);
    pSlot->SetTooltipText(&strTooltip);
    button.pSlot = pSlot;

    m_mapButtons.insert(std::make_pair(byIndex, button));
    ArrangeCommandButtons();
}
