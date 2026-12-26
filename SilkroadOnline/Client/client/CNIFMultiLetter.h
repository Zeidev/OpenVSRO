#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LWString
#include "CNIFWnd.h"

class CNIFScrollBar;
class CNIFMultiLetterSlot;

// SMultiLetterRecipient: one recipient of the multi-letter list (8 bytes): the guild member id
// (list kind 0) or the alliance guild id (list kind 1) and its check state.
struct SMultiLetterRecipient
{
    DWORD dwId;           // +0x00
    BYTE  bSelected;      // +0x04
    BYTE  abyReserved05[3];
};
C_ASSERT(sizeof(SMultiLetterRecipient) == 8);

// CNIFMultiLetter (RTTI .?AVCNIFMultiLetter@@, sriflib): the recipient picker of the letter window:
// a page of CNIFMultiLetterSlot rows over the local guild's members (kind 0) or its alliance guilds
// (kind 1), each with a check box, a "select all" toggle and a scroll bar (117). Own members
// +0x348..+0x393, sizeof 0x394 (factory CreateObject 0x5CBDA0 allocates 916 bytes). Runtime-class
// record 0xEE88B0 (registered at 0xD686B0), base CNIFWnd.
//
// Primary vtable 0xD943BC (CNIFWnd's layout); overrides:
//   0 0x5CB340 GetClassMetadataAddress   1 0x5CB360 GetClassMetadataValue   2 0x5CB940 ~CNIFMultiLetter
//   3 0x5C9070 GetSharedDispatchMetadata 36 0x5CB5D0 OnMouseWheel
// Secondary (CNIFTextBoard, 0xD94374): only slot 0 0x5CB350 (dtor thunk).
// Message map 0xD94244 (base CNIFWnd's 0xE15F38, entries 0xEB3260), stored by the dynamic
// initializer 0xD686C0: OnBindControls (0x5C9080), OnScrollChanged (0x5CB5B0), ToggleSelectAll
// (0x5CB620).
class CNIFMultiLetter : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5CB340): the CNIFMultiLetter runtime-class record (0xEE88B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5CB360): the record's +0x0C dword (0xEE88BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5CB280 (scalar deleting 0x5CB940 frees through MemCacheFree).
    virtual ~CNIFMultiLetter();
    // slot 3 (0x5C9070): the message map 0xD94244.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x5CB5D0): the wheel scrolls the list by one step and refreshes the rows; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5CBB50
    CNIFMultiLetter();

    // 0x5CBDA0: factory create entry of the runtime-class record: MemCacheAlloc(0x394) + ctor; NULL
    // when the allocation fails.
    static CNIFMultiLetter* CreateObject();
    // 0x5C9030: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMultiLetter* pObject);

    // 0x5CB540: set the check state of the recipient dwId (the first one with that id).
    void SetRecipientSelected(DWORD dwId, unsigned char bSelected);
    // 0x5CBF10: take pSlot as one of the rows (the row vector is rebuilt from the row list).
    void RegisterSlot(CNIFMultiLetterSlot* pSlot);
    // 0x5CC1E0: show the guild members (LIST_GUILD_MEMBERS) or the alliance guilds
    // (LIST_ALLIANCE_GUILDS), all unchecked; set the caption (control 71) and the scroll range.
    void SetListMode(BYTE byListKind);
    // 0x5CC0A0: the names of the checked recipients into m_vecSelectedNames and return it.
    // byNameKind 1: the guild member names; 2: the alliance guild masters' names.
    LVector<LWString>::Type* CollectSelectedNames(BYTE byNameKind);
    // 0x5CC1A0: CollectSelectedNames, then their count.
    int  CountSelectedNames(BYTE byNameKind);

    // --- message-map handlers ---
    // 0x5C9080: bind the scroll bar, place the window at the parent's position + (17, 32), hide; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5CB5B0: the scroll position changed: refresh the rows.
    void OnScrollChanged(const int* pInfo, const void* pArgument);
    // 0x5CB620: flip "select all", apply it to every recipient, refresh the rows.
    void ToggleSelectAll();

    enum { LIST_GUILD_MEMBERS = 0, LIST_ALLIANCE_GUILDS = 1 };
    enum { NAMES_GUILD_MEMBERS = 1, NAMES_ALLIANCE_MASTERS = 2 };

private:
    enum
    {
        CONTROL_SCROLL_BAR = 117,
        CONTROL_CAPTION    = 71
    };

    // 0x5CB370: fill the rows from the recipients, starting at the scroll position.
    void RefreshVisibleSlots();

public:
    BYTE                                     m_byListKind;        // +0x348 (ctor 0)
    BYTE                                     abyReserved349[7];
    BYTE                                     m_bSelectAll;        // +0x350 (ctor 0)
    BYTE                                     abyReserved351[3];
    CNIFScrollBar*                           m_pScrollBar;        // +0x354 control 117
    LList<CNIFMultiLetterSlot*>::Type        m_listSlots;         // +0x358 the registered rows
    LVector<CNIFMultiLetterSlot*>::Type      m_vecSlots;          // +0x364 the rows, last registered first
    LVector<SMultiLetterRecipient>::Type     m_vecRecipients;     // +0x374
    LVector<LWString>::Type                  m_vecSelectedNames;  // +0x384 CollectSelectedNames' result

private:
    CNIFMultiLetter(const CNIFMultiLetter&);            // not defined
    CNIFMultiLetter& operator=(const CNIFMultiLetter&); // not defined
};

C_ASSERT(sizeof(CNIFMultiLetter) == 0x394);
C_ASSERT(offsetof(CNIFMultiLetter, m_byListKind)       == 0x348);
C_ASSERT(offsetof(CNIFMultiLetter, m_bSelectAll)       == 0x350);
C_ASSERT(offsetof(CNIFMultiLetter, m_pScrollBar)       == 0x354);
C_ASSERT(offsetof(CNIFMultiLetter, m_listSlots)        == 0x358);
C_ASSERT(offsetof(CNIFMultiLetter, m_vecSlots)         == 0x364);
C_ASSERT(offsetof(CNIFMultiLetter, m_vecRecipients)    == 0x374);
C_ASSERT(offsetof(CNIFMultiLetter, m_vecSelectedNames) == 0x384);

// 0x00EE88B0: the CNIFMultiLetter runtime-class record (defined in CNIFMultiLetter.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFMultiLetterRuntimeClass;
