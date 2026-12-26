#include "CIFSkillPracticeBox.h"
#include "CIFStatic.h"
#include "CIFEdit.h"
#include "CIFSlotWithHelp.h"
#include "CIFMessageBox.h"                      // MSGBOX_SKILL_POINT_SHORT
#include "CMessageBoxManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CSkillData.h"                    // CSkillData / SSkillRecord
#include "Data/MasteryData.h"                   // CMasteryData / SMasteryRecord
#include "Data/LevelData.h"                     // CLevelData / SLevelRecord
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB1FC (registered at 0xD6E6C0): "CIFSkillPracticeBox", sizeof 0x7F4, base CIFPractice.
SGWndRuntimeClass g_CIFSkillPracticeBoxRuntimeClass("CIFSkillPracticeBox", CIFSkillPracticeBox::CreateObject,
                                                    CIFSkillPracticeBox::DestroyObject, &g_CIFPracticeRuntimeClass,
                                                    sizeof(CIFSkillPracticeBox), 0);

// 0xDAF2E0: the CIFSkillPracticeBox message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSkillPracticeBox, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFSkillPracticeBox::OnChar)   // 0x706B30
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V, CIFSkillPracticeBox::OnConfirm)                     // 0x706A20
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFSkillPracticeBox::OnCancel)                      // 0x7061D0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifskillpracticebox.txt";
    const DWORD BACKGROUND_COLOR     = 0xFF0F0F0F;
    const int   DESCRIPTION_MARGIN   = 20;
    const DWORD DESCRIPTION_STYLE    = 0xC0;    // CIFEdit::AddEditStyle of the description
    const BYTE  MASTERY_LEVELS_ADDED = 1;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }
}

// 0x706170
CIFSkillPracticeBox::CIFSkillPracticeBox()   // : CIFPractice() (0x705D00)
    : m_dwCost(0)
{
    m_bConsumeMouse = 1;
    // The control pointers are set by OnCreate.
}

// 0x7061B0 (scalar deleting 0x706270, CTextBoard thunk 0x7061E0): ~CIFPractice (0x706010).
CIFSkillPracticeBox::~CIFSkillPracticeBox()
{
}

// 0x706200
CIFSkillPracticeBox* CIFSkillPracticeBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillPracticeBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillPracticeBox();
}

// 0x706140
void CIFSkillPracticeBox::DestroyObject(CIFSkillPracticeBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillPracticeBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7061A0)
void* CIFSkillPracticeBox::GetClassMetadataAddress()
{
    return &g_CIFSkillPracticeBoxRuntimeClass;
}

// slot 1 (0x7061F0): the dword at record+0x0C (0xEEB208).
INT_PTR CIFSkillPracticeBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillPracticeBoxRuntimeClass.pParent;
}

// slot 3 (0x706160)
void* CIFSkillPracticeBox::GetSharedDispatchMetadata()
{
    return &g_CIFSkillPracticeBoxMessageMap;
}

// slot 10 (0x706870)
char CIFSkillPracticeBox::OnCreate(int nParam)
{
    CIFPractice::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pSkillFrame   = m_resource.FindValueByKey(11, true);
    m_pSkillIcon    = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(12, true));
    m_pSkillName    = static_cast<CIFStatic*>(m_resource.FindValueByKey(13, true));
    m_pSkillLevel   = static_cast<CIFStatic*>(m_resource.FindValueByKey(15, true));
    m_pMasteryFrame = m_resource.FindValueByKey(16, true);
    m_pMasteryName  = static_cast<CIFStatic*>(m_resource.FindValueByKey(17, true));
    m_pDescription  = static_cast<CIFEdit*>(m_resource.FindValueByKey(18, true));
    m_pOkButton     = m_resource.FindValueByKey(CONTROL_OK, true);
    m_pCancelButton = m_resource.FindValueByKey(CONTROL_CANCEL, true);
    m_pQuestion     = static_cast<CIFStatic*>(m_resource.FindValueByKey(21, true));
    m_pCostLabel    = static_cast<CIFStatic*>(m_resource.FindValueByKey(22, true));
    m_pCost         = static_cast<CIFStatic*>(m_resource.FindValueByKey(23, true));
    m_resource.FindValueByKey(CONTROL_BACKGROUND, true)->m_dwBackColor = BACKGROUND_COLOR;   // inline 0x652DF0
    m_dwTargetId = 0;
    m_pSkillIcon->SetFlag64(0);
    m_pSkillIcon->SetSlotKind(SLOT_KIND_PRACTICE);
    RECT rcDescription;   // {x, y, cx, cy}
    m_pDescription->GetRect(&rcDescription);
    m_pDescription->SetWidth(rcDescription.right - DESCRIPTION_MARGIN);
    m_pDescription->AddEditStyle(DESCRIPTION_STYLE);
    SetMode(MODE_SKILL);
    return 1;
}

