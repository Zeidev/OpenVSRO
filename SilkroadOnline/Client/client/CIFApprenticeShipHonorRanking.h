#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFApprenticeShipHonorSlot;
class CIFSpinButtonCtrl;

// CIFApprenticeShipHonorRanking (RTTI .?AVCIFApprenticeShipHonorRanking@@,
// IFApprenticeShipHonorRanking.cpp): the training camp honor ranking window (interface section
// "ApprenticeShipHonorRankWnd", resinfo\ifapprenticeshiphonorranking.txt): ten ranking rows
// (CIFApprenticeShipHonorSlot, controls 30 .. 39) paged by the page spin (control 4); the entries come
// from CCharacterDependentData's ranking list (m_listInvitations). sizeof 0x7E8 (the factory
// CreateObject 0x8075B0 allocates 2024 bytes). Runtime-class record 0xEEC968 (deleter 0x807400, factory
// 0x8075B0), base CIFMainFrame.
//
// Primary vtable 0xDD0894 (CIFMainFrame's 50 slots); overrides:
//   0 0x807460 GetClassMetadataAddress   1 0x8075A0 GetClassMetadataValue
//   2 0x807620 ~CIFApprenticeShipHonorRanking   3 0x807420 GetSharedDispatchMetadata
//  10 0x8079C0 OnCreate                 43 0x807490 CloseWindow
// Secondary (CTextBoard, 0xDD084C): the dtor thunk only.
// Message map 0xDD083C (parent 0xDD1ED0, entries 0xEC1B18, filled by 0xD73CC0), message 1 (click) by
// control: 4 -> OnPageChanged (0x807E20), 3 -> OnClickClose (0x8074B0).
class CIFApprenticeShipHonorRanking : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_CLOSE       = 3,
        CONTROL_PAGE        = 4,          // CIFSpinButtonCtrl
        CONTROL_ROW_FIRST   = 30,         // the rows 30 .. 39
        ROW_COUNT           = 10,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x807460): the CIFApprenticeShipHonorRanking runtime-class record (0xEEC968).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x8075A0): the record's +0x0C dword (0xEEC974, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x807470 (scalar deleting 0x807620 frees through MemCacheFree).
    virtual ~CIFApprenticeShipHonorRanking();
    // slot 3 (0x807420): the message map 0xDD083C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x8079C0): CIFMainFrame::OnCreate, the layout ("Create", "RankingListBtn",
    // "RankingSlotList"), the page spin and the ten rows. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x807490): the ranking list is emptied and the interface drops the window (no base
    // close). 0.
    virtual char CloseWindow();

public:
    // 0x807430
    CIFApprenticeShipHonorRanking();

    // 0x8075B0: factory create entry of the runtime-class record: MemCacheAlloc(0x7E8) + ctor; NULL
    // when the allocation fails.
    static CIFApprenticeShipHonorRanking* CreateObject();
    // 0x807400: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFApprenticeShipHonorRanking* pObject);

    // --- message-map handlers ---
    // 0x807E20 (control 4): the rows show the spin's page.
    void OnPageChanged();
    // 0x8074B0 (control 3): CloseWindow.
    char OnClickClose();

    // 0x807E30 (CGInterface::ToggleApprenticeShipHonorRankWnd): the page count follows the ranking list
    // (ten per page, at least one), the first page is shown.
    void RefreshRanking();
    // 0x807BE0: the rows show the entries of the spin's page; the rows past the list's end are cleared.
    void RefreshPage();

public:
    CIFApprenticeShipHonorSlot* m_apRows[ROW_COUNT];    // +0x7BC controls 30 .. 39
    CIFSpinButtonCtrl*          m_pPageSpin;            // +0x7E4 control 4

private:
    CIFApprenticeShipHonorRanking(const CIFApprenticeShipHonorRanking&);            // not defined
    CIFApprenticeShipHonorRanking& operator=(const CIFApprenticeShipHonorRanking&); // not defined
};

C_ASSERT(sizeof(CIFApprenticeShipHonorRanking) == 0x7E8);
C_ASSERT(offsetof(CIFApprenticeShipHonorRanking, m_apRows)    == 0x7BC);
C_ASSERT(offsetof(CIFApprenticeShipHonorRanking, m_pPageSpin) == 0x7E4);

// 0x00EEC968: the CIFApprenticeShipHonorRanking runtime-class record (defined in
// CIFApprenticeShipHonorRanking.cpp).
extern SGWndRuntimeClass g_CIFApprenticeShipHonorRankingRuntimeClass;
