#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFRadioButton;

// CIFPartyMatchAuto (RTTI .?AVCIFPartyMatchAuto@@, IFPartyMatchAuto.cpp): the party match auto-match
// dialog (resinfo\ifpartymatchauto.txt) of CIFPartyMatch: the wanted purpose, race, experience and item
// settings; the start button queues (at most ten) matching parties of the shown page into the
// interface's auto-match queue and asks the first. sizeof 0x7CC (the factory CreateObject 0x73E6E0
// allocates 1996 bytes). Runtime-class record 0xEEB8EC (deleter 0x73E5C0), base CIFMainFrame.
//
// Primary vtable 0xDB3C2C (CIFMainFrame's slots); overrides:
//   0 0x73E640 GetClassMetadataAddress   1 0x73E6D0 GetClassMetadataValue   2 0x73E770 ~CIFPartyMatchAuto
//   3 0x73E5F0 GetSharedDispatchMetadata 10 0x73E790 OnCreate             43 0x73E670 CloseWindow
// Secondary (CTextBoard): only slot 0 0x73E6C0 (dtor thunk).
// Message map 0xDB3BD4 (entries 0xEBC840): control 50 -> OnStartButton (0x73EBC0), 51 -> OnCancelButton
// (0x73E6B0).
class CIFPartyMatchAuto : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_PURPOSE   = 35,     // CIFRadioButton: hunting / quest / trader / thief
        CONTROL_RACE      = 37,     // CIFRadioButton: Chinese / European / any
        CONTROL_EXP_MODE  = 39,     // CIFRadioButton: shared / own
        CONTROL_ITEM_MODE = 40,     // CIFRadioButton: shared / own
        CONTROL_START     = 50,
        CONTROL_CANCEL    = 51,
        RACE_ANY          = 2,
        MAX_QUEUED        = 10,     // parties queued per start
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x73E640): the CIFPartyMatchAuto runtime-class record (0xEEB8EC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x73E6D0): the record's +0x0C dword (0xEEB8F8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x73E650 (scalar deleting 0x73E770 frees through MemCacheFree).
    virtual ~CIFPartyMatchAuto();
    // slot 3 (0x73E5F0): the message map 0xDB3BD4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x73E790): CIFMainFrame's create, the layout, the four radio groups (the purposes the
    // local character's job excludes disabled; any race, own experience and items preselected). AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x73E670): CIFWnd's close; the party match hides the dialog.
    virtual char CloseWindow();

public:
    // 0x73E600
    CIFPartyMatchAuto();

    // 0x73E6E0: factory create entry of the runtime-class record: MemCacheAlloc(0x7CC) + ctor; NULL
    // when the allocation fails.
    static CIFPartyMatchAuto* CreateObject();
    // 0x73E5C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartyMatchAuto* pObject);

    // --- message-map handlers ---
    // 0x73EBC0 (control 50): unless a party proposal box is open, the matching parties of the party
    // match's shown list (same purpose, race, settings, the local level in their range) are queued
    // and the first asked; the dialog closes.
    void OnStartButton();
    // 0x73E6B0 (control 51)
    void OnCancelButton()                       { CloseWindow(); }

public:
    CIFRadioButton* m_pPurpose;     // +0x7BC control 35
    CIFRadioButton* m_pRace;        // +0x7C0 control 37
    CIFRadioButton* m_pExpMode;     // +0x7C4 control 39
    CIFRadioButton* m_pItemMode;    // +0x7C8 control 40

private:
    CIFPartyMatchAuto(const CIFPartyMatchAuto&);            // not defined
    CIFPartyMatchAuto& operator=(const CIFPartyMatchAuto&); // not defined
};

C_ASSERT(sizeof(CIFPartyMatchAuto) == 0x7CC);
C_ASSERT(offsetof(CIFPartyMatchAuto, m_pPurpose)  == 0x7BC);
C_ASSERT(offsetof(CIFPartyMatchAuto, m_pItemMode) == 0x7C8);

// 0x00EEB8EC: the CIFPartyMatchAuto runtime-class record (defined in CIFPartyMatchAuto.cpp).
extern SGWndRuntimeClass g_CIFPartyMatchAutoRuntimeClass;
