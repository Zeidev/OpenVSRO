#pragma once

#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

struct SGWndRuntimeClass;
class CNIFWnd;
class CNIFCheckBox;

// CNIFGuildGrantPowSlot (RTTI .?AVCNIFGuildGrantPowSlot@@, sriflib): a row of the guild grant-power
// window (CNIFGuildGrantPow): a member's kindred icon (control 231), name (68) and five rights check
// boxes (105..109, bits 0x01..0x10 of the member's rights word). Own members +0x4E4..+0x50F, sizeof
// 0x510 (factory CreateObject 0x5AA230 allocates 1296 bytes). Runtime-class record 0xEE86B0
// (registered at 0xD67960), base CNIFBarWnd.
//
// Primary vtable 0xD91A8C (CNIFBarWnd's layout); overrides:
//   0 0x5A9BC0 GetClassMetadataAddress   1 0x5AA220 GetClassMetadataValue   2 0x5AA320 ~CNIFGuildGrantPowSlot
//   3 0x5A9B50 GetSharedDispatchMetadata
// Secondary (CNIFTextBoard, 0xD91A44).
// Message map 0xD91A1C (base CNIFWnd's 0xE15F38, entries 0xEB2150): OnCheckBoxClicked (0x5AC490, five
// entries), OnBindControls (0x5AD290).
class CNIFGuildGrantPowSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5A9BC0): the CNIFGuildGrantPowSlot runtime-class record (0xEE86B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5AA220): the record's +0x0C dword (0xEE86BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A9BD0 (scalar deleting 0x5AA320 frees through MemCacheFree).
    virtual ~CNIFGuildGrantPowSlot();
    // slot 3 (0x5A9B50): the message map 0xD91A1C.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5A9B60
    CNIFGuildGrantPowSlot();

    // 0x5AA230: factory create entry of the runtime-class record: MemCacheAlloc(0x510) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildGrantPowSlot* CreateObject();
    // 0x5A9A80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildGrantPowSlot* pObject);

    // 0x5AD290 (message-map handler): bind the controls, register the row with the grant-power
    // window. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5AC490 (message-map handler): an editable row stores the toggled right in its rights word
    // and hands it to the grant-power window; a read-only row undoes the toggle.
    void OnCheckBoxClicked();
    // 0x5AC150: show the guild member dwMemberId (0: hide the icon and the check boxes): kindred icon,
    // name, and the check boxes from the rights word the window holds for the member.
    void SetMember(DWORD dwMemberId);

private:
    enum
    {
        CONTROL_ICON   = 231,
        CONTROL_NAME   = 68,
        CONTROL_RIGHT1 = 105,      // 'i'
        CONTROL_RIGHT2 = 106,
        CONTROL_RIGHT3 = 107,      // limited: refused once more than 12 rows hold it
        CONTROL_RIGHT4 = 108,
        CONTROL_RIGHT5 = 109       // 'm'
    };
    enum { MAX_RIGHT3_HOLDERS = 12 };

    void UpdateRightBit(const CNIFCheckBox* pBox, DWORD dwBit);

public:
    BYTE            m_bEditable;      // +0x4E4 (ctor 0)
    BYTE            abyReserved4E5[3];
    DWORD           m_dwMemberId;     // +0x4E8 (ctor 0)
    DWORD*          m_pdwRights;      // +0x4EC points at m_dwRights (ctor)
    DWORD           m_dwRights;       // +0x4F0 the rights bits (not set by the constructor)
    CNIFWnd*        m_pKindredIcon;   // +0x4F4 control 231 (not set by the constructor)
    CNIFWnd*        m_pName;          // +0x4F8 control 68
    CNIFCheckBox*   m_apRight[5];     // +0x4FC controls 105..109

private:
    CNIFGuildGrantPowSlot(const CNIFGuildGrantPowSlot&);            // not defined
    CNIFGuildGrantPowSlot& operator=(const CNIFGuildGrantPowSlot&); // not defined
};

C_ASSERT(sizeof(CNIFGuildGrantPowSlot) == 0x510);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_bEditable)  == 0x4E4);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_dwMemberId) == 0x4E8);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_pdwRights)  == 0x4EC);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_dwRights)   == 0x4F0);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_pKindredIcon) == 0x4F4);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_pName)        == 0x4F8);
C_ASSERT(offsetof(CNIFGuildGrantPowSlot, m_apRight)    == 0x4FC);

// 0x00EE86B0: the CNIFGuildGrantPowSlot runtime-class record (defined in CNIFGuildGrantPowSlot.cpp).
extern SGWndRuntimeClass g_CNIFGuildGrantPowSlotRuntimeClass;
