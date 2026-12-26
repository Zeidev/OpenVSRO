#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFSlot.h"

class CNIFStatic;
struct SKeyOptionEntry;
struct SGWndRuntimeClass;

// CNIFKeyOptionSlot (RTTI .?AVCNIFKeyOptionSlot@@, sriflib): one row of the hotkey page of the option
// window (CNIFOption, the row's great-grandparent): the bound key (211) and the command's name (212)
// over a SKeyOptionEntry; a left press picks the row for rebinding. sizeof 0x358 (factory CreateObject
// 0x6ED930 allocates 856 bytes). Runtime-class record 0xEEB018 (registered at 0xD6DC90), base CNIFSlot.
//
// Primary vtable 0xDAB52C (CNIFSlot's layout); overrides:
//   0 0x6ED790 GetClassMetadataAddress   1 0x6ED920 GetClassMetadataValue
//   2 0x6ED9C0 ~CNIFKeyOptionSlot        3 0x6ED750 GetSharedDispatchMetadata
//  17 0x6ED820 DispatchInputTree
// Message map 0xDAB3C4: OnBindControls (0x6ED7C0).
class CNIFKeyOptionSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x6ED790): the CNIFKeyOptionSlot runtime-class record (0xEEB018).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6ED920): the record's +0x0C dword (0xEEB024, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6ED7A0 (scalar deleting 0x6ED9C0 frees through MemCacheFree).
    virtual ~CNIFKeyOptionSlot();
    // slot 3 (0x6ED750): the message map 0xDAB3C4.
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x6ED820): a left press picks the row in the option window (CNIFOption::SelectHotkey).
    // Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x6ED760
    CNIFKeyOptionSlot();

    // 0x6ED930: factory create entry of the runtime-class record: MemCacheAlloc(0x358) + ctor; NULL
    // when the allocation fails.
    static CNIFKeyOptionSlot* CreateObject();
    // 0x6ED670: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFKeyOptionSlot* pObject);

    // 0x6ED7C0 (message-map handler): bind the key and the name labels, register with the option
    // window; hidden. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x6ED9E0 (stdcall in the original, this unused): pLabel shows the name of the virtual key
    // dwVirtualKey ("F1".."F12", "Tab", arrows, punctuation; another key its character, 0 a blank).
    void SetVirtualKeyLabel(CNIFWnd* pLabel, DWORD dwVirtualKey);
    // 0x6EE0C0 (CNIFOption): mark the row (and its entry) picked or not: the key label's frame.
    void SetSelected(DWORD bSelected);
    // 0x6EE130 (CNIFOption): show the entry again (a key was rebound).
    void RefreshKeyBinding();
    // 0x6EE1E0 (CNIFOption): show pEntry (NULL: hide the row).
    void SetBindingData(SKeyOptionEntry* pEntry);

private:
    enum { CONTROL_KEY = 211, CONTROL_NAME = 212 };

public:
    DWORD            m_bSelected;   // +0x348 (ctor 0)
    CNIFStatic*      m_pKey;        // +0x34C control 211
    CNIFStatic*      m_pName;       // +0x350 control 212
    SKeyOptionEntry* m_pEntry;      // +0x354 the shown entry (ctor NULL)

private:
    CNIFKeyOptionSlot(const CNIFKeyOptionSlot&);            // not defined
    CNIFKeyOptionSlot& operator=(const CNIFKeyOptionSlot&); // not defined
};

C_ASSERT(sizeof(CNIFKeyOptionSlot) == 0x358);
C_ASSERT(offsetof(CNIFKeyOptionSlot, m_bSelected) == 0x348);
C_ASSERT(offsetof(CNIFKeyOptionSlot, m_pEntry)    == 0x354);

// 0x00EEB018: the CNIFKeyOptionSlot runtime-class record (defined in CNIFKeyOptionSlot.cpp).
extern SGWndRuntimeClass g_CNIFKeyOptionSlotRuntimeClass;
