#pragma once

#include <stddef.h>           // offsetof
#include "CNIFFrame.h"

class CNIFEdit;

// CNIFGuildNotifyView (RTTI .?AVCNIFGuildNotifyView@@, sriflib): the guild notice view of the guild
// window (CNIFGuildWnd, its grandparent): the notice text in a read-only multi-line edit (155, up to
// 1024 characters). Closing it unchecks the guild window's notice toggle. Own member +0x78C,
// sizeof 0x790 (factory CreateObject 0x5AA2B0 allocates 1936 bytes). Runtime-class record 0xEE86D0
// (registered at 0xD67A60), base CNIFFrame.
//
// Primary vtable 0xD91BA4 (CNIFFrame's layout); overrides:
//   0 0x5A9CD0 GetClassMetadataAddress   1 0x5AA2A0 GetClassMetadataValue
//   2 0x5AA340 ~CNIFGuildNotifyView      3 0x5A9CA0 GetSharedDispatchMetadata
// Message map 0xD91A24, stored by its dynamic initializer: OnBindControls (0x5A9D00), OnCloseClicked
// (0x5A9D90).
class CNIFGuildNotifyView : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5A9CD0): the CNIFGuildNotifyView runtime-class record (0xEE86D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5AA2A0): the record's +0x0C dword (0xEE86DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A9CE0 (scalar deleting 0x5AA340 frees through MemCacheFree).
    virtual ~CNIFGuildNotifyView();
    // slot 3 (0x5A9CA0): the message map 0xD91A24.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5A9CB0
    CNIFGuildNotifyView();

    // 0x5AA2B0: factory create entry of the runtime-class record: MemCacheAlloc(0x790) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildNotifyView* CreateObject();
    // 0x5A9AB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildNotifyView* pObject);

    // --- message-map handlers ---
    // 0x5A9D00: bind the notice edit: read-only multi-line, 1024 characters, as wide as its frame,
    // both text layout values 0. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5A9D90: uncheck the guild window's notice toggle and hide the view.
    void OnCloseClicked();

    // 0x5AAD40 (CNIFGuildWnd): the notice text.
    void SetNoticeText(LWString strText);

private:
    enum { CONTROL_NOTICE = 155, NOTICE_MAX_LENGTH = 1024 };

public:
    CNIFEdit* m_pNotice;   // +0x78C control 155 (not set by the constructor)

private:
    CNIFGuildNotifyView(const CNIFGuildNotifyView&);            // not defined
    CNIFGuildNotifyView& operator=(const CNIFGuildNotifyView&); // not defined
};

C_ASSERT(sizeof(CNIFGuildNotifyView) == 0x790);
C_ASSERT(offsetof(CNIFGuildNotifyView, m_pNotice) == 0x78C);

// 0x00EE86D0: the CNIFGuildNotifyView runtime-class record (defined in CNIFGuildNotifyView.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFGuildNotifyViewRuntimeClass;
