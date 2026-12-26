#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFWnd.h"

class CNIFButton;
struct SGWndRuntimeClass;

// CNIFSliderCtrl (RTTI .?AVCNIFSliderCtrl@@, sriflib): a slider, the NIF twin of CIFSliderCtrl. A
// CNIFWnd with three CNIFButton children created in OnCreate (control 10 decrement and 11 increment,
// both auto-repeat; 12 the thumb, reporting while dragged), a value range [min, max] with a step, and
// a thumb placed at the thumb base plus track length * (value - min) / range; the two buttons and
// dragging the thumb change the value and report it (message 0x2806C) up the window chain. The
// pictures come from one base name ("<base>_prev.ddj", "_next", "_thumb"). sizeof 0x3A8 (the factory
// CreateObject 0x4884F0 allocates 936 bytes). Runtime-class record 0x115E150.
//
// Primary vtable 0xE18E5C (51 slots = CNIFWnd's 50 + an empty slot 50); overrides:
//   0 0x4884D0 GetClassMetadataAddress   1 0x4884E0 GetClassMetadataValue   2 0x488620 ~CNIFSliderCtrl
//   3 0x488580 GetSharedDispatchMetadata 10 0x4886E0 OnCreate               13 0x489490 DispatchEnabledPhases
//  21 0x489000 SetExtentAlias
// Secondary (CNIFTextBoard, 0xE18F2C): 0 0x4897C0 dtor thunk, 9 0x489670 SetAlpha,
//   13 0x488800 SetPrimaryTextureName.
class CNIFSliderCtrl : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x4884D0): the CNIFSliderCtrl runtime-class record (0x115E150).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4884E0): the record's +0x0C dword (0x115E15C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x488640 (scalar deleting 0x488620 frees through MemCacheFree).
    virtual ~CNIFSliderCtrl();
    // slot 3 (0x488580): the CNIFSliderCtrl message map (0xE15EF0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x4886E0): reset the state (empty range, horizontal) and create the three buttons
    // (24 x 24 at the slider's origin, the thumb 2 pixels lower). AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x489490): CNIFWnd's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 21 (0x489000): resize (CGWndBase), rebuild the geometry and the border windows, and keep
    // the increment button at the right edge.
    virtual int SetExtentAlias(int cx, int cy);

    // --- CNIFTextBoard slot overrides (secondary vtable) ---
    // slot 9 (0x489670): store the current alpha.
    virtual unsigned char SetAlpha(unsigned char byAlpha);
    // slot 13 (0x488800): the track picture; for a name "<base>.ddj" the buttons take
    // "<base>_prev.ddj" / "<base>_next.ddj" / "<base>_thumb.ddj" (falling back to the common arrows and
    // scroll button), are sized to their pictures and placed: the decrement button keeps its place,
    // the increment button goes to the right edge, the thumb right of the decrement button; the thumb
    // base is taken from the thumb.
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x488590
    CNIFSliderCtrl();

    // 0x4884F0: factory create entry of the runtime-class record: MemCacheAlloc(0x3A8) + ctor; NULL
    // when the allocation fails.
    static CNIFSliderCtrl* CreateObject();
    // 0x488560: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSliderCtrl* pObject);

    // --- message-map handlers (entries of the 0xE15EF0 map, command 0 of the children 10/11/12) ---
    // 0x489680: the decrement button: one step down (reported).
    void  Decrement();
    // 0x4896A0: the increment button: one step up (reported).
    void  Increment();
    // 0x4896C0: the thumb is dragged: follow the cursor along the track and take the value there.
    void  UpdateThumbDrag();

    // 0x488F40: the track's own texture by file name (empty: none); the old one is released.
    // (Original: this in ESI.)
    void  SetTrackTexture(LString strName);
    // 0x489470: the thumb travel in pixels.
    int   SetTrackLength(int nLength) { m_nTrackLength = nLength; return nLength; }
    // 0x4894C0: clamp nPos to [min, max] and place the thumb; with bNotify report the value
    // (message 0x2806C, as a new message chain) up the window chain.
    void  SetPos(int nPos, BOOL bNotify);
    // 0x489600: the range between nFirst and nSecond (either order) with the step nStep; the value is
    // clamped and set again.
    void  SetRange(int nFirst, int nSecond, int nStep, BOOL bNotify);

    // Inline accessors (their out-of-line copies 0x4887F0 / 0x489480 / 0x4894A0 / 0x4894B0 are dead).
    CNIFButton*   GetThumb() const { return m_pThumb; }
    unsigned char SetHorizontal(unsigned char bHorizontal) { m_bHorizontal = bHorizontal; return bHorizontal; }
    int           GetMaximum() const { return m_nMax; }
    int           GetMinimum() const { return m_nMin; }
    int           GetPos() const { return m_nPos; }

    enum
    {
        CONTROL_DECREMENT = 10,
        CONTROL_INCREMENT = 11,
        CONTROL_THUMB     = 12,
    };
    enum { MSG_VALUE_CHANGED = 0x2806C };   // SetPos: BubbleMessage code

public:
    DWORD           m_adwReserved348[3]; // +0x348 never written by the slider's own code
    int             m_nThumbBase;        // +0x354 thumb start relative to the slider (x or y)
    CNIFButton*     m_pDecButton;        // +0x358 control 10
    CNIFButton*     m_pIncButton;        // +0x35C control 11
    CNIFButton*     m_pThumb;            // +0x360 control 12
    int             m_nTrackLength;      // +0x364 thumb travel in pixels
    int             m_nThumbOffset;      // +0x368 thumb offset from the thumb base
    unsigned char   m_by36C;             // +0x36C (OnCreate 0)
    unsigned char   m_pad36D[3];         // +0x36D
    int             m_nMin;              // +0x370
    int             m_nMax;              // +0x374
    int             m_nRange;            // +0x378 max - min
    int             m_nStep;             // +0x37C Decrement / Increment step
    unsigned char   m_bHorizontal;       // +0x380 (OnCreate 1)
    unsigned char   m_pad381[3];         // +0x381
    void*           m_pTrackTexture;     // +0x384 cached texture of m_strTrackTextureName
    LString         m_strTrackTextureName; // +0x388
    int             m_nPos;              // +0x3A4 the value

private:
    CNIFSliderCtrl(const CNIFSliderCtrl&);            // not defined
    CNIFSliderCtrl& operator=(const CNIFSliderCtrl&); // not defined
};

C_ASSERT(sizeof(CNIFSliderCtrl) == 0x3A8);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nThumbBase)          == 0x354);
C_ASSERT(offsetof(CNIFSliderCtrl, m_pDecButton)          == 0x358);
C_ASSERT(offsetof(CNIFSliderCtrl, m_pThumb)              == 0x360);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nTrackLength)        == 0x364);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nThumbOffset)        == 0x368);
C_ASSERT(offsetof(CNIFSliderCtrl, m_by36C)               == 0x36C);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nMin)                == 0x370);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nRange)              == 0x378);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nStep)               == 0x37C);
C_ASSERT(offsetof(CNIFSliderCtrl, m_bHorizontal)         == 0x380);
C_ASSERT(offsetof(CNIFSliderCtrl, m_pTrackTexture)       == 0x384);
C_ASSERT(offsetof(CNIFSliderCtrl, m_strTrackTextureName) == 0x388);
C_ASSERT(offsetof(CNIFSliderCtrl, m_nPos)                == 0x3A4);

// 0x0115E150: the CNIFSliderCtrl runtime-class record (defined in CNIFSliderCtrl.cpp).
extern SGWndRuntimeClass g_CNIFSliderCtrlRuntimeClass;
