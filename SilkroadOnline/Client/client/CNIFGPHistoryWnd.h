#pragma once

#include <stddef.h>           // offsetof
#include <time.h>             // __time32_t
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CNIFMainFrame.h"

class CNIFTextBox;
class CNIFVerticalScroll;

// CNIFGPHistoryWnd (RTTI .?AVCNIFGPHistoryWnd@@, sriflib): the guild point history: one text line per
// spent / earned GP entry ("<name> <points> <category> <date>") in a text box (955) with its scroll bar
// (953) and a confirm button (954). sizeof 0x7AC (the factory CreateObject 0x5BA2A0 allocates 1964
// bytes). Runtime-class record 0xEE87D0 (registered at 0xD680F0), base CNIFMainFrame.
//
// Primary vtable 0xD931E4 (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x5BA0A0 GetClassMetadataAddress   1 0x5BA0C0 GetClassMetadataValue   2 0x5BA280 ~CNIFGPHistoryWnd
//   3 0x5B3EA0 GetSharedDispatchMetadata 36 0x5B3EB0 OnMouseWheel          43 0x5B3F10 CloseWindow
// Secondary (CNIFTextBoard) 0xD9319C: only the destructor thunk (0x5BA0B0).
// Message map 0xD92370 (base CNIFMainFrame's 0xE15F20, entries 0xEB2A80), stored by the dynamic
// initializer 0xD68100: OnCreate (0x5BA0D0), HideAndClearHistory (0x5B3EF0).
class CNIFGPHistoryWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5BA0A0): the CNIFGPHistoryWnd runtime-class record (0xEE87D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5BA0C0): the record's +0x0C dword (0xEE87DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5BA000 (scalar deleting 0x5BA280 frees through MemCacheFree).
    virtual ~CNIFGPHistoryWnd();
    // slot 3 (0x5B3EA0): the message map 0xD92370.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x5B3EB0): the wheel scrolls the scroll bar one step. Handled (1).
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x5B3F10): hidden and emptied. 1.
    virtual char CloseWindow();

public:
    // 0x5BA1F0
    CNIFGPHistoryWnd();

    // 0x5BA2A0: factory create entry of the runtime-class record: MemCacheAlloc(0x7AC) + ctor; NULL
    // when the allocation fails.
    static CNIFGPHistoryWnd* CreateObject();
    // 0x5B3B20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGPHistoryWnd* pObject);

    // 0x5B9D70: the category captions 0 .. 8 (fortress buff, structure, NPC / guard employment, fortress
    // item, growth, guild item purchase, dungeon, other).
    void InitializeHistoryLabels();
    // 0x5B9B30 (the GP history packet): a line "<strName> <dwPoints> <category> <local date of tTime>"
    // (UIIT_MSG_GUILD_GP_HISTORY) and an empty line; the list scrolls to the top.
    void AddHistoryEntry(__time32_t tTime, LWString strName, DWORD dwPoints, BYTE byCategory);

    // --- message-map handlers ---
    // 0x5BA0D0: the title, the text box (955: no layout offset, emptied, 20-pixel rows, 200 lines kept,
    // 9 shown) linked with its scroll bar (953), the confirm caption (954), the categories. 0.
    int  OnCreate(const int* pInfo, const void* pArgument);
    // 0x5B3EF0 (also CloseWindow): hide and empty the list.
    void HideAndClearHistory();

private:
    enum
    {
        CONTROL_TEXT_BOX      = 955,
        CONTROL_SCROLL_BAR    = 953,
        CONTROL_CONFIRM       = 954,
        ROW_HEIGHT            = 20,
        MAX_LINES             = 200,
        VISIBLE_LINES         = 9,
    };

    CNIFGPHistoryWnd(const CNIFGPHistoryWnd&);            // not defined
    CNIFGPHistoryWnd& operator=(const CNIFGPHistoryWnd&); // not defined

public:
    CNIFTextBox*                         m_pTextBox;          // +0x798 control 955 (ctor NULL)
    CNIFVerticalScroll*                  m_pScrollBar;        // +0x79C control 953 (ctor NULL)
    LMap<int, const wchar_t*>::Type      m_mapCategoryText;   // +0x7A0 the category captions (text-table strings)
};

C_ASSERT(sizeof(CNIFGPHistoryWnd) == 0x7AC);
C_ASSERT(offsetof(CNIFGPHistoryWnd, m_pTextBox)        == 0x798);
C_ASSERT(offsetof(CNIFGPHistoryWnd, m_pScrollBar)      == 0x79C);
C_ASSERT(offsetof(CNIFGPHistoryWnd, m_mapCategoryText) == 0x7A0);

// 0x00EE87D0: the CNIFGPHistoryWnd runtime-class record (defined in CNIFGPHistoryWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFGPHistoryWndRuntimeClass;
