#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LMap, LWString
#include "CNIFWnd.h"

class CNIFGoldSlot;
class CNIFScrollBar;
struct SQuestRewardParams;

// CNIFQuestReward_GoldWnd (RTTI .?AVCNIFQuestReward_GoldWnd@@, sriflib): the value part of the quest
// reward window (control 121 of CNIFQuestReward): one CNIFGoldSlot row per non-zero value (experience,
// gold, skill experience, skill points, AP), paged by the scroll bar (40). sizeof 0x374 (the factory
// CreateObject 0x605960 allocates 884 bytes). Runtime-class record 0xEE9218 (registered at 0xD69940),
// base CNIFWnd.
//
// Primary vtable 0xD97C14 (CNIFWnd's layout); overrides:
//   0 0x605850 GetClassMetadataAddress   1 0x605870 GetClassMetadataValue   2 0x605940 ~CNIFQuestReward_GoldWnd
//   3 0x602430 GetSharedDispatchMetadata 36 0x605200 OnMouseWheel
// Secondary (CNIFTextBoard): only the destructor thunk (0x605860).
// Message map 0xD979A0, stored by the dynamic initializer 0xD69950: OnCreate (0x602CD0),
// OnScrollChanged (0x6051E0).
class CNIFQuestReward_GoldWnd : public CNIFWnd
{
public:
    // One value row: its caption and amount (the value map's mapped type, 0x28 bytes).
    struct SReward
    {
        LWString strName;     // +0x00 the caption (UIIT_STT_QUESTREWARD_*)
        __int64  n64Amount;   // +0x20
    };

    // --- CNIFWnd slot overrides ---
    // slot 0 (0x605850): the CNIFQuestReward_GoldWnd runtime-class record (0xEE9218).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x605870): the record's +0x0C dword (0xEE9224, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x605760 (scalar deleting 0x605940 frees through MemCacheFree).
    virtual ~CNIFQuestReward_GoldWnd();
    // slot 3 (0x602430): the message map 0xD979A0.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x605200): the wheel scrolls one step and the rows are shown again (handled 1); 0
    // without a scroll bar.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x605880
    CNIFQuestReward_GoldWnd();

    // 0x605960: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CNIFQuestReward_GoldWnd* CreateObject();
    // 0x6023F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFQuestReward_GoldWnd* pObject);

    // 0x605510 (CNIFGoldSlot::OnBindControls): take pSlot as one of the rows (the row vector is
    // rebuilt from the row list).
    void RegisterSlot(CNIFGoldSlot* pSlot);
    // 0x605250 (CNIFQuestReward::SetQuestRewards): a value entry per non-zero value of *pValues (keys
    // 0, 1, ... in the order exp, gold, skill exp, skill points, AP), then the range and the rows.
    void AddRewardValues(SQuestRewardParams* pValues);
    // 0x6029D0: the scroll range: the values past the rows.
    void UpdateScrollRange();
    // 0x604DB0: the scroll bar shows when the values do not fit; every row emptied, then filled from the
    // value 2 * position on.
    void RefreshRewardPage();

    // --- message-map handlers ---
    // 0x602CD0: the scroll bar (40), hidden; the range. 0.
    int  OnCreate(const int* pInfo, const void* pArgument);
    // 0x6051E0: the rows follow the scroll bar.
    void OnScrollChanged(int nUnused1, int nUnused2);

private:
    enum
    {
        CONTROL_SCROLL_BAR = 40,
        VALUE_KIND_COUNT   = 5,
    };

    CNIFQuestReward_GoldWnd(const CNIFQuestReward_GoldWnd&);            // not defined
    CNIFQuestReward_GoldWnd& operator=(const CNIFQuestReward_GoldWnd&); // not defined

public:
    LVector<CNIFGoldSlot*>::Type m_vecSlots;     // +0x348 the rows, last registered first
    LMap<int, SReward>::Type     m_mapRewards;   // +0x358 the values by entry key (72-byte nodes)
    LList<CNIFGoldSlot*>::Type   m_listSlots;    // +0x364 the registered rows
    CNIFScrollBar*               m_pScrollBar;   // +0x370 control 40 (ctor NULL)
};

C_ASSERT(sizeof(CNIFQuestReward_GoldWnd::SReward) == 0x28);
C_ASSERT(sizeof(CNIFQuestReward_GoldWnd) == 0x374);
C_ASSERT(offsetof(CNIFQuestReward_GoldWnd, m_vecSlots)   == 0x348);
C_ASSERT(offsetof(CNIFQuestReward_GoldWnd, m_mapRewards) == 0x358);
C_ASSERT(offsetof(CNIFQuestReward_GoldWnd, m_listSlots)  == 0x364);
C_ASSERT(offsetof(CNIFQuestReward_GoldWnd, m_pScrollBar) == 0x370);

// 0x00EE9218: the CNIFQuestReward_GoldWnd runtime-class record (defined in CNIFQuestReward_GoldWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFQuestReward_GoldWndRuntimeClass;
