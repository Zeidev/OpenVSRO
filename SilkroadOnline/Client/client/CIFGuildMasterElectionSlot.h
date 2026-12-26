#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LWString
#include "CIFCheckBox.h"

class CIFStatic;

struct SGWndRuntimeClass;

// CIFGuildMasterElectionSlot (RTTI .?AVCIFGuildMasterElectionSlot@@; layout
// resinfo\ifguildmasterelectionslot.txt): one candidate row of the guild master election window: a
// check box (control 10, com_checkbutton02_on mark), the candidate's name (11) and vote count (12).
// Clicking the box reports the row to the election window. sizeof 0x380 (the factory CreateObject
// 0x709810 allocates 896 bytes). Runtime-class record 0xEEB2E8 (registered at 0xD6EA10, deleter
// 0x7096F0), base CIFWnd.
//
// Primary vtable 0xDAFF04 (CIFWnd's 49 slots); overrides:
//   0 0x709760 GetClassMetadataAddress   1 0x709800 GetClassMetadataValue   2 0x709880 ~CIFGuildMasterElectionSlot
//   3 0x709710 GetSharedDispatchMetadata 10 0x709990 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x7097F0).
// Message map 0xDAFEB0 (entries 0xEBB108, dynamic initializer 0xD6EA20): control 10 -> OnSelectionClick
// (0x7098A0).
class CIFGuildMasterElectionSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x709760): the CIFGuildMasterElectionSlot runtime-class record (0xEEB2E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x709800): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x709770 (scalar deleting 0x709880 frees through MemCacheFree).
    virtual ~CIFGuildMasterElectionSlot();
    // slot 3 (0x709710): the message map 0xDAFEB0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x709990): the layout, the three controls and the check mark picture; no candidate. (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x709720
    CIFGuildMasterElectionSlot();

    // 0x709810: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFGuildMasterElectionSlot* CreateObject();
    // 0x7096F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildMasterElectionSlot* pObject);

    enum
    {
        CONTROL_CHECK_BOX   = 10,
        CONTROL_NAME        = 11,
        CONTROL_VOTES       = 12,
    };

    // 0x7098D0 (CIFGuildMasterElection::CreateCandidateSlot): the candidate dwCandidateId, its name and
    // vote count; the box cleared.
    void SetCandidateData(DWORD dwCandidateId, LWString strName, BYTE byVotes);
    // 0x7097C0 (CIFGuildMasterElection::RefreshListItems): the vote count shown.
    void SetVoteCount(int nVotes);
    // 0x709790 (inlined): the box is checked.
    BYTE IsChecked() { return m_pCheckBox->IsChecked(); }
    // 0x7097A0 (inlined): the box (un)checked.
    void SetChecked(BYTE bChecked) { m_pCheckBox->SetChecked(bChecked); }

    // --- message-map handlers ---
    // 0x7098A0 (control 10): the click bubbles up from this row (the election window's control 301
    // handler).
    void OnSelectionClick();

public:
    DWORD           m_dwCandidateId;    // +0x36C (ctor 0)
    int             m_nVotes;           // +0x370 SetCandidateData
    CIFCheckBox*    m_pCheckBox;        // +0x374 control 10 (ctor NULL)
    CIFWnd*         m_pName;            // +0x378 control 11 (ctor NULL)
    CIFStatic*      m_pVotes;           // +0x37C control 12 (ctor NULL)

private:
    CIFGuildMasterElectionSlot(const CIFGuildMasterElectionSlot&);            // not defined
    CIFGuildMasterElectionSlot& operator=(const CIFGuildMasterElectionSlot&); // not defined
};

C_ASSERT(sizeof(CIFGuildMasterElectionSlot) == 0x380);
C_ASSERT(offsetof(CIFGuildMasterElectionSlot, m_dwCandidateId) == 0x36C);
C_ASSERT(offsetof(CIFGuildMasterElectionSlot, m_pCheckBox)     == 0x374);
C_ASSERT(offsetof(CIFGuildMasterElectionSlot, m_pVotes)        == 0x37C);

// 0xEEB2E8: the CIFGuildMasterElectionSlot runtime-class record (defined in CIFGuildMasterElectionSlot.cpp).
extern SGWndRuntimeClass g_CIFGuildMasterElectionSlotRuntimeClass;