// slot 50 (0x706290)
void CIFSkillPracticeBox::SetMode(int nMode)
{
    m_nMode = nMode;
    unsigned char bSkill;
    const wchar_t* pszTitleKey;
    if ( nMode == MODE_SKILL )
    {
        bSkill = 1;
        pszTitleKey = L"UIIT_STT_CIRCULATION_PRACTICE_SKILL_WND";
    }
    else if ( nMode == MODE_MASTERY )
    {
        bSkill = 0;
        pszTitleKey = L"UIIT_STT_CIRCULATION_PRACTICE_MASTERY_WND";
    }
    else
    {
        return;
    }
    m_pSkillFrame->SetVisible(bSkill);
    m_pSkillIcon->SetVisible(bSkill);
    m_pSkillName->SetVisible(bSkill);
    m_pSkillLevel->SetVisible(bSkill);
    m_pMasteryFrame->SetVisible(!bSkill);
    m_pMasteryName->SetVisible(!bSkill);
    SetText(Text(pszTitleKey));
}

// 0x706B30 (WM_CHAR)
int CIFSkillPracticeBox::OnChar(int nChar, int /*nArg2*/, int /*nArg3*/)
{
    if ( nChar == VK_RETURN )
    {
        OnConfirm();
        return 1;
    }
    if ( nChar == VK_ESCAPE )
    {
        OnCancel();
        return 1;
    }
    return 0;
}

// 0x706A20 (control 19)
void CIFSkillPracticeBox::OnConfirm()
{
    const bool bEnoughPoints = g_pLocalPlayer->m_dwSkillPoints >= m_dwCost;
    if ( m_nMode == MODE_SKILL || m_nMode == MODE_MASTERY )
    {
        if ( !bEnoughPoints )
            g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
                g_pCGInterface, CIFMessageBox::MSGBOX_SKILL_POINT_SHORT, 0, g_dwLocalPlayerGID, LWString(L""));
        else if ( m_nMode == MODE_SKILL )
            g_InterfaceNetSender.SendSkillLearn(m_dwTargetId);
        else
            g_InterfaceNetSender.SendMasteryLevelUp(m_dwTargetId, MASTERY_LEVELS_ADDED);
    }
    SetVisible(0);
}

// 0x7063D0
void CIFSkillPracticeBox::SetPracticeData(int nMode, DWORD dwTargetId, BYTE byMasteryLevel)
{
    m_dwTargetId = dwTargetId;
    SetMode(nMode);
    if ( nMode == MODE_SKILL )
    {
        SSkillRecord* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwTargetId)->GetRecord();
        m_pSkillIcon->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
        m_pSkillName->SetText(Text(pSkill->strUISkillName));
        wchar_t szLevel[256];
        swprintf_s(szLevel, 256, L"%d", pSkill->byBasicLevel);
        m_pSkillLevel->SetText(szLevel);
        LWString strDescription;
        strDescription.assign(*g_TextStringManager.GetText(pSkill->strUISkillStudyDesc), 0, LWString::npos);
        m_pDescription->SetText(strDescription.c_str());
        m_pSkillIcon->SetHelpTarget(dwTargetId);
        // A first level is learned, a higher one reinforces the skill.
        if ( pSkill->byBasicLevel == 1 )
            m_pQuestion->SetTextFormatted(Text(L"UIIT_STT_SKILL_LEARN"), Text(pSkill->strUISkillName));
        else
            m_pQuestion->SetTextFormatted(Text(L"UIIT_STT_SKILL_REINFORCEMENT_MSG"), Text(pSkill->strUISkillName),
                                          (int)pSkill->byBasicLevel);
        m_pCost->SetTextFormatted(L"%d", pSkill->dwReqLearnSP);
        m_dwCost = pSkill->dwReqLearnSP;
    }
    else if ( nMode == MODE_MASTERY )
    {
        m_dwTargetId = dwTargetId;
        SMasteryRecord* pMastery = g_GlobalDataManager.FindMasteryData(dwTargetId)->GetData();
        m_pMasteryName->SetText(Text(pMastery->strNameCode));
        LWString strDescription;
        strDescription.assign(*g_TextStringManager.GetText(pMastery->strDescriptionID), 0, LWString::npos);
        m_pDescription->SetText(strDescription.c_str());
        m_pQuestion->SetTextFormatted(Text(L"UIIT_STT_SKILL_LEARN"), Text(pMastery->strNameCode),
                                      byMasteryLevel + 1);
        // The cost of the next level (the level table's Exp_M); nothing before the first level.
        if ( byMasteryLevel )
        {
            CLevelData* pLevel = g_GlobalDataManager.FindLevelData(byMasteryLevel);
            m_pCost->SetTextFormatted(L"%d", pLevel->GetData()->nExp_M);
            m_dwCost = pLevel->GetData()->nExp_M;
        }
        else
        {
            m_pCost->SetTextFormatted(L"%d", 0);
            m_dwCost = 0;
        }
    }
}
