#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFFrame.h"

class CIFEdit;
class CIFStatic;

struct SGWndRuntimeClass;

// CIFGuildPointUp (RTTI .?AVCIFGuildPointUp@@): the "donate skill points to the guild" box
// (resinfo\ifguildpointup.txt): the guild's name (control 611), the player's skill points (608) and the
// amount edit (609, digits only, at most the skill points); OK (604) sends request 0x7258 with the amount,
// Cancel (605) and Esc close it. sizeof 0x7C8 (the factory CreateObject 0x70BD60 allocates 1992 bytes).
// Runtime-class record 0xEEB388 (registered at 0xD6ED00, deleter 0x70BC50), base CIFFrame.
//
// Primary vtable 0xDB06DC (CIFFrame's slots); overrides:
//   0 0x70BCA0 GetClassMetadataAddress   1 0x70BD50 GetClassMetadataValue   2 0x70BDD0 ~CIFGuildPointUp
//   3 0x70BC70 GetSharedDispatchMetadata 10 0x70BDF0 OnCreate
// Message map 0xDB0688 (entries 0xEBB4D0, dynamic initializer 0xD6ED10): control 604 -> OnOkButton
// (0x70BCD0), 605 -> OnCancelButton (0x70BD10), WM_CHAR -> OnChar (0x70BD20).
class CIFGuildPointUp : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x70BCA0): the CIFGuildPointUp runtime-class record (0xEEB388).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x70BD50): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x70BCB0 (scalar deleting 0x70BDD0 frees through MemCacheFree).
    virtual ~CIFGuildPointUp();
    // slot 3 (0x70BC70): the message map 0xDB0688.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x70BDF0): CIFFrame's create, the layout, the drag area and the controls; the guild name and the skill points shown; the amount edit limited to the skill points, centred and focused. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x70BC80
    CIFGuildPointUp();

    // 0x70BD60: factory create entry of the runtime-class record: MemCacheAlloc(0x7C8) + ctor; NULL
    // when the allocation fails.
    static CIFGuildPointUp* CreateObject();
    // 0x70BC50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildPointUp* pObject);

    enum
    {
        CONTROL_DRAG_AREA    = 10,      // created by OnCreate
        CONTROL_OK           = 604,
        CONTROL_CANCEL       = 605,
        CONTROL_POINTS       = 608,
        CONTROL_AMOUNT       = 609,
        CONTROL_GUILD_NAME   = 611,
    };

    // --- message-map handlers ---
    // 0x70BCD0 (control 604): request 0x7258 with the amount typed; the box is deleted.
    void OnOkButton();
    // 0x70BD10 (control 605): the box is deleted.
    void OnCancelButton();
    // 0x70BD20 (WM_CHAR): Esc closes the box (1); any other key is not handled (0).
    int  OnChar(int nChar, int nArg2, int nArg3);

public:
    CIFWnd*     m_pDragArea;    // +0x7B0 control 10 (a CIFDragableArea)
    CIFWnd*     m_pOkButton;    // +0x7B4 control 604
    CIFWnd*     m_pCancelButton;// +0x7B8 control 605
    CIFWnd*     m_pGuildName;   // +0x7BC control 611
    CIFStatic*  m_pPoints;      // +0x7C0 control 608
    CIFEdit*    m_pAmount;      // +0x7C4 control 609

private:
    CIFGuildPointUp(const CIFGuildPointUp&);            // not defined
    CIFGuildPointUp& operator=(const CIFGuildPointUp&); // not defined
};

C_ASSERT(sizeof(CIFGuildPointUp) == 0x7C8);
C_ASSERT(offsetof(CIFGuildPointUp, m_pDragArea) == 0x7B0);
C_ASSERT(offsetof(CIFGuildPointUp, m_pAmount)   == 0x7C4);

// 0xEEB388: the CIFGuildPointUp runtime-class record (defined in CIFGuildPointUp.cpp).
extern SGWndRuntimeClass g_CIFGuildPointUpRuntimeClass;
