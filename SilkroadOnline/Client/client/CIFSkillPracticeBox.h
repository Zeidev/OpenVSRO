#pragma once

#include <stddef.h>           // offsetof
#include "CIFPractice.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFEdit;
class CIFSlotWithHelp;

// CIFSkillPracticeBox (RTTI .?AVCIFSkillPracticeBox@@, IFSkillPracticeBox.cpp): the "learn this skill /
// raise this mastery" confirmation of the skill window (resinfo\ifskillpracticebox.txt): the skill's icon,
// name, level and description (skill mode) or the mastery's name and description (mastery mode), the
// question and the skill point cost; OK sends the request when the skill points suffice (else the
// "not enough skill points" box). sizeof 0x7F4 (the factory CreateObject 0x706200 allocates 2036 bytes).
// Runtime-class record 0xEEB1FC (deleter 0x706140, registered at 0xD6E6C0), base CIFPractice.
//
// Primary vtable 0xDAF334 (CIFPractice's 51 slots); overrides:
//   0 0x7061A0 GetClassMetadataAddress   1 0x7061F0 GetClassMetadataValue   2 0x706270 ~CIFSkillPracticeBox
//   3 0x706160 GetSharedDispatchMetadata 10 0x706870 OnCreate             50 0x706290 SetMode
// Secondary (CTextBoard, 0xDAF2EC): only slot 0 0x7061E0 (dtor thunk).
// Message map 0xDAF2E0 (entries 0xEBAD00, filled by the dynamic initializer 0xD6E6D0): WM_CHAR ->
// OnChar (0x706B30), control 19 -> OnConfirm (0x706A20), 20 -> OnCancel (0x7061D0).
class CIFSkillPracticeBox : public CIFPractice
{
public:
    enum
    {
        // m_nMode
        MODE_SKILL   = 0,
        MODE_MASTERY = 1,
        CONTROL_BACKGROUND = 8,
        CONTROL_OK         = 19,
        CONTROL_CANCEL     = 20,
        SLOT_KIND_PRACTICE = 73,    // CIFSlotWithHelp::SetSlotKind of the skill icon
    };

    // --- CIFPractice slot overrides ---
    // slot 0 (0x7061A0): the CIFSkillPracticeBox runtime-class record (0xEEB1FC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7061F0): the record's +0x0C dword (0xEEB208, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7061B0 (scalar deleting 0x706270 frees through MemCacheFree).
    virtual ~CIFSkillPracticeBox();
    // slot 3 (0x706160): the message map 0xDAF2E0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x706870): CIFPractice's create, the layout and its controls; skill mode. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x706290): the skill controls (11, 12, 13, 15) or the mastery controls (16, 17) show,
    // and the matching title.
    virtual void SetMode(int nMode);

public:
    // 0x706170
    CIFSkillPracticeBox();

    // 0x706200: factory create entry of the runtime-class record: MemCacheAlloc(0x7F4) + ctor; NULL
    // when the allocation fails.
    static CIFSkillPracticeBox* CreateObject();
    // 0x706140: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillPracticeBox* pObject);

    // --- message-map handlers ---
    // 0x706B30 (WM_CHAR): Enter confirms, Esc cancels (1); other keys are not handled (0).
    int  OnChar(int nChar, int nArg2, int nArg3);
    // 0x706A20 (control 19): with enough skill points the skill is learned / the mastery raised (else
    // the "not enough skill points" box); the box hides.
    void OnConfirm();
    // 0x7061D0 (control 20): the box hides.
    void OnCancel()                             { SetVisible(0); }

    // 0x7063D0: the box shows the skill dwTargetId (nMode 0) or the mastery dwTargetId (nMode 1) whose
    // current level is byMasteryLevel.
    void SetPracticeData(int nMode, DWORD dwTargetId, BYTE byMasteryLevel);

public:
    DWORD               m_dwCost;           // +0x7C0 the skill points needed
    CIFWnd*             m_pSkillFrame;      // +0x7C4 control 11
    CIFSlotWithHelp*    m_pSkillIcon;       // +0x7C8 control 12
    CIFStatic*          m_pSkillName;       // +0x7CC control 13
    CIFStatic*          m_pSkillLevel;      // +0x7D0 control 15
    CIFWnd*             m_pMasteryFrame;    // +0x7D4 control 16
    CIFStatic*          m_pMasteryName;     // +0x7D8 control 17
    CIFEdit*            m_pDescription;     // +0x7DC control 18
    CIFWnd*             m_pOkButton;        // +0x7E0 control 19
    CIFWnd*             m_pCancelButton;    // +0x7E4 control 20
    CIFStatic*          m_pQuestion;        // +0x7E8 control 21
    CIFStatic*          m_pCostLabel;       // +0x7EC control 22
    CIFStatic*          m_pCost;            // +0x7F0 control 23

private:
    CIFSkillPracticeBox(const CIFSkillPracticeBox&);            // not defined
    CIFSkillPracticeBox& operator=(const CIFSkillPracticeBox&); // not defined
};

C_ASSERT(sizeof(CIFSkillPracticeBox) == 0x7F4);
C_ASSERT(offsetof(CIFSkillPracticeBox, m_dwCost)       == 0x7C0);
C_ASSERT(offsetof(CIFSkillPracticeBox, m_pSkillIcon)   == 0x7C8);
C_ASSERT(offsetof(CIFSkillPracticeBox, m_pDescription) == 0x7DC);
C_ASSERT(offsetof(CIFSkillPracticeBox, m_pQuestion)    == 0x7E8);
C_ASSERT(offsetof(CIFSkillPracticeBox, m_pCost)        == 0x7F0);

// 0x00EEB1FC: the CIFSkillPracticeBox runtime-class record (defined in CIFSkillPracticeBox.cpp).
extern SGWndRuntimeClass g_CIFSkillPracticeBoxRuntimeClass;
