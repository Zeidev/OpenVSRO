#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFStatic.h"

struct SGWndRuntimeClass;

// CNIFButton (RTTI .?AVCNIFButton@@, sriflib NIFButton.cpp): a push button, the NIF twin of CIFButton.
// A CNIFStatic that captures the left mouse button, swaps the text board's primary texture between
// the normal (+0xB8 of the text board), hover ("_focus", the auxiliary texture +0xBC), pressed
// ("_press") and disabled ("_disable") pictures, and reports a click (BubbleMessage with its control
// id) up the window chain. Flags make it an auto-repeat button (timers 1/2 while held) or one that also
// reports while dragged. Unlike CIFButton there is no radio / round mode, no click sound, and the
// disabled picture is derived without the game interface. sizeof 0x3BC (the factory CreateObject
// 0x4714B0 allocates 956 bytes; registration at 0xD645D0 records 0x3BC). Runtime-class record
// 0x115DEC0 (registered under CNIFStatic's 0x115E090).
//
// Primary vtable 0xE1751C (51 slots = CNIFStatic's, no new ones); overrides:
//   0 0x471490 GetClassMetadataAddress   1 0x4714A0 GetClassMetadataValue   2 0x471630 ~CNIFButton
//   3 0x471540 GetSharedDispatchMetadata 5 0x472100 OnTimer                10 0x4717A0 OnCreate
//  12 0x471E20 UpdateChildrenAndOrder   13 0x471E50 DispatchEnabledPhases  17 0x471EA0 DispatchInputTree
//  19 0x472140 OnWndMessage             23 0x4721F0 SetVisible
// Secondary (CNIFTextBoard, 0xE175EC): 0 0x4723B0 dtor thunk, 13 0x4717B0 SetPrimaryTextureName.
class CNIFButton : public CNIFStatic
{
public:
    // --- CNIFStatic slot overrides ---
    // slot 0 (0x471490): the CNIFButton runtime-class record (0x115DEC0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4714A0): the record's +0x0C dword (0x115DECC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x471650 (scalar deleting 0x471630 frees through MemCacheFree): the
    // pressed and disabled pictures are released.
    virtual ~CNIFButton();
    // slot 3 (0x471540): the CNIFButton message map (0xE15F30).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x472100): auto-repeat: timer 1 (the first delay) starts timer 2 (every 50 ms); timer 2
    // reports a click.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x4717A0): accept (AL=1); CNIFStatic's hook is not called.
    virtual char OnCreate(int nParam);
    // slot 12 (0x471E20): the per-window update (the text-board fade) only while enabled.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x471E50): CNIFStatic's (a jump).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x471EA0): the button's mouse handling (move / press / double click / release).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x472140): hover enter / leave swap the hover picture in (unless pressed or disabled);
    // then CNIFStatic's handling.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 23 (0x4721F0): show / hide with the normal picture.
    virtual int SetVisible(unsigned char bVisible);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 13 (0x4717B0): set the normal picture, and from its name ("<name>.ddj") the pressed
    // ("<name>_press.ddj"), hover ("<name>_focus.ddj") and disabled ("<name>_disable.ddj") pictures,
    // unless the name already carries that suffix.
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x471550
    CNIFButton();

    // 0x4714B0: factory create entry of the runtime-class record: MemCacheAlloc(0x3BC) + ctor; NULL
    // when the allocation fails.
    static CNIFButton* CreateObject();
    // 0x471520: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFButton* pObject);

    // 0x471DC0: enable (normal picture, font state 0) or disable (release the capture, font state 3,
    // the disabled picture).
    void  SetEnabled(bool bEnabled);
    // the BUTTON_FLAG_* bits (inline in the original; 0x4721A0, a plain store, is dead).
    DWORD AddButtonFlags(DWORD dwFlags) { m_dwButtonFlags |= dwFlags; return dwFlags; }
    bool  HasButtonFlags(DWORD dwFlags) const { return (dwFlags & m_dwButtonFlags) != 0; }
    bool  IsEnabled() const { return m_bButtonEnabled != 0; }
    // 0x471C40: the pressed picture by texture file name (empty: none); the old one is released.
    void  SetPressedTexture(LString strName);
    // 0x471D00: the disabled picture by texture file name (empty: none); the old one is released.
    void  SetDisabledTexture(LString strName);

    enum
    {
        BUTTON_FLAG_NOTIFY_DRAG = 0x01,   // report (BubbleMessage) every mouse move while held, and a
                                          // release outside the button
        BUTTON_FLAG_REPEAT      = 0x20,   // auto-repeat while held (timers 1 and 2)
    };
    enum
    {
        STATE_CAPTURED = 0x01,            // the left button went down on the button
        STATE_PRESSED  = 0x02,            // ... and the cursor is over it
    };

public:
    unsigned char m_byState;          // +0x368 STATE_* bits
    unsigned char m_pad369[3];        // +0x369
    int           m_nLastMouseX;      // +0x36C cursor of the last mouse message
    int           m_nLastMouseY;      // +0x370
    DWORD         m_dwButtonFlags;    // +0x374 BUTTON_FLAG_* bits
    unsigned char m_bButtonEnabled;   // +0x378 (ctor 1; SetEnabled)
    unsigned char m_pad379[3];        // +0x379
    void*         m_pDisabledTexture; // +0x37C cached texture of m_strDisabledName
    void*         m_pPressedTexture;  // +0x380 cached texture of m_strPressedName
    LString       m_strDisabledName;  // +0x384
    LString       m_strPressedName;   // +0x3A0

private:
    CNIFButton(const CNIFButton&);            // not defined
    CNIFButton& operator=(const CNIFButton&); // not defined
};

C_ASSERT(sizeof(CNIFButton) == 0x3BC);
C_ASSERT(offsetof(CNIFButton, m_byState)          == 0x368);
C_ASSERT(offsetof(CNIFButton, m_nLastMouseX)      == 0x36C);
C_ASSERT(offsetof(CNIFButton, m_nLastMouseY)      == 0x370);
C_ASSERT(offsetof(CNIFButton, m_dwButtonFlags)    == 0x374);
C_ASSERT(offsetof(CNIFButton, m_bButtonEnabled)   == 0x378);
C_ASSERT(offsetof(CNIFButton, m_pDisabledTexture) == 0x37C);
C_ASSERT(offsetof(CNIFButton, m_pPressedTexture)  == 0x380);
C_ASSERT(offsetof(CNIFButton, m_strDisabledName)  == 0x384);
C_ASSERT(offsetof(CNIFButton, m_strPressedName)   == 0x3A0);

// 0x0115DEC0: the CNIFButton runtime-class record (defined in CNIFButton.cpp).
extern SGWndRuntimeClass g_CNIFButtonRuntimeClass;

// 0x00E15F30: the CNIFButton message map (CNIFButton.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CNIFButtonMessageMap;
