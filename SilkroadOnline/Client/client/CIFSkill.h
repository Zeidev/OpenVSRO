#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFWnd.h"
#include "SPlayerSkillLists.h"

struct SGWndRuntimeClass;
class CIFSelectableArea;
class CIFSkillBoard;
class CIFSkillMasteryWndManager;

// CIFSkill (RTTI .?AVCIFSkill@@, IFSkill.cpp): the skill window, the third panel of CIFMainPopup
// (control 73), also the skill withdrawal / circular growth windows: the local character's mastery and
// skill lists, one category tab (CIFSelectableArea, ids 200..) per mastery category with its mastery
// tab manager (CIFSkillMasteryWndManager, ids 300 + category), the skill board (control 10) and the
// skill point texts (resinfo\ifskill.txt, sections "Create", "MainSkillWnd" / "Withdrawal"). sizeof
// 0x3B4 (the factory CreateObject 0x6AB410 allocates 948 bytes). Runtime-class record 0xEEA73C
// (registered at 0xD6C4B0, deleter 0x6A50D0), base CIFWnd.
//
// Primary vtable 0xDA6CDC (CIFWnd's 49 slots); overrides:
//   0 0x6AAB00 GetClassMetadataAddress   1 0x6AAB20 GetClassMetadataValue   2 0x6AACD0 ~CIFSkill
//   3 0x6A5100 GetSharedDispatchMetadata 10 0x6A6E00 OnCreate     12 0x6A5250 UpdateChildrenAndOrder
//  23 0x6AA6F0 SetVisible
// Secondary (CTextBoard): only slot 0 0x6AAB10 (dtor thunk). Message map 0xDA6BA4: the category tabs
// 200 / 201 / 202 clicked (code 1, command 0, signature 0xC) -> OnCategoryTabClicked 0x6A9DE0.
class CIFSkill : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6AAB00): the CIFSkill runtime-class record (0xEEA73C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6AAB20): the record's +0x0C dword (0xEEA748, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6AA920 (scalar deleting 0x6AACD0 frees through MemCacheFree).
    virtual ~CIFSkill();
    // slot 3 (0x6A5100): the message map 0xDA6BA4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6A6E00): the "Create" layout of resinfo\ifskill.txt. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6A5250): empty (no text-board fade update).
    virtual void UpdateChildrenAndOrder();
    // slot 23 (0x6AA6F0): shown: a pending refresh, then the mastery tabs of the selected category;
    // hidden: every category's mastery tabs hide. Then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6AABA0
    CIFSkill();

    // 0x6AB410: factory create entry of the runtime-class record: MemCacheAlloc(0x3B4) + ctor; NULL
    // when the allocation fails.
    static CIFSkill* CreateObject();
    // 0x6A50D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkill* pObject);

    // --- message-map handler ---
    // 0x6A9DE0 (category tabs 200..): the clicked tab's category becomes the selected one.
    void OnCategoryTabClicked();

    // 0x6A5110: the skill point text, the "mastery levels / limit" text, and the skill board.
    void UpdateSkillPoints(int nBoardParam);
    // 0x6A5260: the skill board shows the mastery nMastery (main window: mode 1; withdrawal: 2).
    void UpdateMasterySkills(int nMastery);
    // 0x6A52A0 (inline): the next SetVisible(1) refreshes the skills first.
    void SetRefreshPending(BYTE bPending) { m_bRefreshPending = bPending; }
    // 0x6A6BC0: the withdrawal item (icon, name, "count / max unit" or "count unit"); returns the count
    // of the item in the inventory. Asserts a withdrawal window type.
    int UpdateWithdrawalInfo();
    // 0x6A6E60: the window type and its layout section ("MainSkillWnd" / "Withdrawal"); the withdrawal
    // types also show the withdrawal item.
    void SetWindowType(BYTE byType);
    // 0x6A9CE0: select category nCategory: its mastery tabs and its tab; its last mastery (else the
    // first one).
    void SelectMasteryCategory(int nCategory);
    // 0x6A9DB0: the mastery dwMasteryId becomes the selected one (also of the selected category).
    void SetSelectedMastery(DWORD dwMasteryId);
    // 0x6AA3E0: the skill point texts (with a local player), the withdrawal item, and every category's
    // mastery tabs from the learned masteries; then the selected category's mastery.
    void RefreshSkills();
    // 0x6AACF0: rebuild the categories from the learned masteries: one mastery tab manager and one
    // tab per category (the old tabs and their array freed); category 0 selected.
    void RebuildMasteryCategories();

    // Window types (m_byWindowType).
    enum
    {
        SKILLWND_TYPE_MAIN            = 1,
        SKILLWND_TYPE_WITHDRAWAL      = 2,  // "count / max unit" withdrawal item text
        SKILLWND_TYPE_CIRCULAR_GROWUP = 3,  // "count unit"
        CONTROL_SKILL_BOARD           = 10,
        CONTROL_SKILL_POINTS          = 22,
        CONTROL_MASTERY_LEVELS        = 24,
        CONTROL_ITEM_ICON             = 25,
        CONTROL_ITEM_NAME             = 26,
        CONTROL_ITEM_COUNT            = 27,
        CONTROL_WITHDRAWAL_FRAME      = 5,
        CONTROL_CATEGORY_TAB_BASE     = 200,
        CONTROL_MASTERY_MANAGER_BASE  = 300,
    };

    typedef LMap<int, DWORD>::Type   SelectedMasteryMap;
    typedef LMap<int, CIFSkillMasteryWndManager*>::Type MasteryManagerMap;

