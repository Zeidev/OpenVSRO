#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFStatic.h"

// CIFButton (RTTI .?AVCIFButton@@, source IFButton.cpp): a push button. A CIFStatic that captures the
// left mouse button, swaps its primary texture between the normal (CTextBoard +0xB4), hover ("_focus",
// the text board's auxiliary texture +0xB8), pressed ("_press") and disabled ("_disable") pictures,
// and reports a click to the window chain (BubbleMessage with its control id) with the click sound.
// Flags make it a radio button (the pressed picture stays while selected), an auto-repeat button
// (timers 1/2 while held), a round button (circular hit test) or one that also reports while dragged.
// sizeof 0x3D4 (the factory CreateObject 0x6566F0 allocates 980 bytes; registration at 0xD6B240
// records 0x3D4). Runtime-class record 0xEE9828 (registered under CIFStatic's 0xEE9720).
//
// Primary vtable 0xD9E9AC (52 slots = CIFStatic's, no new ones); overrides:
//   0 0x656560 GetClassMetadataAddress   1 0x656580 GetClassMetadataValue   2 0x656C30 ~CIFButton
//   3 0x655E80 GetSharedDispatchMetadata 5 0x655F40 OnTimer                10 0x655E90 OnCreate
//  12 0x655F20 UpdateChildrenAndOrder   13 0x655F30 DispatchEnabledPhases  17 0x656160 DispatchInputTree
//  19 0x656430 OnWndMessage             23 0x656040 SetVisible             40 0x655EA0 VirtualHook40
//  44 0x6560B0 ContainsPoint
// Secondary (CTextBoard, 0xD9E964): 0 0x656570 dtor thunk, 13 0x656880 SetPrimaryTextureName.
class CIFButton : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x656560): the CIFButton runtime-class record (0xEE9828).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x656580): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x656760 (scalar deleting 0x656C30 frees through MemCacheFree).
    virtual ~CIFButton();
    // slot 3 (0x655E80): the CIFButton message map (0xD9E8D0).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x655F40): auto-repeat: timer 1 (the first delay) starts timer 2 (every 50 ms); timer 2
    // reports a click.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x655E90): CIFStatic's (a jump).
    virtual char OnCreate(int nParam);
    // slot 12 (0x655F20): the per-window update only while enabled.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x655F30): CIFStatic's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x656160): the button's mouse handling (move / press / double click / release).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x656430): hover enter / leave swap the hover picture in (unless pressed, a radio
    // button or disabled); then CIFStatic's handling.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 23 (0x656040): show / hide with the normal picture.
    virtual int SetVisible(unsigned char bVisible);
    // slot 40 (0x655EA0): font colour slot 3 = 0xFFE6E6E6.
    virtual void VirtualHook40();
    // slot 44 (0x6560B0): the window rect, and for a round button the inscribed circle.
    virtual bool ContainsPoint(int x, int y);

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 13 (0x656880): set the normal picture, and from its name ("<name>.ddj") the pressed
    // ("<name>_press.ddj"), hover ("<name>_focus.ddj") and - with the game interface up - disabled
    // ("<name>_disable.ddj") pictures, unless the name already carries that suffix.
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x656490
    CIFButton();

    // 0x6566F0: factory create entry of the runtime-class record: MemCacheAlloc(0x3D4) + ctor; NULL
    // when the allocation fails.
    static CIFButton* CreateObject();
    // 0x655E60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFButton* pObject);

    // --- message-map handler (entry of the 0xD9E8D0 map) ---
    // 0x656060: command 0x4007 (capture changed): losing the capture while held releases the button
    // (the normal picture back unless a radio button). Handled.
    int OnCaptureChanged(int bCaptured, int lParam);

    // 0x655EC0: enable (normal picture, font state 0) or disable (release the capture, font state 3,
    // the disabled picture).
    void SetEnabled(bool bEnabled);
    // 0x655FA0 / 0x655FB0: the BUTTON_FLAG_* bits.
    DWORD AddButtonFlags(DWORD dwFlags) { m_dwButtonFlags |= dwFlags; return dwFlags; }
    bool  HasButtonFlags(DWORD dwFlags) const { return (dwFlags & m_dwButtonFlags) != 0; }
    // 0x655F10
    bool  IsEnabled() const { return m_bButtonEnabled != 0; }
    // 0x655FE0: radio buttons only (asserted): selected shows the pressed picture, else the normal one.
    void  SetRadioSelected(bool bSelected);
    // 0x656590: the pressed picture by texture file name (empty: none); the old one is released.
    void  SetPressedTexture(LString strName);
    // 0x656640: the disabled picture by texture file name (empty: none); the old one is released.
    void  SetDisabledTexture(LString strName);

    enum
    {
        BUTTON_FLAG_NOTIFY_DRAG = 0x01,   // report (BubbleMessage) every mouse move while held, and a
                                          // release outside the button
        BUTTON_FLAG_ROUND       = 0x08,   // ContainsPoint: inside the inscribed circle
        BUTTON_FLAG_RADIO       = 0x10,   // the pressed picture is the selection (SetRadioSelected)
        BUTTON_FLAG_REPEAT      = 0x20,   // auto-repeat while held (timers 1 and 2)
    };
    enum
    {
        STATE_CAPTURED = 0x01,            // the left button went down on the button
        STATE_PRESSED  = 0x02,            // ... and the cursor is over it
    };

public:
    unsigned char m_byState;          // +0x380 STATE_* bits
    unsigned char m_pad381[3];        // +0x381
    int           m_nLastMouseX;      // +0x384 cursor of the last mouse message
    int           m_nLastMouseY;      // +0x388
    DWORD         m_dwButtonFlags;    // +0x38C BUTTON_FLAG_* bits
    void*         m_pDisabledTexture; // +0x390 cached texture of m_strDisabledName
    void*         m_pPressedTexture;  // +0x394 cached texture of m_strPressedName
    LString       m_strDisabledName;  // +0x398
    LString       m_strPressedName;   // +0x3B4
    unsigned char m_bButtonEnabled;         // +0x3D0 (ctor 1; SetEnabled)
    unsigned char m_pad3D1[3];        // +0x3D1

private:
    CIFButton(const CIFButton&);            // not defined
    CIFButton& operator=(const CIFButton&); // not defined
};

C_ASSERT(sizeof(CIFButton) == 0x3D4);
C_ASSERT(offsetof(CIFButton, m_byState)          == 0x380);
C_ASSERT(offsetof(CIFButton, m_nLastMouseX)      == 0x384);
C_ASSERT(offsetof(CIFButton, m_nLastMouseY)      == 0x388);
C_ASSERT(offsetof(CIFButton, m_dwButtonFlags)    == 0x38C);
C_ASSERT(offsetof(CIFButton, m_pDisabledTexture) == 0x390);
C_ASSERT(offsetof(CIFButton, m_pPressedTexture)  == 0x394);
C_ASSERT(offsetof(CIFButton, m_strDisabledName)  == 0x398);
C_ASSERT(offsetof(CIFButton, m_strPressedName)   == 0x3B4);
C_ASSERT(offsetof(CIFButton, m_bButtonEnabled)         == 0x3D0);

// 0x00EE9828: the CIFButton runtime-class record (defined in CIFButton.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFButtonRuntimeClass;

// 0x00D9E8D0: the CIFButton message map (CIFButton.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CIFButtonMessageMap;
