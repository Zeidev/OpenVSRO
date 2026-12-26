#pragma once

#include <stddef.h>           // offsetof
#include "CIFPractice.h"

struct SGWndRuntimeClass;
struct SItemRecord;
class CIFStatic;
class CIFButton;

// CIFSkillRemovalBox (RTTI .?AVCIFSkillRemovalBox@@, IFSkillRemovalBox.cpp): the skill / mastery
// withdrawal dialog of the skill withdrawal window (resinfo\ifskillremovalbox.txt): the skill or
// mastery (icon, name), its level, how many levels to withdraw (the +/- buttons, at most the levels
// the withdrawal scrolls in the inventory allow), the skill points returned and - in the paid layout
// (window type 2) - the gold cost; OK sends the withdrawal. sizeof 0x804 (the factory CreateObject
// 0x706F20 allocates 2052 bytes). Runtime-class record 0xEEB21C (deleter 0x706B60, registered at
// 0xD6E770), base CIFPractice.
//
// Primary vtable 0xDAF5AC (CIFPractice's 51 slots); overrides:
//   0 0x706BC0 GetClassMetadataAddress   1 0x706F10 GetClassMetadataValue   2 0x706F90 ~CIFSkillRemovalBox
//   3 0x706B80 GetSharedDispatchMetadata 10 0x7077C0 OnCreate
// Secondary (CTextBoard): only slot 0 0x706EC0 (dtor thunk).
// Message map 0xDAF554 (entries filled by the dynamic initializer 0xD6E780): control 20 ->
// OnIncrease (0x707380), 21 -> OnDecrease (0x7073A0), 22 -> OnConfirm (0x706E20), 23 -> OnCancel
// (0x706EB0).
class CIFSkillRemovalBox : public CIFPractice
{
public:
    enum
    {
        // m_nMode
        MODE_SKILL   = 0,
        MODE_MASTERY = 1,
        // m_byLayoutType (CIFSkillWithdrawal's window type)
        LAYOUT_PAID  = 2,           // the gold cost and the scroll limit are shown
        LAYOUT_FREE  = 3,
        CONTROL_FRAME       = 5,
        CONTROL_SCROLL_ICON = 30,
    };

    // --- CIFPractice slot overrides ---
    // slot 0 (0x706BC0): the CIFSkillRemovalBox runtime-class record (0xEEB21C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x706F10): the record's +0x0C dword (0xEEB228, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x706BD0 (scalar deleting 0x706F90 frees through MemCacheFree).
    virtual ~CIFSkillRemovalBox();
    // slot 3 (0x706B80): the message map 0xDAF554.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7077C0): CIFPractice's create, the layout and its controls, the layout of the
    // withdrawal window's type. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x706B90
    CIFSkillRemovalBox();

    // 0x706F20: factory create entry of the runtime-class record: MemCacheAlloc(0x804) + ctor; NULL
    // when the allocation fails.
    static CIFSkillRemovalBox* CreateObject();
    // 0x706B60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillRemovalBox* pObject);

    // --- message-map handlers ---
    // 0x707380 (control 20): one level more (up to the limit).
    void OnIncrease();
    // 0x7073A0 (control 21): one level less.
    void OnDecrease();
    // 0x706E20 (control 22): with at least one level chosen the withdrawal is sent; the box hides.
    void OnConfirm();
    // 0x706EB0 (control 23): the box hides.
    void OnCancel()                             { SetVisible(0); }

    // 0x707600: the box shows the skill dwTargetId (nMode 0) or the mastery dwTargetId (nMode 1) and the
    // withdrawal scroll of the interface.
    void SetRemovalData(int nMode, DWORD dwTargetId);
    // 0x7073C0: the current level byLevel and the levels that may be withdrawn byWithdrawable (at most
    // the scrolls held): the gold, the level and the scroll lines.
    void SetRemovalLimits(BYTE byLevel, BYTE byWithdrawable);

private:
    // 0x706BF0: the window size and the controls of layout byType (LAYOUT_PAID / LAYOUT_FREE).
    void SetLayoutType(BYTE byType);
public:   // CGInterface refreshes it
    // 0x706FB0: the +/- buttons, the levels, the skill points returned and the gold cost follow the
    // chosen level count.
    void Refresh();
private:

public:
    BYTE                m_byLayoutType;     // +0x7C0 SetLayoutType
    BYTE                m_pad7C1[3];        // +0x7C1
    const SItemRecord*  m_pScrollItem;      // +0x7C4 the withdrawal scroll (CGInterface::m_pPendingItemRecord)
    DWORD               m_dwRemovalId;      // +0x7C8 the skill / mastery withdrawn
    BYTE                m_byLevel;          // +0x7CC the current level
    BYTE                m_byMaxCount;       // +0x7CD the levels that may be withdrawn
    BYTE                m_byCount;          // +0x7CE the levels chosen
    BYTE                m_byMinLevel;       // +0x7CF m_byLevel - m_byMaxCount (stored, not read)
    CIFStatic*          m_pSkillPoints;     // +0x7D0 control 11
    CIFStatic*          m_pGoldCost;        // +0x7D4 control 12
    CIFStatic*          m_pGold;            // +0x7D8 control 13
    CIFStatic*          m_pCurrentLevel;    // +0x7DC control 14
    CIFStatic*          m_pNewLevel;        // +0x7E0 control 15
    CIFStatic*          m_pCount;           // +0x7E4 control 16
    CIFStatic*          m_pScrollLine;      // +0x7E8 control 17
    CIFWnd*             m_pIcon;            // +0x7EC control 18 (the icon picture)
    CIFStatic*          m_pName;            // +0x7F0 control 19
    CIFButton*          m_pIncrease;        // +0x7F4 control 20
    CIFButton*          m_pDecrease;        // +0x7F8 control 21
    CIFWnd*             m_pOkButton;        // +0x7FC control 22
    CIFWnd*             m_pCancelButton;    // +0x800 control 23

private:
    CIFSkillRemovalBox(const CIFSkillRemovalBox&);            // not defined
    CIFSkillRemovalBox& operator=(const CIFSkillRemovalBox&); // not defined
};

C_ASSERT(sizeof(CIFSkillRemovalBox) == 0x804);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_byLayoutType)  == 0x7C0);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_pScrollItem)   == 0x7C4);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_dwRemovalId)   == 0x7C8);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_byLevel)       == 0x7CC);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_byMinLevel)    == 0x7CF);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_pSkillPoints)  == 0x7D0);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_pIncrease)     == 0x7F4);
C_ASSERT(offsetof(CIFSkillRemovalBox, m_pCancelButton) == 0x800);

// 0x00EEB21C: the CIFSkillRemovalBox runtime-class record (defined in CIFSkillRemovalBox.cpp).
extern SGWndRuntimeClass g_CIFSkillRemovalBoxRuntimeClass;
