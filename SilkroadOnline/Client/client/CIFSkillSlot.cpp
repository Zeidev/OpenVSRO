#include "CIFSkillSlot.h"
#include "CIFSkillPracticeBox.h"
#include "CIFSkillRemovalBox.h"
#include "CIFSkill.h"                           // the skill window's lists
#include "CIFMainPopup.h"
#include "CIFSlotWithHelp.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SMasterySlotTable.h"
#include "SPlayerSkillLists.h"
#include "Data/CSkillData.h"
#include "Data/SSkillTooltipInfo.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s, swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA69C (registered at 0xD6C2B0): "CIFSkillSlot", sizeof 0x3E0, base CIFWnd.
SGWndRuntimeClass g_CIFSkillSlotRuntimeClass("CIFSkillSlot", CIFSkillSlot::CreateObject,
                                             CIFSkillSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFSkillSlot), 0);

// 0xDA61A4: the CIFSkillSlot message map (control 2 -> OnUpgradeClicked), walked by the dispatcher.
BEGIN_MSGMAP(CIFSkillSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFSkillSlot::OnUpgradeClicked)   // 0x6A0700
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifskill_slot.txt";
    const char* const s_szSourceFile    = "D:\\vss-od\\Silkroad\\Client\\client\\IFSkillSlot.cpp";
    const int         ASSERT_LINE_GETDATA = 156;
    const char* const s_szDigitFormat   = "interface\\skill\\skl_lv_number_%d.ddj";
    const char* const s_szWithdraw      = "interface\\recycle\\rec_set_button.ddj";
    const char* const s_szLevelMax      = "interface\\skill\\skl_level_max.ddj";
    const char* const s_szButtonUp      = "interface\\skill\\skl_button_up.ddj";
    const char* const s_szButtonAdd     = "interface\\skill\\skl_button_add.ddj";
    const char* const s_szMasteryDisable = "interface\\skill\\skl_mastery_disable.ddj";

    const BYTE        HALF_ALPHA        = 0x80;
    const BYTE        FULL_ALPHA        = 0xFF;
    const BYTE        TOOLTIP_PARTS     = 7;        // CSkillData::BuildSkillTooltip: all parts

    enum
    {
        MSGBOX_SKILL_PRACTICE = 0,
        MSGBOX_SKILL_REMOVAL  = 1,
    };

    // The skill window's learned masteries and skills.
    SPlayerSkillLists& PlayerSkillLists()
    {
        return g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists;
    }

    // Set the level digit picture nDigit on pDigit.
    void SetDigitPicture(CIFWnd* pDigit, int nDigit)
    {
        char szPath[128];
        _snprintf_s(szPath, sizeof(szPath), _TRUNCATE, s_szDigitFormat, nDigit);
        pDigit->SetPrimaryTextureName(LString(szPath), 0, 0);
    }

    // One requirement line of the upgrade tooltip: the text of pszKey formatted with nValue, then a
    // line break.
    void AppendRequirementLine(LWString& strTooltip, const wchar_t* pszKey, int nValue)
    {
        wchar_t szLine[128];
        swprintf_s(szLine, 128, g_TextStringManager.GetText(pszKey)->c_str(), nValue);
        strTooltip.append(szLine);
        strTooltip.append(1, L'\n');
    }
}

// 0x6A07F0
CIFSkillSlot::CIFSkillSlot()   // : CIFWnd() (0x654520)
    : m_dwSkillId(0)
    , m_dwUpgradeSkillId(0)
    , m_nSlotIndex(-1)
    , m_n3D8(-1)
    , m_pSkillData(NULL)
{
    m_anUnused3CC[0] = -1;
    m_anUnused3CC[1] = -1;
    // The kind, the level and the controls are set by OnCreate / SetSkill.
}

// 0x6A0890 (scalar deleting 0x6A0960, CTextBoard thunk 0x6A0870): m_strUnused, then ~CIFWnd
// (0x653720).
CIFSkillSlot::~CIFSkillSlot()
{
}

