#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"

class CIFButton;
class CLinkedScroll;

// CIFScrollBar (RTTI .?AVCIFScrollBar@@, source IFScrollBar.cpp): the base of the CIF scroll bars
// (CIFVerticalScroll, CIFHorizontalScroll, CIFHScroll_Option). A CIFWnd with three child buttons -
// decrement, increment (both auto-repeat) and the thumb (reports while dragged) - created by the
// derived bars, a position clamped to [min, max] with a line step, and an optional linked view
// (CLinkedScroll) told every new position. The thumb sits at the track origin plus
// track length * (pos - min) / range. sizeof 0x3AC (the factory CreateObject 0x659330 allocates 940
// bytes; registration at 0xD6B610 records 0x3AC). Runtime-class record 0xEE9928 (registered under
// CIFWnd's 0xEE9808).
//
// Primary vtable 0xD9F56C (49 slots = CIFWnd's, no new ones); overrides:
//   0 0x658F70 GetClassMetadataAddress   1 0x659320 GetClassMetadataValue   2 0x6593A0 ~CIFScrollBar
//  10 0x658FA0 OnCreate                 12 0x659110 UpdateChildrenAndOrder 13 0x659120 DispatchEnabledPhases
//  17 0x659290 DispatchInputTree
// Secondary (CTextBoard, 0xD9F524): only slot 0 0x659310 (dtor thunk).
class CIFScrollBar : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x658F70): the CIFScrollBar runtime-class record (0xEE9928).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x659320): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x658F80 (scalar deleting 0x6593A0 frees through MemCacheFree).
    virtual ~CIFScrollBar();
    // slot 10 (0x658FA0): reset the state: no track, empty range 0..0 with step 1, position 0,
    // horizontal. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x659110): empty (no text-board fade update).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x659120): CIFWnd's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x659290): the bar itself takes no input (its buttons do). AL=0.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x658F40
    CIFScrollBar();

    // 0x659330: factory create entry of the runtime-class record: MemCacheAlloc(0x3AC) + ctor; NULL
    // when the allocation fails.
    static CIFScrollBar* CreateObject();
    // 0x658F20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFScrollBar* pObject);

    // 0x659010: take the three child buttons (decrement and increment auto-repeat, the thumb reports
    // while dragged) and the track origin from the bar's rect.
    void  BindButtons(CIFButton* pDecButton, CIFButton* pIncButton, CIFButton* pThumb);
    // 0x6590C0 / 0x6590D0
    CIFButton* GetDecrementButton() const { return m_pDecButton; }
    CIFButton* GetIncrementButton() const { return m_pIncButton; }
    // 0x659140
    int   GetMin() const { return m_nMin; }
    // 0x6592E0
    int   GetLineStep() const { return m_nLineStep; }
    // 0x659150: clamp nPos to [min, max], place the thumb, tell the linked view, and report the
    // position change (message 0x20001) up the window chain.
    void  SetPos(int nPos);
    // 0x6592A0: the range [nMin, max(nMin, nMax)] with the line step nLineStep (negative -> 0); the
    // position goes to nMin.
    void  SetRange(int nMin, int nMax, int nLineStep);
    // 0x65A4E0: SetRange keeping the current line step.
    void  SetRangeKeepStep(int nMin, int nMax);
    // 0x65A5C0: move by nDelta (0: one line step).
    void  ScrollBy(int nDelta);
    // 0x6592F0: link the view told the new positions; a linked view syncs the bar to its content at
    // once (CLinkedScroll::SyncScrollBar).
    // Returns pView (the original's EAX residue on the unlink path; CLinkedScroll::SetScrollBar
    // passes it on).
    int   SetLinkedView(CLinkedScroll* pView);
    // 0x6593C0: the textures of the decrement / increment buttons and the thumb; an empty thumb name
    // hides the thumb.
    void  SetTrackImages(LString strDecButton, LString strIncButton, LString strThumb);

public:
    CLinkedScroll*  m_pLinkedView;       // +0x36C told every new position (vslot 1)
    int             m_nDecButtonId;      // +0x370 control ids of the three buttons (BindButtons)
    int             m_nIncButtonId;      // +0x374
    int             m_nThumbId;          // +0x378
    int             m_nTrackOrigin;      // +0x37C screen x (horizontal) or y of the track start
    CIFButton*      m_pDecButton;        // +0x380
    CIFButton*      m_pIncButton;        // +0x384
    CIFButton*      m_pThumb;            // +0x388
    unsigned short  m_wTrackLength;      // +0x38C thumb travel in pixels (set by the derived bars)
    unsigned short  m_wThumbOffset;      // +0x38E thumb offset from the track origin (SetPos)
    unsigned char   m_by390;             // +0x390 (OnCreate 0; derived use)
    unsigned char   m_pad391[3];         // +0x391
    int             m_nMin;              // +0x394
    int             m_nMax;              // +0x398
    int             m_nRange;            // +0x39C max - min
    int             m_nLineStep;         // +0x3A0 ScrollBy(0) step
    int             m_nPos;              // +0x3A4
    unsigned char   m_bHorizontal;       // +0x3A8 (OnCreate 1)
    unsigned char   m_pad3A9[3];         // +0x3A9

    enum { MSG_POSITION_CHANGED = 0x20001 };   // SetPos: BubbleMessage code (2 << 16 | 1)

private:
    CIFScrollBar(const CIFScrollBar&);            // not defined
    CIFScrollBar& operator=(const CIFScrollBar&); // not defined
};

C_ASSERT(sizeof(CIFScrollBar) == 0x3AC);
C_ASSERT(offsetof(CIFScrollBar, m_pLinkedView)  == 0x36C);
C_ASSERT(offsetof(CIFScrollBar, m_nDecButtonId) == 0x370);
C_ASSERT(offsetof(CIFScrollBar, m_nTrackOrigin) == 0x37C);
C_ASSERT(offsetof(CIFScrollBar, m_pDecButton)   == 0x380);
C_ASSERT(offsetof(CIFScrollBar, m_pThumb)       == 0x388);
C_ASSERT(offsetof(CIFScrollBar, m_wTrackLength) == 0x38C);
C_ASSERT(offsetof(CIFScrollBar, m_wThumbOffset) == 0x38E);
C_ASSERT(offsetof(CIFScrollBar, m_by390)        == 0x390);
C_ASSERT(offsetof(CIFScrollBar, m_nMin)         == 0x394);
C_ASSERT(offsetof(CIFScrollBar, m_nMax)         == 0x398);
C_ASSERT(offsetof(CIFScrollBar, m_nRange)       == 0x39C);
C_ASSERT(offsetof(CIFScrollBar, m_nLineStep)    == 0x3A0);
C_ASSERT(offsetof(CIFScrollBar, m_nPos)         == 0x3A4);
C_ASSERT(offsetof(CIFScrollBar, m_bHorizontal)  == 0x3A8);

// 0x00EE9928: the CIFScrollBar runtime-class record (defined in CIFScrollBar.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFScrollBarRuntimeClass;
