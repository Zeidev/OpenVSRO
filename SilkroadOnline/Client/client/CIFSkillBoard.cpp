#include "CIFSkillBoard.h"
#include "CIFSkillPracticeBox.h"
#include "CIFSkillRemovalBox.h"
#include "CIFSkillGroup.h"
#include "CIFSkillSlot.h"
#include "CIFSkill.h"                           // the skill window's lists
#include "CIFMainPopup.h"
#include "CIFScrollManager.h"
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SMasterySlotTable.h"
#include "SPlayerSkillLists.h"
#include "Data/CSkillData.h"
#include "Data/MasteryData.h"
#include "Data/LevelData.h"                     // SLevelRecord
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEA61C (registered at 0xD6C150): "CIFSkillBoard", sizeof 0x7D8, base CIFFrame.
SGWndRuntimeClass g_CIFSkillBoardRuntimeClass("CIFSkillBoard", CIFSkillBoard::CreateObject,
                                              CIFSkillBoard::DestroyObject, &g_CIFFrameRuntimeClass,
                                              sizeof(CIFSkillBoard), 0);

// 0xDA5AEC: the CIFSkillBoard message map (control 14 -> OpenMasteryDialog).
BEGIN_MSGMAP(CIFSkillBoard, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFSkillBoard::OpenMasteryDialog)   // 0x69BCA0
END_MSGMAP()

namespace
{
    const char* const s_szLayout       = "resinfo\\ifskillboard.txt";
    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\IFSKillBoard.cpp";
    const int         ASSERT_LINE_MASTERY_ID = 83;
    const int         ASSERT_LINE_REQ_SP     = 205;
    const char* const s_szGroupBar     = "interface\\skill\\skl_mastery_bar.ddj";
    const char* const s_szWithdraw     = "interface\\recycle\\rec_setup_button.ddj";
    const int         GROUP_ROW_HEIGHT = 55;
    const int         GROUPS_SHOWN     = 4;
    const int         GROUP_LIST_TOP   = 3;
    const int         GROUP_WIDTH      = 328;
    const int         GROUP_HEIGHT     = 60;
    const BYTE        MASTERY_LEVEL_LIMIT = 120;

    enum
    {
        MSGBOX_SKILL_PRACTICE = 0,
        MSGBOX_SKILL_REMOVAL  = 1,
        PRACTICE_MASTERY      = 1,      // SetPracticeData / SetRemovalData: a mastery
    };

    // The skill slot kinds of the board (CIFSkillSlot::SetSkill).
    enum
    {
        SLOT_LEARNED          = 0,
        SLOT_WITHDRAWABLE     = 5,
        SLOT_REQUIRED         = 6,
        SLOT_WITHDRAW_LINE    = 7,
        SLOT_LEARN_LINE       = 8,
    };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    // The learned masteries and skills (read through the main popup's skill window).
    SPlayerSkillLists& PlayerSkillLists()
    {
        return g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists;
    }
}

// 0x69BB00
CIFSkillBoard::CIFSkillBoard()   // : CIFFrame() (0x8151E0)
    : m_ppGroups(NULL)
    , m_dwMasteryId(0)
    , m_byMasteryLevel(1)
{
    // The mode and the controls are set by OnCreate.
}

// 0x69BB50 (scalar deleting 0x69BFF0, CTextBoard thunk 0x69BF60): the row array, then ~CIFFrame
// (0x815210).
CIFSkillBoard::~CIFSkillBoard()
{
    if ( m_ppGroups )
    {
        free(m_ppGroups);       // the reference pointer-array allocation uses the CRT heap
        m_ppGroups = NULL;
    }
}

// 0x69BF80
CIFSkillBoard* CIFSkillBoard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillBoard));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillBoard();
}

// 0x69BAD0
void CIFSkillBoard::DestroyObject(CIFSkillBoard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillBoard();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69BB40)
void* CIFSkillBoard::GetClassMetadataAddress()
{
    return &g_CIFSkillBoardRuntimeClass;
}

// slot 1 (0x69BF70): the dword at record+0x0C (0xEEA628).
INT_PTR CIFSkillBoard::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillBoardRuntimeClass.pParent;
}

// slot 3 (0x69BAF0)
void* CIFSkillBoard::GetSharedDispatchMetadata()
{
    return &g_CIFSkillBoardMessageMap;
}

// slot 10 (0x69C4E0)
char CIFSkillBoard::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pGroupList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_GROUP_LIST, true));
    m_pGroupList->SetKeepItemVisibility(1);
    m_pGroupList->SetRowHeight(GROUP_ROW_HEIGHT);
    m_pGroupList->SetVisibleItemCount(GROUPS_SHOWN);
    m_pGroupList->SetTopOffset(GROUP_LIST_TOP);
    m_pGroupList->ConfigureMargins(0, 0);
    m_pIcon = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pIcon->SetFlag64(0);
    m_pIcon->SetSlotKind(ICON_SLOT_KIND);
    m_pNameText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pLevelText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pButton    = m_resource.FindValueByKey(CONTROL_BUTTON, true);
    m_nMode = MODE_LEARN;
    return 1;
}