// 0x6A08F0
CIFSkillSlot* CIFSkillSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillSlot();
}

// 0x6A0690
void CIFSkillSlot::DestroyObject(CIFSkillSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6A0860)
void* CIFSkillSlot::GetClassMetadataAddress()
{
    return &g_CIFSkillSlotRuntimeClass;
}

// slot 1 (0x6A0880): the dword at record+0x0C (0xEEA6A8).
INT_PTR CIFSkillSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillSlotRuntimeClass.pParent;
}

// slot 3 (0x6A06B0)
void* CIFSkillSlot::GetSharedDispatchMetadata()
{
    return &g_CIFSkillSlotMessageMap;
}

// slot 10 (0x6A0980)
char CIFSkillSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIcon   = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pButton = m_resource.FindValueByKey(CONTROL_BUTTON, true);
    m_pIcon->SetSlotKind(ICON_SLOT_KIND);
    return 1;
}

// slot 13 (0x6A06C0)
int CIFSkillSlot::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 49 (0x6A06D0)
void CIFSkillSlot::SetDragEnabled(unsigned char bEnabled)
{
    m_pIcon->SetFlag64(bEnabled);
    SetFlag64(0);
}

// 0x6A0700
void CIFSkillSlot::OnUpgradeClicked()
{
    if ( m_bySlotKind == SLOT_KIND_WITHDRAW )
    {
        CIFWnd* pBox = g_pCGInterface->CreatePracticeBox(MSGBOX_SKILL_REMOVAL);
        pBox->SetVisible(1);
        pBox->RequestTailReorder();
        static_cast<CIFSkillRemovalBox*>(pBox)->SetRemovalData(0, m_dwSkillId);
        int nWithdrawable = PlayerSkillLists().GetWithdrawableLevelCount(m_dwSkillId);
        static_cast<CIFSkillRemovalBox*>(pBox)->SetRemovalLimits(m_byLevel, (BYTE)nWithdrawable);
    }
    else
    {
        CIFWnd* pBox = g_pCGInterface->CreatePracticeBox(MSGBOX_SKILL_PRACTICE);
        static_cast<CIFSkillPracticeBox*>(pBox)->SetPracticeData(CIFSkillPracticeBox::MODE_SKILL, m_dwUpgradeSkillId, 0);
        pBox->SetVisible(1);
        pBox->RequestTailReorder();
    }
}

// 0x6A0A00
void CIFSkillSlot::ClearSkill()
{
    m_dwSkillId = 0;
    m_pIcon->SetPrimaryTextureName(LString(""), 0, 0);
}

// 0x6A0A50
void CIFSkillSlot::UpdateLevelDigits()
{
    if ( m_bySlotKind == SLOT_KIND_NEXT_LEVEL || m_bySlotKind == SLOT_KIND_WITHDRAW_LEARNED )
    {
        m_resource.FindValueByKey(CONTROL_LEVEL_BACK, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_LEVEL_DIGIT, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_LEVEL_TENS, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_LEVEL_ONES, true)->SetVisible(0);
        return;
    }

    m_resource.FindValueByKey(CONTROL_LEVEL_BACK, true)->SetVisible(1);
    const BYTE byLevel = g_GlobalDataManager.GetSkillData(m_dwSkillId)->byBasicLevel;
    if ( byLevel < 10 )
    {
        m_resource.FindValueByKey(CONTROL_LEVEL_TENS, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_LEVEL_ONES, true)->SetVisible(0);
        CIFWnd* pDigit = m_resource.FindValueByKey(CONTROL_LEVEL_DIGIT, true);
        pDigit->SetVisible(1);
        SetDigitPicture(pDigit, byLevel);
    }
    else
    {
        m_resource.FindValueByKey(CONTROL_LEVEL_DIGIT, true)->SetVisible(0);
        CIFWnd* pTens = m_resource.FindValueByKey(CONTROL_LEVEL_TENS, true);
        CIFWnd* pOnes = m_resource.FindValueByKey(CONTROL_LEVEL_ONES, true);
        pTens->SetVisible(1);
        pOnes->SetVisible(1);
        SetDigitPicture(pTens, byLevel / 10);
        SetDigitPicture(pOnes, byLevel % 10);
    }
}

