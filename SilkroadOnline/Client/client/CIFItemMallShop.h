#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString, LVector, LMap, LList
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFPageManager;
class CIFSelectableArea;
class CMallItemData;

// CIFItemMallShop (RTTI .?AVCIFItemMallShop@@, IFItemMallShop.cpp): the base of the old item mall's
// shop pages (CIFItemMallMain / Premium / Alchemy / Avata / Consumption / Pet / HotStore / Zzim /
// MallEventPopup / SilkBuyList / SilkRecieveList; layout resinfo\ifitemmallshop.txt): the tab buttons
// (CIFSelectableArea, ids 201 + n, 62 pixels apart) of the shop's first tab group, per tab the goods
// records (CMallItemData) by slot and the page state (6 goods per page), and the optional wish-list
// button, description, page manager and silk inquiry controls its pages create. sizeof 0x428 (the
// factory CreateObject 0x7CE380 allocates 1064 bytes). Runtime-class record 0xEEC468 (registered at
// 0xD72540, deleter 0x7CBD00), base CIFWnd.
//
// Primary vtable 0xDCAA4C (CIFWnd's 49 slots + 6 new); overrides:
//   0 0x7CE1B0 GetClassMetadataAddress   1 0x7CE1D0 GetClassMetadataValue   2 0x7CE360 ~CIFItemMallShop
//   3 0x7CBD20 GetSharedDispatchMetadata 4 0x7CBD30 ReturnMinusOneForArgument (the tab ids)
//  10 0x7CC790 OnCreate                 12 0x7CBD70 UpdateChildrenAndOrder (CIFWnd's)
//  new: 49 0x7CD040 HasShopItems  50 0x7CCE20 SelectTab  51 0x7CCEE0 ResetPages  52 0x7CCF40 UpdatePageCount
//       53 0x7CCF80 SetCurrentPage  54 0x7CB0C0 RefreshPage (empty)
// Secondary (CTextBoard) 0xDCAA04: only slot 0 0x7CE1C0 (dtor thunk).
// Message map 0xDCA968 (shared by the pages): the tab buttons SelectTabByFocus 0x7CBE00, the page
// manager OnPageChanged 0x7CBD80.
class CIFItemMallShop : public CIFWnd
{
public:
    // One tab's page state (m_vecPages).
    struct SPageState
    {
        int nCurrentPage;       // +0x00 SetCurrentPage / ResetPages
        int nPageCount;         // +0x04 LoadShopItems: ceil(goods / 6)
    };

    // One silk history line of m_aHistoryEntries / m_list3FC (CIFSilkRecieveList's rows show them).
    struct SSilkHistoryEntry
    {
        DWORD dwNumber;         // +0x00 the line number (CIFSilkRecieveListSlot::SetRow)
        DWORD dwSilk;           // +0x04 the silk amount (summed into the total)
        DWORD dwPackedTime;     // +0x08 the packed date
    };

    typedef LMap<int, CMallItemData*>::Type   SlotItemMap;      // slot -> goods record (owned)
    typedef LMap<int, SlotItemMap>::Type      ShopItemMap;      // tab -> its goods

    enum
    {
        CONTROL_SILK_INQUIRY_BUTTON  = 28,
        CONTROL_SILK_INQUIRY_CONTENT = 36,
        CONTROL_DESCRIPTION          = 41,
        CONTROL_WISH_LIST_BUTTON     = 42,
        CONTROL_PAGE_MANAGER         = 74,
        CONTROL_TAB_FIRST            = 201,

