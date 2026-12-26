#include "CIFEquipSkillSlotWnd.h"
#include "CIFSkillSlot.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CNIFUnderMenuBar.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA780 (registered at 0xD6C660): "CIFEquipSkillSlotWnd", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFEquipSkillSlotWndRuntimeClass("CIFEquipSkillSlotWnd", CIFEquipSkillSlotWnd::CreateObject,
                                                     CIFEquipSkillSlotWnd::DestroyObject, &g_CIFWndRuntimeClass,
                                                     sizeof(CIFEquipSkillSlotWnd), 0);

// 0xDA7500: the CIFEquipSkillSlotWnd message map (no entries of its own).
BEGIN_MSGMAP(CIFEquipSkillSlotWnd, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifequipskillslotwnd.txt";
}

// 0x6AEBE0
CIFEquipSkillSlotWnd::CIFEquipSkillSlotWnd()   // : CIFWnd() (0x654520)
{
    // The control pointers are set by OnCreate.
}

// 0x6AEC10 (scalar deleting 0x6AEDC0, CTextBoard thunk 0x6AED30): ~CIFWnd (0x653720).
CIFEquipSkillSlotWnd::~CIFEquipSkillSlotWnd()
{
}

// 0x6AED50
CIFEquipSkillSlotWnd* CIFEquipSkillSlotWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEquipSkillSlotWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEquipSkillSlotWnd();
}

// 0x6AEBA0
void CIFEquipSkillSlotWnd::DestroyObject(CIFEquipSkillSlotWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEquipSkillSlotWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6AEC00)
void* CIFEquipSkillSlotWnd::GetClassMetadataAddress()
{
    return &g_CIFEquipSkillSlotWndRuntimeClass;
}

// slot 1 (0x6AED40): the dword at record+0x0C (0xEEA78C).
INT_PTR CIFEquipSkillSlotWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEquipSkillSlotWndRuntimeClass.pParent;
}

// slot 3 (0x6AEBD0)
void* CIFEquipSkillSlotWnd::GetSharedDispatchMetadata()
{
    return &g_CIFEquipSkillSlotWndMessageMap;
}

// slot 10 (0x6AEDE0)
char CIFEquipSkillSlotWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int i = 0; i < SKILL_SLOT_COUNT; ++i )
    {
        m_apSkillSlots[i] = static_cast<CIFSkillSlot*>(m_resource.FindValueByKey(CONTROL_SLOT_BASE + i, true));
        m_apSkillSlots[i]->SetSkill(SLOT_KIND_SKILL, 0);
        m_apFrames[i] = m_resource.FindValueByKey(CONTROL_FRAME_BASE + i, true);
    }
    return 1;
}

// 0x6AEC30
void CIFEquipSkillSlotWnd::SetSkill(DWORD dwSkillId, BYTE byIndex)
{
    CIFSkillSlot* pSlot = m_apSkillSlots[byIndex];
    if ( dwSkillId )
    {
        pSlot->SetSkill(SLOT_KIND_SKILL, dwSkillId);
        m_apSkillSlots[byIndex]->SetVisible(1);
        m_apFrames[byIndex]->SetVisible(1);
    }
    else
    {
        pSlot->SetVisible(0);
        m_apFrames[byIndex]->SetVisible(0);
    }
}

// 0x6AECA0
void CIFEquipSkillSlotWnd::ClearSkills()
{
    for ( int i = 0; i < SKILL_SLOT_COUNT; ++i )
    {
        m_apSkillSlots[i]->ClearSkill();
        m_apSkillSlots[i]->SetVisible(0);
        m_apFrames[i]->SetVisible(0);
    }
}

// 0x6AECE0
void CIFEquipSkillSlotWnd::ClearQuickSlotSkills()
{
    for ( int i = 0; i < SKILL_SLOT_COUNT; ++i )
    {
        const DWORD dwSkillId = m_apSkillSlots[i]->m_dwSkillId;
        if ( dwSkillId && g_pCGInterface->GetUnderMenuBar() )
            g_pCGInterface->GetUnderMenuBar()->UpdateSkillShortcuts(dwSkillId, 0);
    }
}
