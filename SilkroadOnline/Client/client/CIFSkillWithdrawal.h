#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFMainFrame.h"

class CIFSkill;

struct SGWndRuntimeClass;

// CIFSkillWithdrawal (RTTI .?AVCIFSkillWithdrawal@@; source IFSkillWithdrawal.cpp): interface window 43,
// the frame (resinfo\ifskillwithdrawal.txt) around a CIFSkill page (control 10) used for the skill
// withdrawal and the circular grow-up (SKILLWND_TYPE_WITHDRAWAL / _CIRCULAR_GROWUP). sizeof 0x7C0 (the
// factory CreateObject 0x7BCEA0 allocates 1984 bytes). Runtime-class record 0xEEC2C8 (registered at
// 0xD71F70, deleter 0x7BCD50), base CIFMainFrame.
//
// Primary vtable (CIFMainFrame's slots); overrides:
//   0 0x7BCDB0 GetClassMetadataAddress   1 0x7BCE90 GetClassMetadataValue   2 0x7BCF10 ~CIFSkillWithdrawal
//  10 0x7BCF30 OnCreate   43 0x7BCFA0 CloseWindow
// Secondary (CTextBoard): only the destructor thunk (0x7BCE80).
class CIFSkillWithdrawal : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7BCDB0): the CIFSkillWithdrawal runtime-class record (0xEEC2C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7BCE90): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7BCDC0 (scalar deleting 0x7BCF10 frees through MemCacheFree).
    virtual ~CIFSkillWithdrawal();
    // slot 10 (0x7BCF30): CIFMainFrame's create, the layout, the skill page. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7BCFA0): while the NPC talk offers skill withdrawal (talk option 2) the NPC talk is
    // closed (0, the window stays); otherwise the window is closed through the interface (1).
    virtual char CloseWindow();

public:
    // 0x7BCD80
    CIFSkillWithdrawal();

    // 0x7BCEA0: factory create entry of the runtime-class record: MemCacheAlloc(0x7C0) + ctor; NULL
    // when the allocation fails.
    static CIFSkillWithdrawal* CreateObject();
    // 0x7BCD50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillWithdrawal* pObject);

    enum { CONTROL_SKILL = 10 };

    // 0x7BCDE0 (CGInterface::ToggleSkillWithdrawalWnd): the skill page switches to window type byType
    // (withdrawal or circular grow-up only) and rebuilds its mastery categories.
    void SetWithdrawalType(BYTE byType);
    // 0x7BCE40 (the 0xB202 handler 0x87BA20): the withdrawal info refreshed; the skills are refreshed
    // when that reports nothing.
    void OnConfirm();
    // 0x7BCE60 (CIFSkillRemovalBox): the skill page's window type; 0 without a page.
    BYTE GetSkillWindowType();

public:
    CIFSkill* m_pSkill;   // +0x7BC control 10 (OnCreate; ctor NULL)

private:
    CIFSkillWithdrawal(const CIFSkillWithdrawal&);            // not defined
    CIFSkillWithdrawal& operator=(const CIFSkillWithdrawal&); // not defined
};

C_ASSERT(sizeof(CIFSkillWithdrawal) == 0x7C0);
C_ASSERT(offsetof(CIFSkillWithdrawal, m_pSkill) == 0x7BC);

// 0xEEC2C8: the CIFSkillWithdrawal runtime-class record (defined in CIFSkillWithdrawal.cpp).
extern SGWndRuntimeClass g_CIFSkillWithdrawalRuntimeClass;
