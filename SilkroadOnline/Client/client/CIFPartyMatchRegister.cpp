#include "CIFPartyMatchRegister.h"
#include "CIFPartyMatch.h"
#include "CIFRadioButton.h"
#include "CIFEdit.h"
#include "CIFMessageBox.h"                      // MSGBOX_PARTY_PROPOSAL
#include "CMessageBoxManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SPartyInfo.h"
#include "CPartyRegData.h"                      // SPartyRegEntry
#include "SPartyMatchRegistration.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // WideToLString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtol
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB90C: "CIFPartyMatchRegister", sizeof 0x7D0, base CIFMainFrame (deleter 0x73EE60, factory 0x73EFA0).
SGWndRuntimeClass g_CIFPartyMatchRegisterRuntimeClass("CIFPartyMatchRegister", CIFPartyMatchRegister::CreateObject,
                                                      CIFPartyMatchRegister::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                      sizeof(CIFPartyMatchRegister), 0);

// 0xDB3DC8: the CIFPartyMatchRegister message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPartyMatchRegister, CIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFPartyMatchRegister::OnChar)   // 0x73EF60
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFPartyMatchRegister::OnRegisterButton)              // 0x73F370
    MSGMAP_ENTRY(0x1, 0x0, 61, 61, MSGSIG_V, CIFPartyMatchRegister::OnCancelButton)                // 0x73EF50
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CIFPartyMatchRegister::OnPurposeChanged)              // 0x73F610
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifpartymatchregister.txt";

    // The purpose buttons (x, y origin, spacing, label offset / width).
    const int   PURPOSE_UNIT_SPACING = 66;
    const int   PURPOSE_LABEL_OFFSET = 22;
    const int   PURPOSE_LABEL_WIDTH  = 50;
    // The local character's job kinds (CICharactor::GetObjectKind) that restrict the purpose.
    const BYTE  OBJECT_KIND_TRADER   = 1;
    const BYTE  OBJECT_KIND_THIEF    = 2;
    const BYTE  OBJECT_KIND_HUNTER   = 3;

    const UINT  LEVEL_MAX_LENGTH     = 3;
    const int   LEVEL_MIN            = 1;
    const int   LEVEL_MAX            = 110;
    const UINT  TITLE_MAX_LENGTH     = 50;
    const DWORD EDIT_STYLE_NUMERIC   = 1;
    const DWORD EDIT_STYLE_TITLE     = 2;
    const int   MSG_TYPE_ERROR       = 4;
    const DWORD PARTY_SETTING_ON     = 1;           // SPartyInfo dw00 / dw04 / dw08

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The level edits accept 1 .. 110 and clamp to it.
    void SetupLevelEdit(CIFEdit* pEdit, int nValue)
    {
        pEdit->SetMaxLength(LEVEL_MAX_LENGTH);
        pEdit->AddEditStyle(EDIT_STYLE_NUMERIC);
        pEdit->SetNumericLowerBound(LEVEL_MIN);
        pEdit->SetMaxNumber(LEVEL_MAX);
        pEdit->SetClampToMin(1);
        pEdit->SetClampToMax(1);
        pEdit->SetText(FormatToStaticWString(L"%d", nValue));
    }
}

// 0x73EE90
CIFPartyMatchRegister::CIFPartyMatchRegister()   // : CIFMainFrame() (0x816F20)
    : m_bEditMode(MODE_REGISTER)
    , m_dwRegId(0)
    , m_pPurpose(NULL)
    , m_dw7C8(0)
    , m_dw7CC(0)
{
}

// 0x73EEE0 (scalar deleting 0x73F010, CTextBoard thunk 0x73EF80): ~CIFMainFrame (0x816F60).
CIFPartyMatchRegister::~CIFPartyMatchRegister()
{
}

// 0x73EFA0
CIFPartyMatchRegister* CIFPartyMatchRegister::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartyMatchRegister));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartyMatchRegister();
}

// 0x73EE60
void CIFPartyMatchRegister::DestroyObject(CIFPartyMatchRegister* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartyMatchRegister();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x73EED0)
void* CIFPartyMatchRegister::GetClassMetadataAddress()
{
    return &g_CIFPartyMatchRegisterRuntimeClass;
}

// slot 1 (0x73EF90): the dword at record+0x0C (0xEEB918).
INT_PTR CIFPartyMatchRegister::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartyMatchRegisterRuntimeClass.pParent;
}

