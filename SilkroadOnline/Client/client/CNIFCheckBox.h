#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFCheckBox (RTTI .?AVCNIFCheckBox@@, sriflib): a check box. The window shows the box picture (the
// "..._off.ddj" texture); a child CNIFStatic (control 0, the window's size) shows the check mark (the
// "..._on.ddj" texture) and is visible while the box is checked. A left release toggles it (when
// enabled) and reports code 0 up the window chain. sizeof 0x350 (the factory CreateObject 0x482950
// allocates 848 bytes). Runtime-class record 0x115E0D0 (registered at 0xD64A90), base CNIFWnd.
//
// Primary vtable 0xE18874 (CNIFWnd's layout); overrides:
//   0 0x482930 GetClassMetadataAddress   1 0x482940 GetClassMetadataValue   2 0x482A50 ~CNIFCheckBox
//  10 0x482AA0 OnCreate   13 0x482B60 DispatchEnabledPhases   17 0x482B70 DispatchInputTree
//  21 0x482D50 SetExtentAlias
// Secondary (CNIFTextBoard): 0 0x483020 dtor thunk, 13 0x482DC0 SetPrimaryTextureName.
class CNIFCheckBox : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x482930): the CNIFCheckBox runtime-class record (0x115E0D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x482940): the record's +0x0C dword (0x115E0DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (inlined; scalar deleting 0x482A50 frees through MemCacheFree).
    virtual ~CNIFCheckBox();
    // slot 10 (0x482AA0): create the check-mark static (control 0) and show the default box picture
    // "interface\ifcommon\com_checkbutton_off.ddj". AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x482B60): CNIFWnd's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x482B70): a left press is taken; a left release toggles the check (when enabled) and
    // reports code 0 up the window chain. Other messages are not taken (0).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 21 (0x482D50): CGWndBase resize, RebuildGeometry, the border windows, the content hook, then
    // the check mark to the window's size.
    virtual int SetExtentAlias(int cx, int cy);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 13 (0x482DC0): a name "<prefix>_<anything>" (longer than 4 characters) gives the box
    // picture "<prefix>_off.ddj" and the check mark "<prefix>_on.ddj"; a shorter name is ignored.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);

public:
    // (inlined into 0x482950): CNIFWnd() (0x46C3D0), checked, enabled, no check mark yet.
    CNIFCheckBox();

    // 0x482950: factory create entry of the runtime-class record: MemCacheAlloc(0x350) + ctor; NULL
    // when the allocation fails.
    static CNIFCheckBox* CreateObject();
    // 0x4829F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCheckBox* pObject);

    // 0x482D00: enable / disable the toggling; a disabled box is drawn half transparent (alpha 128).
    void SetEnabled(bool bEnabled);
    // 0x482CB0: check / uncheck the box (only while enabled; no report), showing or hiding the mark.
    void SetChecked(unsigned char bChecked);
    bool IsChecked() const { return m_bChecked != 0; }

protected:
    // 0x482BD0 (this in ESI): the check-mark texture strName, the mark sized to the window.
    void SetCheckMarkTexture(LString strName);

public:
    unsigned char   m_bChecked;      // +0x348 1 after the constructor; toggled by a left release
    unsigned char   m_bEnabled;      // +0x349 1: a release toggles (SetEnabled)
    unsigned char   m_pad34A[2];     // +0x34A
    CNIFStatic*     m_pCheckMark;    // +0x34C control 0, visible while checked

private:
    CNIFCheckBox(const CNIFCheckBox&);            // not defined
    CNIFCheckBox& operator=(const CNIFCheckBox&); // not defined
};

C_ASSERT(sizeof(CNIFCheckBox) == 0x350);
C_ASSERT(offsetof(CNIFCheckBox, m_bChecked)   == 0x348);
C_ASSERT(offsetof(CNIFCheckBox, m_bEnabled)   == 0x349);
C_ASSERT(offsetof(CNIFCheckBox, m_pCheckMark) == 0x34C);

// 0x0115E0D0: the CNIFCheckBox runtime-class record (defined in CNIFCheckBox.cpp).
extern SGWndRuntimeClass g_CNIFCheckBoxRuntimeClass;