public:
    SPlayerSkillLists       m_skillLists;           // +0x36C learned masteries and skills
    BYTE                    m_byWindowType;         // +0x384 SKILLWND_TYPE_* (ctor 1)
    BYTE                    m_byCategoryCount;      // +0x385 tabs in m_ppCategoryTabs
    BYTE                    m_bRefreshPending;      // +0x386 SetRefreshPending
    BYTE                    m_byPad387;             // +0x387
    int                     m_nSelectedCategory;    // +0x388
    DWORD                   m_dwSelectedMastery;    // +0x38C SetSelectedMastery
    CIFWnd*                 m_pSkillPointText;      // +0x390 control 22 (SetWindowType)
    CIFSelectableArea**     m_ppCategoryTabs;       // +0x394 operator new array of m_byCategoryCount
    CIFSkillBoard*          m_pSkillBoard;          // +0x398 control 10
    SelectedMasteryMap      m_selectedMasteries;    // +0x39C category -> its last selected mastery
    MasteryManagerMap       m_masteryManagers;      // +0x3A8 category -> CIFSkillMasteryWndManager

private:
    CIFSkill(const CIFSkill&);            // not defined
    CIFSkill& operator=(const CIFSkill&); // not defined
};

C_ASSERT(sizeof(CIFSkill) == 0x3B4);
C_ASSERT(offsetof(CIFSkill, m_skillLists)        == 0x36C);
C_ASSERT(offsetof(CIFSkill, m_byWindowType)      == 0x384);
C_ASSERT(offsetof(CIFSkill, m_byCategoryCount)   == 0x385);
C_ASSERT(offsetof(CIFSkill, m_bRefreshPending)   == 0x386);
C_ASSERT(offsetof(CIFSkill, m_nSelectedCategory) == 0x388);
C_ASSERT(offsetof(CIFSkill, m_dwSelectedMastery) == 0x38C);
C_ASSERT(offsetof(CIFSkill, m_pSkillPointText)   == 0x390);
C_ASSERT(offsetof(CIFSkill, m_ppCategoryTabs)    == 0x394);
C_ASSERT(offsetof(CIFSkill, m_pSkillBoard)       == 0x398);
C_ASSERT(offsetof(CIFSkill, m_selectedMasteries) == 0x39C);
C_ASSERT(offsetof(CIFSkill, m_masteryManagers)   == 0x3A8);

// 0x00EEA73C: the CIFSkill runtime-class record (defined in CIFSkill.cpp).
extern SGWndRuntimeClass g_CIFSkillRuntimeClass;