// slot 3 (0x73EE80)
void* CIFPartyMatchRegister::GetSharedDispatchMetadata()
{
    return &g_CIFPartyMatchRegisterMessageMap;
}

// slot 10 (0x73F820)
char CIFPartyMatchRegister::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The four purpose buttons in a row.
    m_pPurpose = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PURPOSE, true));
    m_pPurpose->SetOrigin(0, 0);
    m_pPurpose->SetUnitSpacing(PURPOSE_UNIT_SPACING);
    m_pPurpose->SetLabelOffset(PURPOSE_LABEL_OFFSET);
    m_pPurpose->SetLabelWidth(PURPOSE_LABEL_WIDTH);
    m_pPurpose->CreateButtons(PURPOSE_COUNT, 1);
    m_pPurpose->SetButtonTexts(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTCOMBAT"), Text(L"UIIT_STT_QUEST"),
                               Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTRADER"),
                               Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTHIEF"));

    // A trader or hunter only registers as a trader party, a thief only as a thief party; anybody
    // else cannot pick those two.
    const BYTE byKind = g_pLocalPlayer->GetObjectKind();
    if ( byKind == OBJECT_KIND_TRADER || byKind == OBJECT_KIND_HUNTER )
    {
        m_pPurpose->SetButtonEnabled(PURPOSE_HUNTING, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_QUEST, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_THIEF, 0);
        m_pPurpose->SelectButton(PURPOSE_TRADER);
        OnPurposeChanged();
    }
    else if ( g_pLocalPlayer->GetObjectKind() == OBJECT_KIND_THIEF )
    {
        m_pPurpose->SetButtonEnabled(PURPOSE_HUNTING, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_QUEST, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_TRADER, 0);
        m_pPurpose->SelectButton(PURPOSE_THIEF);
        OnPurposeChanged();
    }
    else
    {
        m_pPurpose->SetButtonEnabled(PURPOSE_TRADER, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_THIEF, 0);
    }

    SetupLevelEdit(static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_MIN_LEVEL, true)), LEVEL_MIN);
    SetupLevelEdit(static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_MAX_LEVEL, true)), LEVEL_MAX);
    OnPurposeChanged();
    RefreshPartyModeTexts();
    m_dwRegId = 0;

    CIFEdit* pTitle = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_TITLE, true));
    pTitle->SetMaxLength(TITLE_MAX_LENGTH);
    pTitle->AddEditStyle(EDIT_STYLE_TITLE);
    pTitle->SetFocusWindow();
    pTitle->SetHighlighted(1);
    return 1;
}

// slot 43 (0x73EF00)
char CIFPartyMatchRegister::CloseWindow()
{
    CIFWnd::CloseWindow();
    if ( GetParent()->IsKindOf(&g_CIFPartyMatchRuntimeClass) )
    {
        CIFPartyMatch* pPartyMatch = static_cast<CIFPartyMatch*>(GetParent());
        pPartyMatch->ShowRegistrationDialog(0, 0);
        pPartyMatch->RefreshButtonStates();
    }
    return 1;
}

// 0x73EF60 (WM_CHAR)
int CIFPartyMatchRegister::OnChar(int nChar, int /*nArg2*/, int /*nArg3*/)
{
    if ( nChar != VK_ESCAPE )
        return 0;
    OnCancelButton();
    return 1;
}

