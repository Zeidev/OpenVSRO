#include "CIFAction.h"
#include "CIFSlotWithHelp.h"
#include "CGInterface.h"                        // g_pCGInterface (the key bindings)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (actionwnddata.txt)
#include "CNIFUnderMenuBar.h"                   // VirtualKeyToText
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/ActionWndData.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memcpy
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA71C (registered at 0xD6C480): "CIFAction", sizeof 0x398, base CIFWnd.
SGWndRuntimeClass g_CIFActionRuntimeClass("CIFAction", CIFAction::CreateObject, CIFAction::DestroyObject,
                                          &g_CIFWndRuntimeClass, sizeof(CIFAction), 0);

namespace
{
    const char* const s_szLayout     = "resinfo\\ifaction.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFAction.cpp";

    // The four slot groups: their size and first control id; the slots' help kind is 100 + group.
    const int   s_anSlotTabSize[CIFAction::SLOT_TAB_COUNT]     = { 18, 8, 8, 18 };
    const int   s_anSlotTabFirstId[CIFAction::SLOT_TAB_COUNT]  = { 100, 200, 300, 400 };
    const int   SLOT_HELP_KIND_BASE      = 100;

    // The cool-down ratio's full span (seconds).
    const double COOLDOWN_SPAN           = 600.0;

    // The CGInterface key-binding indices of the captioned actions.
    const int   KEY_BINDING_SIT          = 12;
    const int   KEY_BINDING_PICKUP       = 13;
    const int   KEY_BINDING_PARTY_MATCH  = 23;
    const int   KEY_BINDING_TRAINING     = 30;
    const int   KEY_BINDING_COUNT        = 33;

    const size_t TOOLTIP_BUFFER          = 128;
}

// 0x6A4F90
CIFAction::CIFAction()   // : CIFWnd() (0x654520)
    : m_dw388(0)
    , m_nCooldown(0)
    , m_dw394(0)
{
    for ( int nTab = 0; nTab < SLOT_TAB_COUNT; ++nTab )
        m_appSlotTabs[nTab] = NULL;
}

// 0x6A4E30 (scalar deleting 0x6A5040): the map, the four slot tables (operator new, freed with the CRT
// free in the original), then ~CIFWnd (0x653720).
CIFAction::~CIFAction()
{
    m_mapCommandID_WndPtr.clear();
    for ( int nTab = 0; nTab < SLOT_TAB_COUNT; ++nTab )
    {
        delete[] m_appSlotTabs[nTab];
        m_appSlotTabs[nTab] = NULL;
    }
}

// 0x6A5060
CIFAction* CIFAction::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAction));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAction();
}

// 0x6A29C0
void CIFAction::DestroyObject(CIFAction* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAction();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6A4F60)
void* CIFAction::GetClassMetadataAddress()
{
    return &g_CIFActionRuntimeClass;
}

// slot 1 (0x6A4F80): the dword at record+0x0C (0xEEA728).
INT_PTR CIFAction::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFActionRuntimeClass.pParent;
}

// slot 5 (0x6A2BA0)
void CIFAction::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_COOLDOWN )
        return;
    if ( --m_nCooldown <= 0 )
    {
        m_nCooldown = 0;
        KillTimer(TIMER_COOLDOWN);
    }
}

// slot 10 (0x6A4870)
char CIFAction::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    for ( int nTab = 0; nTab < SLOT_TAB_COUNT; ++nTab )
    {
        m_appSlotTabs[nTab] = new CIFSlotWithHelp*[s_anSlotTabSize[nTab]];
        for ( int i = 0; i < s_anSlotTabSize[nTab]; ++i )
        {
            CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(
                m_resource.FindValueByKey(s_anSlotTabFirstId[nTab] + i, true));
            m_appSlotTabs[nTab][i] = pSlot;
            pSlot->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_ACTION);
            pSlot->m_bSlotEnabled = 0;
            pSlot->SetHelpKind(SLOT_HELP_KIND_BASE + nTab);
            pSlot->SetFlag64(0);
        }
    }

    m_mapCommandID_WndPtr.clear();
    CIFSlotWithHelp* pSlot = NULL;
    const LMap<DWORD, CActionWndData*>::Type& mapActions = g_GlobalDataManager.m_mapActionWnd;   // 0x8CB820 (inline)
    for ( LMap<DWORD, CActionWndData*>::Type::const_iterator it = mapActions.begin(); it != mapActions.end(); ++it )
    {
        SActionWndRecord* pRecord = it->second->GetData();
        if ( !pRecord->dwEnable )
            continue;
        if ( pRecord->dwSlotTab >= 1 && pRecord->dwSlotTab <= SLOT_TAB_COUNT )
            pSlot = m_appSlotTabs[pRecord->dwSlotTab - 1][pRecord->dwSlotIndex];
        else if ( !BSAssertDialog(198, s_szSourceFile, "Slot Overflow") )
            __debugbreak();     // the original goes on with the previous slot
        pSlot->SetPrimaryTextureName(pRecord->strIconPath, 0, 0);
        if ( pRecord->dwID == ACTION_NO_TOOLTIP )
            pSlot->RemoveStyle(CIFWnd::STYLE_TOOLTIP);
        else
            pSlot->SetTooltipText(g_TextStringManager.GetText(pRecord->strUIITStrID));
        pSlot->SetHelpTarget(pRecord->dwID);
        pSlot->m_bSlotEnabled = 1;
        pSlot->SetFlag64(1);
        m_mapCommandID_WndPtr.insert(CommandSlotMap::value_type(pRecord->dwID, pSlot));
    }
    RefreshActionCaptions();
    return 1;
}

