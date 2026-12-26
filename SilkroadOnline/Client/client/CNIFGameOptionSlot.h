#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"

class CNIFStatic;
class CNIFCheckBox;
struct SGameOptionEntry;
struct SGWndRuntimeClass;

// CNIFGameOptionSlot (RTTI .?AVCNIFGameOptionSlot@@, sriflib): one row of the game options page of the
// option window (CNIFOption, the row's great-grandparent): a label (200) and a check box (201) over a
// SGameOptionEntry. sizeof 0x354 (factory CreateObject 0x6ECDD0 allocates 852 bytes). Runtime-class
// record 0xEEAF98 (registered at 0xD6DAA0), base CNIFSlot.
//
// Primary vtable 0xDAB054 (CNIFSlot's layout); overrides:
//   0 0x6EC9B0 GetClassMetadataAddress   1 0x6ECDC0 GetClassMetadataValue
//   2 0x6ECEC0 ~CNIFGameOptionSlot       3 0x6EC970 GetSharedDispatchMetadata
//  10 0x6EC9E0 OnCreate
// Message map 0xDAAFF8: OnBindControls (0x6EC9F0), OnCheckChanged (0x6ECAD0).
class CNIFGameOptionSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x6EC9B0): the CNIFGameOptionSlot runtime-class record (0xEEAF98).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6ECDC0): the record's +0x0C dword (0xEEAFA4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6EC9C0 (scalar deleting 0x6ECEC0 frees through MemCacheFree).
    virtual ~CNIFGameOptionSlot();
    // slot 3 (0x6EC970): the message map 0xDAAFF8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6EC9E0, `retn 4`): accept (1).
    virtual char OnCreate(int nParam);

public:
    // 0x6EC980
    CNIFGameOptionSlot();

    // 0x6ECDD0: factory create entry of the runtime-class record: MemCacheAlloc(0x354) + ctor; NULL
    // when the allocation fails.
    static CNIFGameOptionSlot* CreateObject();
    // 0x6EC930: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGameOptionSlot* pObject);

    // --- message-map handlers ---
    // 0x6EC9F0: bind the label and the check box, register with the option window; hidden. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x6ECAD0: the check box changed: store it in the entry; options 9 / 10 and 14 / 15 refresh the
    // option window's linked switches (14 / 15 always stay checked).
    void OnCheckChanged();

    // 0x6ECA50: enable or disable the row (the label greyed when disabled).
    void SetOptionEnabled(BYTE bEnabled);
    // 0x6ECAB0: check or uncheck the check box.
    void SetChecked(BYTE bChecked);
    // 0x6ECF00 (CNIFOption): show pEntry (NULL: hide the row).
    void SetOption(SGameOptionEntry* pEntry);

private:
    enum { CONTROL_LABEL = 200, CONTROL_CHECK_BOX = 201 };

public:
    CNIFStatic*       m_pLabel;      // +0x348 control 200 (ctor NULL)
    CNIFCheckBox*     m_pCheckBox;   // +0x34C control 201 (ctor NULL)
    SGameOptionEntry* m_pEntry;      // +0x350 the shown entry (ctor NULL)

private:
    CNIFGameOptionSlot(const CNIFGameOptionSlot&);            // not defined
    CNIFGameOptionSlot& operator=(const CNIFGameOptionSlot&); // not defined
};

C_ASSERT(sizeof(CNIFGameOptionSlot) == 0x354);
C_ASSERT(offsetof(CNIFGameOptionSlot, m_pLabel) == 0x348);
C_ASSERT(offsetof(CNIFGameOptionSlot, m_pEntry) == 0x350);

// 0x00EEAF98: the CNIFGameOptionSlot runtime-class record (defined in CNIFGameOptionSlot.cpp).
extern SGWndRuntimeClass g_CNIFGameOptionSlotRuntimeClass;
