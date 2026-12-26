#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFSlot.h"

// CNIFGuildNotifySlot (RTTI .?AVCNIFGuildNotifySlot@@, sriflib): the notice toggle of the guild window
// (CNIFGuildWnd, the toggle's grandparent; control 222 under 47): a two-state picture
// (gil_windo02_on / _off.ddj); a left press flips it and shows or hides the guild notice view.
// sizeof 0x34C (the factory CreateObject 0x5B4530 allocates 844 bytes). Runtime-class record 0xEE8790
// (registered at 0xD67FE0), base CNIFSlot.
//
// Primary vtable 0xD92514 (CNIFSlot's layout); overrides:
//   0 0x5B3E10 GetClassMetadataAddress   1 0x5B4520 GetClassMetadataValue
//   2 0x5B4680 ~CNIFGuildNotifySlot      3 0x5B3DD0 GetSharedDispatchMetadata
//   17 0x5B7110 DispatchInputTree
// Message map 0xD92360: one entry whose handler 0x5B3E40 returns 0 (shared stub, not ported).
class CNIFGuildNotifySlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x5B3E10): the CNIFGuildNotifySlot runtime-class record (0xEE8790).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5B4520): the record's +0x0C dword (0xEE879C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5B3E20 (scalar deleting 0x5B4680 frees through MemCacheFree).
    virtual ~CNIFGuildNotifySlot();
    // slot 3 (0x5B3DD0): the message map 0xD92360.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x5B3E40: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // slot 17 (0x5B7110): a left press flips the toggle and shows / hides the guild notice
    // (CNIFGuildWnd::ShowGuildNotice). Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5B3DE0
    CNIFGuildNotifySlot();

    // 0x5B4530: factory create entry of the runtime-class record: MemCacheAlloc(0x34C) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildNotifySlot* CreateObject();
    // 0x5B3AE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildNotifySlot* pObject);

    // 0x5B54C0 (CNIFGuildWnd): the notice title in the title label (117), cut to 400 pixels.
    void SetNoticeTitle(LWString strTitle);
    // 0x5B71B0 (CNIFGuildWnd::SetGuildNotificationChecked): set the toggle and its picture.
    void SetChecked(BYTE bChecked);

private:
    enum { CONTROL_TITLE = 117, TITLE_MAX_WIDTH = 400 };

    // The picture of the toggle state.
    void ShowStatePicture();

public:
    BYTE m_bChecked;   // +0x348
    BYTE m_pad349[3];  // +0x349

private:
    CNIFGuildNotifySlot(const CNIFGuildNotifySlot&);            // not defined
    CNIFGuildNotifySlot& operator=(const CNIFGuildNotifySlot&); // not defined
};

C_ASSERT(sizeof(CNIFGuildNotifySlot) == 0x34C);
C_ASSERT(offsetof(CNIFGuildNotifySlot, m_bChecked) == 0x348);

// 0x00EE8790: the CNIFGuildNotifySlot runtime-class record (defined in CNIFGuildNotifySlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFGuildNotifySlotRuntimeClass;
