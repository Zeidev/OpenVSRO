#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFScrollBar.h"

class CIFButton;
struct SGWndRuntimeClass;

// CIFVerticalScroll (RTTI .?AVCIFVerticalScroll@@): the vertical scroll bar of the CIF interface (edit
// boxes, lists, chat windows). A CIFScrollBar whose layout (resinfo\ifverticalscroll.txt, section
// "Create") adds the up arrow (control 0), the down arrow (control 1) and the thumb (control 2); the
// down arrow sits 16 pixels below the track and the track picture (com_scroll_bar.ddj) is drawn
// 16 pixels taller. The twin of sriflib's CNIFVerticalScroll. sizeof 0x3BC (the factory CreateObject
// 0x65A690 allocates 956 bytes; registration at 0xD6B6F0). Runtime-class record 0xEE9968 (base
// CIFScrollBar).
//
// Primary vtable 0xD9F7DC (50 slots: CIFScrollBar's + new slot 49); overrides:
//   0 0x65A2E0 GetClassMetadataAddress   1 0x65A680 GetClassMetadataValue   2 0x65A700 ~CIFVerticalScroll
//   3 0x65A2A0 GetSharedDispatchMetadata 10 0x65A9C0 OnCreate
//   new: 49 0x65A310 SetChildrenEnabled
// Secondary (CTextBoard, 0xD9F794): 0 0x65A670 dtor thunk, 11 0x65AAC0 DrawPrimaryTexture.
class CIFVerticalScroll : public CIFScrollBar
{
public:
    // --- CIFScrollBar slot overrides ---
    // slot 0 (0x65A2E0): the CIFVerticalScroll runtime-class record (0xEE9968).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65A680): the record's +0x0C dword (0xEE9974, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65A2F0 (scalar deleting 0x65A700 frees through MemCacheFree).
    virtual ~CIFVerticalScroll();
    // slot 3 (0x65A2A0): the CIFVerticalScroll message map (0xD9F784).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x65A9C0): CIFScrollBar's reset, the layout's three parts and the track picture, then a
    // vertical layout over the bar's height (range 0 .. 100, step 1). AL=1.
    virtual char OnCreate(int nParam);

    // --- new virtual slot 49 ---
    // 0x65A310: enable / disable the three parts and the bar.
    virtual void SetChildrenEnabled(unsigned char bEnabled);

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 11 (0x65AAC0): with the track shown, draw the track picture with the texture-factor alpha,
    // its lower edge moved 16 pixels down.
    virtual void DrawPrimaryTexture();

public:
    // 0x65A2B0: vertical, track drawn.
    CIFVerticalScroll();

    // 0x65A690: factory create entry of the runtime-class record: MemCacheAlloc(0x3BC) + ctor; NULL
    // when the allocation fails.
    static CIFVerticalScroll* CreateObject();
    // 0x65A280 (named DeleteCIFSliderCtrl in the index): deleting destructor (slot 2, flags 1) on a
    // non-null object.
    static void DestroyObject(CIFVerticalScroll* pObject);

    // --- message-map handlers (entries of the 0xD9F784 map, stored by the initializer 0xD6B6F0) ---
    // 0x65A350: one line step up.
    void  ScrollUp();
    // 0x65A370: one line step down.
    void  ScrollDown();
    // 0x65A720: the position under the cursor (the thumb was dragged).
    void  ScrollToCursor();

    // 0x65A390: vertical layout: track length, range nMin .. max(nMin, nMax) with the line step
    // (negative: 0), the position nMin; the thumb goes to the bar's top, the down arrow below the
    // track.
    void  Initialize(short nTrackLength, int nMin, int nMax, int nLineStep);
    // 0x65A430: place the bar at (x, y) below the up arrow (less nTopInset) and fit it with its arrows
    // into nHeight pixels (plus the insets), then Initialize with the new track length.
    void  FitVerticalTrack(int x, int y, short nHeight, int nMin, int nMax, int nLineStep, int nTopInset,
                           int nBottomInset);
    // 0x65A500: Initialize's layout with a new track length, keeping the range.
    void  SetTrackLength(short nTrackLength);
    // 0x65A5A0: move back by nDelta (0: one line step).
    void  ScrollBackward(int nDelta);
    // 0x65A590 (inlined): show / hide the track picture.
    void  SetDrawTrack(BYTE bDraw) { m_bDrawTrack = bDraw; }
    // 0x65A7E0 / 0x65A880 / 0x65A920: the picture of the up arrow / the down arrow / the thumb.
    void  SetUpTexture(LString strName);
    void  SetDownTexture(LString strName);
    void  SetThumbTexture(LString strName);

    enum
    {
        CONTROL_UP    = 0,
        CONTROL_DOWN  = 1,
        CONTROL_THUMB = 2,
    };

public:
    CIFButton*    m_pUpButton;      // +0x3AC control 0
    CIFButton*    m_pDownButton;    // +0x3B0 control 1
    CIFButton*    m_pThumbButton;   // +0x3B4 control 2
    unsigned char m_bDrawTrack;     // +0x3B8 DrawPrimaryTexture draws the track (ctor 1)
    unsigned char m_pad3B9[3];      // +0x3B9

private:
    CIFVerticalScroll(const CIFVerticalScroll&);            // not defined
    CIFVerticalScroll& operator=(const CIFVerticalScroll&); // not defined
};

C_ASSERT(sizeof(CIFVerticalScroll) == 0x3BC);
C_ASSERT(offsetof(CIFVerticalScroll, m_pUpButton)    == 0x3AC);
C_ASSERT(offsetof(CIFVerticalScroll, m_pDownButton)  == 0x3B0);
C_ASSERT(offsetof(CIFVerticalScroll, m_pThumbButton) == 0x3B4);
C_ASSERT(offsetof(CIFVerticalScroll, m_bDrawTrack)   == 0x3B8);

// 0x00EE9968: the CIFVerticalScroll runtime-class record (defined in CIFVerticalScroll.cpp).
extern SGWndRuntimeClass g_CIFVerticalScrollRuntimeClass;
