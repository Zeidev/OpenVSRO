#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"

class CIFButton;

// CIFSliderCtrl (RTTI .?AVCIFSliderCtrl@@, source IFSliderCtrl.cpp): a slider. A CIFWnd track with
// three child buttons created from the layout resinfo\ifsliderctrl.txt (ids 1 decrement, 2 increment,
// 3 thumb), a value range [min, max] with a step, and a thumb placed at the thumb base plus
// track length * (pos - min) / range; dragging the thumb, or the two buttons, change the value and
// report it (message 0x2806B) up the window chain. sizeof 0x3CC (the factory CreateObject 0x659C60
// allocates 972 bytes; registration at 0xD6B640 records 0x3CC). Runtime-class record 0xEE9948
// (registered under CIFWnd's 0xEE9808).
//
// Primary vtable 0xD9F694 (49 slots = CIFWnd's, no new ones); overrides:
//   0 0x659BD0 GetClassMetadataAddress   1 0x659BF0 GetClassMetadataValue   2 0x659CD0 ~CIFSliderCtrl
//   3 0x659550 GetSharedDispatchMetadata 4 0x659560 ReturnMinusOneForArgument (the button role)
//  10 0x6595A0 OnCreate                 13 0x659860 DispatchEnabledPhases
// Secondary (CTextBoard, 0xD9F64C): 0 0x659BE0 dtor thunk, 9 0x659890 SetAlpha,
//   13 0x65A0F0 SetPrimaryTextureName.
class CIFSliderCtrl : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x659BD0): the CIFSliderCtrl runtime-class record (0xEE9948).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x659BF0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x659C00 (scalar deleting 0x659CD0 frees through MemCacheFree).
    virtual ~CIFSliderCtrl();
    // slot 3 (0x659550): the CIFSliderCtrl message map (0xD9F640).
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x659560): the role of the child with control id pId (passed as the argument): 1
    // decrement, 2 increment, 3 thumb, -1 other.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6595A0): reset the state (no buttons, empty range, horizontal). AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x659860): CIFWnd's (a jump).
    virtual int DispatchEnabledPhases();

    // --- CTextBoard slot overrides (secondary vtable) ---
    // slot 9 (0x659890): CTextBoard's (a jump).
    virtual unsigned char SetAlpha(unsigned char byAlpha);
    // slot 13 (0x65A0F0): set the normal picture and - with the game interface up - the disabled
    // picture "<name>_disable.ddj" (unless the name already carries the suffix).
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x659B90
    CIFSliderCtrl();

    // 0x659C60: factory create entry of the runtime-class record: MemCacheAlloc(0x3CC) + ctor; NULL
    // when the allocation fails.
    static CIFSliderCtrl* CreateObject();
    // 0x659530: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSliderCtrl* pObject);

    // --- message-map handlers (entries of the 0xD9F640 map, command 1 of the children 1/2/3) ---
    // 0x659A50: the decrement button: one step down (reported).
    void  Decrement();
    // 0x659A70: the increment button: one step up (reported).
    void  Increment();
    // 0x659A90: the thumb is dragged: follow the cursor along the track and take the value there.
    void  UpdateThumbDrag();

    // 0x659610
    CIFButton* GetThumb() const { return m_pThumb; }
    // 0x659620: take the three buttons (decrement / increment auto-repeat, the thumb reports while
    // dragged) and the thumb base from the thumb's position.
    void  BindSliderControls(CIFButton* pDecButton, CIFButton* pIncButton, CIFButton* pThumb);
    // 0x6596F0: place the three buttons at offsets from the slider and take the thumb base again.
    void  PositionTrackChildren(int nDecX, int nDecY, int nIncX, int nIncY, int nThumbX, int nThumbY);
    // 0x6597D0: on a change: CGWnd's enabled state, the buttons shown / hidden with it, and the normal
    // or disabled picture.
    void  SetEnabled(bool bEnabled);
    // 0x659840: the thumb travel in pixels.
    int   SetTrackLength(int nLength) { m_nTrackLength = nLength; return nLength; }
    // 0x659850
    unsigned char SetHorizontal(unsigned char bHorizontal) { m_bHorizontal = bHorizontal; return bHorizontal; }
    // 0x659870 / 0x659880
    int   GetMaximum() const { return m_nMax; }
    int   GetMinimum() const { return m_nMin; }
    // 0x6598A0: clamp nPos to [min, max] and place the thumb; with bNotify report the value
    // (message 0x2806B, as a new message chain) up the window chain.
    void  SetPos(int nPos, BOOL bNotify);
    // 0x6599E0: the range between nFirst and nSecond (either order) with the step nStep; the value is
    // clamped into [nFirst, nSecond] and set again.
    void  SetRange(int nFirst, int nSecond, int nStep, BOOL bNotify);
    // 0x659CF0: the disabled picture by texture file name (empty: none); the old one is released.
    void  SetDisabledTexture(LString strName);
    // 0x659DA0: build the three buttons from resinfo\ifsliderctrl.txt with the given textures (an
    // empty name hides the button), size each button to its texture, and bind them.
    void  CreateTrackImages(LString strDecButton, LString strIncButton, LString strThumb);

    enum
    {
        ROLE_DECREMENT = 1,
        ROLE_INCREMENT = 2,
        ROLE_THUMB     = 3,
        ROLE_NONE      = -1,
    };
    enum { MSG_VALUE_CHANGED = 0x2806B };   // SetPos: BubbleMessage code

