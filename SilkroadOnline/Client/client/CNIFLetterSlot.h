#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SStoredEntry;
struct SGWndRuntimeClass;

// CNIFLetterSlot (RTTI .?AVCNIFLetterSlot@@, sriflib): one row of the mail box letter list (CNIFLetter,
// the row's parent): the letter's title (control 341) and its date (304), bold while unread. A left
// press selects the row's letter, a double click also opens it. sizeof 0x4F4 (the factory CreateObject
// 0x5BF660 allocates 1268 bytes). Runtime-class record 0xEE8850, base CNIFBarWnd.
//
// Primary vtable 0xD93A2C (CNIFBarWnd's layout); overrides:
//   0 0x5BED80 GetClassMetadataAddress   1 0x5BF650 GetClassMetadataValue   2 0x5BF730 ~CNIFLetterSlot
//   3 0x5BED40 GetSharedDispatchMetadata 17 0x5C2B10 DispatchInputTree
// Secondary (CNIFTextBoard): 0 0x5BF640 dtor thunk.
// Message map 0xD939D8 (base CNIFWnd's 0xE15F38, entries 0xEB3058): one handler, OnBindControls
// (0x5C4110).
class CNIFLetterSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5BED80): the CNIFLetterSlot runtime-class record (0xEE8850).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5BF650): the record's +0x0C dword (0xEE885C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5BED90 (scalar deleting 0x5BF730 frees through MemCacheFree).
    virtual ~CNIFLetterSlot();
    // slot 3 (0x5BED40): the CNIFLetterSlot message map (0xD939D8).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x5C2B10): on a row with a letter, a left press selects it in the letter list and a
    // double click also opens it. Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5BED50
    CNIFLetterSlot();

    // 0x5BF660: factory create entry of the runtime-class record: MemCacheAlloc(0x4F4) + ctor; NULL
    // when the allocation fails.
    static CNIFLetterSlot* CreateObject();
    // 0x5BEB50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFLetterSlot* pObject);

    // 0x5C4110 (message-map handler): bind the title and the date, register the row with the letter
    // list (CNIFLetter 0x5C3FC0). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5C13D0 (CNIFLetter 0x5C32B0): show pLetter (NULL: hide the title and the date): its title, its
    // date as "yy-mm-dd <forenoon/afternoon> hh:mm" (a 12-hour clock) and its read style.
    void SetLetter(SStoredEntry* pLetter);

private:
    enum { CONTROL_DATE = 304, CONTROL_TITLE = 341 };
    enum { READ_STATE_UNREAD = 0, READ_STATE_READ = 1 };

    // 0x5BEDB0: byReadState 0 adds, 1 clears the bold style of the title and the date in the normal
    // slot; both select state 0 and lay their text out again.
    void SetReadState(BYTE byReadState);

public:
    CNIFWnd*    m_pTitle;         // +0x4E4 control 341
    CNIFStatic* m_pDate;          // +0x4E8 control 304
    SStoredEntry* m_pLetter;      // +0x4EC the shown letter (ctor NULL; read inline by CNIFLetter, 0x5BEE90)
    BYTE        m_byRowNumber;    // +0x4F0 the letter's index in the stored letter list, 0xFF for an
                                  //        empty row (ctor 0xFF; set by CNIFLetter::RefreshLetterRows)
    BYTE        abyReserved4F1[3];

private:
    CNIFLetterSlot(const CNIFLetterSlot&);            // not defined
    CNIFLetterSlot& operator=(const CNIFLetterSlot&); // not defined
};

C_ASSERT(sizeof(CNIFLetterSlot) == 0x4F4);
C_ASSERT(offsetof(CNIFLetterSlot, m_pTitle)      == 0x4E4);
C_ASSERT(offsetof(CNIFLetterSlot, m_pDate)       == 0x4E8);
C_ASSERT(offsetof(CNIFLetterSlot, m_pLetter)     == 0x4EC);
C_ASSERT(offsetof(CNIFLetterSlot, m_byRowNumber) == 0x4F0);

// 0x00EE8850: the CNIFLetterSlot runtime-class record (defined in CNIFLetterSlot.cpp).
extern SGWndRuntimeClass g_CNIFLetterSlotRuntimeClass;