// 0x73F370 (control 60)
void CIFPartyMatchRegister::OnRegisterButton()
{
    if ( g_pCGInterface->GetMessageBoxManager()->FindMessageBox(CIFMessageBox::MSGBOX_PARTY_PROPOSAL) )
        return;

    SPartyMatchRegistration reg;
    reg.dwRegId = m_dwRegId;
    reg.dwReserved04 = 0;
    SPartyInfo* pParty = g_charDependentData.GetParty();
    if ( pParty->dw00 == PARTY_SETTING_ON )
        reg.byPartyMode |= 1;
    if ( pParty->dw04 == PARTY_SETTING_ON )
        reg.byPartyMode |= 2;
    if ( pParty->dw08 == PARTY_SETTING_ON )
        reg.byPartyMode |= 4;
    reg.byPurpose = (BYTE)static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PURPOSE, true))
                        ->GetSelectedIndex();
    const int nMinLevel = _wtol(m_resource.FindValueByKey(CONTROL_MIN_LEVEL, true)->GetText());
    const int nMaxLevel = _wtol(m_resource.FindValueByKey(CONTROL_MAX_LEVEL, true)->GetText());
    reg.byMinLevel = (BYTE)nMinLevel;
    reg.byMaxLevel = (BYTE)nMaxLevel;
    reg.strTitle = WideToLString(m_resource.FindValueByKey(CONTROL_TITLE, true)->GetText());

    if ( nMinLevel <= 0 || nMinLevel > nMaxLevel )
    {
        g_pCGInterface->ShowSystemMessageByType(MSG_TYPE_ERROR, Text(L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_LEVEL"));
        return;
    }
    if ( reg.strTitle.empty() )
    {
        g_pCGInterface->ShowSystemMessageByType(MSG_TYPE_ERROR, Text(L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_TITLE"));
        return;
    }
    if ( m_bEditMode == MODE_REGISTER )
        g_InterfaceNetSender.SendPartyMatchRegister(&reg);
    else if ( m_bEditMode == MODE_EDIT )
        g_InterfaceNetSender.SendPartyMatchUpdate(&reg);
    CloseWindow();
}

// 0x73F610 (control 40)
void CIFPartyMatchRegister::OnPurposeChanged()
{
    // (The original copies the current title into an unused local string first.)
    CIFWnd* pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    switch ( m_pPurpose->GetSelectedIndex() )
    {
    case PURPOSE_HUNTING:
        pTitle->SetText(Text(L"UIIT_MSG_PARTYMATCH_RECORD_DEFAULT1"));
        break;
    case PURPOSE_TRADER:
        pTitle->SetText(Text(L"UIIT_MSG_PARTYMATCH_RECORD_DEFAULT2"));
        break;
    case PURPOSE_QUEST:
        pTitle->SetText(Text(L"UIIT_MSG_PARTYMATCH_RECORD_DEFAULT3"));
        break;
    case PURPOSE_THIEF:
        pTitle->SetText(Text(L"UIIT_MSG_PARTYMATCH_RECORD_DEFAULT4"));
        break;
    }
}

// 0x73F030
void CIFPartyMatchRegister::SetRegistration(const SPartyRegEntry* pEntry)
{
    m_dwRegId = pEntry->dwRegId;
    static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PURPOSE, true))->SelectButton(pEntry->byPurpose);
    m_resource.FindValueByKey(CONTROL_EXP_MODE, true)->SetText(
        (pEntry->byPartyMode & 1) ? Text(L"UIIT_STT_PARTY_EXP_SHARE") : Text(L"UIIT_STT_PARTY_EXP_SELF"));
    m_resource.FindValueByKey(CONTROL_ITEM_MODE, true)->SetText(
        (pEntry->byPartyMode & 2) ? Text(L"UIIT_STT_PARTY_ITEM_SHARE") : Text(L"UIIT_STT_PARTY_ITEM_SELF"));

    CIFWnd* pMinLevel = m_resource.FindValueByKey(CONTROL_MIN_LEVEL, true);
    CIFWnd* pMaxLevel = m_resource.FindValueByKey(CONTROL_MAX_LEVEL, true);
    wchar_t szBuffer[128];
    swprintf_s(szBuffer, 128, L"%d", pEntry->byMinLevel);
    pMinLevel->SetText(szBuffer);
    swprintf_s(szBuffer, 128, L"%d", pEntry->byMaxLevel);
    pMaxLevel->SetText(szBuffer);
    // SPartyRegEntry::strLeader holds the party title text.
    m_resource.FindValueByKey(CONTROL_TITLE, true)->SetText(pEntry->strLeader.c_str());
}

// 0x73F1F0
void CIFPartyMatchRegister::RefreshPartyModeTexts()
{
    CIFWnd* pExpMode  = m_resource.FindValueByKey(CONTROL_EXP_MODE, true);
    CIFWnd* pItemMode = m_resource.FindValueByKey(CONTROL_ITEM_MODE, true);
    pExpMode->SetText(g_charDependentData.GetParty()->dw00 ? Text(L"UIIT_STT_PARTY_EXP_SHARE")
                                                           : Text(L"UIIT_STT_PARTY_EXP_SELF"));
    pItemMode->SetText(g_charDependentData.GetParty()->dw04 ? Text(L"UIIT_STT_PARTY_ITEM_SHARE")
                                                            : Text(L"UIIT_STT_PARTY_ITEM_SELF"));
}
