#include "CIFPartyMatchAuto.h"
#include "CIFPartyMatch.h"
#include "CIFRadioButton.h"
#include "CIFMessageBox.h"                      // MSGBOX_PARTY_PROPOSAL
#include "CMessageBoxManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData (the party, the registrations)
#include "SPartyInfo.h"
#include "CPartyRegData.h"
#include "CPartyRegDataMgr.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB8EC: "CIFPartyMatchAuto", sizeof 0x7CC, base CIFMainFrame (deleter 0x73E5C0, factory 0x73E6E0).
SGWndRuntimeClass g_CIFPartyMatchAutoRuntimeClass("CIFPartyMatchAuto", CIFPartyMatchAuto::CreateObject,
                                                  CIFPartyMatchAuto::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                  sizeof(CIFPartyMatchAuto), 0);

// 0xDB3BD4: the CIFPartyMatchAuto message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPartyMatchAuto, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CIFPartyMatchAuto::OnStartButton)    // 0x73EBC0
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CIFPartyMatchAuto::OnCancelButton)   // 0x73E6B0
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\ifpartymatchauto.txt";

    // The local character's job kinds (CICharactor::GetObjectKind) that restrict the purpose.
    const BYTE  OBJECT_KIND_TRADER = 1;
    const BYTE  OBJECT_KIND_THIEF  = 2;
    const BYTE  OBJECT_KIND_HUNTER = 3;
    const int   PURPOSE_HUNTING    = 0;
    const int   PURPOSE_QUEST      = 1;
    const int   PURPOSE_TRADER     = 2;
    const int   PURPOSE_THIEF      = 3;
    const int   MODE_OWN           = 1;             // the experience / item radio: 0 shared, 1 own
    const DWORD PARTY_SETTING_ON   = 1;
    const int   MSG_TYPE_ERROR     = 4;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // A horizontal radio row (purpose / race).
    void CreateRow(CIFRadioButton* pRadio, int nSpacing, int nLabelWidth, int nCount)
    {
        pRadio->SetOrigin(0, 0);
        pRadio->SetUnitSpacing(nSpacing);
        pRadio->SetLabelOffset(22);
        pRadio->SetLabelWidth(nLabelWidth);
        pRadio->CreateButtons(nCount, 1);
    }

    // A vertical shared / own pair.
    void CreateModePair(CIFRadioButton* pRadio, const wchar_t* pszShared, const wchar_t* pszOwn)
    {
        pRadio->SetOrigin(2, 2);
        pRadio->SetUnitSpacing(20);
        pRadio->SetLabelOffset(20);
        pRadio->SetLabelLayout(1);
        pRadio->SetLabelWidth(100);
        pRadio->CreateButtons(2, 0);
        pRadio->SetButtonTexts(Text(pszShared), Text(pszOwn));
    }
}

// 0x73E600
CIFPartyMatchAuto::CIFPartyMatchAuto()   // : CIFMainFrame() (0x816F20)
    : m_pPurpose(NULL)
    , m_pRace(NULL)
    , m_pExpMode(NULL)
    , m_pItemMode(NULL)
{
}

// 0x73E650 (scalar deleting 0x73E770, CTextBoard thunk 0x73E6C0): ~CIFMainFrame (0x816F60).
CIFPartyMatchAuto::~CIFPartyMatchAuto()
{
}

// 0x73E6E0
CIFPartyMatchAuto* CIFPartyMatchAuto::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartyMatchAuto));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartyMatchAuto();
}

// 0x73E5C0
void CIFPartyMatchAuto::DestroyObject(CIFPartyMatchAuto* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartyMatchAuto();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x73E640)
void* CIFPartyMatchAuto::GetClassMetadataAddress()
{
    return &g_CIFPartyMatchAutoRuntimeClass;
}

// slot 1 (0x73E6D0): the dword at record+0x0C (0xEEB8F8).
INT_PTR CIFPartyMatchAuto::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartyMatchAutoRuntimeClass.pParent;
}

// slot 3 (0x73E5F0)
void* CIFPartyMatchAuto::GetSharedDispatchMetadata()
{
    return &g_CIFPartyMatchAutoMessageMap;
}

