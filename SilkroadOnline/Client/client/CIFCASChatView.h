#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFFrame.h"
#include "BSLib/PoolStl.h"    // LWString

class CIFStatic;
class CIFTextBox;
class CIFScrollBar;

struct SGWndRuntimeClass;

// CIFCASChatView (RTTI .?AVCIFCASChatView@@; layout resinfo\ifcaschatview.txt): the customer-service
// (GM consultation) chat window: a title, a drag area, the chat text box (control 40) with its scroll
// bar (41) and control 42. The chat itself (append 0x7EFB10, start 0x7EFD50, GM name 0x7EFFC0) is dead
// in the original and not ported. sizeof 0x7E4 (the factory CreateObject 0x7EFA80 allocates 2020
// bytes). Runtime-class record 0xEEC7C8 (registered at 0xD73700, deleter 0x7EF930), base CIFFrame.
//
// Primary vtable 0xDCDCBC (CIFFrame's slots); overrides:
//   0 0x7EF9F0 GetClassMetadataAddress   1 0x7EFA10 GetClassMetadataValue   2 0x7EFAF0 ~CIFCASChatView
//   3 0x7EF950 GetSharedDispatchMetadata 10 0x7F0140 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x7EFA00).
class CIFCASChatView : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x7EF9F0): the CIFCASChatView runtime-class record (0xEEC7C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7EFA10): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7EFA20 (scalar deleting 0x7EFAF0 frees through MemCacheFree).
    virtual ~CIFCASChatView();
    // slot 3 (0x7EF950): the message map 0xDCDC64.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x7EF9A0: WM_CHAR: consumed (1).
    int OnChar(int nChar, int nRepeat, int nFlags);
    // 0x7EF960: command 0x8077 (a message box answered): consumed (1).
    int OnMessageBoxResult(int wParam, int lParam);
    // 0x7EF990: control 31: an empty handler.
    void OnButton31Clicked();
    // slot 10 (0x7F0140): CIFFrame's create, the layout, the title (light-yellow) and the drag area, the text box (14-pixel rows, 20 rows, wrapped lines indented) linked to its scroll bar. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7EF9B0
    CIFCASChatView();

    // 0x7EFA80: factory create entry of the runtime-class record: MemCacheAlloc(0x7E4) + ctor; NULL
    // when the allocation fails.
    static CIFCASChatView* CreateObject();
    // 0x7EF930: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCASChatView* pObject);

    enum
    {
        CONTROL_TITLE       = 0,        // created by OnCreate
        CONTROL_DRAG_AREA   = 1,
        CONTROL_TEXT        = 40,
        CONTROL_SCROLL      = 41,
        CONTROL_42          = 42,
    };

public:
    CIFStatic*      m_pTitle;           // +0x7B0 control 0
    CIFWnd*         m_pDragArea;        // +0x7B4 control 1 (a CIFDragableArea)
    CIFWnd*         m_pControl42;       // +0x7B8 control 42
    CIFScrollBar*   m_pScrollBar;       // +0x7BC control 41
    CIFTextBox*     m_pTextBox;         // +0x7C0 control 40
    DWORD           m_dw7C4;            // +0x7C4 (ctor 0; dead code only)
    LWString        m_strGmName;        // +0x7C8 (dead code only)

private:
    CIFCASChatView(const CIFCASChatView&);            // not defined
    CIFCASChatView& operator=(const CIFCASChatView&); // not defined
};

C_ASSERT(sizeof(CIFCASChatView) == 0x7E4);
C_ASSERT(offsetof(CIFCASChatView, m_pTitle)    == 0x7B0);
C_ASSERT(offsetof(CIFCASChatView, m_pTextBox)  == 0x7C0);
C_ASSERT(offsetof(CIFCASChatView, m_strGmName) == 0x7C8);

// 0xEEC7C8: the CIFCASChatView runtime-class record (defined in CIFCASChatView.cpp).
extern SGWndRuntimeClass g_CIFCASChatViewRuntimeClass;