// 0x69BCA0
void CIFSkillBoard::OpenMasteryDialog()
{
    if ( m_nMode == MODE_LEARN )
    {
        CIFWnd* pBox = g_pCGInterface->CreatePracticeBox(MSGBOX_SKILL_PRACTICE);
        const BYTE byLevel = PlayerSkillLists().FindMastery(m_dwMasteryId)->byLevel;
        static_cast<CIFSkillPracticeBox*>(pBox)->SetPracticeData(PRACTICE_MASTERY, m_dwMasteryId, byLevel);
        pBox->SetVisible(1);
        pBox->RequestTailReorder();
    }
    else if ( m_nMode == MODE_WITHDRAW )
    {
        CIFWnd* pBox = g_pCGInterface->CreatePracticeBox(MSGBOX_SKILL_REMOVAL);
        pBox->SetVisible(1);
        pBox->RequestTailReorder();
        static_cast<CIFSkillRemovalBox*>(pBox)->SetRemovalData(PRACTICE_MASTERY, m_dwMasteryId);
        const int nWithdrawable = PlayerSkillLists().GetWithdrawableMasteryLevelCount(m_dwMasteryId);
        static_cast<CIFSkillRemovalBox*>(pBox)->SetRemovalLimits(m_byMasteryLevel, (BYTE)nWithdrawable);
    }
}

// 0x69BBA0
void CIFSkillBoard::UpdateSkill(DWORD dwSkillId, int nSlotKind)
{
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( pSkill->GetRecord()->adwReqCommonMastery[0] != m_dwMasteryId )
        return;
    if ( !g_GlobalDataManager.FindMasterySlotTable(GetMasteryId()) )
        return;
    const SSkillRecord* pRecord = pSkill->GetRecord();
    m_ppGroups[pRecord->dwUISkillColumn]->GetSkillSlot((int)pRecord->dwUISkillRow)->SetSkill((BYTE)nSlotKind,
                                                                                            dwSkillId);
}

// 0x69BC20
void CIFSkillBoard::ClearSkillGroups()
{
    if ( m_ppGroups )
    {
        g_GlobalDataManager.FindMasterySlotTable(m_dwMasteryId);
        const int nGroups = g_GlobalDataManager.FindMasteryData(m_dwMasteryId)->GetData()->nGroupNum;
        for ( int i = 0; i < nGroups; ++i )
        {
            if ( m_ppGroups[i] )
                CGWnd::DestroyWnd(m_ppGroups[i]);
        }
        free(m_ppGroups);       // the reference pointer-array allocation uses the CRT heap
    }
    m_ppGroups = NULL;
}

// 0x69C5F0
void CIFSkillBoard::RefreshMasteryControls()
{
    g_GlobalDataManager.FindMasterySlotTable(m_dwMasteryId);   // (result unused)
    CMasteryData* pMastery = g_GlobalDataManager.FindMasteryData(m_dwMasteryId);
    m_byMasteryLevel = PlayerSkillLists().FindMastery(m_dwMasteryId)->byLevel;
    m_pNameText->SetTextFormatted(L"%s %s", Text(pMastery->GetData()->strNameCode), Text(L"PARAM_MASTERY"));
    m_pLevelText->SetTextFormatted(L"%s %d", Text(L"UIIT_STT_LEVEL_LV"), m_byMasteryLevel);
    m_pIcon->SetHelpTarget(m_dwMasteryId);
    m_pIcon->SetPrimaryTextureName(pMastery->GetData()->strIcon, 0, 0);
    m_pIcon->SetAuxiliaryTextureName(pMastery->GetData()->strFocusIcon);

    const BYTE byLevel = PlayerSkillLists().FindMastery(m_dwMasteryId)->byLevel;
    if ( !byLevel )
    {
        // Not learned: the learn button only.
        if ( m_nMode == MODE_LEARN )
            m_pButton->SetVisible(1);
        else if ( m_nMode == MODE_WITHDRAW )
            m_pButton->SetVisible(0);
        return;
    }
    if ( m_nMode == MODE_LEARN )
    {
        // The next level: within the character level, below 120, enough skill points.
        const bool bCanLearn = byLevel + 1 <= g_pLocalPlayer->m_byLevel && byLevel < MASTERY_LEVEL_LIMIT
            && (DWORD)g_GlobalDataManager.GetLevelData(byLevel)->nExp_M <= g_pLocalPlayer->m_dwSkillPoints;
        m_pButton->SetVisible(bCanLearn ? 1 : 0);
    }
    else if ( m_nMode == MODE_WITHDRAW )
    {
        m_pButton->SetPrimaryTextureName(LString(s_szWithdraw), 0, 0);
        m_pButton->SetVisible(PlayerSkillLists().IsMasteryWithdrawable(m_dwMasteryId) ? 1 : 0);
    }
}

// 0x69D380
void CIFSkillBoard::UpdateSkillAvailability()
{
    SPlayerSkillLists::EntryMap skills = PlayerSkillLists().skills;     // a copy
    LSet<DWORD>::Type setLines;                                         // the lines not learned yet

    SMasterySlotTable* pTable = g_GlobalDataManager.FindMasterySlotTable(m_dwMasteryId);
    for ( LList<SMasterySkillSlot>::Type::iterator it = pTable->listSlots.begin(); it != pTable->listSlots.end(); ++it )
        setLines.insert(it->dwGroupID);

    for ( SPlayerSkillLists::EntryMap::iterator it = skills.begin(); it != skills.end(); ++it )
    {
        SSkillListEntry* pEntry = it->second;
        SSkillRecord* pRecord = static_cast<CSkillData*>(pEntry->pRecord)->GetRecord();
        SMasteryRecord* pMastery = g_GlobalDataManager.GetMasteryRecord(pRecord->adwReqCommonMastery[0]);
        if ( !pRecord->dwReqLearnSP
          && !BSAssertDialog(ASSERT_LINE_REQ_SP, s_szSourceFile, "pSkill->pSkillData->GetData()->m_nReq_Sp") )
            __debugbreak();
        if ( (DWORD)pMastery->nTabID != pRecord->dwUISkillTab || (DWORD)pMastery->nID != pRecord->adwReqCommonMastery[0] )
            continue;

        if ( m_nMode == MODE_LEARN )
            UpdateSkill(pEntry->dwId, SLOT_LEARNED);
        else if ( m_nMode == MODE_WITHDRAW )
            UpdateSkill(pEntry->dwId, PlayerSkillLists().IsSkillWithdrawable(pEntry->dwId) ? SLOT_WITHDRAWABLE
                                                                                           : SLOT_REQUIRED);
        LSet<DWORD>::Type::iterator itLine = setLines.find(pRecord->dwGroupID);
        if ( itLine != setLines.end() )
            setLines.erase(itLine);
    }

    // The lines without a learned level show their first level.
    for ( LSet<DWORD>::Type::iterator it = setLines.begin(); it != setLines.end(); ++it )
    {
        CSkillData* pFirst = g_GlobalDataManager.FindSkillInGroupByLevel(*it, 1);
        if ( m_nMode == MODE_LEARN )
            UpdateSkill(pFirst->GetRecord()->dwID, SLOT_LEARN_LINE);
        else if ( m_nMode == MODE_WITHDRAW )
            UpdateSkill(pFirst->GetRecord()->dwID, SLOT_WITHDRAW_LINE);
    }
}

// 0x69D790
void CIFSkillBoard::OnSkillPointsChanged(int /*nUnused*/)
{
    RefreshMasteryControls();
    UpdateSkillAvailability();
}

// 0x69D7B0
void CIFSkillBoard::PopulateSkillGroups(DWORD dwMasteryId, int nMode)
{
    m_nMode = nMode;
    m_dwMasteryId = dwMasteryId;
    RefreshMasteryControls();
    const int nGroups = g_GlobalDataManager.FindMasteryData(m_dwMasteryId)->GetData()->nGroupNum;
    m_pGroupList->ClearItems();
    // Not in the original (fix): the original (0x69D7B0) allocates 4 * nGroupNum bytes without checking the count;
    // a negative count from bad mastery data turns into an allocation of 0xFFFFFFFF bytes, and with no
    // groups the skill slots are still looked up in the empty array. A count <= 0 builds no groups and
    // fills no slots. The array is zeroed so ClearSkillGroups never sees a stale pointer.
    if ( nGroups > 0 )
        m_ppGroups = new CIFSkillGroup*[nGroups]();
    for ( int i = 0; i < nGroups; ++i )
    {
        RECT rcGroup = { 0, 0, GROUP_WIDTH, GROUP_HEIGHT };
        CIFSkillGroup* pGroup = static_cast<CIFSkillGroup*>(
            CGWnd::CreateWnd(m_pGroupList, &g_CIFSkillGroupRuntimeClass, &rcGroup, i + CONTROL_GROUP_BASE, 0));
        m_ppGroups[i] = pGroup;
        pGroup->SetMode((BYTE)nMode);
        pGroup->SetSkillGroup((WORD)dwMasteryId, i);
        pGroup->SetPrimaryTextureName(LString(s_szGroupBar), 0, 0);
        m_pGroupList->InsertItem(pGroup, 1, 0);
    }
    m_pGroupList->SetLayoutFlag(1);
    if ( nGroups > 0 && g_GlobalDataManager.FindMasterySlotTable(dwMasteryId) )
        UpdateSkillAvailability();
}

// 0x69D930
void CIFSkillBoard::SetMastery(DWORD dwMasteryId, int nMode)
{
    ClearSkillGroups();
    CMasteryData* pMastery = g_GlobalDataManager.FindMasteryData(dwMasteryId);
    if ( !pMastery && !BSAssertDialog(ASSERT_LINE_MASTERY_ID, s_szSourceFile, "InCorrect Mastery ID :%d", dwMasteryId) )
        __debugbreak();
    m_pMasteryData = pMastery;
    m_dwMasteryId = dwMasteryId;
    if ( nMode )
        PopulateSkillGroups(dwMasteryId, nMode);
}
