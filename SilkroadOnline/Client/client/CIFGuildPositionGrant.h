#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

class CIFCheckBox;

// CIFGuildPositionGrant (RTTI .?AVCIFGuildPositionGrant@@): the window a guild master grants a member
// a fortress war position in (layout resinfo\ifguildpositiongrant.txt, opened from the guild window):
// six check boxes (706 .. 711: sub-commander, battle, production, training manager, engineer, no
// position), their labels "name (free places)" (712 .. 716, with the position as tooltip) and the "no
// position" label (717). Without a fortress the three manager positions are disabled and shown red.
// The choice is sent as request 0x70FF. sizeof 0x7DC (registration call 0xD6EDB0, factory 0x70C210,
// deleter 0x70BFE0). Runtime-class record 0xEEB3A8, base CIFMainFrame.
//
// Primary vtable 0xDB0824 (CIFMainFrame's 50 slots); overrides:
//   0 0x70C040 GetClassMetadataAddress   1 0x70C200 GetClassMetadataValue   2 0x70C280 ~CIFGuildPositionGrant
//   3 0x70C000 GetSharedDispatchMetadata 10 0x70C2A0 OnCreate   43 0x70C180 CloseWindow
// Secondary (CTextBoard) 0xDB07DC: only the dtor thunk. Message map 0xDB07D0 (handlers stored by
// 0xD6EDC0): OnPositionSelected 0x70C070 (the six check boxes), SubmitPositionGrant 0x70C190, OnCancel
// 0x70C1D0.
class CIFGuildPositionGrant : public CIFMainFrame
{
public:
    enum
    {
        POSITION_COUNT          = 6,
        CONTROL_CHECK_FIRST     = 706,
        CONTROL_LABEL_FIRST     = 712,
        CONTROL_NO_POSITION     = 717,
        NO_POSITION_CHOSEN      = -1,
    };

    // m_nPosition: the position bits of the guild member record.
    enum
    {
        POSITION_NONE           = 0,
        POSITION_SUBCOMMANDER   = 2,
        POSITION_BATTLE         = 4,
        POSITION_PRODUCTION     = 8,
        POSITION_TRAINING       = 16,
        POSITION_ENGINEER       = 32,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x70C040): the CIFGuildPositionGrant runtime-class record (0xEEB3A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x70C200): the record's +0x0C dword (0xEEB3B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x70C050 (scalar deleting 0x70C280 frees through MemCacheFree).
    virtual ~CIFGuildPositionGrant();
    // slot 3 (0x70C000): the CIFGuildPositionGrant message map (0xDB07D0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x70C2A0): CIFMainFrame's, the layout, the unticked boxes and their labels with the free
    // places. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x70C180): the window deletes itself. AL=1.
    virtual char CloseWindow();

public:
    // 0x70C010
    CIFGuildPositionGrant();

    // 0x70C210: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFGuildPositionGrant* CreateObject();
    // 0x70BFE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildPositionGrant* pObject);

    // 0x70C1E0 (inlined): the member the position is granted to.
    void SetMemberId(DWORD dwMemberId)   { m_dwMemberId = dwMemberId; }

    // --- message-map handlers ---
    // 0x70C070: the clicked box is the only one ticked; its position is chosen.
    void OnPositionSelected();
    // 0x70C190: a chosen position for a member goes to the server (0x70FF); the window closes.
    void SubmitPositionGrant();
    // 0x70C1D0: CloseWindow (slot 43).
    void OnCancel();

public:
    CIFCheckBox*    m_apChecks[POSITION_COUNT];    // +0x7BC controls 706 .. 711
    DWORD           m_dwMemberId;                  // +0x7D4 (ctor 0)
    int             m_nPosition;                   // +0x7D8 POSITION_* (ctor NO_POSITION_CHOSEN)

private:
    CIFGuildPositionGrant(const CIFGuildPositionGrant&);            // not defined
    CIFGuildPositionGrant& operator=(const CIFGuildPositionGrant&); // not defined
};

C_ASSERT(sizeof(CIFGuildPositionGrant) == 0x7DC);
C_ASSERT(offsetof(CIFGuildPositionGrant, m_apChecks) == 0x7BC);
C_ASSERT(offsetof(CIFGuildPositionGrant, m_dwMemberId) == 0x7D4);
C_ASSERT(offsetof(CIFGuildPositionGrant, m_nPosition) == 0x7D8);

// 0x00EEB3A8: the CIFGuildPositionGrant runtime-class record (defined in CIFGuildPositionGrant.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGuildPositionGrantRuntimeClass;
