#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "CIFStatic.h"

// CIFMainFrame (RTTI .?AVCIFMainFrame@@): a CIFFrame with a caption bar - a title text (CIFStatic,
// control id 0), a drag area over the top band that moves the window (CIFDragableArea, id 1) and a
// close button in the top-right corner (CIFCloseButton, id 2) whose click closes the window. sizeof
// 0x7BC (factory CreateObject 0x817270 allocates 1980 bytes): CIFFrame (0x7B0) + three child
// pointers. Runtime-class record 0xEECB54 (registered at 0xD741C0 under CIFFrame's 0xEECB14).
//
// Primary vtable 0xDD1F24 (50 slots, same layout as CIFTileWnd's); overrides of CIFFrame:
//   0 0x816F50 GetClassMetadataAddress   1 0x817260 GetClassMetadataValue   2 0x8172E0 ~CIFMainFrame
//   3 0x816F10 GetSharedDispatchMetadata 10 0x816F80 OnCreate             21 0x817210 SetExtentAlias
//  45 0x817230 SetText
// Secondary (CTextBoard, 0xDD1EDC): only slot 0 0x817250 (dtor thunk).
class CIFMainFrame : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x816F50): the CIFMainFrame runtime-class record (0xEECB54).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x817260): the record's +0x0C dword (0xEECB60, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x816F60 (scalar deleting 0x8172E0 frees through MemCacheFree).
    virtual ~CIFMainFrame();
    // slot 3 (0x816F10): the CIFMainFrame message map (0xDD1ED0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x816F80): CIFFrame::OnCreate, then create the three caption children with zero client
    // margins, the context's default font, centred text (layout values 1 / 0); AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x817210): CIFTileWnd's resize, then re-place the caption children.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 45 (0x817230): the window text is the title's text.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x816F20
    CIFMainFrame();

    // 0x817270: factory create entry of the runtime-class record: MemCacheAlloc(0x7BC) + ctor; NULL
    // when the allocation fails.
    static CIFMainFrame* CreateObject();
    // 0x816EF0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMainFrame* pObject);

    // --- message-map handler (entry of the 0xDD1ED0 map) ---
    // 0x817240: control 2 (the close button) clicked -> CloseWindow (virtual slot 43).
    char OnCloseButtonClicked();

    // 0x817170: place the caption children for the current window rect: the title at (10, 12),
    // window width - 21 wide and 12 high; the drag area at (10, 0), width - 21 by 34; the close button
    // at (width - 26, 10).
    void LayoutCaptionControls();

    enum
    {
        CONTROL_TITLE = 0,
        CONTROL_DRAG_AREA = 1,
        CONTROL_CLOSE_BUTTON = 2,
    };

public:
    CIFStatic* m_pTitle;      // +0x7B0 caption text (control 0)
    CIFWnd*    m_pDragArea;   // +0x7B4 CIFDragableArea over the caption band (control 1)
    CIFWnd*    m_pCloseButton;// +0x7B8 CIFCloseButton (control 2)

private:
    CIFMainFrame(const CIFMainFrame&);            // not defined
    CIFMainFrame& operator=(const CIFMainFrame&); // not defined
};

C_ASSERT(sizeof(CIFMainFrame) == 0x7BC);

// 0x00EECB54: the CIFMainFrame runtime-class record (defined in CIFMainFrame.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFMainFrameRuntimeClass;
C_ASSERT(offsetof(CIFMainFrame, m_pTitle)       == 0x7B0);
C_ASSERT(offsetof(CIFMainFrame, m_pDragArea)    == 0x7B4);
C_ASSERT(offsetof(CIFMainFrame, m_pCloseButton) == 0x7B8);

// 0x00DD1ED0: the CIFMainFrame message map (CIFMainFrame.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CIFMainFrameMessageMap;