public:
    int             m_nDecButtonId;      // +0x36C control ids of the three buttons
    int             m_nIncButtonId;      // +0x370
    int             m_nThumbId;          // +0x374
    int             m_nThumbBase;        // +0x378 thumb start relative to the slider (x or y)
    CIFButton*      m_pDecButton;        // +0x37C
    CIFButton*      m_pIncButton;        // +0x380
    CIFButton*      m_pThumb;            // +0x384
    int             m_nTrackLength;      // +0x388 thumb travel in pixels
    int             m_nThumbOffset;      // +0x38C thumb offset from the thumb base
    unsigned char   m_by390;             // +0x390 (OnCreate 0)
    unsigned char   m_pad391[3];         // +0x391
    int             m_nMin;              // +0x394
    int             m_nMax;              // +0x398
    int             m_nRange;            // +0x39C max - min
    int             m_nStep;             // +0x3A0 Decrement / Increment step
    unsigned char   m_bHorizontal;       // +0x3A4 (OnCreate 1)
    unsigned char   m_pad3A5[3];         // +0x3A5
    void*           m_pDisabledTexture;  // +0x3A8 cached texture of m_strDisabledName
    LString         m_strDisabledName;   // +0x3AC
    int             m_nPos;              // +0x3C8 the value

private:
    CIFSliderCtrl(const CIFSliderCtrl&);            // not defined
    CIFSliderCtrl& operator=(const CIFSliderCtrl&); // not defined
};

C_ASSERT(sizeof(CIFSliderCtrl) == 0x3CC);
C_ASSERT(offsetof(CIFSliderCtrl, m_nDecButtonId)     == 0x36C);
C_ASSERT(offsetof(CIFSliderCtrl, m_nThumbBase)       == 0x378);
C_ASSERT(offsetof(CIFSliderCtrl, m_pDecButton)       == 0x37C);
C_ASSERT(offsetof(CIFSliderCtrl, m_pThumb)           == 0x384);
C_ASSERT(offsetof(CIFSliderCtrl, m_nTrackLength)     == 0x388);
C_ASSERT(offsetof(CIFSliderCtrl, m_nThumbOffset)     == 0x38C);
C_ASSERT(offsetof(CIFSliderCtrl, m_by390)            == 0x390);
C_ASSERT(offsetof(CIFSliderCtrl, m_nMin)             == 0x394);
C_ASSERT(offsetof(CIFSliderCtrl, m_nRange)           == 0x39C);
C_ASSERT(offsetof(CIFSliderCtrl, m_nStep)            == 0x3A0);
C_ASSERT(offsetof(CIFSliderCtrl, m_bHorizontal)      == 0x3A4);
C_ASSERT(offsetof(CIFSliderCtrl, m_pDisabledTexture) == 0x3A8);
C_ASSERT(offsetof(CIFSliderCtrl, m_strDisabledName)  == 0x3AC);
C_ASSERT(offsetof(CIFSliderCtrl, m_nPos)             == 0x3C8);

// 0x00EE9948: the CIFSliderCtrl runtime-class record (defined in CIFSliderCtrl.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFSliderCtrlRuntimeClass;
