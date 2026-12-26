#include "CIFSkillRemovalBox.h"
#include "CIFSkillWithdrawal.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"                       // GetInventory
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CSkillData.h"                    // CSkillData / SSkillRecord
#include "Data/MasteryData.h"                   // SMasteryRecord
#include "Data/LevelData.h"                     // CLevelData / SLevelRecord
#include "Data/DropGoldData.h"                  // SDropGoldRecord
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <math.h>                               // floor
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB21C (registered at 0xD6E770): "CIFSkillRemovalBox", sizeof 0x804, base CIFPractice.
SGWndRuntimeClass g_CIFSkillRemovalBoxRuntimeClass("CIFSkillRemovalBox", CIFSkillRemovalBox::CreateObject,
                                                   CIFSkillRemovalBox::DestroyObject, &g_CIFPracticeRuntimeClass,
                                                   sizeof(CIFSkillRemovalBox), 0);

// 0xDAF554: the CIFSkillRemovalBox message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSkillRemovalBox, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFSkillRemovalBox::OnIncrease)   // 0x707380
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CIFSkillRemovalBox::OnDecrease)   // 0x7073A0
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CIFSkillRemovalBox::OnConfirm)    // 0x706E20
    MSGMAP_ENTRY(0x1, 0x0, 23, 23, MSGSIG_V, CIFSkillRemovalBox::OnCancel)     // 0x706EB0
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szLayout     = "resinfo\\ifskillremovalbox.txt";
    const char* const s_szSourceFile = "IFSkillRemovalBox.cpp";
    const int   WND_SKILL_WITHDRAWAL = 43;          // CGInterface panel: CIFSkillWithdrawal (0x799570)
    const int   GROUP_DIGITS         = 3;
    const int   SKILL_POINT_PENALTY  = 20;          // % of the skill points kept back in the paid layout
    const wchar_t* const s_szCountZero = L"0";

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    // The gold of one withdrawn level: (byLevel / 10 + 1) * the level's gold base, rounded.
    int LevelGoldCost(int nLevel, double dGoldBase)
    {
        return (int)floor(((double)nLevel / 10.0 + 1.0) * dGoldBase + 0.5);
    }

    // A button enabled / disabled only when its state changes.
    void SetButtonState(CIFButton* pButton, bool bEnabled)
    {
        if ( pButton->IsEnabled() != bEnabled )
            pButton->SetEnabled(bEnabled);
    }
}

// 0x706B90
CIFSkillRemovalBox::CIFSkillRemovalBox()   // : CIFPractice() (0x705D00)
    : m_pScrollItem(NULL)
{
    // The other members are set by OnCreate / SetRemovalData / SetRemovalLimits.
}

// 0x706BD0 (scalar deleting 0x706F90, CTextBoard thunk 0x706EC0): ~CIFPractice (0x706010).
CIFSkillRemovalBox::~CIFSkillRemovalBox()
{
}

// 0x706F20
CIFSkillRemovalBox* CIFSkillRemovalBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillRemovalBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillRemovalBox();
}

// 0x706B60
void CIFSkillRemovalBox::DestroyObject(CIFSkillRemovalBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillRemovalBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x706BC0)
void* CIFSkillRemovalBox::GetClassMetadataAddress()
{
    return &g_CIFSkillRemovalBoxRuntimeClass;
}

// slot 1 (0x706F10): the dword at record+0x0C (0xEEB228).
INT_PTR CIFSkillRemovalBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillRemovalBoxRuntimeClass.pParent;
}

// slot 3 (0x706B80)
void* CIFSkillRemovalBox::GetSharedDispatchMetadata()
{
    return &g_CIFSkillRemovalBoxMessageMap;
}

// slot 10 (0x7077C0)
char CIFSkillRemovalBox::OnCreate(int nParam)
{
    CIFPractice::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pSkillPoints  = static_cast<CIFStatic*>(m_resource.FindValueByKey(11, true));
    m_pGoldCost     = static_cast<CIFStatic*>(m_resource.FindValueByKey(12, true));
    m_pGold         = static_cast<CIFStatic*>(m_resource.FindValueByKey(13, true));
    m_pCurrentLevel = static_cast<CIFStatic*>(m_resource.FindValueByKey(14, true));
    m_pNewLevel     = static_cast<CIFStatic*>(m_resource.FindValueByKey(15, true));
    m_pCount        = static_cast<CIFStatic*>(m_resource.FindValueByKey(16, true));
    m_pScrollLine   = static_cast<CIFStatic*>(m_resource.FindValueByKey(17, true));
    m_pIcon         = m_resource.FindValueByKey(18, true);
    m_pName         = static_cast<CIFStatic*>(m_resource.FindValueByKey(19, true));
    m_pIncrease     = static_cast<CIFButton*>(m_resource.FindValueByKey(20, true));
    m_pDecrease     = static_cast<CIFButton*>(m_resource.FindValueByKey(21, true));
    m_pOkButton     = m_resource.FindValueByKey(22, true);
    m_pCancelButton = m_resource.FindValueByKey(23, true);

    CIFWnd* pWithdrawal = g_pCGInterface->m_windows.FindValueByKey(WND_SKILL_WITHDRAWAL, true);
    if ( !pWithdrawal )
        if ( !BSAssertDialog(102, s_szSourceFile, "m_pGInterface->GetSkillWithdrawal()") )
            __debugbreak();
    SetLayoutType(static_cast<CIFSkillWithdrawal*>(
        g_pCGInterface->m_windows.FindValueByKey(WND_SKILL_WITHDRAWAL, true))->GetSkillWindowType());
    m_pGoldCost->SetText(s_szCountZero);
    return 1;
}

