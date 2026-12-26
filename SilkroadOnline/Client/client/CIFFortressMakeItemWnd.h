#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString, LMap, LList, LVector
#include "CIFMainFrame.h"
#include "SUIEventInfo.h"

class CIFSelectableArea;
class CIFScrollManager;
class CIFGauge;
class CIFButton;
class CIFMessageBox;
class CIFSlotWithHelp;
class CIFFortressMakeItemWndSlot;
class CSOItem;
struct SGWndRuntimeClass;

// CIFFortressMakeItemWnd (RTTI .?AVCIFFortressMakeItemWnd@@): the fortress item-making window (the
// interface's panel 304, "resinfo\iffortressmakeitemwnd.txt"). Mode 1 is the smithy ("SN_FORTRESS_SMITH_
// PRODUCT", the fortress's plain forge items), mode 2 the training camp ("UIIT_STT_FORT_ETC_TRAINING", the
// TypeID 3/3/3/2 items). The recipes are listed per tab category (one tab is made) as
// CIFFortressMakeItemWndSlot rows in a scroll list (control 210, 7 rows, empty rows fill it up). The
// selected forge job (the fortress answer 0xB05E, kept in m_info) shows its item (212), name (213), count
// (238), the time left (231) and a progress gauge (240) running on a 1 s timer; the make button (214) sends
// the job, the cancel button (215) asks through a message box (400 / 401).
// sizeof 0x930 (the factory CreateObject 0x75AC70 allocates 2352 bytes). Runtime-class record 0xEEBB88
// (registered at 0xD70730, deleter 0x755840), base CIFMainFrame.
//
// Primary vtable 0xDB6504 (CIFMainFrame's 50 slots + 4 new); overrides:
//   0 0x75A7A0 GetClassMetadataAddress   1 0x75A7C0 GetClassMetadataValue   2 0x75AB60 ~CIFFortressMakeItemWnd
//   3 0x755860 GetSharedDispatchMetadata 5 0x7599E0 OnTimer                10 0x75A010 OnCreate
//  43 0x755870 CloseWindow
//  new: 50 0x75AFC0 AddRecipeToCategory   51 0x755920 SelectTab   52 0x7593D0 AddRecipeSlot
//       53 0x75A220 SetRecipeCategory
// Message map 0xDB6438 (entries 0xEBD628): click 300..302 OnTabClicked, click 214 SendCraftRequest,
// click 215 OnCancelClicked, 0x8075 (message box closed) OnQuantityDialogResult.
class CIFFortressMakeItemWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_RECIPE_LIST   = 210,
        CONTROL_ITEM_SLOT     = 212,
        CONTROL_ITEM_NAME     = 213,
        CONTROL_MAKE          = 214,
        CONTROL_CANCEL        = 215,
        CONTROL_TIME_LEFT     = 231,
        CONTROL_GAUGE_LABEL_0 = 232,   // 232..236: "0%" .. "100%"
        CONTROL_ITEM_COUNT    = 238,
        CONTROL_GAUGE         = 240,
        CONTROL_TAB_FIRST     = 300,
        CONTROL_SMITH_BOX     = 400,   // the cancel box of mode 1
        CONTROL_TRAINING_BOX  = 401,   // the cancel box of mode 2
        RECIPE_SLOT_ID_BASE   = 500,   // a recipe row's control id is its item / slot id + 500
        VISIBLE_RECIPE_ROWS   = 7,
        TIMER_PROGRESS        = 10,
    };
    enum { MODE_SMITH = 1, MODE_TRAINING = 2 };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x75A7A0): the CIFFortressMakeItemWnd runtime-class record (0xEEBB88).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x75A7C0): the record's +0x0C dword (0xEEBB94, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x75A630 (scalar deleting 0x75AB60 frees through MemCacheFree).
    virtual ~CIFFortressMakeItemWnd();
    // slot 3 (0x755860): the message map 0xDB6438.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x7599E0): timer 10 advances the job one second (gauge, time left); a finished job is
    // shown as ready and the timer stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x75A010): the layout, the gauge labels, the controls, the list (7 rows of 32); empty rows,
    // no job shown. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x755870): CIFWnd's, then the interface closes the panel. 1.
    virtual char CloseWindow();

    // --- new slots ---
    // slot 50 (0x75AFC0): dwRefItemId appended to the recipes of tab byCategory (0 when the id is 0 or
    // the category does not exist).
    virtual char AddRecipeToCategory(BYTE byCategory, DWORD dwRefItemId);
    // slot 51 (0x755920): tab byTab selected (its recipes listed), the other tabs deselected.
    virtual void SelectTab(BYTE byTab);
    // slot 52 (0x7593D0): a recipe row for dwRefItemId appended to the list.
    virtual void AddRecipeSlot(DWORD dwRefItemId);
    // slot 53 (0x75A220): the list rebuilt from the recipes of tab byCategory (when it exists).
    virtual void SetRecipeCategory(BYTE byCategory);

