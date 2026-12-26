#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFStatic.h"

struct IDirect3DTexture9;

// CNIFTabButton (RTTI .?AVCNIFTabButton@@): a sriflib tab: a CNIFStatic drawn with one of three textures
// ("<base>on.ddj" selected, "off.ddj", "disable.ddj"). A release selects it: the other tabs of its group
// (the parent's CNIFTabButton children with the same group id) go back to "off" and hide their page (the
// parent's child with the tab's page id), this one shows its page and notifies the parents. Own members
// +0x368..+0x3D3, sizeof 0x3D4 (factory CreateObject 0x479E60 allocates 980 bytes). Runtime-class record
// 0x115DFC8 (registered under CNIFStatic's 0x115E090).
//
// Primary vtable 0xE17EE4 (51 slots, CNIFStatic's layout); overrides:
//   0 0x479E40 GetClassMetadataAddress   1 0x479E50 GetClassMetadataValue   2 0x47A000 ~CNIFTabButton
//   3 0x479EF0 GetSharedDispatchMetadata 10 0x47A1E0 OnCreate               17 0x47A240 DispatchInputTree
//  42 0x47A470 OnContentChanged
// Secondary (CNIFTextBoard): only slot 0 0x47A9D0 (dtor thunk).
class CNIFTabButton : public CNIFStatic
{
public:
    // --- CNIFStatic slot overrides ---
    // slot 0 (0x479E40): the CNIFTabButton runtime-class record (0x115DFC8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x479E50): the record's +0x0C dword (0x115DFD4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x47A020 (scalar deleting 0x47A000 frees through MemCacheFree).
    virtual ~CNIFTabButton();
    // slot 3 (0x479EF0): the message map 0xE15F18.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x47A1E0): AL=1, nothing else.
    virtual char OnCreate(int nParam);
    // slot 17 (0x47A240): a left button release selects the tab (see the class comment); always handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 42 (0x47A470): CNIFStatic's, then a vertically centred text is re-centred 3 px lower.
    virtual void OnContentChanged();

public:
    // 0x479F00: CNIFStatic(), no group, no page (-1), no textures.
    CNIFTabButton();

    // 0x479E60: factory create entry of the runtime-class record: MemCacheAlloc(0x3D4) + ctor; NULL
    // when the allocation fails.
    static CNIFTabButton* CreateObject();
    // 0x479ED0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFTabButton* pObject);

    // 0x47A1F0 (no callers; the window in EAX): the group and the page of the tab.
    void SetTabGroup(int nGroupId, int nPageId) { m_nGroupId = nGroupId; m_nPageId = nPageId; }
    // 0x47A950: draw the tab selected ("on", font state flag 2) or not ("off"); nothing while locked.
    void SetSelected(unsigned char bSelected);
    // 0x47A200: SetSelected, and show / hide the tab's page.
    void SetActive(unsigned char bActive);
    // 0x47A4E0 (this in ESI): the three textures from a base name: its part up to the last '_' plus
    // "on.ddj" / "off.ddj" / "disable.ddj" (a missing "disable" falls back to "off"); the window shows
    // "off". A name of 4 characters or fewer changes nothing.
    void SetTextureSetFromBaseName(LString strBaseName);

public:
    int                m_nGroupId;          // +0x368 the tab group (0)
    int                m_nPageId;           // +0x36C control id of the page the tab shows (-1)
    IDirect3DTexture9* m_pTexOn;            // +0x370 the selected texture (texture cache)
    IDirect3DTexture9* m_pTexOff;           // +0x374 the normal texture
    IDirect3DTexture9* m_pTexDisable;       // +0x378 the disabled texture (not drawn here)
    LString            m_strOnName;         // +0x37C cache names of the loaded textures
    LString            m_strOffName;        // +0x398
    LString            m_strDisableName;    // +0x3B4
    unsigned char      m_bSelected;         // +0x3D0
    unsigned char      m_bLocked;           // +0x3D1 the state does not change (no writer in the binary)
    unsigned char      m_pad3D2[2];         // +0x3D2

private:
    CNIFTabButton(const CNIFTabButton&);            // not defined
    CNIFTabButton& operator=(const CNIFTabButton&); // not defined
};

C_ASSERT(sizeof(CNIFTabButton) == 0x3D4);
C_ASSERT(offsetof(CNIFTabButton, m_nGroupId)       == 0x368);
C_ASSERT(offsetof(CNIFTabButton, m_nPageId)        == 0x36C);
C_ASSERT(offsetof(CNIFTabButton, m_pTexOn)         == 0x370);
C_ASSERT(offsetof(CNIFTabButton, m_pTexDisable)    == 0x378);
C_ASSERT(offsetof(CNIFTabButton, m_strOnName)      == 0x37C);
C_ASSERT(offsetof(CNIFTabButton, m_strOffName)     == 0x398);
C_ASSERT(offsetof(CNIFTabButton, m_strDisableName) == 0x3B4);
C_ASSERT(offsetof(CNIFTabButton, m_bSelected)      == 0x3D0);
C_ASSERT(offsetof(CNIFTabButton, m_bLocked)        == 0x3D1);

// 0x0115DFC8: the CNIFTabButton runtime-class record (defined in CNIFTabButton.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFTabButtonRuntimeClass;
