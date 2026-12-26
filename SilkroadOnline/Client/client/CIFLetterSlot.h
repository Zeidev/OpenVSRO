#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFSlot.h"

class CIFStatic;
struct SGWndRuntimeClass;

// CIFLetterSlot (RTTI .?AVCIFLetterSlot@@): one row of the letter (mail) list: the sender's kindred
// icon (control 9), the title (control 10) and the received date-time (control 11) of the layout
// resinfo\ifletterslot.txt (section "Create"); an unread letter draws its texts in style bit 2.
// Selection switches the row picture (interface\guild\gil_bar02_select / _deselect). sizeof 0x378 (the
// factory CreateObject 0x711C00 allocates 888 bytes). Runtime-class record 0xEEB468 (registered at
// 0xD6F0D0, deleter 0x711AD0), base CIFSlot.
//
// Primary vtable 0xDB121C (CIFSlot's 49 slots); overrides:
//   0 0x711B20 GetClassMetadataAddress   1 0x711BF0 GetClassMetadataValue   2 0x711C70 ~CIFLetterSlot
//  10 0x711C90 OnCreate
// Secondary (CTextBoard, 0xDB11D4): only slot 0 0x711BE0 (dtor thunk).
class CIFLetterSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x711B20): the CIFLetterSlot runtime-class record (0xEEB468).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x711BF0): the record's +0x0C dword (0xEEB474, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x711B30 (scalar deleting 0x711C70 frees through MemCacheFree).
    virtual ~CIFLetterSlot();
    // slot 10 (0x711C90): the layout's children; the icon hidden, no letter. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x711AF0
    CIFLetterSlot();

    // 0x711C00: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFLetterSlot* CreateObject();
    // 0x711AD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFLetterSlot* pObject);

    // 0x711D20: show a letter: the read style of byReadState, the kindred icon of the sender's
    // character dwSenderRefObjId (none when unknown), the title and the packed time dwPackedTime as
    // "yy-mm-dd <forenoon/afternoon> hh:mm" (bits 0..5 year, 6..9 month, 10..14 day, 15..19 hour,
    // 20..25 minute; a 12-hour clock).
    void SetLetter(LWString strTitle, DWORD dwSenderRefObjId, DWORD dwPackedTime, BYTE byReadState);
    // 0x711FC0: the row picture of the selected / normal state.
    void SetSelected(bool bSelected);

    enum { CONTROL_ICON = 9, CONTROL_TITLE = 10, CONTROL_DATE = 11 };
    enum { READ_STATE_UNREAD = 0, READ_STATE_READ = 1 };

protected:
    // 0x711B50: byReadState 0 adds, 1 clears the style bit 2 of the title and date texts; both are
    // laid out again (state 0).
    void ApplyReadStyle(BYTE byReadState);

public:
    BYTE       m_bLetterSet;   // +0x36C a letter is shown (SetLetter)
    BYTE       pad36D[3];      // +0x36D
    CIFStatic* m_pTitle;       // +0x370 control 10
    CIFStatic* m_pDate;        // +0x374 control 11

private:
    CIFLetterSlot(const CIFLetterSlot&);            // not defined
    CIFLetterSlot& operator=(const CIFLetterSlot&); // not defined
};

C_ASSERT(sizeof(CIFLetterSlot) == 0x378);
C_ASSERT(offsetof(CIFLetterSlot, m_bLetterSet) == 0x36C);
C_ASSERT(offsetof(CIFLetterSlot, m_pTitle)     == 0x370);
C_ASSERT(offsetof(CIFLetterSlot, m_pDate)      == 0x374);

// 0x00EEB468: the CIFLetterSlot runtime-class record (defined in CIFLetterSlot.cpp).
extern SGWndRuntimeClass g_CIFLetterSlotRuntimeClass;
