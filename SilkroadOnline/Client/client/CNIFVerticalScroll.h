#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFScrollBar.h"

class CNIFButton;
struct SGWndRuntimeClass;

// CNIFVerticalScroll (RTTI .?AVCNIFVerticalScroll@@, sriflib): the vertical scroll bar of the NIF
// interface (chat windows, lists). A CNIFScrollBar that builds its own three CNIFButton parts in
// OnCreate - the up arrow (control 0) above the bar, the down arrow (control 1) below it, the thumb
// (control 2) - all 16 pixels high and as wide as the bar, and draws the track picture
// (com_scroll_bar.ddj) shifted 16 pixels down. sizeof 0x398 (the factory CreateObject 0x478CF0
// allocates 920 bytes; registration at 0xD64710). Runtime-class record 0x115DF88 (registered under
// CNIFScrollBar's 0x115DF68).
//
// Primary vtable 0xE17C4C (51 slots: CNIFScrollBar's + new slot 50); overrides:
//   0 0x478CD0 GetClassMetadataAddress   1 0x478CE0 GetClassMetadataValue   2 0x478DF0 ~CNIFVerticalScroll
//   3 0x478DB0 GetSharedDispatchMetadata 10 0x478E40 OnCreate               21 0x479810 SetExtentAlias
//   new: 50 0x479080 SetButtonsEnabled
// Secondary (CNIFTextBoard, 0xE17D1C): 0 0x4798B0 dtor thunk, 11 0x479370 DrawPrimaryTexture.
class CNIFVerticalScroll : public CNIFScrollBar
{
public:
    // --- CNIFScrollBar slot overrides ---
    // slot 0 (0x478CD0): the CNIFVerticalScroll runtime-class record (0x115DF88).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x478CE0): the record's +0x0C dword (0x115DF94, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x478E20 (inlined into the scalar deleting 0x478DF0, which frees
    // through MemCacheFree).
    virtual ~CNIFVerticalScroll();
    // slot 3 (0x478DB0): the CNIFVerticalScroll message map (0xE15F28).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x478E40): CNIFScrollBar's reset, the track picture, the three parts with their
    // pictures, and a vertical layout over the bar's height (range 0 .. 0, step 1). AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x479810): resize (CGWndBase), rebuild the geometry and the border windows; the parts
    // take the new width, the down arrow goes below the new bottom.
    virtual int SetExtentAlias(int cx, int cy);

    // --- new virtual slot 50 ---
    // 0x479080: enable / disable the three parts and the bar.
    virtual void SetButtonsEnabled(unsigned char bEnabled);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 11 (0x479370): with the track shown, draw the track picture with the alpha stage states,
    // its lower edge moved 16 pixels down.
    virtual void DrawPrimaryTexture();

public:
    // ctor (inlined into the factory 0x478CF0)
    CNIFVerticalScroll();

    // 0x478CF0: factory create entry of the runtime-class record: MemCacheAlloc(0x398) + ctor; NULL
    // when the allocation fails.
    static CNIFVerticalScroll* CreateObject();
    // 0x478D90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFVerticalScroll* pObject);

    // --- message-map handlers (entries of the 0xE15F28 map) ---
    // 0x4790C0: one line step up.
    void  ScrollUp();
    // 0x4790E0: one line step down.
    void  ScrollDown();
    // 0x479100: the position under the cursor (the thumb was dragged).
    void  ScrollToMouse();

    // 0x4791C0: vertical layout: track length, range nMin .. max(nMin, nMax) with the line step
    // (negative: 0), the position nMin; the thumb goes to the bar's top, the down arrow below the
    // track.
    void  SetupVertical(short nTrackLength, int nMin, int nMax, int nLineStep);

    enum
    {
        CONTROL_UP    = 0,
        CONTROL_DOWN  = 1,
        CONTROL_THUMB = 2,
    };

public:
    CNIFButton*   m_pUpButton;      // +0x388 control 0
    CNIFButton*   m_pDownButton;    // +0x38C control 1
    CNIFButton*   m_pThumbButton;   // +0x390 control 2
    unsigned char m_bDrawTrack;     // +0x394 DrawPrimaryTexture draws the track (ctor 1)
    unsigned char m_pad395[3];      // +0x395

private:
    CNIFVerticalScroll(const CNIFVerticalScroll&);            // not defined
    CNIFVerticalScroll& operator=(const CNIFVerticalScroll&); // not defined
};

C_ASSERT(sizeof(CNIFVerticalScroll) == 0x398);
C_ASSERT(offsetof(CNIFVerticalScroll, m_pUpButton)    == 0x388);
C_ASSERT(offsetof(CNIFVerticalScroll, m_pDownButton)  == 0x38C);
C_ASSERT(offsetof(CNIFVerticalScroll, m_pThumbButton) == 0x390);
C_ASSERT(offsetof(CNIFVerticalScroll, m_bDrawTrack)   == 0x394);

// 0x0115DF88: the CNIFVerticalScroll runtime-class record (defined in CNIFVerticalScroll.cpp).
extern SGWndRuntimeClass g_CNIFVerticalScrollRuntimeClass;
