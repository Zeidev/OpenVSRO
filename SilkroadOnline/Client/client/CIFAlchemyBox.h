#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFSelectableArea;
class CIFAlchemyProcess;
class CIFAlchemyReinforce;

// CIFAlchemyBox (RTTI .?AVCIFAlchemyBox@@): the alchemy window (layout resinfo\ifnewalchemybox.txt)
// with two tabs: material processing (the CIFAlchemyProcess pane, control 21) and attribute
// reinforcement (the CIFAlchemyReinforce pane, control 22). Each tab is a CIFSelectableArea
// (ids 100 + i) with a lamp icon (ids 200 + i) inside; the caption (control 11) explains the tab.
// sizeof 0x390 (registration 0xD6F660, factory 0x722440, deleter 0x7222E0). Runtime-class record
// 0xEEB5F0, base CIFWnd.
//
// Primary vtable 0xDB2494 (CIFWnd's 49 slots); overrides:
//   0 0x722350 GetClassMetadataAddress   1 0x722430 GetClassMetadataValue   2 0x7224B0 ~CIFAlchemyBox
//   3 0x722310 GetSharedDispatchMetadata 10 0x722770 OnCreate   23 0x7226C0 SetVisible
//   45 0x722400 SetText (the title, control 0)
// Secondary (CTextBoard) 0xDB244C: only the dtor thunk 0x722420. Message map 0xDB243C (entries
// 0xEBC110, handlers stored by 0xD6F680): OnCloseClicked 0x722410, OnTabClicked 0x7226F0 (four
// entries: both tabs and both lamps).
class CIFAlchemyBox : public CIFWnd
{
public:
    enum
    {
        TAB_COUNT = 2,
        TAB_MATERIAL_PROCESSING = 0,
        TAB_REINFORCE           = 1,
    };

    enum
    {
        CONTROL_TITLE     = 0,
        CONTROL_1         = 1,
        CONTROL_2         = 2,
        CONTROL_CAPTION   = 11,
        CONTROL_PROCESS   = 21,     // CIFAlchemyProcess
        CONTROL_REINFORCE = 22,     // CIFAlchemyReinforce
        CONTROL_TAB       = 100,    // the tabs 100 + i
        CONTROL_TAB_LAMP  = 200,    // their lamps 200 + i
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x722350): the CIFAlchemyBox runtime-class record (0xEEB5F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x722430): the record's +0x0C dword (0xEEB5FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x722360 (scalar deleting 0x7224B0 frees through MemCacheFree); the
    // two tab tables are freed.
    virtual ~CIFAlchemyBox();
    // slot 3 (0x722310): the CIFAlchemyBox message map (0xDB243C).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x722770): the layout, the two tabs with their lamps, the controls; the material
    // processing tab, and the inventory shown next to the window. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x7226C0): CIFWnd's; shown, the current tab again.
    virtual int SetVisible(unsigned char bVisible);
    // slot 45 (0x722400): the title (control 0) takes the text.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x722320
    CIFAlchemyBox();

    // 0x722440: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CIFAlchemyBox* CreateObject();
    // 0x7222E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAlchemyBox* pObject);

    // 0x7224D0: show tab byTab: its caption, its pane (the other pane hidden: a running process is
    // reset when the reinforce tab is newly chosen, a reinforcement cancelled for the processing
    // tab) and the tab / lamp selected.
    void SelectTab(BYTE byTab);

    // --- message-map handlers ---
    // 0x722410: the close button: CloseWindow (slot 43).
    void OnCloseClicked();
    // 0x7226F0: a tab or its lamp clicked: everything unselected, then that tab.
    void OnTabClicked();

public:
    BYTE                    m_byTab;            // +0x36C the tab shown (OnCreate: TAB_MATERIAL_PROCESSING)
    BYTE                    m_pad36D[3];        // +0x36D
    CIFAlchemyProcess*      m_pProcess;         // +0x370 control 21
    CIFAlchemyReinforce*    m_pReinforce;       // +0x374 control 22
    DWORD                   m_dw378;            // +0x378 not used
    CIFWnd*                 m_pTitle;           // +0x37C control 0
    CIFWnd*                 m_pControl1;        // +0x380 control 1
    CIFWnd*                 m_pControl2;        // +0x384 control 2
    CIFSelectableArea**     m_ppTabs;           // +0x388 TAB_COUNT tabs (operator new, ctor NULL)
    CIFSelectableArea**     m_ppTabLamps;       // +0x38C their lamps (operator new, ctor NULL)

private:
    CIFAlchemyBox(const CIFAlchemyBox&);            // not defined
    CIFAlchemyBox& operator=(const CIFAlchemyBox&); // not defined
};

C_ASSERT(sizeof(CIFAlchemyBox) == 0x390);
C_ASSERT(offsetof(CIFAlchemyBox, m_byTab) == 0x36C);
C_ASSERT(offsetof(CIFAlchemyBox, m_pProcess) == 0x370);
C_ASSERT(offsetof(CIFAlchemyBox, m_pTitle) == 0x37C);
C_ASSERT(offsetof(CIFAlchemyBox, m_ppTabs) == 0x388);
C_ASSERT(offsetof(CIFAlchemyBox, m_ppTabLamps) == 0x38C);

// 0x00EEB5F0: the CIFAlchemyBox runtime-class record (defined in CIFAlchemyBox.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFAlchemyBoxRuntimeClass;
