#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
struct SPartyRegEntry;
class CIFRadioButton;

// CIFPartyMatchRegister (RTTI .?AVCIFPartyMatchRegister@@, IFPartyMatchRegister.cpp): the party match
// registration dialog (resinfo\ifpartymatchregister.txt), control 105 of CIFPartyMatch. The purpose
// (radio buttons, control 40), the level range (edits 42 / 43, 1 .. 110), the title (edit 49) and the
// party's experience / item settings (texts 45 / 47); the register button sends a new registration or
// the edit of the own one. sizeof 0x7D0 (the factory CreateObject 0x73EFA0 allocates 2000 bytes).
// Runtime-class record 0xEEB90C (deleter 0x73EE60), base CIFMainFrame.
//
// Primary vtable 0xDB3E1C (CIFMainFrame's slots); overrides:
//   0 0x73EED0 GetClassMetadataAddress   1 0x73EF90 GetClassMetadataValue   2 0x73F010 ~CIFPartyMatchRegister
//   3 0x73EE80 GetSharedDispatchMetadata 10 0x73F820 OnCreate             43 0x73EF00 CloseWindow
// Secondary (CTextBoard): only slot 0 0x73EF80 (dtor thunk).
// Message map 0xDB3DC8 (entries 0xEBC8F8): WM_CHAR -> OnChar (0x73EF60), control 60 -> OnRegisterButton
// (0x73F370), 61 -> OnCancelButton (0x73EF50), 40 -> OnPurposeChanged (0x73F610).
class CIFPartyMatchRegister : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_PURPOSE        = 40,    // CIFRadioButton
        CONTROL_MIN_LEVEL      = 42,    // CIFEdit
        CONTROL_MAX_LEVEL      = 43,    // CIFEdit
        CONTROL_EXP_MODE       = 45,
        CONTROL_ITEM_MODE      = 47,
        CONTROL_TITLE          = 49,    // CIFEdit
        CONTROL_REGISTER       = 60,
        CONTROL_CANCEL         = 61,
        // The purposes (radio button index).
        PURPOSE_HUNTING        = 0,
        PURPOSE_QUEST          = 1,
        PURPOSE_TRADER         = 2,
        PURPOSE_THIEF          = 3,
        PURPOSE_COUNT          = 4,
        // m_bEditMode
        MODE_REGISTER          = 0,
        MODE_EDIT              = 1,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x73EED0): the CIFPartyMatchRegister runtime-class record (0xEEB90C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x73EF90): the record's +0x0C dword (0xEEB918, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x73EEE0 (scalar deleting 0x73F010 frees through MemCacheFree).
    virtual ~CIFPartyMatchRegister();
    // slot 3 (0x73EE80): the message map 0xDB3DC8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x73F820): CIFMainFrame's create, the layout, the purpose buttons (the ones a trader /
    // hunter / thief job cannot use are disabled), the level edits, the title edit (focused). AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x73EF00): CIFWnd's close; the party match hides the dialog and refreshes its buttons.
    virtual char CloseWindow();

public:
    // 0x73EE90
    CIFPartyMatchRegister();

    // 0x73EFA0: factory create entry of the runtime-class record: MemCacheAlloc(0x7D0) + ctor; NULL
    // when the allocation fails.
    static CIFPartyMatchRegister* CreateObject();
    // 0x73EE60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartyMatchRegister* pObject);

    // --- message-map handlers ---
    // 0x73EF60 (WM_CHAR): Esc closes the dialog (1); any other key is not handled (0).
    int  OnChar(int nChar, int nArg2, int nArg3);
    // 0x73F370 (control 60): unless a party proposal box is open, the registration is built from the
    // controls and sent (new or edit) when the levels and the title are valid; else an error line.
    void OnRegisterButton();
    // 0x73EF50 (control 61)
    void OnCancelButton()                       { CloseWindow(); }
    // 0x73F610 (control 40): the title edit gets the default title of the selected purpose.
    void OnPurposeChanged();

    // 0x73F030: the dialog shows the registration *pEntry (the one to edit).
    void SetRegistration(const SPartyRegEntry* pEntry);
    // 0x73F1F0: the experience / item texts follow the current party settings.
    void RefreshPartyModeTexts();

public:
    BYTE            m_bEditMode;    // +0x7BC MODE_REGISTER / MODE_EDIT (CIFPartyMatch sets it)
    BYTE            m_pad7BD[3];    // +0x7BD
    DWORD           m_dwRegId;      // +0x7C0 the registration being edited (0: none)
    CIFRadioButton* m_pPurpose;     // +0x7C4 control 40
    DWORD           m_dw7C8;        // +0x7C8 ctor 0, not read
    DWORD           m_dw7CC;        // +0x7CC ctor 0, not read

private:
    CIFPartyMatchRegister(const CIFPartyMatchRegister&);            // not defined
    CIFPartyMatchRegister& operator=(const CIFPartyMatchRegister&); // not defined
};

C_ASSERT(sizeof(CIFPartyMatchRegister) == 0x7D0);
C_ASSERT(offsetof(CIFPartyMatchRegister, m_bEditMode) == 0x7BC);
C_ASSERT(offsetof(CIFPartyMatchRegister, m_dwRegId)   == 0x7C0);
C_ASSERT(offsetof(CIFPartyMatchRegister, m_pPurpose)  == 0x7C4);

// 0x00EEB90C: the CIFPartyMatchRegister runtime-class record (defined in CIFPartyMatchRegister.cpp).
extern SGWndRuntimeClass g_CIFPartyMatchRegisterRuntimeClass;