// slot 10 (0x73E790)
char CIFPartyMatchAuto::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPurpose  = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PURPOSE, true));
    m_pRace     = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_RACE, true));
    m_pExpMode  = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_EXP_MODE, true));
    m_pItemMode = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_ITEM_MODE, true));

    CreateRow(m_pPurpose, 66, 50, 4);
    m_pPurpose->SetButtonTexts(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTCOMBAT"), Text(L"UIIT_STT_QUEST"),
                               Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTRADER"),
                               Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTHIEF"));
    // A trader or hunter only looks for trader parties, a thief only for thief parties; anybody else
    // cannot pick those two.
    const BYTE byKind = g_pLocalPlayer->GetObjectKind();
    if ( byKind == OBJECT_KIND_TRADER || byKind == OBJECT_KIND_HUNTER )
    {
        m_pPurpose->SetButtonEnabled(PURPOSE_HUNTING, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_QUEST, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_THIEF, 0);
    }
    else if ( g_pLocalPlayer->GetObjectKind() == OBJECT_KIND_THIEF )
    {
        m_pPurpose->SetButtonEnabled(PURPOSE_HUNTING, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_QUEST, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_TRADER, 0);
    }
    else
    {
        m_pPurpose->SetButtonEnabled(PURPOSE_TRADER, 0);
        m_pPurpose->SetButtonEnabled(PURPOSE_THIEF, 0);
    }

    CreateRow(m_pRace, 91, 100, 3);
    m_pRace->SetButtonTexts(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_CH"), Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_EU"),
                            Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_ANYTHING"));
    CreateModePair(m_pExpMode, L"UIIT_STT_PARTY_EXP_SHARE", L"UIIT_STT_PARTY_EXP_SELF");
    CreateModePair(m_pItemMode, L"UIIT_STT_PARTY_ITEM_SHARE", L"UIIT_STT_PARTY_ITEM_SELF");
    m_pRace->SelectButton(RACE_ANY);
    m_pExpMode->SelectButton(MODE_OWN);
    m_pItemMode->SelectButton(MODE_OWN);
    return 1;
}

// slot 43 (0x73E670)
char CIFPartyMatchAuto::CloseWindow()
{
    CIFWnd::CloseWindow();
    if ( GetParent()->IsKindOf(&g_CIFPartyMatchRuntimeClass) )
        static_cast<CIFPartyMatch*>(GetParent())->ShowAutoMatchDialog(0);
    return 1;
}

// 0x73EBC0 (control 50)
void CIFPartyMatchAuto::OnStartButton()
{
    if ( g_pCGInterface->GetMessageBoxManager()->FindMessageBox(CIFMessageBox::MSGBOX_PARTY_PROPOSAL) )
        return;
    if ( !GetParent()->IsKindOf(&g_CIFPartyMatchRuntimeClass) )
        return;
    CIFPartyMatch* pPartyMatch = static_cast<CIFPartyMatch*>(GetParent());
    if ( pPartyMatch->m_vecShownIds.empty() )
        return;

    g_pCGInterface->m_autoMatchQueue.Reset();
    CPartyRegData* pPage = g_charDependentData.m_partyReg.FindPageRegistrations((BYTE)pPartyMatch->GetSelectedPage());

    // The wanted settings (the party mode bits of SPartyRegEntry::byPartyMode).
    BYTE byPartyMode = (m_pExpMode->GetSelectedIndex() == 0) ? 1 : 0;
    if ( m_pItemMode->GetSelectedIndex() == 0 )
        byPartyMode |= 2;
    if ( g_charDependentData.GetParty()->dw08 == PARTY_SETTING_ON )
        byPartyMode |= 4;
    const BYTE byPurpose = (BYTE)m_pPurpose->GetSelectedIndex();
    const BYTE byRace = (BYTE)m_pRace->GetSelectedIndex();

    // Every shown party that matches (and takes the local level) is queued, ten at most.
    CIFPartyMatch::IdVector& vecIds = pPartyMatch->m_vecShownIds;
    for ( CIFPartyMatch::IdVector::iterator it = vecIds.begin(); it != vecIds.end(); ++it )
    {
        const SPartyRegEntry* pEntry = pPage->FindEntry(*it);
        if ( pEntry->byPurpose != byPurpose || pEntry->byPartyMode != byPartyMode )
            continue;
        if ( byRace != RACE_ANY && pEntry->byCountry != byRace )
            continue;
        const BYTE byLevel = g_pLocalPlayer->m_byLevel;
        if ( pEntry->byMinLevel <= byLevel && pEntry->byMaxLevel >= byLevel )
            g_pCGInterface->m_autoMatchQueue.vecIds.push_back(*it);
        if ( g_pCGInterface->m_autoMatchQueue.vecIds.size() == MAX_QUEUED )
            break;
    }

    g_pCGInterface->m_autoMatchQueue.bActive = 1;
    pPartyMatch->SetButtonsDisabled(1);
    const wchar_t* pszText;
    if ( g_pCGInterface->m_autoMatchQueue.ProcessNext() )
    {
        pszText = L"UIIT_MSG_PARTYMATCH_AUTO_PROGRESS";
    }
    else
    {
        pPartyMatch->SetButtonsDisabled(0);
        pszText = L"UIIT_MSG_PARTYMATCH_PSEARCH_NORESULT";
    }
    g_pCGInterface->ShowSystemMessageByType(MSG_TYPE_ERROR, Text(pszText));
    CloseWindow();
}
