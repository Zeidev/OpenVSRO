#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

class CNIFButton;
class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFSpinButtonCtrl (RTTI .?AVCNIFSpinButtonCtrl@@, sriflib): a horizontal number spinner. Two arrow
// buttons (control 1 left at x 0, control 2 right at x 34, 16x16) around a label (control 0) showing
// m_nValue + 1 on a slot background; the arrows step the value within [m_nMin, m_nMax] and report
// code 0 to the parent. sizeof 0x360 (the factory CreateObject 0x49D170 allocates 864 bytes).
// Runtime-class record 0x115E368 (registered at 0xD65010), base CNIFWnd.
//
// Primary vtable 0xE19BB4 (CNIFWnd's layout); overrides:
//   0 0x49D150 GetClassMetadataAddress   1 0x49D160 GetClassMetadataValue   2 0x49D290 ~CNIFSpinButtonCtrl
//   3 0x49D240 GetSharedDispatchMetadata 10 0x49D2E0 OnCreate   17 0x49D4C0 DispatchInputTree
// Secondary (CNIFTextBoard, 0xE19C84): only slot 0 0x49D600 (dtor thunk).
//
// Message map 0xE15EB8 {base 0xE15F38 (CNIFWnd's), entries 0xEE63B8, handlers stored by the dynamic
// initializer 0xD65020}: control 1 code 1 command 0 (MSGSIG_V) OnLeftArrow; control 2 code 1
// command 0 OnRightArrow; then the end entry.
class CNIFSpinButtonCtrl : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x49D150): the CNIFSpinButtonCtrl runtime-class record (0x115E368).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x49D160): the record's +0x0C dword (0x115E374, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (inlined; scalar deleting 0x49D290 frees through MemCacheFree).
    virtual ~CNIFSpinButtonCtrl();
    // slot 3 (0x49D240): the message map 0xE15EB8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x49D2E0): create the label and the two arrow buttons, their textures
    // ("interface\ifcommon\com_left_arrow.ddj" / "com_right_arrow.ddj", the background
    // "interface\store\str_slot_02.ddj"), show the value. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x49D4C0): no input of its own (0).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // (inlined into 0x49D170): CNIFWnd() (0x46C3D0), no children yet, range [0, 1], value 0.
    CNIFSpinButtonCtrl();

    // 0x49D170: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFSpinButtonCtrl* CreateObject();
    // 0x49D220: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSpinButtonCtrl* pObject);

    // --- message-map handlers ---
    // 0x49D580: one step down (not below m_nMin), then the label and the parent (code 0).
    void OnLeftArrow();
    // 0x49D5C0: one step up (not above m_nMax), then the label and the parent (code 0).
    void OnRightArrow();

protected:
    // 0x49D4D0 (this in ESI): the label shows m_nValue + 1.
    void UpdateLabel();

public:
    CNIFButton*     m_pLeftButton;    // +0x348 control 1
    CNIFButton*     m_pRightButton;   // +0x34C control 2
    CNIFStatic*     m_pLabel;         // +0x350 control 0
    int             m_nMax;           // +0x354 (1)
    int             m_nMin;           // +0x358 (0)
    int             m_nValue;         // +0x35C (0; shown plus one)

private:
    CNIFSpinButtonCtrl(const CNIFSpinButtonCtrl&);            // not defined
    CNIFSpinButtonCtrl& operator=(const CNIFSpinButtonCtrl&); // not defined
};

C_ASSERT(sizeof(CNIFSpinButtonCtrl) == 0x360);
C_ASSERT(offsetof(CNIFSpinButtonCtrl, m_pLeftButton)  == 0x348);
C_ASSERT(offsetof(CNIFSpinButtonCtrl, m_pRightButton) == 0x34C);
C_ASSERT(offsetof(CNIFSpinButtonCtrl, m_pLabel)       == 0x350);
C_ASSERT(offsetof(CNIFSpinButtonCtrl, m_nMax)         == 0x354);
C_ASSERT(offsetof(CNIFSpinButtonCtrl, m_nMin)         == 0x358);
C_ASSERT(offsetof(CNIFSpinButtonCtrl, m_nValue)       == 0x35C);

// 0x0115E368: the CNIFSpinButtonCtrl runtime-class record (defined in CNIFSpinButtonCtrl.cpp).
extern SGWndRuntimeClass g_CNIFSpinButtonCtrlRuntimeClass;
