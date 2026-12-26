#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFStatic.h"

class CIFTextBox;

struct SGWndRuntimeClass;

// CIFChatBubbleWindow (RTTI .?AVCIFChatBubbleWindow@@): the speech bubble over a talking character
// (resinfo\ifchatbubblewindow.txt; interface\conversation\chatbubblewindow*.ddj): the text box (control
// 0), the front cap (1) and the back cap (2) that the per-frame update keeps at the right end of the
// text. sizeof 0x38C (the factory CreateObject 0x7765F0 allocates 908 bytes). Runtime-class record
// 0xEEBFBC (registered at 0xD71090, deleter 0x776500), base CIFStatic.
//
// Primary vtable 0xDB8944 (CIFStatic's slots); overrides:
//   0 0x776540 GetClassMetadataAddress   1 0x7765E0 GetClassMetadataValue   2 0x776660 ~CIFChatBubbleWindow
//  10 0x776740 OnCreate                 12 0x776680 UpdateChildrenAndOrder   13 0x776570 DispatchEnabledPhases
// Secondary (CTextBoard): only the destructor thunk (0x7765D0). 0x776690 (set the text and stretch the
// bubble to it) is dead in the original and not ported.
class CIFChatBubbleWindow : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x776540): the CIFChatBubbleWindow runtime-class record (0xEEBFBC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7765E0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x776550 (scalar deleting 0x776660 frees through MemCacheFree).
    virtual ~CIFChatBubbleWindow();
    // slot 10 (0x776740): the layout and the three bubble textures, the text box shown and emptied; then CIFStatic's create.
    virtual char OnCreate(int nParam);
    // slot 12 (0x776680): the back cap repositioned (UpdateLayerPositions); the CIFWnd fade is not advanced.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x776570): CIFWnd's draw (the CIFStatic text pass is skipped).
    virtual int DispatchEnabledPhases();

public:
    // 0x776520
    CIFChatBubbleWindow();

    // 0x7765F0: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFChatBubbleWindow* CreateObject();
    // 0x776500: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChatBubbleWindow* pObject);

    enum { CONTROL_TEXT = 0, CONTROL_FRONT = 1, CONTROL_BACK = 2 };

    // 0x776580: the width of the text box's widest line.
    int  GetTextWidth();
    // 0x776590: the back cap follows the window's position, right of the text.
    void UpdateLayerPositions();

public:
    CIFTextBox* m_pText;    // +0x380 control 0
    CIFWnd*     m_pFront;   // +0x384 control 1 (chatbubblewindowfront.ddj)
    CIFWnd*     m_pBack;    // +0x388 control 2 (chatbubblewindowback.ddj)

private:
    CIFChatBubbleWindow(const CIFChatBubbleWindow&);            // not defined
    CIFChatBubbleWindow& operator=(const CIFChatBubbleWindow&); // not defined
};

C_ASSERT(sizeof(CIFChatBubbleWindow) == 0x38C);
C_ASSERT(offsetof(CIFChatBubbleWindow, m_pText) == 0x380);
C_ASSERT(offsetof(CIFChatBubbleWindow, m_pBack) == 0x388);

// 0xEEBFBC: the CIFChatBubbleWindow runtime-class record (defined in CIFChatBubbleWindow.cpp).
extern SGWndRuntimeClass g_CIFChatBubbleWindowRuntimeClass;