        GOODS_PER_PAGE               = 6,
        NO_TAB                       = 0xFF,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7CE1B0): the CIFItemMallShop runtime-class record (0xEEC468).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7CE1D0): the record's +0x0C dword (0xEEC474, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7CDFE0 (scalar deleting 0x7CE360 frees through MemCacheFree).
    virtual ~CIFItemMallShop();
    // slot 3 (0x7CBD20): the message map 0xDCA968.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7CBD30): the tab button ids 201..201+n-1 map to 201; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7CC790): the layout; no shop group, no tab with goods yet. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7CBD70): CIFWnd's (a jump).
    virtual void UpdateChildrenAndOrder();

    // --- new virtual slots 49-54 ---
    // slot 49 (0x7CD040): a tab of the shop group (m_dwShopGroupId) of the mall's shop group has goods.
    virtual BYTE HasShopItems();
    // slot 50 (0x7CCE20): tab byTab selected (the others not), its page count shown, its page reset,
    // the page refreshed.
    virtual void SelectTab(BYTE byTab);
    // slot 51 (0x7CCEE0): every tab back to page 0; the first tab with goods selected.
    virtual void ResetPages();
    // slot 52 (0x7CCF40): the page manager shows the page count of tab byTab.
    virtual void UpdatePageCount(BYTE byTab);
    // slot 53 (0x7CCF80): the selected tab shows page nPage; refreshed.
    virtual void SetCurrentPage(int nPage, int nUnused);
    // slot 54 (0x7CB0C0): the pages fill their tiles (empty here).
    virtual void RefreshPage();

public:
    // 0x7CE1E0
    CIFItemMallShop();

    // 0x7CE380: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallShop* CreateObject();
    // 0x7CBD00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallShop* pObject);

    // 0x7CC7F0: byCount tab buttons (the old ones freed).
    void CreateTabs(BYTE byCount);
    // 0x7CCA00 (cdecl, varargs): byCount tab buttons captioned by the byCount const wchar_t* that
    // follow (NULL: no caption).
    void __cdecl CreateLabeledTabs(BYTE byCount, ...);
    // 0x7CBDB0: the tab button array freed (the buttons are child windows).
    void ReleaseTabArray();
    // 0x7CCC30 / 0x7CCC80 / 0x7CCCD0 / 0x7CCD20 / 0x7CCD70: the optional controls' layouts.
    void CreateWishListButton();
    void CreateDescription();
    void CreatePageManager();
    void CreateSilkInquiryButton();
    void CreateSilkInquiryContent();

    // 0x7CD8B0: the goods of the shop m_strShopName (its first tab group): the tabs, one record per
    // goods slot, the page counts; the stock asked for when the mall group has stock records.
    void LoadShopItems();
    // 0x7CD680: every goods record deleted, the tabs and pages forgotten.
    void ClearShopItems();
    // 0x7CD1D0: the record of slot bySlot of tab byTab; NULL when there is none.
    CMallItemData* FindShopItem(BYTE byTab, BYTE bySlot);

    // 0x7BD090 / 0x7C66E0 / 0x7C66F0 / 0x7C8080 / 0x7C80E0 = 0x7CE410 (inline getters), 0x7CBDF0.
    DWORD   GetShopGroupId() const          { return m_dwShopGroupId; }
    BYTE    GetShopType() const             { return m_byShopType; }
    CIFWnd* GetDescription() const          { return m_pDescription; }
    CIFPageManager* GetPageManager() const  { return m_pPageManager; }
    BYTE    GetSelectedTab() const          { return m_bySelectedTab; }
    void    SetShopType(BYTE byType)        { m_byShopType = byType; }

    // --- message-map handlers ---
    // 0x7CBE00: the clicked tab button selected (unless it is already).
    void SelectTabByFocus();
    // 0x7CBD80: the page manager's page (pMsg +0x0C, +0x14) shown.
    void OnPageChanged(const BYTE* pMsg, int nParam);

