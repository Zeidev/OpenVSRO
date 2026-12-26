#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFStretchWnd.h"

class CIFStatic;

struct SGWndRuntimeClass;

// CIFNotify (RTTI .?AVCIFNotify@@): a centred notice line (resinfo\ifnotify.txt; the
// com_notice_edge / edge2 / corner frame pieces) on a half-transparent coloured backing: ShowNotification
// shows a text for 7 s, the last 2 s fading out, then the line hides itself. The interface keeps three
// of them (controls 20 / 35 / 42) at their own heights and colours. sizeof 0x7DC (the factory
// CreateObject 0x7B3D90 allocates 2012 bytes). Runtime-class record 0xEEC208 (registered at 0xD71CD0,
// deleter 0x7B3C10), base CIFStretchWnd.
//
// Primary vtable 0xDBD19C (CIFStretchWnd's slots); overrides:
//   0 0x7B3C80 GetClassMetadataAddress   1 0x7B3D80 GetClassMetadataValue   2 0x7B3E00 ~CIFNotify
//  10 0x7B3FE0 OnCreate                 12 0x7B3E20 UpdateChildrenAndOrder 13 0x7B3CB0 DispatchEnabledPhases
// Secondary (CTextBoard): only the destructor thunk (0x7B3D70).
class CIFNotify : public CIFStretchWnd
{
public:
    // --- CIFStretchWnd slot overrides ---
    // slot 0 (0x7B3C80): the CIFNotify runtime-class record (0xEEC208).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B3D80): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B3C90 (scalar deleting 0x7B3E00 frees through MemCacheFree).
    virtual ~CIFNotify();
    // slot 10 (0x7B3FE0): the layout, the text (control 0), the frame pieces (edges and the shared corner, orientation 0); inactive. (CIFStretchWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7B3E20): while active: the frame time is taken off the time left; the last 2 s fade the alpha; at zero the line goes inactive, the text hides and the window shrinks to nothing. (CIFWnd's fade is not advanced.)
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x7B3CB0): while active: the backing in the line colour, its alpha half the text board's (0..128), then CIFStretchWnd's frame draw.
    virtual int DispatchEnabledPhases();

public:
    // 0x7B3C40
    CIFNotify();

    // 0x7B3D90: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFNotify* CreateObject();
    // 0x7B3C10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNotify* pObject);

    enum { CONTROL_TEXT = 0 };

    // 0x7B3D10 (CGInterface): the backing colour (red, green, blue).
    void SetTextColor(BYTE byRed, BYTE byGreen, BYTE byBlue);
    // 0x7B3D40 (CGInterface): the line's screen y.
    void SetVerticalPosition(int y);
    // 0x7B3EB0 (CGInterface::ShowNotificationIfNonEmpty / ...42): show pText for 7 s, centred on the
    // screen at the line's y, the frame stretched to the text.
    void ShowNotification(const LWString* pText);

private:
    // 0x7B3D50: the line is (not) active; shown / hidden accordingly.
    void SetActive(bool bActive);

public:
    CIFStatic*  m_pText;            // +0x7C4 control 0
    DWORD       m_dwRemainingMs;    // +0x7C8 time left of the notice (ctor 1000; ShowNotification 7000)
    bool        m_bActive;          // +0x7CC a notice is up (ctor false)
    BYTE        m_abyPad7CD[3];     // +0x7CD
    DWORD       m_dwReserved7D0;    // +0x7D0 not used by the class
    int         m_nPosY;            // +0x7D4 the line's screen y (ctor 0)
    BYTE        m_byRed;            // +0x7D8 the backing colour (SetTextColor)
    BYTE        m_byGreen;          // +0x7D9
    BYTE        m_byBlue;           // +0x7DA
    BYTE        m_byPad7DB;         // +0x7DB

private:
    CIFNotify(const CIFNotify&);            // not defined
    CIFNotify& operator=(const CIFNotify&); // not defined
};

C_ASSERT(sizeof(CIFNotify) == 0x7DC);
C_ASSERT(offsetof(CIFNotify, m_pText)         == 0x7C4);
C_ASSERT(offsetof(CIFNotify, m_dwRemainingMs) == 0x7C8);
C_ASSERT(offsetof(CIFNotify, m_bActive)       == 0x7CC);
C_ASSERT(offsetof(CIFNotify, m_nPosY)         == 0x7D4);
C_ASSERT(offsetof(CIFNotify, m_byRed)         == 0x7D8);

// 0xEEC208: the CIFNotify runtime-class record (defined in CIFNotify.cpp).
extern SGWndRuntimeClass g_CIFNotifyRuntimeClass;
