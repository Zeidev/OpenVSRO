#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CNIFSlot.h"

class CNIFStatic;
struct SQuest;

// CNIFMiniQuestSlot (RTTI .?AVCNIFMiniQuestSlot@@, sriflib): one quest of the mini quest list
// (CNIFMiniQuestWnd, its parent): the title (control 57, "[party] / [guild]" prefixed), an open/close
// button (control 56) and, while open, one CNIFStatic per objective under the title ("[in progress]" /
// "[done]" prefixed, coloured). sizeof 0x374 (the factory CreateObject 0x5C80C0 allocates 884 bytes).
// Runtime-class record 0xEE8870 (registered at 0xD685A0), base CNIFSlot.
//
// Primary vtable 0xD93F64 (CNIFSlot's layout); overrides:
//   0 0x5C61D0 GetClassMetadataAddress   1 0x5C61F0 GetClassMetadataValue   2 0x5C63A0 ~CNIFMiniQuestSlot
//   3 0x5C4ED0 GetSharedDispatchMetadata
// Message map 0xD93F04: OnBindControls (0x5C8BF0), OnToggleQuestList (0x5C8C60).
class CNIFMiniQuestSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x5C61D0): the CNIFMiniQuestSlot runtime-class record (0xEE8870).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5C61F0): the record's +0x0C dword (0xEE887C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5C6170 (scalar deleting 0x5C63A0 frees through MemCacheFree).
    virtual ~CNIFMiniQuestSlot();
    // slot 3 (0x5C4ED0): the message map 0xD93F04.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5C7DF0
    CNIFMiniQuestSlot();

    // 0x5C80C0: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CNIFMiniQuestSlot* CreateObject();
    // 0x5C4E80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMiniQuestSlot* pObject);

    // 0x5C6EC0: remember whether the objective list is open and show the matching button picture.
    void SetQuestListOpenState(bool bOpen);
    // 0x5C81A0: delete the objective windows and hide the slot.
    void DestroyQuestEntryWnds();
    // 0x5C8320: show pQuest (NULL: hide the slot). While the list is open: the title, then one window per
    // objective under it; the slot grows to the expanded size and is shown.
    void ShowQuestEntryDetail(SQuest* pQuest);
    // 0x5C8C50 (inlined): show the slot's quest again.
    void RefreshQuestEntry()                 { ShowQuestEntryDetail(m_pQuest); }
    // The shown quest (NULL: none).
    SQuest* GetQuest() const                 { return m_pQuest; }

    // --- message-map handlers ---
    // 0x5C8BF0: the button (56), hide the slot, register it with the parent list, keep the size as the
    // collapsed size. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5C8C60: the button was clicked: close an open list (objectives hidden, collapsed size) or open a
    // closed one (objectives shown, expanded size); the parent lays its slots out again.
    int  OnToggleQuestList();

private:
    enum
    {
        CONTROL_TOGGLE_BUTTON = 56,
        CONTROL_TITLE         = 57,
        ENTRY_ID_FIRST        = 10,   // the objective windows: ids 10, 20, 30, ...
        ENTRY_ID_STEP         = 10,
        ENTRY_GAP             = 6,    // the objectives start 6 pixels under one title height
        EXPANDED_BOTTOM_GAP   = 10,
    };

    CNIFMiniQuestSlot(const CNIFMiniQuestSlot&);            // not defined
    CNIFMiniQuestSlot& operator=(const CNIFMiniQuestSlot&); // not defined

public:
    LVector<CNIFStatic*>::Type m_vecEntryWnds;   // +0x348 the objective windows
    CNIFWnd*  m_pToggleButton;                   // +0x358 control 56 (OnBindControls)
    SQuest*   m_pQuest;                          // +0x35C the shown quest (ctor NULL)
    BYTE      m_bListOpen;                       // +0x360 the objectives are shown (ctor 1)
    BYTE      m_pad361[3];
    SIZE      m_sizeCollapsed;                   // +0x364 the slot's size without objectives
    SIZE      m_sizeExpanded;                    // +0x36C ... with them (ShowQuestEntryDetail)
};

C_ASSERT(sizeof(CNIFMiniQuestSlot) == 0x374);
C_ASSERT(offsetof(CNIFMiniQuestSlot, m_vecEntryWnds)  == 0x348);
C_ASSERT(offsetof(CNIFMiniQuestSlot, m_pToggleButton) == 0x358);
C_ASSERT(offsetof(CNIFMiniQuestSlot, m_pQuest)        == 0x35C);
C_ASSERT(offsetof(CNIFMiniQuestSlot, m_bListOpen)     == 0x360);
C_ASSERT(offsetof(CNIFMiniQuestSlot, m_sizeCollapsed) == 0x364);
C_ASSERT(offsetof(CNIFMiniQuestSlot, m_sizeExpanded)  == 0x36C);

// 0x00EE8870: the CNIFMiniQuestSlot runtime-class record (defined in CNIFMiniQuestSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFMiniQuestSlotRuntimeClass;
