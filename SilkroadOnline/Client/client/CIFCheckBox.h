#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFCheckBox (RTTI .?AVCIFCheckBox@@): a check box. A CIFWnd whose layout (resinfo\ifcheckbox.txt,
// section "Create") adds the check mark as child 0; a click shown / hides the mark, flips the state
// and reports command 0 with its control id up the window chain. sizeof 0x370 (the factory
// CreateObject 0x656E30 allocates 880 bytes; registration at 0xD6B2C0). Runtime-class record 0xEE9848.
//
// Primary vtable 0xD9EAD4; overrides:
//   0 0x656CA0 GetClassMetadataAddress   1 0x656E20 GetClassMetadataValue   2 0x656EA0 ~CIFCheckBox
//  10 0x656F90 OnCreate   13 0x656CD0 DispatchEnabledPhases (jump to CIFWnd's)
//  17 0x656CE0 DispatchInputTree
// Secondary (CTextBoard, 0xD9EA8C): only slot 0 0x656E10 (dtor thunk).
class CIFCheckBox : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x656CA0): the CIFCheckBox runtime-class record (0xEE9848).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x656E20): the record's +0x0C dword (0xEE9854, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x656CB0 (scalar deleting 0x656EA0 frees through MemCacheFree).
    virtual ~CIFCheckBox();
    // slot 10 (0x656F90): build the layout (the check mark) and the box picture
    // (com_checkbutton_off.ddj). AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x656CD0): CIFWnd::DispatchEnabledPhases.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x656CE0): WM_LBUTTONDOWN is swallowed; WM_LBUTTONUP on an enabled box flips the state,
    // shows / hides the check mark and reports command 0. 1 for those two messages, 0 for the rest.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x656C70: checked and enabled.
    CIFCheckBox();

    // 0x656E30: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFCheckBox* CreateObject();
    // 0x656C50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCheckBox* pObject);

    // 0x656D50: an enabled box takes the state bit 0 of bChecked and shows / hides the check mark (a
    // disabled box keeps its state).
    void SetChecked(BYTE bChecked);
    // 0x656DB0: the state.
    BYTE IsChecked() const                      { return m_bChecked; }
    // 0x656DC0: enable (full alpha) or disable (half alpha) the box; a disabled box ignores clicks.
    void SetEnabled(bool bEnabled);
    // 0x656EC0: the check mark's picture: load strName onto child 0 and size it to the texture.
    void SetCheckImage(LString strName);

    enum
    {
        CONTROL_CHECK_MARK = 0,   // the check mark child of the layout
        CMD_TOGGLED        = 0,   // BubbleMessage command of a click
    };

public:
    BYTE m_bChecked;      // +0x36C 1 by default; flipped by a click
    BYTE m_bEnabled;      // +0x36D 1 by default (SetEnabled)
    BYTE m_ab36E[2];      // +0x36E

private:
    CIFCheckBox(const CIFCheckBox&);            // not defined
    CIFCheckBox& operator=(const CIFCheckBox&); // not defined
};

C_ASSERT(sizeof(CIFCheckBox) == 0x370);
C_ASSERT(offsetof(CIFCheckBox, m_bChecked) == 0x36C);
C_ASSERT(offsetof(CIFCheckBox, m_bEnabled) == 0x36D);

// 0x00EE9848: the CIFCheckBox runtime-class record (defined in CIFCheckBox.cpp).
extern SGWndRuntimeClass g_CIFCheckBoxRuntimeClass;