// 0x6A0F20
void CIFSkillSlot::UpdateUpgradeButton()
{
    LWString strTooltip(L"");
    m_pButton->SetTooltipText(&strTooltip);
    m_pButton->RemoveStyle(STYLE_TOOLTIP);

    if ( m_bySlotKind == SLOT_KIND_WITHDRAW || m_bySlotKind == SLOT_KIND_WITHDRAW_HIDDEN
      || m_bySlotKind == SLOT_KIND_WITHDRAW_LEARNED )
    {
        m_pButton->SetPrimaryTextureName(LString(s_szWithdraw), 0, 0);
        return;
    }

    SSkillTooltipInfo info;
    CSkillData* pNext = NULL;      // the skill the button learns (kinds 1..4 leave it NULL)
    if ( m_bySlotKind == SLOT_KIND_NEXT_LEVEL )
    {
        pNext = m_pSkillData;
        m_dwUpgradeSkillId = m_pSkillData->GetRecord()->dwID;
    }
    else if ( m_bySlotKind == SLOT_KIND_LEARN )
    {
        SSkillRecord* pRecord = m_pSkillData->GetRecord();
        pNext = g_GlobalDataManager.FindSkillInGroupByLevel(pRecord->dwGroupID,
                                                            (BYTE)(pRecord->byBasicLevel + 1));
        if ( !pNext )
        {
            // The last level of the line: "max level" when the mastery board shows the skill.
            m_dwUpgradeSkillId = pRecord->dwID;
            SMasterySlotTable* pTable = g_GlobalDataManager.FindMasterySlotTable(pRecord->adwReqCommonMastery[0]);
            if ( pTable->ContainsSkill(pRecord->dwID) )
            {
                m_pButton->SetPrimaryTextureName(LString(s_szLevelMax), 0, 0);
                m_pButton->SetEnabled(0);
            }
            return;
        }
        pNext->BuildSkillTooltip(TOOLTIP_PARTS, &info, 0);
        m_dwUpgradeSkillId = pNext->GetRecord()->dwID;
    }

    SPlayerSkillLists& lists = PlayerSkillLists();
    SSkillRecord* pNextRecord = pNext->GetRecord();
    if ( lists.FindMastery(pNextRecord->adwReqCommonMastery[0])->byLevel < pNextRecord->abyReqCommonMasteryLevel[0] )
    {
        m_pButton->SetVisible(0);
        return;
    }

    // Every skill one level below in the line must be learned.
    bool bPreviousLearned = true;
    CSkillData::LevelList* pPrevious = pNext->GetPreviousLevels();
    for ( CSkillData::LevelList::iterator it = pPrevious->begin(); it != pPrevious->end(); ++it )
    {
        if ( !PlayerSkillLists().IsSkillOrHigherKnown((*it)->GetRecord()->dwID) )
        {
            bPreviousLearned = false;
            break;
        }
    }
    if ( m_bySlotKind == SLOT_KIND_NEXT_LEVEL )
        m_pIcon->SetAlpha(HALF_ALPHA);

    if ( !bPreviousLearned )
    {
        if ( m_bySlotKind != SLOT_KIND_NEXT_LEVEL )
            m_pButton->SetVisible(0);
        return;
    }
    if ( g_pLocalPlayer->m_wStrength < pNextRecord->nReqCommonStr
      || g_pLocalPlayer->m_wIntellect < pNextRecord->nReqCommonInt )
        return;
    if ( g_pLocalPlayer->m_dwSkillPoints < pNextRecord->dwReqLearnSP )
    {
        m_pButton->SetVisible(0);
        return;
    }

    m_dwUpgradeSkillId = pNextRecord->dwID;
    m_pButton->SetVisible(1);
    if ( m_bySlotKind == SLOT_KIND_NEXT_LEVEL )
    {
        m_pIcon->SetAlpha(HALF_ALPHA);
        m_pButton->SetPrimaryTextureName(LString(s_szButtonAdd), 0, 0);
        return;
    }

    m_pButton->AddStyle(STYLE_TOOLTIP);
    m_pButton->SetPrimaryTextureName(LString(s_szButtonUp), 0, 0);
    if ( pNextRecord->nConsumeHP )
        AppendRequirementLine(strTooltip, L"PARAM_REQ_HP", pNextRecord->nConsumeHP);
    if ( pNextRecord->nConsumeMP )
        AppendRequirementLine(strTooltip, L"PARAM_REQ_MP", pNextRecord->nConsumeMP);
    if ( pNextRecord->wConsumeHPRatio )
        AppendRequirementLine(strTooltip, L"PARAM_REQ_HP_RATIO", pNextRecord->wConsumeHPRatio);
    if ( pNextRecord->wConsumeMPRatio )
        AppendRequirementLine(strTooltip, L"PARAM_REQ_MP_RATIO", pNextRecord->wConsumeMPRatio);
    strTooltip.append(info.strEffect);
    // The last character (the effect text's line break) is cut off.
    strTooltip = strTooltip.substr(0, strTooltip.size() - 1);
    m_pButton->SetTooltipText(&strTooltip);
}