public:
    LWString                    m_strShopName;          // +0x36C the RefShop code name (set by the pages)
    CIFSelectableArea**         m_ppTabs;               // +0x388 CreateTabs (operator new; free)
    BYTE                        m_byTabCount;           // +0x38C
    BYTE                        m_bySelectedTab;        // +0x38D
    BYTE                        m_byFirstTabWithItems;  // +0x38E NO_TAB until LoadShopItems
    BYTE                        m_byPad38F;             // +0x38F
    void*                       m_p390;                 // +0x390 (ctor 0; freed with free by the dtor)
    LVector<DWORD>::Type        m_vecTabIndices;        // +0x394 LoadShopItems: 0, 1, ... per tab
    ShopItemMap                 m_mapShopItems;         // +0x3A4
    LVector<SPageState>::Type   m_vecPages;             // +0x3B0 per tab
    LList<CIFWnd*>::Type        m_aHistoryRows[2];      // +0x3C0 the silk list rows (CIFSilkRecieveList)
    LList<DWORD>::Type          m_list3D8;              // +0x3D8
    LList<SSilkHistoryEntry>::Type m_aHistoryEntries[2]; // +0x3E4 the silk history lines (gift / received)
    LList<SSilkHistoryEntry>::Type m_list3FC;           // +0x3FC
    BYTE                        m_byShopType;           // +0x408 SetShopType
    BYTE                        m_abyPad409[3];         // +0x409
    DWORD                       m_dwShopGroupId;        // +0x40C the RefShop id (LoadShopItems)
    CIFWnd*                     m_pWishListButton;      // +0x410 control 42 ("ShopZzimBtn")
    CIFWnd*                     m_pDescription;         // +0x414 control 41 ("ShopDescription")
    CIFPageManager*             m_pPageManager;         // +0x418 control 74 ("PageManager")
    DWORD                       m_dw41C;                // +0x41C (ctor 0)
    CIFWnd*                     m_pSilkInquiryContent;  // +0x420 control 36 ("SilkInquiryContent")
    CIFWnd*                     m_pSilkInquiryButton;   // +0x424 control 28 ("SilkInquiryBtn")

private:
    CIFItemMallShop(const CIFItemMallShop&);            // not defined
    CIFItemMallShop& operator=(const CIFItemMallShop&); // not defined
};

C_ASSERT(sizeof(CIFItemMallShop::SPageState) == 8);
C_ASSERT(sizeof(CIFItemMallShop) == 0x428);
C_ASSERT(offsetof(CIFItemMallShop, m_strShopName)         == 0x36C);
C_ASSERT(offsetof(CIFItemMallShop, m_ppTabs)              == 0x388);
C_ASSERT(offsetof(CIFItemMallShop, m_byTabCount)          == 0x38C);
C_ASSERT(offsetof(CIFItemMallShop, m_bySelectedTab)       == 0x38D);
C_ASSERT(offsetof(CIFItemMallShop, m_byFirstTabWithItems) == 0x38E);
C_ASSERT(offsetof(CIFItemMallShop, m_p390)                == 0x390);
C_ASSERT(offsetof(CIFItemMallShop, m_vecTabIndices)       == 0x394);
C_ASSERT(offsetof(CIFItemMallShop, m_mapShopItems)        == 0x3A4);
C_ASSERT(offsetof(CIFItemMallShop, m_vecPages)            == 0x3B0);
C_ASSERT(offsetof(CIFItemMallShop, m_aHistoryRows)        == 0x3C0);
C_ASSERT(offsetof(CIFItemMallShop, m_list3D8)             == 0x3D8);
C_ASSERT(offsetof(CIFItemMallShop, m_aHistoryEntries)     == 0x3E4);
C_ASSERT(offsetof(CIFItemMallShop, m_list3FC)             == 0x3FC);
C_ASSERT(offsetof(CIFItemMallShop, m_byShopType)          == 0x408);
C_ASSERT(offsetof(CIFItemMallShop, m_dwShopGroupId)       == 0x40C);
C_ASSERT(offsetof(CIFItemMallShop, m_pWishListButton)     == 0x410);
C_ASSERT(offsetof(CIFItemMallShop, m_pPageManager)        == 0x418);
C_ASSERT(offsetof(CIFItemMallShop, m_pSilkInquiryContent) == 0x420);
C_ASSERT(offsetof(CIFItemMallShop, m_pSilkInquiryButton)  == 0x424);

// 0x00EEC468: the CIFItemMallShop runtime-class record (defined in CIFItemMallShop.cpp).
extern SGWndRuntimeClass g_CIFItemMallShopRuntimeClass;

// 0x00DCA968: the CIFItemMallShop message map (CIFItemMallShop.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CIFItemMallShopMessageMap;
