#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFScrollBar.h"

class CIFButton;
struct SGWndRuntimeClass;

// CIFHScroll_Option (RTTI .?AVCIFHScroll_Option@@): the horizontal slider of the option window. A
// CIFScrollBar whose layout (resinfo\ifhscroll_option.txt, section "Create") adds the decrement arrow
// (control 0), the increment arrow (control 1) - both auto-repeat - and the thumb (control 2). Its own
// draw puts the track picture behind the thumb, 5 pixels higher and 8 pixels taller than the bar; the
// arrows step the value by the line step and the dragged thumb follows the cursor. sizeof 0x3B8 (the
// factory CreateObject 0x6ED290 allocates 952 bytes). Runtime-class record 0xEEAFD8 (registered at
// 0xD6DBB0, deleter 0x6ED100), base CIFScrollBar.
//
// Primary vtable 0xDAB2CC (CIFScrollBar's 49 slots); overrides:
//   0 0x6ED160 GetClassMetadataAddress   1 0x6ED280 GetClassMetadataValue   2 0x6ED300 ~CIFHScroll_Option
//   3 0x6ED120 GetSharedDispatchMetadata 10 0x6ED3C0 OnCreate               13 0x6ED490 DispatchEnabledPhases
// Secondary (CTextBoard, 0xDAB284): only slot 0 0x6ED270 (dtor thunk).
//
// Message map 0xDAB278 {base 0xD9E6CC (CIFWnd's), entries 0xEB9F08, handlers stored by the dynamic
// initializer 0xD6DBC0}: the decrement arrow DecreaseValue, the increment arrow IncreaseValue, the thumb
// UpdateValueFromCursor; then the end entry.
class CIFHScroll_Option : public CIFScrollBar
{
public:
    // --- CIFScrollBar slot overrides ---
    // slot 0 (0x6ED160): the CIFHScroll_Option runtime-class record (0xEEAFD8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6ED280): the record's +0x0C dword (0xEEAFE4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6ED170 (scalar deleting 0x6ED300 frees through MemCacheFree).
    virtual ~CIFHScroll_Option();
    // slot 3 (0x6ED120): the message map 0xDAB278.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6ED3C0): CIFScrollBar's reset, the layout's three parts (the arrows auto-repeat), the
    // parts bound to the bar, then a 186-pixel track over 0 .. 100 with step 1. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x6ED490): the track picture (when the window is not hidden by style 0x20 and has one).
    virtual int DispatchEnabledPhases();

public:
    // 0x6ED130: horizontal.
    CIFHScroll_Option();

    // 0x6ED290: factory create entry of the runtime-class record: MemCacheAlloc(0x3B8) + ctor; NULL
    // when the allocation fails.
    static CIFHScroll_Option* CreateObject();
    // 0x6ED100: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFHScroll_Option* pObject);

    // 0x6ED190: a track of nTrackLength pixels over [nMin, nMax] with the line step nLineStep: the thumb
    // to the track start, the increment arrow right after the track (16 pixels on, 3 pixels up).
    void ConfigureRange(short nTrackLength, int nMin, int nMax, int nLineStep);

    // --- message-map handlers (entries of the 0xDAB278 map) ---
    // 0x6ED230: one line step back.
    void DecreaseValue();
    // 0x6ED250: one line step on.
    void IncreaseValue();
    // 0x6ED320: the position under the cursor (the thumb was dragged).
    void UpdateValueFromCursor();

    enum
    {
        CONTROL_DECREMENT = 0,
        CONTROL_INCREMENT = 1,
        CONTROL_THUMB     = 2,
    };

public:
    CIFButton* m_pDecrementButton;   // +0x3AC control 0
    CIFButton* m_pIncrementButton;   // +0x3B0 control 1
    CIFButton* m_pThumbButton;       // +0x3B4 control 2

private:
    CIFHScroll_Option(const CIFHScroll_Option&);            // not defined
    CIFHScroll_Option& operator=(const CIFHScroll_Option&); // not defined
};

C_ASSERT(sizeof(CIFHScroll_Option) == 0x3B8);
C_ASSERT(offsetof(CIFHScroll_Option, m_pDecrementButton) == 0x3AC);
C_ASSERT(offsetof(CIFHScroll_Option, m_pIncrementButton) == 0x3B0);
C_ASSERT(offsetof(CIFHScroll_Option, m_pThumbButton)     == 0x3B4);

// 0x00EEAFD8: the CIFHScroll_Option runtime-class record (defined in CIFHScroll_Option.cpp).
extern SGWndRuntimeClass g_CIFHScroll_OptionRuntimeClass;
