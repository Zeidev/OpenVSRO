#include "CNIFSummonPartyUserSlot.h"
#include "CNIFSummonPartyUserWnd.h"             // the parent window
#include "CNIFStatic.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SSummonPartyEntry.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9278 (registered at 0xD69B00): "CNIFSummonPartyUserSlot", sizeof 0x4FC, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFSummonPartyUserSlotRuntimeClass("CNIFSummonPartyUserSlot",
                                                        CNIFSummonPartyUserSlot::CreateObject,
                                                        CNIFSummonPartyUserSlot::DestroyObject,
                                                        &g_CNIFBarWndRuntimeClass,
                                                        sizeof(CNIFSummonPartyUserSlot), 0);

// 0xD97EE4: the CNIFSummonPartyUserSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB4D28): one
// handler, OnBindControls (0x60A100), stored by the dynamic initializer 0xD69B10; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFSummonPartyUserSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSummonPartyUserSlot::OnBindControls)   // 0x60A100
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_NAME    = 14,
        CONTROL_STATE   = 15,
        CONTROL_LEVEL   = 16,
        CONTROL_MINUTES = 17,
    };

    enum { STATE_COMPLETE = 1, STATE_POSSIBLE = 2, STATE_IMPOSSIBLE = 3 };

    const DWORD kCooldownMs = 20000;

    const DWORD kCompleteColor   = 0xFF80DA11;
    const DWORD kPossibleColor   = 0xFF02DA11;
    const DWORD kImpossibleColor = 0xFFD40000;

    const wchar_t* const kEmptyText          = L"";
    const wchar_t* const kNumberFormat       = L"%d";      // 0xE18B1C
    const wchar_t* const kMinutesFormat      = L"%d %s";   // 0xD955A4
    const wchar_t* const kCompleteText       = L"UIIT_STT_FORT_SMITH_COMPLETE";      // 0xD95E7C
    const wchar_t* const kPossibleText       = L"UIIT_CTL_PARTY_SUMMON_POSSILBE";    // 0xD981D4
    const wchar_t* const kImpossibleText     = L"UIIT_CTL_PARTY_SUMMON_IMPOSSILBE";  // 0xD98190
    const wchar_t* const kImpossibleTooltip  = L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE";  // 0xD98148
    const wchar_t* const kMinuteText         = L"UIIT_STT_MINUTE";                   // 0xD98128
}

// 0x6075C0
CNIFSummonPartyUserSlot::CNIFSummonPartyUserSlot()   // : CNIFBarWnd() (0x472480)
    : m_pEntry(NULL)
    , m_bCooldown(0)
{
    // The four columns are set by OnBindControls.
}

// 0x607600 (scalar deleting 0x607C00, CNIFTextBoard thunk 0x607B70)
CNIFSummonPartyUserSlot::~CNIFSummonPartyUserSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x607B90
CNIFSummonPartyUserSlot* CNIFSummonPartyUserSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSummonPartyUserSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSummonPartyUserSlot();
}

// 0x607560
void CNIFSummonPartyUserSlot::DestroyObject(CNIFSummonPartyUserSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSummonPartyUserSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6075F0)
void* CNIFSummonPartyUserSlot::GetClassMetadataAddress()
{
    return &g_CNIFSummonPartyUserSlotRuntimeClass;
}

// slot 1 (0x607B80): the dword at record+0x0C.
INT_PTR CNIFSummonPartyUserSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSummonPartyUserSlotRuntimeClass.pParent;
}

// slot 3 (0x6075B0)
void* CNIFSummonPartyUserSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFSummonPartyUserSlotMessageMap;
}

// slot 5 (0x607C50)
void CNIFSummonPartyUserSlot::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_SUMMON_COOLDOWN )
        return;
    m_bCooldown = 0;
    static_cast<CNIFSummonPartyUserWnd*>(GetParent())->SetSummonButtonEnabled(1);
    KillTimer(TIMER_SUMMON_COOLDOWN);
}

// slot 17 (0x609A80)
char CNIFSummonPartyUserSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_pEntry )
        static_cast<CNIFSummonPartyUserWnd*>(GetParent())->SetSelectedSlot(this);
    return 1;
}

// 0x60A100
int CNIFSummonPartyUserSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pName    = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pState   = static_cast<CNIFStatic*>(FindChildById(CONTROL_STATE));
    m_pLevel   = static_cast<CNIFStatic*>(FindChildById(CONTROL_LEVEL));
    m_pMinutes = static_cast<CNIFStatic*>(FindChildById(CONTROL_MINUTES));
    static_cast<CNIFSummonPartyUserWnd*>(GetParent())->AddSlot(this);   // the row's parent
    return 0;
}

// 0x607C20
void CNIFSummonPartyUserSlot::StartSummonCooldown()
{
    AddTimer(TIMER_SUMMON_COOLDOWN, kCooldownMs);
    m_bCooldown = 1;
    static_cast<CNIFSummonPartyUserWnd*>(GetParent())->SetSummonButtonEnabled(0);
}

// 0x608780
void CNIFSummonPartyUserSlot::SetEntry(const SSummonPartyEntry* pEntry)
{
    m_pEntry = pEntry;
    LWString strTooltip(kEmptyText);
    m_pState->RemoveStyle(CNIFWnd::STYLE_TOOLTIP);
    m_pState->SetTooltipText(&strTooltip);

    if ( !pEntry )
    {
        m_pName->SetText(kEmptyText);
        m_pState->SetText(kEmptyText);
        m_pLevel->SetText(kEmptyText);
        m_pMinutes->SetText(kEmptyText);
        return;
    }

    const SPartyMember* pMember = g_charDependentData.FindPartyPlayerById(pEntry->dwPlayerId);
    m_pName->SetText(pMember->strName.c_str());

    switch ( pEntry->byState )
    {
    case STATE_COMPLETE:
        m_pState->SetText(g_TextStringManager.GetText(kCompleteText)->c_str());
        m_pState->m_font.SetAllColorSlots(kCompleteColor);
        break;
    case STATE_POSSIBLE:
        m_pState->SetText(g_TextStringManager.GetText(kPossibleText)->c_str());
        m_pState->m_font.SetAllColorSlots(kPossibleColor);
        break;
    case STATE_IMPOSSIBLE:
        m_pState->SetText(g_TextStringManager.GetText(kImpossibleText)->c_str());
        m_pState->m_font.SetAllColorSlots(kImpossibleColor);
        strTooltip = *g_TextStringManager.GetText(kImpossibleTooltip);
        m_pState->AddStyle(CNIFWnd::STYLE_TOOLTIP);
        m_pState->SetTooltipText(&strTooltip);
        break;
    default:
        return;
    }

    m_pLevel->SetTextFormatted(kNumberFormat, (int)pEntry->byLevel);
    m_pMinutes->SetTextFormatted(kMinutesFormat, (int)pEntry->wMinutes,
                                 g_TextStringManager.GetText(kMinuteText)->c_str());
}
