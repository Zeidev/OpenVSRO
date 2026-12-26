#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFMainFrame.h"
#include "BSLib/PoolStl.h"    // LList

class CIFStatic;
class CIFTextBox;

struct SGWndRuntimeClass;

// CIFSimpleMsgBox (RTTI .?AVCIFSimpleMsgBox@@): a CIF main-frame message box (msgbox2_window_ frame,
// com_bg_tile_k background, a text box) whose buttons (controls 18 / 19) and close request report to
// the parent as command 0x8077 (this box, the control id). The text / button setup 0x562960 and the
// button builder 0x562580 (with the layout 0x5627F0) are dead in the original and not ported.
// sizeof 0x7DC (the factory CreateObject 0x562020 allocates 2012 bytes). Runtime-class record 0xEE7AC0
// (registered at 0xD65D00, deleter 0x5619E0), base CIFMainFrame.
//
// Primary vtable 0xD89E84 (CIFMainFrame's slots); overrides:
//   0 0x561EB0 GetClassMetadataAddress   1 0x561ED0 GetClassMetadataValue   2 0x561F40 ~CIFSimpleMsgBox
//   3 0x561A60 GetSharedDispatchMetadata 10 0x562280 OnCreate              43 0x561A90 CloseWindow
// Secondary (CTextBoard): only the destructor thunk (0x561EC0).
// Message map 0xD89E2C (entries 0xEAFCE0, dynamic initializer 0xD65D10): controls 18 and 19 ->
// SendResultCommand (0x561A70).
class CIFSimpleMsgBox : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x561EB0): the CIFSimpleMsgBox runtime-class record (0xEE7AC0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x561ED0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x561E70 (scalar deleting 0x561F40 frees through MemCacheFree).
    virtual ~CIFSimpleMsgBox();
    // slot 3 (0x561A60): the message map 0xD89E2C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x562280): CIFMainFrame's create, no buttons, the frame texture, the background static and the text box over the client area (x+10, y+36, cx-20, cy-45). AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x561A90): reported to the parent like control 19 (command 0x8077); AL=1.
    virtual char CloseWindow();

public:
    // 0x561FA0
    CIFSimpleMsgBox();

    // 0x562020: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFSimpleMsgBox* CreateObject();
    // 0x5619E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSimpleMsgBox* pObject);

    enum
    {
        CONTROL_TEXT        = 17,
        CONTROL_BUTTON_1    = 18,
        CONTROL_BUTTON_2    = 19,
        CONTROL_BACKGROUND  = 128,
        CMD_RESULT          = 0x8077,   // to the parent: (this box, the control id)
    };

    // --- message-map handlers ---
    // 0x561A70 (controls 18 / 19): command 0x8077 (this box, nId) to the parent.
    void SendResultCommand(UINT nId);

public:
    LList<CIFWnd*>::Type    m_listButtons;      // +0x7BC the buttons (filled by the dead 0x562580)
    CIFTextBox*             m_pTextBox;         // +0x7C8 control 17 (ctor NULL)
    CIFStatic*              m_pBackground;      // +0x7CC control 128
    int                     m_nTextWidth;       // +0x7D0 (dead 0x562960 / 0x5627F0 only)
    int                     m_nTextHeight;      // +0x7D4 (dead 0x562960 / 0x5627F0 only)
    DWORD                   m_dwReserved7D8;    // +0x7D8 not used by the live code

private:
    CIFSimpleMsgBox(const CIFSimpleMsgBox&);            // not defined
    CIFSimpleMsgBox& operator=(const CIFSimpleMsgBox&); // not defined
};

C_ASSERT(sizeof(CIFSimpleMsgBox) == 0x7DC);
C_ASSERT(offsetof(CIFSimpleMsgBox, m_listButtons) == 0x7BC);
C_ASSERT(offsetof(CIFSimpleMsgBox, m_pTextBox)    == 0x7C8);
C_ASSERT(offsetof(CIFSimpleMsgBox, m_pBackground) == 0x7CC);
C_ASSERT(offsetof(CIFSimpleMsgBox, m_nTextWidth)  == 0x7D0);

// 0xEE7AC0: the CIFSimpleMsgBox runtime-class record (defined in CIFSimpleMsgBox.cpp).
extern SGWndRuntimeClass g_CIFSimpleMsgBoxRuntimeClass;