public:
    // 0x75A9D0
    CIFFortressMakeItemWnd();

    // 0x75AC70: factory create entry of the runtime-class record: MemCacheAlloc(0x930) + ctor; NULL
    // when the allocation fails.
    static CIFFortressMakeItemWnd* CreateObject();
    // 0x755840: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressMakeItemWnd* pObject);

    // 0x75B5B0 (CGInterface::ToggleFortressMakeItemWnd): the window set up for byMode (MODE_*): title,
    // one tab, the recipes of the local player's fortress (sorted by level), the buttons.
    void SetModeAndFillTabs(BYTE byMode);
    // 0x75AB80 (fortress answer 0xB05E): the job kept; a job in progress locks the recipe buttons.
    void OnCraftingResponse(const SUIEventInfo* pInfo);
    // 0x759680 (fortress answer 0xB05E): the job shown; nState 0 = none, 1 = ready to make,
    // 2 = in progress (the timer runs).
    char RefreshCraftingInfo(char nState);
    // 0x759E10 (fortress answer 0xB05E): wCount items of the job made; the job shown as ready.
    void SubtractCount(WORD wCount);
    // 0x755A70 (cdecl; fortress answer 0xB05E): the job item, wCount of it, handed to the inventory's
    // RefreshSlot (slot -1); its own count is kept.
    static void ShowJobItemInInventory(WORD wCount);
    // 0x755AE0: the items of the job left.
    WORD GetItemCount() const { return m_info.wFieldA8; }

    // --- message-map handlers ---
    // 0x7558C0 (click on 300..302): the clicked tab selected.
    void OnTabClicked();
    // 0x7559D0 (click on 214): the job sent (request 16 for the smithy, 20 for the training camp).
    void SendCraftRequest();
    // 0x756340 (click on 215): the cancel box of the mode.
    void OnCancelClicked();
    // 0x755A20 (0x8075, a message box closed): an accepted make-item box sends its request for the
    // selected NPC. 0.
    int  OnQuantityDialogResult(CIFMessageBox* pBox, int nResult);

private:
    // 0x755890: the tab array freed.
    void ReleaseTabButtons();
    // 0x75B330: byCount tabs (300 + i), each captioned with the next wide-string argument (NULL: none),
    // their recipe lists emptied; tab 0 selected.
    void CreateTabButtons(BYTE byCount, ...);
    // 0x755990: an open cancel box closed (only box 400 is closed; 0 for another one).
    bool CloseQuantityDialog();
    // 0x756220: the cancel box nBoxType (400 / 401) for the job's item and count. 0.
    char ShowQuantityDialog(int nBoxType);
    // 0x758F70: rows of m_spareSlots dropped while the list holds more than 7 rows.
    void TrimRecipeSlots();
    // 0x759060: the first gap in the row ids (the id after the last one; 0 when there is none).
    int  FindUnusedSlotId();
    // 0x7590E0: every recipe row's make button enabled / disabled.
    void SetRecipeButtonsEnabled(bool bEnabled);
    // 0x759150: for the guild master or the fortress's smith (mode 1) / trainer (mode 2): the buttons
    // set as asked; for others everything disabled. Whether the player may use the window.
    char UpdateActionAvailability(bool bMakeEnabled, bool bCancelEnabled, bool bRecipesEnabled);
    // 0x7594D0: empty rows until the list holds 7.
    void FillEmptyRecipeSlots();
    // 0x759590: no job shown (buttons, item, texts, gauge, timer).
    char ClearCraftingInfo();