// 0x6A15F0
void CIFSkillSlot::SetSkill(BYTE bySlotKind, DWORD dwSkillId)
{
    if ( !dwSkillId )
    {
        m_pButton->SetVisible(0);
        return;
    }

    m_bySlotKind = bySlotKind;
    m_dwSkillId  = dwSkillId;
    m_pSkillData = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    m_byLevel    = m_pSkillData->GetRecord()->byBasicLevel;
    m_pIcon->SetAlpha(FULL_ALPHA);
    m_pButton->SetVisible(1);
    switch ( bySlotKind )
    {
    case SLOT_KIND_LEARN:
        m_pButton->SetVisible(1);
        m_pIcon->SetFlag64(1);
        break;
    case SLOT_KIND_WITHDRAW:
        m_pButton->SetVisible(1);
        m_pIcon->SetFlag64(0);
        break;
    case SLOT_KIND_WITHDRAW_HIDDEN:
    case SLOT_KIND_WITHDRAW_LEARNED:
    case SLOT_KIND_NEXT_LEVEL:
        m_pButton->SetVisible(0);
        m_pIcon->SetFlag64(0);
        break;
    default:
        break;
    }
    if ( m_pIcon->m_currentAlpha != FULL_ALPHA )
        m_pIcon->SetFlag64(0);
    if ( !m_pSkillData->GetRecord()->byBasicActivity )
        m_pIcon->SetFlag64(0);

    // The icon of a learned skill, or of one whose mastery allows it; else the disabled picture.
    if ( PlayerSkillLists().IsSkillOrHigherKnown(dwSkillId)
      || (m_bySlotKind != SLOT_KIND_WITHDRAW_LEARNED && PlayerSkillLists().HasRequiredMastery(dwSkillId)) )
        m_pIcon->SetPrimaryTextureName(m_pSkillData->GetRecord()->strUIIconFile, 0, 0);
    else
        m_pIcon->SetPrimaryTextureName(LString(s_szMasteryDisable), 0, 0);
    m_pIcon->SetHelpTarget(dwSkillId);

    if ( bySlotKind == SLOT_KIND_DISPLAY )
    {
        m_pIcon->SetPrimaryTextureName(m_pSkillData->GetRecord()->strUIIconFile, 0, 0);
        m_pButton->SetVisible(0);
        return;
    }

    RECT rcUnused;      // the original reads the window rect and does not use it
    GetRect(&rcUnused);
    if ( !m_pSkillData->GetRecord() && !BSAssertDialog(ASSERT_LINE_GETDATA, s_szSourceFile, "m_pSkill->GetData()") )
        __debugbreak();
    UpdateUpgradeButton();
    UpdateLevelDigits();
}
