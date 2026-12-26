#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

class CNIFButton;
class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFVerticalSpinButtonCtrl (RTTI .?AVCNIFVerticalSpinButtonCtrl@@, sriflib): the number spinner of
// the layout files (the world-map floor selector): its children come from the interface file - the
// label (control 27, bold), the down button (control 24) and the up button (control 22). The buttons
// step m_nValue within [m_nMin, m_nMax], keep themselves enabled only while a step is possible and
// report code 0 to the parent; the label shows m_nValue + 1, optionally with a unit character before
// or after it. A step first ends a pending world-map state (see OnDownButton). sizeof 0x368 (the
// factory CreateObject 0x60EF30 allocates 872 bytes). Runtime-class record 0xEE9318 (registered at
// 0xD6A090), base CNIFWnd.
//
// Primary vtable 0xD98F54 (CNIFWnd's layout); overrides:
//   0 0x60ED90 GetClassMetadataAddress   1 0x60EF20 GetClassMetadataValue
//   2 0x60EFA0 ~CNIFVerticalSpinButtonCtrl   3 0x60ED30 GetSharedDispatchMetadata   10 0x60EDC0 OnCreate
// Secondary (CNIFTextBoard): only slot 0 0x60EF10 (dtor thunk).
//
// Message map 0xD98F00 {base 0xE15F38 (CNIFWnd's), entries 0xEB5468, handlers stored by the dynamic
// initializer 0xD6A0A0}: control 24 code 1 command 0 (MSGSIG_V) OnDownButton; control 22 code 1
// command 0 OnUpButton; then the end entry.
class CNIFVerticalSpinButtonCtrl : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x60ED90): the CNIFVerticalSpinButtonCtrl runtime-class record (0xEE9318).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x60EF20): the record's +0x0C dword (0xEE9324, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x60EDA0 (scalar deleting 0x60EFA0 frees through MemCacheFree).
    virtual ~CNIFVerticalSpinButtonCtrl();
    // slot 3 (0x60ED30): the message map 0xD98F00.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x60EDC0): accept (AL=1); the children are bound later by BindControls.
    virtual char OnCreate(int nParam);

public:
    // 0x60ED40: CNIFWnd() (0x46C3D0), no children yet, range [0, 1], value 0, plain format.
    CNIFVerticalSpinButtonCtrl();

    // 0x60EF30: factory create entry of the runtime-class record: MemCacheAlloc(0x368) + ctor; NULL
    // when the allocation fails.
    static CNIFVerticalSpinButtonCtrl* CreateObject();
    // 0x60ED10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFVerticalSpinButtonCtrl* pObject);

    // 0x60F210: take the label (control 27, made bold), the down (24) and up (22) buttons from the
    // loaded children, the background "interface\store\str_slot_02.ddj", show the value.
    void BindControls();

    // --- message-map handlers ---
    // 0x60EFC0: end a pending world-map state, then one step down (not below m_nMin): the label, the
    // parent (code 0) and the buttons' enabled states.
    void OnDownButton();
    // 0x60F080: as OnDownButton, one step up (not above m_nMax).
    void OnUpButton();

    enum
    {
        FORMAT_PLAIN       = 0,   // "%d"
        FORMAT_UNIT_BEFORE = 1,   // "%c%d"
        FORMAT_UNIT_AFTER  = 2    // "%d%c"
    };

protected:
    // 0x60EDD0: the label shows m_nValue + 1 in the format m_nFormat.
    void UpdateLabel();
    // The world-map reset at the start of both handlers (inlined accessors 0x60FC00 / 0x60FC10 /
    // 0x60FC30 on the interface window 0x1C).
    void EndWorldMapPendingState();

public:
    CNIFButton*     m_pDownButton;    // +0x348 control 24
    CNIFButton*     m_pUpButton;      // +0x34C control 22
    CNIFStatic*     m_pLabel;         // +0x350 control 27
    int             m_nMax;           // +0x354 (1)
    int             m_nMin;           // +0x358 (0)
    int             m_nValue;         // +0x35C (0; shown plus one)
    char            m_chUnit;         // +0x360 the unit character of the formats 1 / 2 (0)
    unsigned char   m_pad361[3];      // +0x361
    int             m_nFormat;        // +0x364 FORMAT_* (0)

private:
    CNIFVerticalSpinButtonCtrl(const CNIFVerticalSpinButtonCtrl&);            // not defined
    CNIFVerticalSpinButtonCtrl& operator=(const CNIFVerticalSpinButtonCtrl&); // not defined
};

C_ASSERT(sizeof(CNIFVerticalSpinButtonCtrl) == 0x368);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_pDownButton) == 0x348);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_pUpButton)   == 0x34C);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_pLabel)      == 0x350);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_nMax)        == 0x354);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_nMin)        == 0x358);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_nValue)      == 0x35C);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_chUnit)      == 0x360);
C_ASSERT(offsetof(CNIFVerticalSpinButtonCtrl, m_nFormat)     == 0x364);

// 0x00EE9318: the CNIFVerticalSpinButtonCtrl runtime-class record (defined in
// CNIFVerticalSpinButtonCtrl.cpp).
extern SGWndRuntimeClass g_CNIFVerticalSpinButtonCtrlRuntimeClass;
