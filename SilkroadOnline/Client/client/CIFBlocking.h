#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFFrame.h"

class CIFSelectableArea;

struct SGWndRuntimeClass;

// CIFBlocking (RTTI .?AVCIFBlocking@@; layout resinfo\ifblocking.txt): the block list window with two
// tabs (CIFSelectableArea controls 100 / 101, "UIIT_STT_GET_WHISPER" / "UIIT_CTL_WARENETWORK_DETAIL_TOTAL")
// over the two pages of the layout, control 20 (the whisper block list) and control 21 (the chat
// block list); a tab shows its page and hides the other. sizeof 0x7C0 (the factory CreateObject
// 0x71CB40 allocates 1984 bytes). Runtime-class record 0xEEB550 (registered at 0xD6F3B0, deleter
// 0x71C980), base CIFFrame.
//
// Primary vtable 0xDB1D2C (CIFFrame's slots); overrides:
//   0 0x71C9E0 GetClassMetadataAddress   1 0x71CB30 GetClassMetadataValue   2 0x71CBB0 ~CIFBlocking
//   3 0x71C9A0 GetSharedDispatchMetadata 10 0x71CBD0 OnCreate
// Message map 0xDB1CD4 (handlers stored by the dynamic initializer 0xD6F3B0..): OnTabClicked
// (0x71CAB0) for both tabs.
class CIFBlocking : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x71C9E0): the CIFBlocking runtime-class record (0xEEB550).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x71CB30): the record's +0x0C dword (0xEEB55C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x71C9F0 (scalar deleting 0x71CBB0 frees through MemCacheFree).
    virtual ~CIFBlocking();
    // slot 3 (0x71C9A0): the message map 0xDB1CD4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x71CBD0): CIFFrame's create, the layout, the two pages, the two tabs (76 pixels apart,
    // guild tab pictures), then the first tab selected. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x71C9B0
    CIFBlocking();

    // 0x71CB40: factory create entry of the runtime-class record: MemCacheAlloc(0x7C0) + ctor; NULL
    // when the allocation fails.
    static CIFBlocking* CreateObject();
    // 0x71C980: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFBlocking* pObject);

    // 0x71CA10: tab byTab (TAB_WHISPER / TAB_CHAT) selected and its page shown, the other tab
    // unselected and its page hidden; another value does nothing.
    void SelectTab(BYTE byTab);
    // 0x71CAB0 (message map, both tabs): the tab that sent the message is selected.
    void OnTabClicked();

    enum
    {
        TAB_WHISPER         = 0,
        TAB_CHAT            = 1,
        TAB_COUNT           = 2,

        CONTROL_WHISPER_PAGE = 20,
        CONTROL_CHAT_PAGE    = 21,
        CONTROL_TAB          = 100,     // + the tab
    };

public:
    CIFSelectableArea*  m_apTab[TAB_COUNT];     // +0x7B0 controls 100 / 101
    CIFWnd*             m_pWhisperPage;         // +0x7B8 control 20
    CIFWnd*             m_pChatPage;            // +0x7BC control 21

private:
    CIFBlocking(const CIFBlocking&);            // not defined
    CIFBlocking& operator=(const CIFBlocking&); // not defined
};

C_ASSERT(sizeof(CIFBlocking) == 0x7C0);
C_ASSERT(offsetof(CIFBlocking, m_apTab)        == 0x7B0);
C_ASSERT(offsetof(CIFBlocking, m_pWhisperPage) == 0x7B8);
C_ASSERT(offsetof(CIFBlocking, m_pChatPage)    == 0x7BC);

// 0xEEB550: the CIFBlocking runtime-class record (defined in CIFBlocking.cpp).
extern SGWndRuntimeClass g_CIFBlockingRuntimeClass;
