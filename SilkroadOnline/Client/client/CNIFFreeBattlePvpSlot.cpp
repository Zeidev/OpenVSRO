#include "CNIFFreeBattlePvpSlot.h"
#include "CNIFCheckBox.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetCharacterData
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8630 (registered at 0xD675B0): "CNIFFreeBattlePvpSlot", sizeof 0x388, base CNIFWnd.
SGWndRuntimeClass g_CNIFFreeBattlePvpSlotRuntimeClass("CNIFFreeBattlePvpSlot", CNIFFreeBattlePvpSlot::CreateObject,
                                                      CNIFFreeBattlePvpSlot::DestroyObject, &g_CNIFWndRuntimeClass,
                                                      sizeof(CNIFFreeBattlePvpSlot), 0);

// 0xD91460: the CNIFFreeBattlePvpSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFFreeBattlePvpSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFFreeBattlePvpSlot::OnBindControls)   // 0x5A5050
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CNIFFreeBattlePvpSlot::OnRedCapeClicked)                  // 0x5A5670
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CNIFFreeBattlePvpSlot::OnGrayCapeClicked)               // 0x5A5860
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CNIFFreeBattlePvpSlot::OnBlueCapeClicked)               // 0x5A5A50
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CNIFFreeBattlePvpSlot::OnWhiteCapeClicked)              // 0x5A5C40
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CNIFFreeBattlePvpSlot::OnYellowCapeClicked)             // 0x5A5E30
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFFreeBattlePvpSlot::OnCancelClicked)                   // 0x5A6020
END_MSGMAP()

namespace
{
    // The tooltips of capes 1 .. 5.
    const wchar_t* const s_aszCapeTooltips[CNIFFreeBattlePvpSlot::CAPE_COUNT] =
    {
        L"UIIT_STT_FRPVP_RED", L"UIIT_STT_FRPVP_GRAY", L"UIIT_STT_FRPVP_BLUE",
        L"UIIT_STT_FRPVP_WHITE", L"UIIT_STT_FRPVP_YELLOW",
    };
    // The icon controls of capes 1 .. 5.
    const int s_anCapeIconIds[CNIFFreeBattlePvpSlot::CAPE_COUNT] = { 14, 16, 15, 17, 18 };

    const wchar_t* const s_szTextCancel    = L"UIIT_STT_FRPVP_CANCEL";
    const wchar_t* const s_szTextDead      = L"UIIT_MGS_ERR_CHAR_DEATH_CANT_ANITHING";
    const wchar_t* const s_szTextJobState  = L"UIIT_MGS_ERR_FRPVP_JOB_STATE";   // 0xD91678
    const wchar_t* const s_szTextOff       = L"UIIT_MGS_ERR_FRPVP_OFF";         // 0xD91704

    const WORD  STATE_ALIVE           = 0x0001;   // CICharactor::m_wActiveStates bit
    const DWORD PLAYER_CAPE_STATE_OFF = 6;        // CICUser::SetUnknown828: no cape (taken off)

    // A system message (type 0) with the text of pszKey. The text is used as the format (exact).
    void ShowCapeMessage(const wchar_t* pszKey)
    {
        wchar_t szText[128];
        swprintf_s(szText, 128, g_TextStringManager.GetText(pszKey)->c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
}

// 0x5A4FC0
CNIFFreeBattlePvpSlot::CNIFFreeBattlePvpSlot()   // : CNIFWnd() (0x46C3D0)
    : m_bCapeTakenOff(FALSE)
{
    // The boxes, the icons and the requested flags are set by OnBindControls.
}

// 0x5A5000: ~CNIFWnd (0x46C690).
CNIFFreeBattlePvpSlot::~CNIFFreeBattlePvpSlot()
{
}

// 0x5A5550
CNIFFreeBattlePvpSlot* CNIFFreeBattlePvpSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFFreeBattlePvpSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFFreeBattlePvpSlot();
}

// 0x5A4F90
void CNIFFreeBattlePvpSlot::DestroyObject(CNIFFreeBattlePvpSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFFreeBattlePvpSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A4FF0)
void* CNIFFreeBattlePvpSlot::GetClassMetadataAddress()
{
    return &g_CNIFFreeBattlePvpSlotRuntimeClass;
}

// slot 1 (0x5A5540): the dword at record+0x0C (0xEE863C).
INT_PTR CNIFFreeBattlePvpSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFFreeBattlePvpSlotRuntimeClass.pParent;
}

