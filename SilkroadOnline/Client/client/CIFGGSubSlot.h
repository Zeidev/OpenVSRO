#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGameGuideRecord;
struct SGWndRuntimeClass;

// CIFGGSubSlot (RTTI .?AVCIFGGSubSlot@@): an entry row of the game guide menu (CIFGGMenu): the title
// of a gameguidedata.txt row (label, control 2) and a lamp (control 3) lit while it is the selected
// entry. Event entries (parent 50000) sit further left. A click selects it and reports message 0x806D
// to the menu.
// sizeof 0x3A0 (the factory CreateObject 0x768E50 allocates 928 bytes). Runtime-class record
// 0xEEBF00 (registered at 0xD70E40, deleter 0x768C90), base CIFWnd.
//
// Primary vtable 0xDB831C (CIFWnd's 49 slots); overrides:
//   0 0x768DC0 GetClassMetadataAddress   1 0x768DE0 GetClassMetadataValue   2 0x768EC0 ~CIFGGSubSlot
//  10 0x768F20 OnCreate                 30 0x768D70 StubReturnZero30 (left button down)
// No message map of its own (slot 3 is CIFWnd's).
class CIFGGSubSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_TITLE      = 2,
        CONTROL_LAMP       = 3,
        MSG_ENTRY_SELECTED = 0x2806D,   // (2 << 16 | 0x806D): to the menu (OnSubSlotClicked)
        EVENT_PARENT_ID    = 50000,     // the parent id of the event entries
        QUEST_GUIDE_FIRST  = 100000,    // ids from here are quest guide entries
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x768DC0): the CIFGGSubSlot runtime-class record (0xEEBF00).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x768DE0): the record's +0x0C dword (0xEEBF0C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x768DF0 (scalar deleting 0x768EC0 frees through MemCacheFree).
    virtual ~CIFGGSubSlot();
    // slot 10 (0x768F20): the "Create" controls of "resinfo\ifggsubslot.txt"; the lamp hidden with
    // its picture; not selected. AL=1.
    virtual char OnCreate(int nParam);
    // slot 30 (0x768D70): left button down: selected. Handled (1).
    virtual int StubReturnZero30(int nFlags, int x, int y);

public:
    // 0x768D80
    CIFGGSubSlot();

    // 0x768E50: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFGGSubSlot* CreateObject();
    // 0x768C90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGGSubSlot* pObject);

    // 0x768CF0: selected (MSG_ENTRY_SELECTED reported, the lamp shown) or not (the lamp hidden).
    void SetSelected(BYTE bSelected);
    // 0x768FE0: the entry of game guide dwGuideId in dwColor: its record and parent, its picture and
    // layout (event entries further left and wider), its title (quest guide entries truncated to 90
    // px, the full title kept as the description).
    void SetGuideData(DWORD dwGuideId, DWORD dwColor);
    // 0x768EE0: a copy of the description (quest guide entries' full title).
    LWString GetDescription() const;

    // 0x768CB0 / 0x768CC0
    DWORD GetParentGuideId() const { return m_dwParentId; }
    DWORD SetParentGuideId(DWORD dwParentId) { m_dwParentId = dwParentId; return dwParentId; }
    // 0x768CD0
    DWORD GetGuideId() const { return m_dwGuideId; }
    // 0x768CE0: the lamp shown (without selecting).
    void ShowIndicator() { m_pLamp->SetVisible(1); }

public:
    CIFWnd*             m_pLamp;          // +0x36C control 3
    CIFWnd*             m_pTitle;         // +0x370 control 2
    DWORD               m_dwGuideId;      // +0x374 (= its control id)
    DWORD               m_dwParentId;     // +0x378 the record's column 5 (a heading id, or 50000)
    SGameGuideRecord*   m_pRecord;        // +0x37C
    BYTE                m_bSelected;      // +0x380
    BYTE                m_pad381[3];      // +0x381
    LWString            m_strDescription; // +0x384

private:
    CIFGGSubSlot(const CIFGGSubSlot&);            // not defined
    CIFGGSubSlot& operator=(const CIFGGSubSlot&); // not defined
};

C_ASSERT(offsetof(CIFGGSubSlot, m_pLamp)          == 0x36C);
C_ASSERT(offsetof(CIFGGSubSlot, m_pTitle)         == 0x370);
C_ASSERT(offsetof(CIFGGSubSlot, m_dwGuideId)      == 0x374);
C_ASSERT(offsetof(CIFGGSubSlot, m_dwParentId)     == 0x378);
C_ASSERT(offsetof(CIFGGSubSlot, m_pRecord)        == 0x37C);
C_ASSERT(offsetof(CIFGGSubSlot, m_bSelected)      == 0x380);
C_ASSERT(offsetof(CIFGGSubSlot, m_strDescription) == 0x384);
C_ASSERT(sizeof(CIFGGSubSlot) == 0x3A0);

// 0x00EEBF00: the CIFGGSubSlot runtime-class record (defined in CIFGGSubSlot.cpp).
extern SGWndRuntimeClass g_CIFGGSubSlotRuntimeClass;
