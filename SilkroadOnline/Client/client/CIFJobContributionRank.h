#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFJobContributionRankSlot;
class CIFSpinButtonCtrl;

// CIFJobContributionRank (RTTI .?AVCIFJobContributionRank@@): the job guild contribution (trader:
// donation) ranking (interface window 65, CGInterface::ToggleJobContributionRankWnd; layout
// resinfo\ifjobcontributionrank.txt). Ten rank rows (controls 30..39) paged by the spin control 50 over
// CGInterface's text row list B of the job type; a member of that job sees his own contribution
// (controls 10..16), anyone else the notice 60. sizeof 0x7EC (the factory CreateObject 0x74BAB0
// allocates 2028 bytes). Runtime-class record 0xEEBA14 (registered at 0xD70310, deleter 0x74B960),
// base CIFMainFrame.
//
// Primary vtable 0xDB4F24 (CIFTileWnd's 50 slots); overrides:
//   0 0x74BA00 GetClassMetadataAddress   1 0x74BAA0 GetClassMetadataValue
//   2 0x74BB20 ~CIFJobContributionRank   3 0x74B980 GetSharedDispatchMetadata
//  10 0x74BC70 OnCreate                 43 0x74BA30 CloseWindow
// Secondary (CTextBoard, 0xDB4EDC): slot 0 0x74BA90 (dtor thunk).
// Message map 0xDB4ED0: OnPageChanged 0x74C0F0.
class CIFJobContributionRank : public CIFMainFrame
{
public:
    enum
    {
        ROW_COUNT               = 10,
        CONTROL_MY_TITLE        = 10,   // controls 10..16: the own contribution
        CONTROL_MY_FIRST        = 10,
        CONTROL_MY_POINTS_LABEL = 13,
        CONTROL_MY_ALIAS        = 14,
        CONTROL_MY_LEVEL        = 15,
        CONTROL_MY_POINTS       = 16,
        CONTROL_MY_LAST         = 16,
        CONTROL_RANK_TITLE      = 20,
        CONTROL_POINTS_HEADER   = 28,
        CONTROL_ROW_FIRST       = 30,   // CIFJobContributionRankSlot 30..39
        CONTROL_PAGE            = 50,   // CIFSpinButtonCtrl
        CONTROL_NOT_MEMBER      = 60,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x74BA00): the CIFJobContributionRank runtime-class record (0xEEBA14).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74BAA0): the record's +0x0C dword (0xEEBA20, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74BA10 (scalar deleting 0x74BB20 frees through MemCacheFree).
    virtual ~CIFJobContributionRank();
    // slot 3 (0x74B980): the message map 0xDB4ED0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x74BC70): CIFMainFrame::OnCreate, the layout, the page control and the rows. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x74BA30): the interface closes the window. 0.
    virtual char CloseWindow();

public:
    // 0x74B990
    CIFJobContributionRank();

    // 0x74BAB0: factory create entry of the runtime-class record: MemCacheAlloc(0x7EC) + ctor; NULL
    // when the allocation fails.
    static CIFJobContributionRank* CreateObject();
    // 0x74B960: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFJobContributionRank* pObject);

    // 0x74BE50: the rows of the page shown (empty rows cleared).
    void  RefreshRankPage();
    // 0x74C100: the ranking of job byJobType (1 trader, 2 / 3 hunter / thief): the captions, the own
    // contribution and the first page.
    void  SetJobType(BYTE byJobType);

    // --- message-map handler ---
    // 0x74C0F0: the page changed.
    void  OnPageChanged();

public:
    BYTE                        m_byJobType;            // +0x7BC the ranking shown
    BYTE                        m_ab7BD[3];             // +0x7BD
    CIFJobContributionRankSlot* m_apRows[ROW_COUNT];    // +0x7C0 controls 30..39
    CIFSpinButtonCtrl*          m_pPage;                // +0x7E8 control 50

private:
    CIFJobContributionRank(const CIFJobContributionRank&);            // not defined
    CIFJobContributionRank& operator=(const CIFJobContributionRank&); // not defined
};

C_ASSERT(sizeof(CIFJobContributionRank) == 0x7EC);
C_ASSERT(offsetof(CIFJobContributionRank, m_byJobType) == 0x7BC);
C_ASSERT(offsetof(CIFJobContributionRank, m_apRows)    == 0x7C0);
C_ASSERT(offsetof(CIFJobContributionRank, m_pPage)     == 0x7E8);

// 0x00EEBA14: the CIFJobContributionRank runtime-class record (defined in CIFJobContributionRank.cpp).
extern SGWndRuntimeClass g_CIFJobContributionRankRuntimeClass;
