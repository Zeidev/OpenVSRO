#include "CIFSkillWithdrawal.h"
#include "CIFSkill.h"
#include "CGInterface.h"                         // g_pCGInterface: the talk options, the window toggle
#include "BSLib/BSDebug.h"                       // BS_ASSERT_DIALOG
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC2C8 (registered at 0xD71F70): "CIFSkillWithdrawal", sizeof 0x7C0, base CIFMainFrame.
SGWndRuntimeClass g_CIFSkillWithdrawalRuntimeClass("CIFSkillWithdrawal", CIFSkillWithdrawal::CreateObject, CIFSkillWithdrawal::DestroyObject,
                                   &g_CIFMainFrameRuntimeClass, sizeof(CIFSkillWithdrawal), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifskillwithdrawal.txt";
}

// 0x7BCD80
CIFSkillWithdrawal::CIFSkillWithdrawal()   // : CIFMainFrame() (0x816F20)
{
    m_pSkill = NULL;
}

// 0x7BCDC0: ~CIFMainFrame (0x816F60).
CIFSkillWithdrawal::~CIFSkillWithdrawal()
{
}

// 0x7BCEA0
CIFSkillWithdrawal* CIFSkillWithdrawal::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillWithdrawal));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillWithdrawal();
}

// 0x7BCD50
void CIFSkillWithdrawal::DestroyObject(CIFSkillWithdrawal* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillWithdrawal();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7BCDB0)
void* CIFSkillWithdrawal::GetClassMetadataAddress()
{
    return &g_CIFSkillWithdrawalRuntimeClass;
}

// slot 1 (0x7BCE90): the dword at record+0x0C.
INT_PTR CIFSkillWithdrawal::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillWithdrawalRuntimeClass.pParent;
}

// slot 10 (0x7BCF30)
char CIFSkillWithdrawal::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pSkill = static_cast<CIFSkill*>(m_resource.FindValueByKey(CONTROL_SKILL, true));
    return 1;
}

// 0x7BCDE0
void CIFSkillWithdrawal::SetWithdrawalType(BYTE byType)
{
    BS_ASSERT_DIALOG(byType == CIFSkill::SKILLWND_TYPE_CIRCULAR_GROWUP || byType == CIFSkill::SKILLWND_TYPE_WITHDRAWAL);
    m_pSkill->SetWindowType(byType);
    m_pSkill->RebuildMasteryCategories();
}

// 0x7BCE40
void CIFSkillWithdrawal::OnConfirm()
{
    if ( !m_pSkill->UpdateWithdrawalInfo() )
        m_pSkill->RefreshSkills();
}

// 0x7BCE60
BYTE CIFSkillWithdrawal::GetSkillWindowType()
{
    if ( !m_pSkill )
        return 0;
    return m_pSkill->m_byWindowType;
}

// slot 43 (0x7BCFA0)
char CIFSkillWithdrawal::CloseWindow()
{
    const BYTE kTalkOptionSkillWithdrawal = 2;   // m_set4FC: the NPC talk offers the withdrawal
    if ( g_pCGInterface->m_set4FC.find(kTalkOptionSkillWithdrawal) == g_pCGInterface->m_set4FC.end() )
    {
        g_pCGInterface->ToggleSkillWithdrawalWnd(0, 0);
        return 1;
    }
    g_pCGInterface->SendNpcCloseRequest();
    return 0;
}
