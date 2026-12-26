#pragma once

#include <stddef.h>           // offsetof
#include "CNIFFrame.h"
#include "CNIFStatic.h"

// CNIFMainFrame (RTTI .?AVCNIFMainFrame@@, sriflib): a CNIFFrame with a caption bar - a title text
// (CNIFStatic, control id 0xFFFF), a drag area over the top band that moves the window
// (CNIFDragableArea, id 0xFFFE) and a close button in the top-right corner (CNIFButton with
// "interface\ifcommon\com_windowclose.ddj", id 0xFFFD) whose click closes the window; the NIF twin of
// CIFMainFrame. sizeof 0x798 (factory CreateObject 0x479900 allocates 1944 bytes): CNIFFrame (0x78C) +
// three child pointers. Runtime-class record 0x115DFA8 (registered at 0xD647A0 under CNIFFrame's
// 0x115DF28). Base of CNIFWorldMap and the other NIF main windows (their fields start at +0x798).
//
// Primary vtable 0xE17D9C (51 slots, same layout as CNIFTileWnd's); overrides of CNIFFrame:
//   0 0x4798E0 GetClassMetadataAddress   1 0x4798F0 GetClassMetadataValue   2 0x479A00 ~CNIFMainFrame
//   3 0x4799B0 GetSharedDispatchMetadata 10 0x479A50 OnCreate             21 0x479DD0 SetExtentAlias
//  47 0x479E10 SetText
// Secondary (CNIFTextBoard, 0xE17E6C): only slot 0 0x479E30 (dtor thunk).
class CNIFMainFrame : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x4798E0): the CNIFMainFrame runtime-class record (0x115DFA8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4798F0): the record's +0x0C dword (0x115DFB4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x479A30 (scalar deleting 0x479A00 frees through MemCacheFree).
    virtual ~CNIFMainFrame();
    // slot 3 (0x4799B0): the CNIFMainFrame message map (0xE15F20).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x479A50): CNIFFrame::OnCreate, then create the three caption children (the close
    // button gets its texture) with zero content margins, the default font, layout values 1 / 0; AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x479DD0): CNIFWnd's resize, then re-place the caption children.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 47 (0x479E10): the window text is the title's text.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x4799C0
    CNIFMainFrame();

    // 0x479900: factory create entry of the runtime-class record: MemCacheAlloc(0x798) + ctor; NULL
    // when the allocation fails.
    static CNIFMainFrame* CreateObject();
    // 0x479990: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMainFrame* pObject);

    // --- message-map handler (entry of the 0xE15F20 map) ---
    // 0x479E20: control 0xFFFD (the close button) clicked -> CloseWindow (virtual slot 43).
    char OnCloseButtonClicked();

    // 0x479D20: place the caption children for the current window rect: the title at (10, 12),
    // window width - 21 wide and 12 high; the drag area at (10, 0), width - 21 by 34; the close button
    // at (width - 26, 10).
    void LayoutCaptionControls();

    enum
    {
        CONTROL_TITLE = 0xFFFF,
        CONTROL_DRAG_AREA = 0xFFFE,
        CONTROL_CLOSE_BUTTON = 0xFFFD,
    };

public:
    CNIFStatic* m_pTitle;     // +0x78C caption text (control 0xFFFF)
    CNIFWnd*    m_pDragArea;  // +0x790 CNIFDragableArea over the caption band (control 0xFFFE)
    CNIFWnd*    m_pCloseButton; // +0x794 CNIFButton (control 0xFFFD)

private:
    CNIFMainFrame(const CNIFMainFrame&);            // not defined
    CNIFMainFrame& operator=(const CNIFMainFrame&); // not defined
};

C_ASSERT(sizeof(CNIFMainFrame) == 0x798);

// 0x0115DFA8: the CNIFMainFrame runtime-class record (defined in CNIFMainFrame.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFMainFrameRuntimeClass;
C_ASSERT(offsetof(CNIFMainFrame, m_pTitle)       == 0x78C);
C_ASSERT(offsetof(CNIFMainFrame, m_pDragArea)    == 0x790);
C_ASSERT(offsetof(CNIFMainFrame, m_pCloseButton) == 0x794);

// 0x00E15F20: the CNIFMainFrame message map (CNIFMainFrame.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CNIFMainFrameMessageMap;
