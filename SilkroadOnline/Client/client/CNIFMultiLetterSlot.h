#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFCheckBox;
class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFMultiLetterSlot (RTTI .?AVCNIFMultiLetterSlot@@, sriflib layout): one recipient row of the
// multi-letter (mail to many) window (CNIFMultiLetter, the row's parent): a check box, a kindred icon
// and a name - an alliance guild (SetAllianceGuild) or a guild member (SetGuildMember). Toggling the
// check box reports the recipient's selection to the window. The children are bound by the
// message-map handler OnBindControls. sizeof 0x4F4 (the factory CreateObject 0x5C95A0 allocates 1268
// bytes). Runtime-class record 0xEE88D0 (registered at 0xD68760), base CNIFBarWnd.
//
// Primary vtable 0xD942A4 (CNIFBarWnd's layout); overrides:
//   0 0x5C9130 GetClassMetadataAddress   1 0x5C9590 GetClassMetadataValue
//   2 0x5C9610 ~CNIFMultiLetterSlot      3 0x5C90F0 GetSharedDispatchMetadata
// Secondary (CNIFTextBoard, 0xD9425C): 0 0x5C9580 dtor thunk.
// Message map 0xD9424C (base CNIFWnd's 0xE15F38; entries 0xEB3300): OnBindControls and OnCheckToggled
// (the check box's notification), stored by the dynamic initializer 0xD68770.
class CNIFMultiLetterSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5C9130): the CNIFMultiLetterSlot runtime-class record (0xEE88D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5C9590): the record's +0x0C dword (0xEE88DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5C9140 (scalar deleting 0x5C9610 frees through MemCacheFree).
    virtual ~CNIFMultiLetterSlot();
    // slot 3 (0x5C90F0): the CNIFMultiLetterSlot message map (0xD9424C).
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5C9100
    CNIFMultiLetterSlot();

    // 0x5C95A0: factory create entry of the runtime-class record: MemCacheAlloc(0x4F4) + ctor; NULL
    // when the allocation fails.
    static CNIFMultiLetterSlot* CreateObject();
    // 0x5C9050: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMultiLetterSlot* pObject);

    // 0x5CC020 (message-map handler): bind the check box (control 75), the kindred icon (76) and the
    // name (341), hide them, then register the row with the window (CNIFMultiLetter::RegisterSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5CB680 (message-map handler, the check box's notification): report the recipient's new check
    // state to the window (CNIFMultiLetter::SetRecipientSelected).
    void OnCheckToggled();
    // 0x5C9890: the alliance guild dwGuildId (0: the row hidden) with the check state bChecked; no
    // kindred icon.
    void SetAllianceGuild(DWORD dwGuildId, unsigned char bChecked);
    // 0x5CA320: the guild member dwMemberId (0: the row hidden) with the check state bChecked and the
    // kindred icon of its character's country.
    void SetGuildMember(DWORD dwMemberId, unsigned char bChecked);

public:
    DWORD         m_dwRecipientId;   // +0x4E4 the guild or the member; 0: an empty row
    CNIFCheckBox* m_pCheck;          // +0x4E8 control 75
    CNIFStatic*   m_pKindredIcon;    // +0x4EC control 76
    CNIFStatic*   m_pName;           // +0x4F0 control 341

private:
    CNIFMultiLetterSlot(const CNIFMultiLetterSlot&);            // not defined
    CNIFMultiLetterSlot& operator=(const CNIFMultiLetterSlot&); // not defined
};

C_ASSERT(sizeof(CNIFMultiLetterSlot) == 0x4F4);
C_ASSERT(offsetof(CNIFMultiLetterSlot, m_dwRecipientId) == 0x4E4);
C_ASSERT(offsetof(CNIFMultiLetterSlot, m_pCheck)        == 0x4E8);
C_ASSERT(offsetof(CNIFMultiLetterSlot, m_pKindredIcon)  == 0x4EC);
C_ASSERT(offsetof(CNIFMultiLetterSlot, m_pName)         == 0x4F0);

// 0x00EE88D0: the CNIFMultiLetterSlot runtime-class record (defined in CNIFMultiLetterSlot.cpp).
extern SGWndRuntimeClass g_CNIFMultiLetterSlotRuntimeClass;
