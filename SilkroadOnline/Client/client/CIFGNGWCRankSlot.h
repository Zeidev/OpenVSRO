#pragma once

#include <stddef.h>               // offsetof
#include "CIFWnd.h"
#include "SGuildPositionRecord.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFGNGWCRankSlot (RTTI .?AVCIFGNGWCRankSlot@@, IFGNGWCRank.cpp): one row of the guild-war (GNGWC)
// rank list (layout resinfo\ifgngwcrankslot.txt): the rank (control 1), the character name (2), the
// score (3) and the highlight frame (10) of one SGuildPositionRecord. A click on the row selects the
// character as the target. sizeof 0x3A0 (the factory CreateObject 0x55C270 allocates 928 bytes).
// Runtime-class record 0xEE78F8 (registered at 0xD65A70, deleter 0x55C080), base CIFWnd.
//
// Primary vtable 0xD893E4 (CIFWnd's 49 slots); overrides:
//   0 0x55C1C0 GetClassMetadataAddress   1 0x55C1E0 GetClassMetadataValue
//   2 0x55C250 ~CIFGNGWCRankSlot         3 0x55C0A0 GetSharedDispatchMetadata
//   10 0x55C310 OnCreate                 30 0x55C0B0 StubReturnZero30 (select the character)
//
// SetRankEntry (0x55C3C0) is dead in the original: its only callers are CIFGNGWCRank::SetRankEntries
// (0x55B420) and an unreferenced code fragment (0x55A3F8), both without callers; it is not ported.
class CIFGNGWCRankSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_RANK      = 1,
        CONTROL_NAME      = 2,
        CONTROL_SCORE     = 3,
        CONTROL_HIGHLIGHT = 10,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x55C1C0): the CIFGNGWCRankSlot runtime-class record (0xEE78F8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55C1E0): the record's +0x0C dword (0xEE7904, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55C160 (scalar deleting 0x55C250 frees through MemCacheFree).
    virtual ~CIFGNGWCRankSlot();
    // slot 3 (0x55C0A0): the CIFGNGWCRankSlot message map (0xD89390, no entries of its own).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x55C310): the layout; the score right-aligned, the highlight hidden. AL=1. (No
    // CIFWnd::OnCreate call.)
    virtual char OnCreate(int nParam);
    // slot 30 (0x55C0B0): the row's character (looked up by name) becomes the selected target. 1.
    virtual int StubReturnZero30(int nFlags, int x, int y);

public:
    // 0x55C1F0
    CIFGNGWCRankSlot();

    // 0x55C270: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFGNGWCRankSlot* CreateObject();
    // 0x55C080: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGNGWCRankSlot* pObject);

    // 0x55C0E0: the highlight frame shown / hidden.
    void SetHighlighted(bool bHighlighted);
    // 0x55C0F0: the row's record, NULL while the row has no name.
    SGuildPositionRecord* GetCharacterData();

public:
    CIFStatic*           m_pRank;       // +0x36C control 1
    CIFWnd*              m_pName;       // +0x370 control 2
    CIFStatic*           m_pScore;      // +0x374 control 3
    CIFWnd*              m_pHighlight;  // +0x378 control 10
    SGuildPositionRecord m_record;      // +0x37C the shown rank entry (name, rank, score)

private:
    CIFGNGWCRankSlot(const CIFGNGWCRankSlot&);            // not defined
    CIFGNGWCRankSlot& operator=(const CIFGNGWCRankSlot&); // not defined
};

C_ASSERT(sizeof(CIFGNGWCRankSlot) == 0x3A0);
C_ASSERT(offsetof(CIFGNGWCRankSlot, m_pRank)      == 0x36C);
C_ASSERT(offsetof(CIFGNGWCRankSlot, m_pName)      == 0x370);
C_ASSERT(offsetof(CIFGNGWCRankSlot, m_pScore)     == 0x374);
C_ASSERT(offsetof(CIFGNGWCRankSlot, m_pHighlight) == 0x378);
C_ASSERT(offsetof(CIFGNGWCRankSlot, m_record)     == 0x37C);

// 0x00EE78F8: the CIFGNGWCRankSlot runtime-class record (defined in CIFGNGWCRankSlot.cpp).
extern SGWndRuntimeClass g_CIFGNGWCRankSlotRuntimeClass;
