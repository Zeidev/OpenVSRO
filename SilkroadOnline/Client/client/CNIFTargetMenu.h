#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFFrame.h"

struct SGWndRuntimeClass;

// CNIFTargetMenu (RTTI .?AVCNIFTargetMenu@@, sriflib): the popup menu over the selected player: whisper,
// exchange, add as a friend, party invitation and the player's action window; each entry closes the
// menu. The title (control 8) shows the player's name. sizeof 0x7A0 (factory CreateObject 0x60A420
// allocates 1952 bytes; the 0x14 bytes past CNIFFrame are never touched). Runtime-class record 0xEE92B8
// (registered at 0xD69C50), base CNIFFrame.
//
// Primary vtable 0xD9829C (CNIFFrame's layout); overrides:
//   0 0x60A1B0 GetClassMetadataAddress   1 0x60A410 GetClassMetadataValue
//   2 0x60A490 ~CNIFTargetMenu           3 0x60A180 GetSharedDispatchMetadata
// Secondary (CNIFTextBoard, 0xD98254): 0 0x60A400 dtor thunk.
// Message map 0xD98244 (base CNIFWnd's 0xE15F38, entries 0xEB4EC8.., stored by the dynamic initializer
// 0xD69C60): the shared stub 0x60A1E0 (`xor eax, eax; retn 8`, not ported), OnWhisperClicked
// (0x60A1F0), OnExchangeClicked (0x60A280), OnAddFriendClicked (0x60A2D0), OnPartyClicked (0x60A330),
// OnActionClicked (0x60A3D0).
class CNIFTargetMenu : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x60A1B0): the CNIFTargetMenu runtime-class record (0xEE92B8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x60A410): the record's +0x0C dword (0xEE92C4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x60A1C0 (scalar deleting 0x60A490 frees through MemCacheFree).
    virtual ~CNIFTargetMenu();
    // slot 3 (0x60A180): the message map 0xD98244.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x60A190
    CNIFTargetMenu();

    // 0x60A420: factory create entry of the runtime-class record: MemCacheAlloc(0x7A0) + ctor; NULL
    // when the allocation fails.
    static CNIFTargetMenu* CreateObject();
    // 0x60A160: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFTargetMenu* pObject);

    // --- message-map handlers: each acts on the selected player (another player than ours, a CICUser)
    // 0x60A1E0: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // and hides the menu ---
    // 0x60A1F0: start a whisper line to the player in the chat viewer and focus its input.
    void OnWhisperClicked();
    // 0x60A280: ask the player for an exchange.
    void OnExchangeClicked();
    // 0x60A2D0: ask the player to be a friend.
    void OnAddFriendClicked();
    // 0x60A330: without a party, ask the player to create one; in a party, invite the player when the
    // local player leads it or the party lets members invite (SPartyInfo::dw08 == 1).
    void OnPartyClicked();
    // 0x60A3D0: hotkey command 1003 (the player's action window).
    void OnActionClicked();

    // 0x60A4B0 (CIFMainPopup): the title text (control 8).
    void SetTargetName(LWString strName);

private:
    enum { CONTROL_TITLE = 8 };
    enum { HOTKEY_TARGET_ACTION = 1003 };

public:
    BYTE abyUnused78C[0x14];   // +0x78C (allocated, never touched)

private:
    CNIFTargetMenu(const CNIFTargetMenu&);            // not defined
    CNIFTargetMenu& operator=(const CNIFTargetMenu&); // not defined
};

C_ASSERT(sizeof(CNIFTargetMenu) == 0x7A0);
C_ASSERT(offsetof(CNIFTargetMenu, abyUnused78C) == 0x78C);

// 0x00EE92B8: the CNIFTargetMenu runtime-class record (defined in CNIFTargetMenu.cpp).
extern SGWndRuntimeClass g_CNIFTargetMenuRuntimeClass;
