#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

class CNIFEdit;
class CNIFStatic;
struct SUIEventInfo;

// CNIFGuildIntroWnd (RTTI .?AVCNIFGuildIntroWnd@@, sriflib): the "guild introduction" editor: a
// multi-line edit (1215, at most 120 characters) with a live "n / 120" counter (1216); confirming
// sends the text as a type-26 interface request (SUIEventInfo), unless the abuse filter rejects it.
// Own members +0x798..+0x7A7, sizeof 0x7A8 (factory CreateObject 0x5B45B0 allocates 1960 bytes).
// Runtime-class record 0xEE87B0 (registered at 0xD68060), base CNIFMainFrame.
//
// Primary vtable 0xD9262C (CNIFMainFrame's layout); overrides:
//   0 0x5B3E80 GetClassMetadataAddress   1 0x5B45A0 GetClassMetadataValue
//   2 0x5B9940 ~CNIFGuildIntroWnd        3 0x5B3E50 GetSharedDispatchMetadata
//   12 0x5B4AA0 UpdateChildrenAndOrder
// Message map 0xD92368, stored by its dynamic initializer: OnBindControls (0x5B9960), OnConfirmClicked
// (0x5B7210).
class CNIFGuildIntroWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5B3E80): the CNIFGuildIntroWnd runtime-class record (0xEE87B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5B45A0): the record's +0x0C dword (0xEE87BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5B95F0 (scalar deleting 0x5B9940 frees through MemCacheFree).
    virtual ~CNIFGuildIntroWnd();
    // slot 3 (0x5B3E50): the message map 0xD92368.
    virtual void* GetSharedDispatchMetadata();
    // slot 12 (0x5B4AA0): the counter shows the typed length against the 120 limit; then CNIFWnd's
    // update.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x5B3E60
    CNIFGuildIntroWnd();

    // 0x5B45B0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildIntroWnd* CreateObject();
    // 0x5B3B00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildIntroWnd* pObject);

    // --- message-map handlers ---
    // 0x5B9960: allocate the request block, set the title, bind the edit (multi-line, 120 characters,
    // as wide as its frame), the counter, the tip text (1214) and the confirm button text (1228). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5B7210: the request (type 26) takes the typed text (emptied when it is only spaces); a text
    // the abuse filter rejects shows the chat filter message, any other is sent. The window hides.
    void OnConfirmClicked();

    // 0x5B7440 (CNetProcessIn::OnFortressAnswer, the guild introduction answer): the request block takes
    // the answer's ids and text; only the guild master (CCharacterDependentData role 1) may edit it and
    // confirm (1228); the edit shows the text and takes the focus.
    void SetIntroduction(const SUIEventInfo* pInfo);

private:
    enum
    {
        CONTROL_TIP     = 1214,
        CONTROL_EDIT    = 1215,
        CONTROL_COUNTER = 1216,
        CONTROL_CONFIRM = 1228
    };
    enum { INTRODUCE_MAX_LENGTH = 120, UI_EVENT_GUILD_INTRODUCE = 26 };

public:
    SUIEventInfo* m_pEventInfo;   // +0x798 the request block (new in OnBindControls, deleted by the
                                  //        dtor when set; the constructor leaves it unset)
    CNIFEdit*     m_pEdit;        // +0x79C control 1215
    CNIFStatic*   m_pCounter;     // +0x7A0 control 1216
    DWORD         m_dw7A4;        // +0x7A4 OnBindControls 0, never read

private:
    CNIFGuildIntroWnd(const CNIFGuildIntroWnd&);            // not defined
    CNIFGuildIntroWnd& operator=(const CNIFGuildIntroWnd&); // not defined
};

C_ASSERT(sizeof(CNIFGuildIntroWnd) == 0x7A8);
C_ASSERT(offsetof(CNIFGuildIntroWnd, m_pEventInfo) == 0x798);
C_ASSERT(offsetof(CNIFGuildIntroWnd, m_dw7A4)      == 0x7A4);

// 0x00EE87B0: the CNIFGuildIntroWnd runtime-class record (defined in CNIFGuildIntroWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFGuildIntroWndRuntimeClass;
