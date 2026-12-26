#pragma once

#include "CIFMainFrame.h"

// CIFExtQuickSlotOption (RTTI .?AVCIFExtQuickSlotOption@@): the option panel (control 5, layout section
// "Option" of resinfo\ifextquickslot.txt) of the extended quick-slot bar: four check boxes (25
// transparent background, 26 slots locked, 27 window locked, 28 two rows) applied to CIFExtQuickSlot
// by the confirm button. Its own layout is resinfo\ifextquickslotoption.txt. No members of its own:
// sizeof 0x7BC (the factory CreateObject 0x65F920 allocates 1980 bytes). Runtime-class record
// 0xEE9A48 (registered at 0xD6BA20, deleter 0x65F760), base CIFMainFrame.
//
// Primary vtable 0xDA069C (CIFMainFrame's 50 slots); overrides:
//   0 0x65F7B0 GetClassMetadataAddress   1 0x65F910 GetClassMetadataValue   2 0x65F990 ~CIFExtQuickSlotOption
//   3 0x65F780 GetSharedDispatchMetadata (message map 0xDA0648)   10 0x65F9D0 OnCreate
//   43 0x65F7E0 CloseWindow
// Secondary (CTextBoard): only the dtor thunk 0x65F900.
class CIFExtQuickSlotOption : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x65F7B0): the CIFExtQuickSlotOption runtime-class record (0xEE9A48).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65F910): the record's +0x0C dword (0xEE9A54, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65F7C0 (scalar deleting 0x65F990 frees through MemCacheFree).
    virtual ~CIFExtQuickSlotOption();
    // slot 3 (0x65F780): the message map 0xDA0648.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x65F9D0): CIFMainFrame::OnCreate, then the layout. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x65F7E0): closing hides the panel through the quick-slot bar (ShowOptions(0)). AL=0.
    virtual char CloseWindow();

public:
    // 0x65F790
    CIFExtQuickSlotOption();

    // 0x65F920: factory create entry of the runtime-class record: MemCacheAlloc(0x7BC) + ctor; NULL
    // when the allocation fails.
    static CIFExtQuickSlotOption* CreateObject();
    // 0x65F760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFExtQuickSlotOption* pObject);

    // 0x65F800: the four check boxes from the bar's options.
    void SetOptionChecks(BYTE bTransparent, BYTE bSlotsLocked, BYTE bWindowLocked, BYTE bTwoRows);

    // --- message-map handlers ---
    // 0x65F870: the four check boxes to the bar's options, which are applied.
    void ApplyOptionChecks();
    // 0x65F9B0: ApplyOptionChecks, then CloseWindow.
    char ApplyAndClose();

private:
    CIFExtQuickSlotOption(const CIFExtQuickSlotOption&);            // not defined
    CIFExtQuickSlotOption& operator=(const CIFExtQuickSlotOption&); // not defined
};

C_ASSERT(sizeof(CIFExtQuickSlotOption) == 0x7BC);

// 0x00EE9A48: the CIFExtQuickSlotOption runtime-class record (defined in CIFExtQuickSlotOption.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFExtQuickSlotOptionRuntimeClass;
