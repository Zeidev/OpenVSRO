#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFRadioButton;
class CIFScrollManager;
class CIFKeyOptionSlot;

// CIFOption_Input (RTTI .?AVCIFOption_Input@@, IFOption_Input.cpp): the input page of the option
// window (CIFOption, resinfo\ifoption_input.txt): the mouse-wheel mode (control 20, a two-unit
// CIFRadioButton: change the sight / use a skill) and the hotkey list (control 10, a CIFScrollManager
// with 33 CIFKeyOptionSlot rows, ids 100..132). A row is selected with a click; the next key pressed
// becomes its binding (a key bound elsewhere is taken away from the other row). ApplySettings writes
// the wheel mode and the 33 bindings into the interface. sizeof 0x94C (the factory CreateObject
// 0x6F18D0 allocates 2380 bytes). Runtime-class record 0xEEB0B8 (registered at 0xD6E070, deleter
// 0x6F1690), base CIFFrame.
//
// Primary vtable 0xDABCE4 (CIFFrame's 50 slots); overrides:
//   0 0x6F1740 GetClassMetadataAddress   1 0x6F18C0 GetClassMetadataValue   2 0x6F1940 ~CIFOption_Input
//   3 0x6F16B0 GetSharedDispatchMetadata 4 0x6F16C0 ReturnMinusOneForArgument
//   10 0x6F21A0 OnCreate                 23 0x6F1790 SetVisible (CIFWnd's, a jump)
// Message map 0xDABC90 (entries 0xEBA540): OnKeyDown 0x6F17E0, AssignSelectedKey 0x6F1FF0, the rows
// (shared entry 100) OnBindingClick 0x6F1840.
class CIFOption_Input : public CIFFrame
{
public:
    enum
    {
        CONTROL_KEY_LIST   = 10,
        CONTROL_MOUSE_MODE = 20,
        CONTROL_FIRST_KEY  = 100,       // the rows 100..132
        KEY_BINDING_COUNT  = 33,
        KEY_HISTORY_SIZE   = 0x100,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x6F1740): the CIFOption_Input runtime-class record (0xEEB0B8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F18C0): the record's +0x0C dword (0xEEB0C4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F1750 (scalar deleting 0x6F1940 frees through MemCacheFree).
    virtual ~CIFOption_Input();
    // slot 3 (0x6F16B0): the message map 0xDABC90.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6F16C0): the row ids 100..132 share the handler entry of 100; else -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6F21A0): CIFFrame's, the layout, the wheel modes, the 33 rows and their labels. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x6F1790): CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6F16F0
    CIFOption_Input();

    // 0x6F18D0: factory create entry of the runtime-class record: MemCacheAlloc(0x94C) + ctor; NULL
    // when the allocation fails.
    static CIFOption_Input* CreateObject();
    // 0x6F1690: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption_Input* pObject);

    // 0x6F17A0: the wheel mode and the 33 bindings written into the interface.
    void ApplySettings();
    // 0x6F1F70 (RestoreSettings 0x6F1FE0 jumps here): the wheel mode and the bindings read from the
    // interface, every row's key label refreshed.
    void LoadSettings();
    // 0x6F2970 (CIFOption button 50 on this page): the default wheel mode (0, written into the interface)
    // and the interface's default key bindings shown in the rows.
    void ResetDefaults();
    // 0x6F1960 (stdcall, no window): the name of the virtual key dwKey shown on pKeyControl (" " for
    // none, the key's character for the letters and digits).
    static void SetKeyLabel(CIFWnd* pKeyControl, DWORD dwKey);

    // --- message-map handlers ---
    // 0x6F17E0: Esc closes the option window (the parent, when it is a CIFOption). 1 for Esc, else 0.
    int  OnKeyDown(int nKey, int nParam2, int nParam3);
    // 0x6F1840: the row whose window sent the message becomes the selected one.
    void OnBindingClick();
    // 0x6F1830: the wheel mode radio buttons (20): an empty handler (the mode is read on apply).
    void OnMouseModeClicked();
    // 0x6F1FF0: a key press: the reserved keys are ignored; any other key becomes the selected row's
    // binding (and is removed from every other row). 1.
    int  AssignSelectedKey(int nKey, int nParam2, int nParam3);

public:
    int                 m_nKeyHistoryCount;                   // +0x7B0 keys assigned so far
    BYTE                m_abyKeyHistory[KEY_HISTORY_SIZE];    // +0x7B4 every assigned key, in order
    int                 m_nSelectedSlot;                      // +0x8B4 the selected row (-1 for none)
    DWORD               m_adwKeyBindings[KEY_BINDING_COUNT];  // +0x8B8 the edited bindings
    BYTE                m_byReserved93C;                      // +0x93C ctor 0, not read
    BYTE                m_abyPad93D[3];
    CIFRadioButton*     m_pMouseMode;                         // +0x940 control 20
    CIFScrollManager*   m_pKeyList;                           // +0x944 control 10
    CIFKeyOptionSlot**  m_ppKeySlots;                         // +0x948 operator new[33], the rows 100..132

private:
    CIFOption_Input(const CIFOption_Input&);            // not defined
    CIFOption_Input& operator=(const CIFOption_Input&); // not defined
};

C_ASSERT(sizeof(CIFOption_Input) == 0x94C);
C_ASSERT(offsetof(CIFOption_Input, m_nKeyHistoryCount) == 0x7B0);
C_ASSERT(offsetof(CIFOption_Input, m_abyKeyHistory)    == 0x7B4);
C_ASSERT(offsetof(CIFOption_Input, m_nSelectedSlot)    == 0x8B4);
C_ASSERT(offsetof(CIFOption_Input, m_adwKeyBindings)   == 0x8B8);
C_ASSERT(offsetof(CIFOption_Input, m_byReserved93C)    == 0x93C);
C_ASSERT(offsetof(CIFOption_Input, m_pMouseMode)       == 0x940);
C_ASSERT(offsetof(CIFOption_Input, m_pKeyList)         == 0x944);
C_ASSERT(offsetof(CIFOption_Input, m_ppKeySlots)       == 0x948);

// 0x00EEB0B8: the CIFOption_Input runtime-class record (defined in CIFOption_Input.cpp).
extern SGWndRuntimeClass g_CIFOption_InputRuntimeClass;
