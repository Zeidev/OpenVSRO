#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

class CNIFButton;
class CNLinkedScroll;
struct SGWndRuntimeClass;

// CNIFScrollBar (RTTI .?AVCNIFScrollBar@@, sriflib): a scroll bar, the NIF twin of CIFScrollBar. A
// CNIFWnd with three CNIFButton parts handed over by the derived bar (SetButtons: decrement and
// increment auto-repeat, the thumb reporting while dragged), a range [min, max] with a line step, and
// a thumb placed at the track origin plus track length * (pos - min) / range. Every new position is
// told to the linked scroll consumer (a CNLinkedScroll, which links itself in) and reported (message
// 0x20001) up the window chain. It draws nothing of its own and does not take the mouse.
// sizeof 0x388 (the factory CreateObject 0x478690 allocates 904 bytes; registration at 0xD646E0).
// Runtime-class record 0x115DF68 (registered under CNIFWnd's 0x115DEA0). Base of CNIFVerticalScroll.
//
// Primary vtable 0xE17A64 (51 slots = CNIFWnd's 50 + an empty slot 50); overrides:
//   0 0x478670 GetClassMetadataAddress   1 0x478680 GetClassMetadataValue   2 0x478770 ~CNIFScrollBar
//  10 0x4787C0 OnCreate                 12 0x478920 UpdateChildrenAndOrder (empty)
//  13 0x478930 DispatchEnabledPhases    17 0x478AA0 DispatchInputTree
// Secondary (CNIFTextBoard, 0xE17B34): only slot 0 0x478CC0 (dtor thunk).
class CNIFScrollBar : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x478670): the CNIFScrollBar runtime-class record (0x115DF68).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x478680): the record's +0x0C dword (0x115DF74, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x4787A0 (inlined into the scalar deleting 0x478770, which frees through
    // MemCacheFree).
    virtual ~CNIFScrollBar();
    // slot 10 (0x4787C0): reset the state (no parts, empty range, line step 1, horizontal). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x478920): empty (no text-board fade).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x478930): CNIFWnd's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x478AA0): the bar itself takes no input (0).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // ctor (inlined into the factory 0x478690)
    CNIFScrollBar();

    // 0x478690: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CNIFScrollBar* CreateObject();
    // 0x478720: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFScrollBar* pObject);

    // 0x478830: take the three parts and their control ids (decrement / increment auto-repeat, the
    // thumb reports while dragged) and the track origin from the thumb. (Original: this in ESI, the
    // parts in ECX / EBX / EDI.)
    void  SetButtons(CNIFButton* pDecButton, CNIFButton* pIncButton, CNIFButton* pThumb);
    // 0x478960: clamp nPos to [min, max], place the thumb, tell the linked consumer and report the
    // position (message 0x20001) up the window chain.
    void  SetPos(int nPos);
    // 0x478AB0: the range nMin .. max(nMin, nMax) with the line step (negative: 0); the position
    // becomes nMin.
    void  SetRange(int nMin, int nMax, int nLineStep);
    // 0x4794D0 / 0x4794F0: nLines (0: one line step) back / forward.
    void  ScrollBackward(int nLines);
    void  ScrollForward(int nLines);
    // 0x478940 (inline): the upper end of the range.
    int   GetMaximum() const { return m_nMax; }
    int   GetPos() const { return m_nPos; }

    enum { MSG_POSITION_CHANGED = 0x20001 };   // SetPos: BubbleMessage code

public:
    CNLinkedScroll* m_pLinkedScroll;     // +0x348 the consumer told every new position (vslot 1);
                                         //        set by CNLinkedScroll::SetLinkedScroll
    int             m_nDecButtonId;      // +0x34C control ids of the three parts
    int             m_nIncButtonId;      // +0x350
    int             m_nThumbId;          // +0x354
    int             m_nTrackOrigin;      // +0x358 the bar's x or y (the thumb's track start)
    CNIFButton*     m_pDecButton;        // +0x35C
    CNIFButton*     m_pIncButton;        // +0x360
    CNIFButton*     m_pThumb;            // +0x364
    unsigned short  m_wTrackLength;      // +0x368 thumb travel in pixels
    unsigned short  m_wThumbOffset;      // +0x36A thumb offset from the track origin
    unsigned char   m_by36C;             // +0x36C (OnCreate 0)
    unsigned char   m_pad36D[3];         // +0x36D
    int             m_nMin;              // +0x370
    int             m_nMax;              // +0x374
    int             m_nRange;            // +0x378 max - min
    int             m_nLineStep;         // +0x37C (OnCreate 1)
    int             m_nPos;              // +0x380
    unsigned char   m_bHorizontal;       // +0x384 (OnCreate 1)
    unsigned char   m_pad385[3];         // +0x385

private:
    CNIFScrollBar(const CNIFScrollBar&);            // not defined
    CNIFScrollBar& operator=(const CNIFScrollBar&); // not defined
};

C_ASSERT(sizeof(CNIFScrollBar) == 0x388);
C_ASSERT(offsetof(CNIFScrollBar, m_pLinkedScroll) == 0x348);
C_ASSERT(offsetof(CNIFScrollBar, m_nDecButtonId)  == 0x34C);
C_ASSERT(offsetof(CNIFScrollBar, m_nTrackOrigin)  == 0x358);
C_ASSERT(offsetof(CNIFScrollBar, m_pDecButton)    == 0x35C);
C_ASSERT(offsetof(CNIFScrollBar, m_pThumb)        == 0x364);
C_ASSERT(offsetof(CNIFScrollBar, m_wTrackLength)  == 0x368);
C_ASSERT(offsetof(CNIFScrollBar, m_wThumbOffset)  == 0x36A);
C_ASSERT(offsetof(CNIFScrollBar, m_by36C)         == 0x36C);
C_ASSERT(offsetof(CNIFScrollBar, m_nMin)          == 0x370);
C_ASSERT(offsetof(CNIFScrollBar, m_nRange)        == 0x378);
C_ASSERT(offsetof(CNIFScrollBar, m_nLineStep)     == 0x37C);
C_ASSERT(offsetof(CNIFScrollBar, m_nPos)          == 0x380);
C_ASSERT(offsetof(CNIFScrollBar, m_bHorizontal)   == 0x384);

// 0x0115DF68: the CNIFScrollBar runtime-class record (defined in CNIFScrollBar.cpp).
extern SGWndRuntimeClass g_CNIFScrollBarRuntimeClass;