// slot 3 (0x5A4FB0)
void* CNIFFreeBattlePvpSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFFreeBattlePvpSlotMessageMap;
}

// slot 10 (0x5A5020)
char CNIFFreeBattlePvpSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 23 (0x5A5030)
int CNIFFreeBattlePvpSlot::SetVisible(unsigned char bVisible)
{
    return CNIFWnd::SetVisible(bVisible);
}

// slot 43 (0x5A5040)
char CNIFFreeBattlePvpSlot::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// 0x5A5050
int CNIFFreeBattlePvpSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    int nCape;
    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeChecks[nCape] = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_CHECK_FIRST + nCape));
    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeChecks[nCape]->SetChecked(0);
    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeChecks[nCape]->SetTooltipText(g_TextStringManager.GetText(s_aszCapeTooltips[nCape]));
    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeChecks[nCape]->AddStyle(STYLE_TOOLTIP);

    static_cast<CNIFWnd*>(FindChildById(CONTROL_CANCEL))->SetTooltipText(g_TextStringManager.GetText(s_szTextCancel));
    static_cast<CNIFWnd*>(FindChildById(CONTROL_CANCEL))->AddStyle(STYLE_TOOLTIP);

    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeIcons[nCape] = static_cast<CNIFWnd*>(FindChildById(s_anCapeIconIds[nCape]));
    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeIcons[nCape]->SetTooltipText(g_TextStringManager.GetText(s_aszCapeTooltips[nCape]));
    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeIcons[nCape]->AddStyle(STYLE_TOOLTIP);

    for ( nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_abCapeRequested[nCape] = FALSE;
    return 0;
}

// 0x5A5670
void CNIFFreeBattlePvpSlot::OnRedCapeClicked()
{
    OnCapeClicked(1);
}

// 0x5A5860
void CNIFFreeBattlePvpSlot::OnGrayCapeClicked()
{
    OnCapeClicked(2);
}

// 0x5A5A50
void CNIFFreeBattlePvpSlot::OnBlueCapeClicked()
{
    OnCapeClicked(3);
}

// 0x5A5C40
void CNIFFreeBattlePvpSlot::OnWhiteCapeClicked()
{
    OnCapeClicked(4);
}

// 0x5A5E30
void CNIFFreeBattlePvpSlot::OnYellowCapeClicked()
{
    OnCapeClicked(5);
}

void CNIFFreeBattlePvpSlot::OnCapeClicked(int nCape)
{
    CNIFCheckBox* pCheck = m_apCapeChecks[nCape - 1];
    if ( !(g_pLocalPlayer->m_wActiveStates & STATE_ALIVE) )
    {
        // Dead: the click is undone.
        pCheck->SetChecked(!pCheck->IsChecked());
        ShowCapeMessage(s_szTextDead);
        return;
    }

    if ( pCheck->IsChecked() )
    {
        // The box stays unchecked until the server confirms the cape (CICPlayer::SetCapeMenuButton).
        pCheck->SetChecked(0);
        if ( g_pLocalPlayer->GetEquipCooldownSeconds() )
        {
            ShowCapeMessage(s_szTextJobState);
            return;
        }
        SetCapeChecksEnabled(0);
        for ( int nOther = 1; nOther <= CAPE_COUNT; ++nOther )
            SetCapeRequested(nOther, nOther == nCape);
        UncheckOtherCapes(nCape);
        g_pLocalPlayer->SetUnknown828(nCape);
        g_InterfaceNetSender.SendFreePvpCape((BYTE)nCape);
        return;
    }

    // Unchecked: the cape comes off.
    SetCapeChecksEnabled(0);
    SetCapeRequested(nCape, FALSE);
    if ( !g_pLocalPlayer->GetEquipCooldownSeconds() )
    {
        m_bCapeTakenOff = TRUE;
        g_pCGInterface->m_dw70C = 1;   // inlined 0x7796C0
        g_pLocalPlayer->SetUnknown828(PLAYER_CAPE_STATE_OFF);
    }
    g_InterfaceNetSender.SendFreePvpCape(CAPE_NONE);
}

void CNIFFreeBattlePvpSlot::UncheckOtherCapes(int nCape)
{
    if ( nCape != 1 ) SetRedCapeChecked(0);
    if ( nCape != 2 ) SetGrayCapeChecked(0);
    if ( nCape != 3 ) SetBlueCapeChecked(0);
    if ( nCape != 4 ) SetWhiteCapeChecked(0);
    if ( nCape != 5 ) SetYellowCapeChecked(0);
}

// 0x5A6020
void CNIFFreeBattlePvpSlot::OnCancelClicked()
{
    if ( !(g_pLocalPlayer->m_wActiveStates & STATE_ALIVE) )
    {
        ShowCapeMessage(s_szTextDead);
        return;
    }
    // A player shown as a COS model (TypeID 1 / 2 / 3) cannot take the cape off.
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(g_pLocalPlayer->GetRefObjId());
    if ( pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2 && pRecord->GetTID3() == 3 )
    {
        ShowCapeMessage(s_szTextOff);
        return;
    }
    bool bAnyCape = (m_bCapeTakenOff == TRUE);
    for ( int nCape = 1; nCape <= CAPE_COUNT; ++nCape )
    {
        if ( IsCapeChecked(nCape) || IsCapeRequested(nCape) )
            bAnyCape = true;
    }
    if ( !bAnyCape )
    {
        ShowCapeMessage(s_szTextOff);
        return;
    }

    for ( int nCape = 1; nCape <= CAPE_COUNT; ++nCape )
        SetCapeRequested(nCape, FALSE);
    UncheckOtherCapes(0);
    g_pLocalPlayer->SetUnknown828(PLAYER_CAPE_STATE_OFF);
    SetCapeChecksEnabled(0);
    g_InterfaceNetSender.SendFreePvpCape(CAPE_NONE);
    if ( !g_pLocalPlayer->GetEquipCooldownSeconds() )
        g_pCGInterface->m_dw70C = 1;   // inlined 0x7796C0
}

// 0x5A5330
void CNIFFreeBattlePvpSlot::SetRedCapeChecked(BYTE bChecked)
{
    m_apCapeChecks[0]->SetChecked(bChecked);
}

// 0x5A5350
void CNIFFreeBattlePvpSlot::SetGrayCapeChecked(BYTE bChecked)
{
    m_apCapeChecks[1]->SetChecked(bChecked);
}

// 0x5A5370
void CNIFFreeBattlePvpSlot::SetBlueCapeChecked(BYTE bChecked)
{
    m_apCapeChecks[2]->SetChecked(bChecked);
}

// 0x5A5390
void CNIFFreeBattlePvpSlot::SetWhiteCapeChecked(BYTE bChecked)
{
    m_apCapeChecks[3]->SetChecked(bChecked);
}

// 0x5A53B0
void CNIFFreeBattlePvpSlot::SetYellowCapeChecked(BYTE bChecked)
{
    m_apCapeChecks[4]->SetChecked(bChecked);
}

// 0x5A54E0
void CNIFFreeBattlePvpSlot::SetCapeChecksEnabled(BYTE bEnabled)
{
    for ( int nCape = 0; nCape < CAPE_COUNT; ++nCape )
        m_apCapeChecks[nCape]->SetEnabled(bEnabled);
}

// 0x5A53D0 .. 0x5A5410 (inlined)
bool CNIFFreeBattlePvpSlot::IsCapeChecked(int nCape) const
{
    return m_apCapeChecks[nCape - 1]->IsChecked();
}