// 0x6A29E0
CIFSlotWithHelp* CIFAction::FindActionSlot(DWORD dwActionId)
{
    for ( int nTab = 0; nTab < SLOT_TAB_COUNT; ++nTab )
    {
        for ( int i = 0; i < s_anSlotTabSize[nTab]; ++i )
        {
            if ( m_appSlotTabs[nTab][i]->GetHelpTargetId() == dwActionId )
                return m_appSlotTabs[nTab][i];
        }
    }
    return NULL;
}

// 0x6A2B40
void CIFAction::StartCooldown(int nSeconds)
{
    m_nCooldown = nSeconds;
    AddTimer(TIMER_COOLDOWN, COOLDOWN_TICK_MS);
}

// 0x6A2B70
float CIFAction::GetCooldownRatio()
{
    if ( !m_nCooldown )
        return 0.0f;
    return (float)((double)m_nCooldown / COOLDOWN_SPAN);
}

// The slot of dwActionId must exist for SetActionIcon (the original asserts it for the run icon only
// and dereferences end() otherwise).
void CIFAction::ShowActionIcon(DWORD dwActionId, const char* pszIcon, const wchar_t* pszTooltipKey)
{
    CommandSlotMap::iterator it = m_mapCommandID_WndPtr.find(dwActionId);
    CIFSlotWithHelp* pSlot = it->second;
    pSlot->SetPrimaryTextureName(LString(pszIcon), 0, 0);
    pSlot->SetTooltipText(g_TextStringManager.GetText(pszTooltipKey));
    pSlot->RefreshQuantityState();
}

// 0x6A3FB0
void CIFAction::SetActionIcon(int nIcon)
{
    switch ( (char)nIcon )
    {
    case ICON_SIT:
        ShowActionIcon(ACTION_SIT_STAND, "icon\\action\\icon_cha_sit.ddj", L"UIIT_CTL_SIT");
        break;
    case ICON_RUN:
        if ( m_mapCommandID_WndPtr.find(ACTION_RUN_WALK) == m_mapCommandID_WndPtr.end()
          && !BSAssertDialog(351, s_szSourceFile, "itWnd != m_mapCommandID_WndPtr.end()") )
            __debugbreak();
        ShowActionIcon(ACTION_RUN_WALK, "icon\\action\\icon_cha_run.ddj", L"UIIT_CTL_RUN");
        break;
    case ICON_WALK:
        ShowActionIcon(ACTION_RUN_WALK, "icon\\action\\icon_cha_walk.ddj", L"UIIT_CTL_WALK");
        break;
    case ICON_STAND:
        ShowActionIcon(ACTION_SIT_STAND, "icon\\action\\icon_cha_stand.ddj", L"UIIT_CTL_STAND");
        break;
    case ICON_FREE_PVP_ON:
        ShowActionIcon(ACTION_FREE_PVP, "icon\\action\\icon_cha_frpvp_on.ddj", L"UIIT_STT_FRPVP_ON");
        break;
    case ICON_FREE_PVP_OFF:
        ShowActionIcon(ACTION_FREE_PVP, "icon\\action\\icon_cha_frpvp_off.ddj", L"UIIT_STT_FRPVP_OFF");
        break;
    default:
        break;
    }
}

// Part of RefreshActionCaptions: the format text with the key's caption becomes the slot's tooltip.
void CIFAction::ShowKeyTooltip(CIFSlotWithHelp* pSlot, const wchar_t* pszFormatKey, DWORD dwVirtualKey)
{
    const LWString strKey = VirtualKeyToText(dwVirtualKey);
    wchar_t szText[TOOLTIP_BUFFER];
    swprintf_s(szText, TOOLTIP_BUFFER, g_TextStringManager.GetText(pszFormatKey)->c_str(), strKey.c_str());
    const LWString strTooltip(szText);
    pSlot->SetTooltipText(&strTooltip);
    pSlot->RefreshQuantityState();
}

// 0x6A4320
void CIFAction::RefreshActionCaptions()
{
    DWORD adwKeys[KEY_BINDING_COUNT];
    memcpy(adwKeys, g_pCGInterface->GetPrimaryKeyBindings(), sizeof(adwKeys));
    for ( CommandSlotMap::iterator it = m_mapCommandID_WndPtr.begin(); it != m_mapCommandID_WndPtr.end(); ++it )
    {
        switch ( it->first )
        {
        case ACTION_SIT_STAND:
            ShowKeyTooltip(it->second, L"UIIT_STT_TOGGLE_CONTENTS_MENU_SITDOWN", adwKeys[KEY_BINDING_SIT]);
            break;
        case ACTION_PICKUP:
            ShowKeyTooltip(it->second, L"UIIT_STT_TOGGLE_CONTENTS_MENU_PICKUP", adwKeys[KEY_BINDING_PICKUP]);
            break;
        case ACTION_TRAINING_CAMP:
            ShowKeyTooltip(it->second, L"UIIT_STT_TOGGLE_CONTENTS_MENU_TRAININGCAMP", adwKeys[KEY_BINDING_TRAINING]);
            break;
        case ACTION_PARTY_MATCH:
            ShowKeyTooltip(it->second, L"UIIT_STT_TOGGLE_CONTENTS_MENU_PARTYMATCH", adwKeys[KEY_BINDING_PARTY_MATCH]);
            break;
        default:
            break;
        }
    }
}

// 0x6A4760
const LWString* CIFAction::GetActionTooltip(DWORD dwActionId)
{
    // 0xEEA6FC: the empty text of an action without a slot (function static).
    static const LWString s_strEmpty;
    CommandSlotMap::iterator it = m_mapCommandID_WndPtr.find(dwActionId);
    if ( it == m_mapCommandID_WndPtr.end() )
        return &s_strEmpty;
    return &it->second->m_wstrTooltip;
}
