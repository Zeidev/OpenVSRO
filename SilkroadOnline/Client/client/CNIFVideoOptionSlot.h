#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"

class CNIFComboBox;
struct SVideoOptionEntry;
struct SGWndRuntimeClass;

// CNIFVideoOptionSlot (RTTI .?AVCNIFVideoOptionSlot@@, sriflib): one row of the graphics page of the
// option window (CNIFOption, the row's grandparent): a label (216) and a combo box (217) of the choices
// of a SVideoOptionEntry, with the entry's tooltip. sizeof 0x358 (factory CreateObject 0x6F6E70
// allocates 856 bytes). Runtime-class record 0xEEB158 (registered at 0xD6E4A0), base CNIFSlot.
//
// Primary vtable 0xDAC634 (CNIFSlot's layout); overrides:
//   0 0x6F6C10 GetClassMetadataAddress   1 0x6F6E60 GetClassMetadataValue
//   2 0x6F6F60 ~CNIFVideoOptionSlot      3 0x6F6BD0 GetSharedDispatchMetadata
//  10 0x6F6C40 OnCreate
// Message map 0xDAC5D4: OnBindControls (0x6F6C50), OnSelectionChanged (0x6F6CC0).
class CNIFVideoOptionSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x6F6C10): the CNIFVideoOptionSlot runtime-class record (0xEEB158).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F6E60): the record's +0x0C dword (0xEEB164, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F6C20 (scalar deleting 0x6F6F60 frees through MemCacheFree).
    virtual ~CNIFVideoOptionSlot();
    // slot 3 (0x6F6BD0): the message map 0xDAC5D4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F6C40, `retn 4`): accept (1).
    virtual char OnCreate(int nParam);

public:
    // 0x6F6BE0
    CNIFVideoOptionSlot();

    // 0x6F6E70: factory create entry of the runtime-class record: MemCacheAlloc(0x358) + ctor; NULL
    // when the allocation fails.
    static CNIFVideoOptionSlot* CreateObject();
    // 0x6F6B90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFVideoOptionSlot* pObject);

    // --- message-map handlers ---
    // 0x6F6C50: hidden, with a tooltip; the combo box shows 5 rows; register with the option window.
    // 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x6F6CC0: the combo box changed: store the choice in the entry; a setting turns the preset
    // custom, the preset entry applies the chosen preset (no choice: select the first).
    void OnSelectionChanged(int nArg1, int nArg2);

    // 0x6F6D30 (CNIFOption): select the entry's choice in the combo box again.
    void RefreshSelection();
    // 0x6F7040 (CNIFOption): show pEntry (NULL: hide the row): its label, tooltip and choices.
    void SetOptionData(SVideoOptionEntry* pEntry);

private:
    enum { CONTROL_LABEL = 216, CONTROL_COMBO = 217 };
    enum { COMBO_VISIBLE_ROWS = 5 };
public:
    // SVideoOptionEntry::dwKind
    enum { KIND_SETTING = 0, KIND_PRESET = 1 };

public:
    DWORD              m_dw348;      // +0x348 (not touched)
    CNIFComboBox*      m_pCombo;     // +0x34C control 217
    DWORD              m_dw350;      // +0x350 (not touched)
    SVideoOptionEntry* m_pEntry;     // +0x354 the shown entry (ctor NULL)

private:
    CNIFVideoOptionSlot(const CNIFVideoOptionSlot&);            // not defined
    CNIFVideoOptionSlot& operator=(const CNIFVideoOptionSlot&); // not defined
};

C_ASSERT(sizeof(CNIFVideoOptionSlot) == 0x358);
C_ASSERT(offsetof(CNIFVideoOptionSlot, m_pCombo) == 0x34C);
C_ASSERT(offsetof(CNIFVideoOptionSlot, m_pEntry) == 0x354);

// 0x00EEB158: the CNIFVideoOptionSlot runtime-class record (defined in CNIFVideoOptionSlot.cpp).
extern SGWndRuntimeClass g_CNIFVideoOptionSlotRuntimeClass;
