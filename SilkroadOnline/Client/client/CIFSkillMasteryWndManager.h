#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSkillMastery;

// CIFSkillMasteryWndManager (RTTI .?AVCIFSkillMasteryWndManager@@, IFSkillMasteryWndManager.cpp): the
// mastery tabs of one category of the skill window (CIFSkill, ids 300 + category, 330 x 28): one
// CIFSkillMastery (68 pixels apart) per learned mastery of the category; the selected one drives the
// skill board. sizeof 0x384 (the factory CreateObject 0x69FEF0 allocates 900 bytes). Runtime-class
// record 0xEEA67C (registered at 0xD6C230, deleter 0x69F9C0), base CIFWnd.
//
// Primary vtable 0xDA606C (CIFWnd's 49 slots); overrides:
//   0 0x69FD80 GetClassMetadataAddress   1 0x69FDA0 GetClassMetadataValue   2 0x69FE10 ~CIFSkillMasteryWndManager
//   3 0x69F9E0 GetSharedDispatchMetadata 4 0x6A0320 ReturnMinusOneForArgument (the tab ids -> 100)
//  10 0x69F9F0 OnCreate
// Message map 0xDA6018: a tab (id 100) -> OnMasteryTabClicked 0x6A05D0.
class CIFSkillMasteryWndManager : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x69FD80): the CIFSkillMasteryWndManager runtime-class record (0xEEA67C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69FDA0): the record's +0x0C dword (0xEEA688, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69FD40 (scalar deleting 0x69FE10 frees through MemCacheFree).
    virtual ~CIFSkillMasteryWndManager();
    // slot 3 (0x69F9E0): the message map 0xDA6018.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6A0320): the control id of a tab shares the handler entry of 100; else -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x69F9F0): nothing to build. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x69FE70
    CIFSkillMasteryWndManager();

    // 0x69FEF0: factory create entry of the runtime-class record: MemCacheAlloc(0x384) + ctor; NULL
    // when the allocation fails.
    static CIFSkillMasteryWndManager* CreateObject();
    // 0x69F9C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillMasteryWndManager* pObject);

    // --- message-map handler ---
    // 0x6A05D0: the clicked tab's mastery is selected.
    void OnMasteryTabClicked();

    // 0x6A0380: every tab is deleted (deferred) and the list emptied.
    void ClearMasteryTabs();
    // 0x6A0400: a tab for dwMasteryId (id dwMasteryId + 100) at the end of the row.
    void AddMasteryTab(DWORD dwMasteryId);
    // 0x6A04E0: the tab of dwMasteryId (0: the current one; asserted) selected, the others not; the skill
    // window remembers it and the board shows it.
    void SelectMastery(DWORD dwMasteryId);
    // 0x6A0650: the first tab selected; false without tabs.
    bool SelectFirstMastery();

    typedef LList<CIFSkillMastery*>::Type TabList;

public:
    int         m_nActiveIndex;             // +0x36C the selected tab's place
    DWORD       m_dwCurActiveMasteryId;     // +0x370
    DWORD       m_dw374;                    // +0x374 (not touched)
    TabList     m_listTabs;                 // +0x378

private:
    CIFSkillMasteryWndManager(const CIFSkillMasteryWndManager&);            // not defined
    CIFSkillMasteryWndManager& operator=(const CIFSkillMasteryWndManager&); // not defined
};

C_ASSERT(sizeof(CIFSkillMasteryWndManager) == 0x384);
C_ASSERT(offsetof(CIFSkillMasteryWndManager, m_nActiveIndex)         == 0x36C);
C_ASSERT(offsetof(CIFSkillMasteryWndManager, m_dwCurActiveMasteryId) == 0x370);
C_ASSERT(offsetof(CIFSkillMasteryWndManager, m_listTabs)             == 0x378);

// 0x00EEA67C: the CIFSkillMasteryWndManager runtime-class record (defined in CIFSkillMasteryWndManager.cpp).
extern SGWndRuntimeClass g_CIFSkillMasteryWndManagerRuntimeClass;
