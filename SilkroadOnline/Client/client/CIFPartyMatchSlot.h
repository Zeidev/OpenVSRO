#pragma once

#include <stddef.h>           // offsetof
#include "CIFSlot.h"
#include "CPartyRegData.h"    // SPartyRegEntry

struct SGWndRuntimeClass;

// CIFPartyMatchSlot (RTTI .?AVCIFPartyMatchSlot@@, IFPartyMatchSlot.cpp): one row of the party-match
// list (resinfo\ifpartymatchslot.txt): the registration number (control 10), the race (12), the
// master's name (13), the title (14), the purpose (15), the members (16), the level range (17), the
// party-mode icon (11) and the selection bar (5). It keeps a copy of the registration it shows.
// sizeof 0x3B8 (the factory CreateObject 0x740BC0 allocates 952 bytes). Runtime-class record 0xEEB94C
// (registered at 0xD6FE10, deleter 0x740710), base CIFSlot.
//
// Primary vtable 0xDB42D4 (CIFSlot's 49 slots); overrides:
//   0 0x740AE0 GetClassMetadataAddress   1 0x740B00 GetClassMetadataValue   2 0x740BA0 ~CIFPartyMatchSlot
//  10 0x741250 OnCreate                 48 0x740750 ShowTooltip
// Secondary (CTextBoard, 0xDB428C): only slot 0 0x740AF0 (dtor thunk).
class CIFPartyMatchSlot : public CIFSlot
{
public:
    enum
    {
        CONTROL_SELECT_BAR = 5,
        CONTROL_NUMBER     = 10,
        CONTROL_MODE_ICON  = 11,
        CONTROL_RACE       = 12,
        CONTROL_MASTER     = 13,
        CONTROL_TITLE      = 14,
        CONTROL_PURPOSE    = 15,
        CONTROL_MEMBERS    = 16,
        CONTROL_LEVELS     = 17,
    };

    // --- CIFSlot slot overrides ---
    // slot 0 (0x740AE0): the CIFPartyMatchSlot runtime-class record (0xEEB94C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x740B00): the record's +0x0C dword (0xEEB958, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x740AB0 (scalar deleting 0x740BA0 frees through MemCacheFree).
    virtual ~CIFPartyMatchSlot();
    // slot 10 (0x741250): the layout, an empty unselected row, the tooltip style. AL=1.
    virtual char OnCreate(int nParam);
    // slot 48 (0x740750): a filled row shows its experience / item modes in the helper bubble.
    virtual void ShowTooltip();

public:
    // 0x740B10
    CIFPartyMatchSlot();

    // 0x740BC0: factory create entry of the runtime-class record: MemCacheAlloc(0x3B8) + ctor; NULL
    // when the allocation fails.
    static CIFPartyMatchSlot* CreateObject();
    // 0x740710: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartyMatchSlot* pObject);

    // 0x740740: the registration number shown (0: none).
    DWORD GetRegId() const { return m_entry.dwRegId; }
    // 0x740870: the race text (0 Chinese, 1 European).
    void  SetRaceText(BYTE byRace);
    // 0x740910: the purpose text (0 hunting, 1 quest, 2 trader, 3 thief).
    void  SetPurposeText(BYTE byPurpose);
    // 0x740CA0: a filled row is selected or not (the bar picture). 0 for an empty row.
    char  SetSelected(char bSelected);
    // 0x740D30: the row shows a copy of *pEntry (bOwn: the own registration, in another colour), or is
    // emptied for NULL.
    void  SetEntry(const SPartyRegEntry* pEntry, char bOwn);

public:
    SPartyRegEntry  m_entry;        // +0x36C the registration shown
    BYTE            m_bValid;       // +0x3B4 the row shows a registration
    BYTE            m_bSelected;    // +0x3B5 SetSelected

private:
    CIFPartyMatchSlot(const CIFPartyMatchSlot&);            // not defined
    CIFPartyMatchSlot& operator=(const CIFPartyMatchSlot&); // not defined
};

C_ASSERT(sizeof(CIFPartyMatchSlot) == 0x3B8);
C_ASSERT(offsetof(CIFPartyMatchSlot, m_entry)     == 0x36C);
C_ASSERT(offsetof(CIFPartyMatchSlot, m_bValid)    == 0x3B4);
C_ASSERT(offsetof(CIFPartyMatchSlot, m_bSelected) == 0x3B5);

// 0x00EEB94C: the CIFPartyMatchSlot runtime-class record (defined in CIFPartyMatchSlot.cpp).
extern SGWndRuntimeClass g_CIFPartyMatchSlotRuntimeClass;
