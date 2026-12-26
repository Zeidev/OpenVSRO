#pragma once

#include <stddef.h>               // offsetof
#include "CIFSlot.h"
#include "SMentorRegEntry.h"

struct SGWndRuntimeClass;

// CIFMentorMatchSlot (RTTI .?AVCIFMentorMatchSlot@@): one row of the mentor-match list
// (resinfo\ifmentormatchslot.txt): the registration number (control 10), the level (11), the race (12),
// the master's name (13), the text (14), the value +0x14 (15), the camp members (16), the honor icon (17)
// and level (18), and the selection bar (5). It keeps a copy of the registration it shows. sizeof 0x3CC
// (the factory CreateObject 0x773060 allocates 972 bytes). Runtime-class record 0xEEBF44 (registered at
// 0xD71000, deleter 0x772D30), base CIFSlot.
//
// Primary vtable 0xDB87D4 (CIFSlot's 49 slots); overrides:
//   0 0x772FA0 GetClassMetadataAddress   1 0x772FC0 GetClassMetadataValue   2 0x773040 ~CIFMentorMatchSlot
//  10 0x773840 OnCreate                 48 0x772D70 ShowTooltip
// Secondary (CTextBoard): only the dtor thunk 0x772FB0.
class CIFMentorMatchSlot : public CIFSlot
{
public:
    enum
    {
        CONTROL_SELECT_BAR = 5,
        CONTROL_NUMBER     = 10,
        CONTROL_LEVEL      = 11,
        CONTROL_RACE       = 12,
        CONTROL_MASTER     = 13,
        CONTROL_MESSAGE    = 14,
        CONTROL_VALUE14    = 15,
        CONTROL_MEMBERS    = 16,
        CONTROL_HONOR_ICON = 17,
        CONTROL_HONOR      = 18,
    };

    // --- CIFSlot slot overrides ---
    // slot 0 (0x772FA0): the CIFMentorMatchSlot runtime-class record (0xEEBF44).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x772FC0): the record's +0x0C dword (0xEEBF50, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x772F70 (scalar deleting 0x773040 frees through MemCacheFree).
    virtual ~CIFMentorMatchSlot();
    // slot 10 (0x773840): the layout, an empty unselected row, the tooltip style. AL=1.
    virtual char OnCreate(int nParam);
    // slot 48 (0x772D70): a filled row shows what the camp recruits in the helper bubble.
    virtual void ShowTooltip();

public:
    // 0x772FD0
    CIFMentorMatchSlot();

    // 0x773060: factory create entry of the runtime-class record: MemCacheAlloc(0x3CC) + ctor; NULL
    // when the allocation fails.
    static CIFMentorMatchSlot* CreateObject();
    // 0x772D30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMentorMatchSlot* pObject);

    // 0x772D60: the registration number shown (0: none).
    DWORD GetRegId() const { return m_entry.dwRegId; }
    // 0x772E60: the race text (0 Chinese, 1 European).
    void  SetRaceText(BYTE byRace);
    // 0x7730D0: a filled row is selected or not (the bar picture). 0 for an empty row.
    char  SetSelected(char bSelected);
    // 0x7731E0: the honor icon of level byHonorLevel.
    void  SetHonorIcon(BYTE byHonorLevel);
    // 0x773320: the row shows a copy of *pEntry (bOwn: the own registration, in another colour), or is
    // emptied for NULL.
    void  SetEntry(const SMentorRegEntry* pEntry, char bOwn);

public:
    SMentorRegEntry m_entry;        // +0x36C the registration shown
    BYTE            m_bValid;       // +0x3C8 the row shows a registration
    BYTE            m_bSelected;    // +0x3C9 SetSelected

private:
    CIFMentorMatchSlot(const CIFMentorMatchSlot&);            // not defined
    CIFMentorMatchSlot& operator=(const CIFMentorMatchSlot&); // not defined
};

C_ASSERT(sizeof(CIFMentorMatchSlot) == 0x3CC);
C_ASSERT(offsetof(CIFMentorMatchSlot, m_entry)     == 0x36C);
C_ASSERT(offsetof(CIFMentorMatchSlot, m_bValid)    == 0x3C8);
C_ASSERT(offsetof(CIFMentorMatchSlot, m_bSelected) == 0x3C9);

// 0x00EEBF44: the CIFMentorMatchSlot runtime-class record (defined in CIFMentorMatchSlot.cpp).
extern SGWndRuntimeClass g_CIFMentorMatchSlotRuntimeClass;