public:
    LWString                m_strUnused;            // +0x7BC (cleared by the ctor, not read)
    CIFSelectableArea**     m_ppTabs;               // +0x7D8 operator new array of m_byTabCount
    BYTE                    m_byTabCount;           // +0x7DC
    BYTE                    m_bySelectedTab;        // +0x7DD
    BYTE                    m_by7DE;                // +0x7DE (ctor 0)
    BYTE                    m_byMode;               // +0x7DF MODE_*
    CIFScrollManager*       m_pRecipeList;          // +0x7E0 control 210
    CIFGauge*               m_pGauge;               // +0x7E4 control 240
    CIFButton*              m_pMakeButton;          // +0x7E8 control 214
    CIFButton*              m_pCancelButton;        // +0x7EC control 215
    CIFMessageBox*          m_pQuantityBox;         // +0x7F0 the cancel box (400 / 401)
    CIFSlotWithHelp*        m_pItemSlot;            // +0x7F4 control 212
    CIFWnd*                 m_pCountText;           // +0x7F8 control 238
    CIFWnd*                 m_pNameText;            // +0x7FC control 213
    CIFWnd*                 m_pTimeText;            // +0x800 control 231
    DWORD                   m_dw804;                // +0x804 (not initialized)
    SUIEventInfo            m_info;                 // +0x808 the job (byFieldA0 in progress, dwFieldA4
                                                    //   the item, wFieldA8 the count, nValueB0 seconds left)
    unsigned __int64        m_qwTotalSeconds;       // +0x8F0 the job's whole time
    unsigned __int64        m_qwElapsedSeconds;     // +0x8F8
    LMap<int, CIFFortressMakeItemWndSlot*>::Type    m_mapSlotsById;     // +0x900 row id -> row
    LMap<DWORD, CIFFortressMakeItemWndSlot*>::Type  m_mapSlotsByItem;   // +0x90C item id -> recipe row
    LList<CIFFortressMakeItemWndSlot*>::Type        m_spareSlots;       // +0x918 (never filled)
    LMap<BYTE, LVector<DWORD>::Type>::Type          m_mapRecipes;       // +0x924 tab -> item ids

    // 0x00EEBBA8: the item shown in the job slot (control 212).
    static CSOItem s_jobItem;

private:
    CIFFortressMakeItemWnd(const CIFFortressMakeItemWnd&);            // not defined
    CIFFortressMakeItemWnd& operator=(const CIFFortressMakeItemWnd&); // not defined
};

C_ASSERT(sizeof(CIFFortressMakeItemWnd) == 0x930);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_strUnused)        == 0x7BC);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_ppTabs)           == 0x7D8);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_byTabCount)       == 0x7DC);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_byMode)           == 0x7DF);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_pRecipeList)      == 0x7E0);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_pQuantityBox)     == 0x7F0);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_pTimeText)        == 0x800);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_info)             == 0x808);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_qwTotalSeconds)   == 0x8F0);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_qwElapsedSeconds) == 0x8F8);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_mapSlotsById)     == 0x900);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_mapSlotsByItem)   == 0x90C);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_spareSlots)       == 0x918);
C_ASSERT(offsetof(CIFFortressMakeItemWnd, m_mapRecipes)       == 0x924);

// 0x00EEBB88: the CIFFortressMakeItemWnd runtime-class record (defined in CIFFortressMakeItemWnd.cpp).
extern SGWndRuntimeClass g_CIFFortressMakeItemWndRuntimeClass;