// 0x707380 (control 20)
void CIFSkillRemovalBox::OnIncrease()
{
    if ( m_byCount < m_byMaxCount )
    {
        ++m_byCount;
        Refresh();
    }
}

// 0x7073A0 (control 21)
void CIFSkillRemovalBox::OnDecrease()
{
    if ( m_byCount )
    {
        --m_byCount;
        Refresh();
    }
}

// 0x706E20 (control 22)
void CIFSkillRemovalBox::OnConfirm()
{
    if ( !m_byCount )
        return;
    const BYTE byNewLevel = (BYTE)(m_byLevel - m_byCount);
    if ( m_nMode == MODE_SKILL )
    {
        g_InterfaceNetSender.SendSkillWithdraw(m_pScrollItem->dwID, m_dwRemovalId, byNewLevel);
        SetVisible(0);
    }
    else if ( m_nMode == MODE_MASTERY )
    {
        g_InterfaceNetSender.SendMasteryWithdraw(m_pScrollItem->dwID, m_dwRemovalId, byNewLevel);
        SetVisible(0);
    }
}

// 0x707600
void CIFSkillRemovalBox::SetRemovalData(int nMode, DWORD dwTargetId)
{
    m_nMode = nMode;
    m_dwRemovalId = dwTargetId;
    const wchar_t* pszTitleKey = NULL;
    if ( nMode == MODE_SKILL )
    {
        SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwTargetId);
        m_pIcon->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
        m_pName->SetText(Text(pSkill->strUISkillName));
        pszTitleKey = L"UIIT_STT_CIRCULATION_WITHDRAW_SKILL_WND";
    }
    else if ( nMode == MODE_MASTERY )
    {
        SMasteryRecord* pMastery = g_GlobalDataManager.GetMasteryRecord(dwTargetId);
        m_pIcon->SetPrimaryTextureName(pMastery->strIcon, 0, 0);
        m_pName->SetText(Text(pMastery->strNameCode));
        pszTitleKey = L"UIIT_STT_CIRCULATION_WITHDRAW_MASTERY_WND";
    }
    if ( pszTitleKey )
        SetText(Text(pszTitleKey));

    // The withdrawal scroll the interface keeps for the dialog.
    m_pScrollItem = g_pCGInterface->m_pPendingItemRecord;
    m_resource.FindValueByKey(CONTROL_SCROLL_ICON, true)->SetPrimaryTextureName(m_pScrollItem->strAssocFileIcon, 0, 0);
}

// 0x7073C0
void CIFSkillRemovalBox::SetRemovalLimits(BYTE byLevel, BYTE byWithdrawable)
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    const __int64 n64Gold = pInventory->m_n64Gold;
    const int nScrolls = pInventory->CountItemQuantity(m_pScrollItem->dwID);
    m_byLevel = byLevel;
    m_byMaxCount = (byWithdrawable >= nScrolls) ? (BYTE)nScrolls : byWithdrawable;
    m_byMinLevel = (BYTE)(byLevel - m_byMaxCount);
    m_byCount = 0;

    LWString strGold;
    FormatInt64Grouped(&strGold, n64Gold, GROUP_DIGITS, NULL);
    m_pGold->SetTextFormatted(L"%s", strGold.c_str());
    m_pCurrentLevel->SetTextFormatted(L"%s %d", Text(L"UIIT_STT_LEVEL_LV"), byLevel);
    // The scroll line: "<scroll> <held> / <stack size> <unit>" in the paid layout, else without the size.
    if ( m_byLayoutType == LAYOUT_PAID )
        m_pScrollLine->SetTextFormatted(L"%s %d / %d %s", Text(m_pScrollItem->strNameStrID), nScrolls,
                                        m_pScrollItem->dwMaxContain, Text(L"UIIT_STT_UNIT"));
    else
        m_pScrollLine->SetTextFormatted(L"%s %d %s", Text(m_pScrollItem->strNameStrID), nScrolls,
                                        Text(L"UIIT_STT_UNIT"));
    Refresh();
}

// 0x706BF0
void CIFSkillRemovalBox::SetLayoutType(BYTE byType)
{
    m_byLayoutType = byType;
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    int nButtonsY;
    unsigned char bPaid;
    if ( byType == LAYOUT_PAID )
    {
        SetExtentAlias(300, 244);
        m_resource.FindValueByKey(CONTROL_FRAME, true)->SetExtentAlias(268, 188);
        bPaid = 1;
        nButtonsY = rcWindow.top + 212;
    }
    else if ( byType == LAYOUT_FREE )
    {
        SetExtentAlias(300, 208);
        m_resource.FindValueByKey(CONTROL_FRAME, true)->SetExtentAlias(268, 152);
        bPaid = 0;
        nButtonsY = rcWindow.top + 167;
    }
    else
    {
        return;
    }
    // The gold cost, the gold and the scroll limit lines (controls 12, 13, 32 .. 35).
    m_resource.FindValueByKey(12, true)->SetVisible(bPaid);
    m_resource.FindValueByKey(13, true)->SetVisible(bPaid);
    m_resource.FindValueByKey(32, true)->SetVisible(bPaid);
    m_resource.FindValueByKey(33, true)->SetVisible(bPaid);
    m_resource.FindValueByKey(34, true)->SetVisible(bPaid);
    m_resource.FindValueByKey(35, true)->SetVisible(bPaid);
    m_pOkButton->MoveTo(rcWindow.left + 77, nButtonsY);
    m_pCancelButton->MoveTo(rcWindow.left + 158, nButtonsY);
}

// 0x706FB0
void CIFSkillRemovalBox::Refresh()
{
    SetButtonState(m_pIncrease, m_byCount < m_byMaxCount);
    SetButtonState(m_pDecrease, m_byCount != 0);
    m_pNewLevel->SetTextFormatted(L"%s %d", Text(L"UIIT_STT_LEVEL_LV"), m_byLevel - m_byCount);
    m_pCount->SetTextFormatted(L"%d", m_byCount);

    // The gold of a level: the drop gold of the character's highest level, scaled.
    const int nDropGold = g_GlobalDataManager.GetDropGoldRecord(g_pLocalPlayer->GetMaxLevel())->dwGoldMin;
    const double dGoldBase = (double)nDropGold / 0.8 * 80.0;
    DWORD dwSkillPoints = 0;
    __int64 n64GoldCost = 0;
    if ( m_nMode == MODE_SKILL )
    {
        // Each withdrawn level returns its learn cost; a skill requiring a mastery costs gold by that
        // mastery level.
        const DWORD dwGroupId = g_GlobalDataManager.GetSkillData(m_dwRemovalId)->dwGroupID;
        for ( int i = 0; i < m_byCount; ++i )
        {
            SSkillRecord* pSkill = g_GlobalDataManager.FindSkillInGroupByLevel(dwGroupId, (BYTE)(m_byLevel - i))
                                       ->GetRecord();
            dwSkillPoints += pSkill->dwReqLearnSP;
            if ( m_byLayoutType != LAYOUT_PAID )
                continue;
            for ( int k = 0; k < 2; ++k )
            {
                if ( pSkill->adwReqCommonMastery[k] )
                {
                    n64GoldCost += LevelGoldCost(pSkill->abyReqCommonMasteryLevel[k], dGoldBase);
                    break;
                }
            }
        }
    }
    else if ( m_nMode == MODE_MASTERY )
    {
        // Each withdrawn level returns the level table's mastery cost of the level below it.
        for ( int i = 0; i < m_byCount; ++i )
        {
            if ( m_byLevel > i + 1 )
                dwSkillPoints += g_GlobalDataManager.FindLevelData((BYTE)(m_byLevel - i - 1))->GetData()->nExp_M;
        }
        if ( m_byLayoutType == LAYOUT_PAID && m_byCount )
        {
            int nLevel = m_byLevel - 1;
            for ( int i = 0; i < m_byCount; ++i, --nLevel )
                n64GoldCost += LevelGoldCost(nLevel, dGoldBase);
        }
    }

    if ( m_byLayoutType != LAYOUT_PAID )
    {
        m_pSkillPoints->SetTextFormatted(L"%u", dwSkillPoints);
        return;
    }
    // The paid layout keeps 20 % of the skill points back.
    m_pSkillPoints->SetTextFormatted(L"%u", dwSkillPoints - SKILL_POINT_PENALTY * dwSkillPoints / 100);
    LWString strGold;
    FormatInt64Grouped(&strGold, n64GoldCost, GROUP_DIGITS, NULL);
    m_pGoldCost->SetTextFormatted(L"%s", strGold.c_str());
}
