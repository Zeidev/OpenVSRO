#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFKeyOptionSlot (RTTI .?AVCIFKeyOptionSlot@@): one row of the key binding page of the option window
// (CIFOption_Input, layout resinfo\ifkeyoptionslot.txt): the action name (control 10) and the bound key
// (control 11, its picture shows the selection). A left-button press bubbles the row's control id.
// sizeof 0x378 (the factory CreateObject 0x6ED8B0 allocates 888 bytes). Runtime-class record 0xEEAFF8
// (registered at 0xD6DC60, deleter 0x6ED650), base CIFWnd.
//
// Primary vtable 0xDAB41C (CIFWnd's layout); overrides:
//   0 0x6ED6C0 GetClassMetadataAddress   1 0x6ED8A0 GetClassMetadataValue   2 0x6ED9A0 ~CIFKeyOptionSlot
//  10 0x6EDFF0 OnCreate                 17 0x6ED6F0 DispatchInputTree
class CIFKeyOptionSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_ACTION  = 10,
        CONTROL_KEY     = 11,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6ED6C0): the CIFKeyOptionSlot runtime-class record (0xEEAFF8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6ED8A0): the record's +0x0C dword (0xEEB004, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6ED6D0 (scalar deleting 0x6ED9A0 frees through MemCacheFree).
    virtual ~CIFKeyOptionSlot();
    // slot 10 (0x6EDFF0): the layout and the two text controls. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x6ED6F0): a left-button press bubbles the row's control id (message 0). 1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x6ED690
    CIFKeyOptionSlot();

    // 0x6ED8B0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFKeyOptionSlot* CreateObject();
    // 0x6ED650: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFKeyOptionSlot* pObject);

    // 0x6ED730: the action name.
    void SetActionLabel(const wchar_t* pszText) { m_pAction->SetText(pszText); }
    // 0x6ED740: the key control (CIFOption_Input::SetKeyLabel writes the key name into it).
    CIFWnd* GetKeyControl() const { return m_pKey; }
    // 0x6EE060: the selected / plain key picture.
    void SetSelected(BYTE bSelected);

public:
    BYTE        m_bSelected;        // +0x36C
    BYTE        m_pad36D[3];        // +0x36D
    CIFWnd*     m_pKey;             // +0x370 control 11
    CIFWnd*     m_pAction;          // +0x374 control 10

private:
    CIFKeyOptionSlot(const CIFKeyOptionSlot&);            // not defined
    CIFKeyOptionSlot& operator=(const CIFKeyOptionSlot&); // not defined
};

C_ASSERT(sizeof(CIFKeyOptionSlot) == 0x378);
C_ASSERT(offsetof(CIFKeyOptionSlot, m_bSelected) == 0x36C);
C_ASSERT(offsetof(CIFKeyOptionSlot, m_pKey)      == 0x370);
C_ASSERT(offsetof(CIFKeyOptionSlot, m_pAction)   == 0x374);

// 0x00EEAFF8: the CIFKeyOptionSlot runtime-class record (defined in CIFKeyOptionSlot.cpp).
extern SGWndRuntimeClass g_CIFKeyOptionSlotRuntimeClass;
