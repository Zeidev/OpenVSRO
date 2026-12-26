#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LString
#include "CIFStatic.h"

// CIFSelectableArea (RTTI .?AVCIFSelectableArea@@): a text label with three state pictures (selected,
// unselected, disabled) used as a tab or toggle area. A left click bubbles the window's control id to
// the parent's message map; the hover messages swap in the hover picture of the text board. sizeof
// 0x3F0 (the factory CreateObject 0x64D0A0 allocates 1008 bytes). Runtime-class record 0xEE96C0
// (registered at 0xD6AF50, deleter 0x64CB50), base CIFStatic.
//
// Primary vtable 0xD9DD7C (CIFStatic's 52 slots); overrides:
//   0 0x64CE00 GetClassMetadataAddress   1 0x64CE20 GetClassMetadataValue   2 0x64D2F0 ~CIFSelectableArea
//  17 0x64CB80 DispatchInputTree        19 0x64CBB0 OnWndMessage
//  (slots 10 0x64CB70 / 13 0x64CBF0 are compiler thunks straight into CIFStatic's OnCreate /
//   DispatchEnabledPhases: inherited here.)
// Secondary (CTextBoard, 0xD9DD34): only slot 0 0x64CE10 (dtor thunk).
class CIFSelectableArea : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x64CE00): the CIFSelectableArea runtime-class record (0xEE96C0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64CE20): the record's +0x0C dword (0xEE96CC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64D110 (scalar deleting 0x64D2F0 frees through MemCacheFree).
    virtual ~CIFSelectableArea();
    // slot 17 (0x64CB80): a left button press bubbles this window's control id (message 0) to the
    // message maps up the parent chain; handled. Any other message: not handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 19 (0x64CBB0): with a hover picture, mouse enter (0x4009) shows it and mouse leave (0x400A)
    // the resting picture again; then CIFStatic's.
    virtual void OnWndMessage(const MSG* pMsg);

public:
    // 0x64CD20
    CIFSelectableArea();

    // 0x64D0A0: factory create entry of the runtime-class record: MemCacheAlloc(0x3F0) + ctor; NULL
    // when the allocation fails.
    static CIFSelectableArea* CreateObject();
    // 0x64CB50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSelectableArea* pObject);

    // 0x64CC20 (no caller in the client)
    DWORD SetUserData(DWORD dwData) { m_dwUserData = dwData; return dwData; }

    // 0x64CC30: (not while disabled) the selected picture and bold text, or the unselected picture
    // and normal text; re-aligns the text.
    void SetSelected(BYTE bSelected);
    // 0x64CCB0: disabled: the window disabled, the disabled picture and text colour; enabled again:
    // the window enabled and the last selection state restored.
    void SetDisabled(BYTE bDisabled);
    // 0x64CE30: load the three state pictures (each an empty name for none); the selected one is drawn
    // at once. Without a disabled picture the unselected one serves as disabled.
    void SetStateTextures(LString strSelected, LString strUnselected, LString strDisabled);

    BYTE IsSelected() const { return m_bSelected; }
    BYTE IsDisabled() const { return m_bDisabled; }

public:
    IDirect3DTexture9* m_pSelectedTexture;      // +0x380
    IDirect3DTexture9* m_pUnselectedTexture;    // +0x384
    IDirect3DTexture9* m_pDisabledTexture;      // +0x388
    LString            m_strSelectedTexture;    // +0x38C
    LString            m_strUnselectedTexture;  // +0x3A8
    LString            m_strDisabledTexture;    // +0x3C4
    DWORD              m_dwReserved3E0;         // +0x3E0 (no access)
    DWORD              m_dwReserved3E4;         // +0x3E4 (no access)
    DWORD              m_dwUserData;            // +0x3E8 SetUserData
    BYTE               m_bSelected;             // +0x3EC
    BYTE               m_bDisabled;             // +0x3ED
    BYTE               abyReserved3EE[2];

private:
    CIFSelectableArea(const CIFSelectableArea&);            // not defined
    CIFSelectableArea& operator=(const CIFSelectableArea&); // not defined
};

C_ASSERT(sizeof(CIFSelectableArea) == 0x3F0);
C_ASSERT(offsetof(CIFSelectableArea, m_pSelectedTexture)     == 0x380);
C_ASSERT(offsetof(CIFSelectableArea, m_pDisabledTexture)     == 0x388);
C_ASSERT(offsetof(CIFSelectableArea, m_strSelectedTexture)   == 0x38C);
C_ASSERT(offsetof(CIFSelectableArea, m_strUnselectedTexture) == 0x3A8);
C_ASSERT(offsetof(CIFSelectableArea, m_strDisabledTexture)   == 0x3C4);
C_ASSERT(offsetof(CIFSelectableArea, m_dwUserData)           == 0x3E8);
C_ASSERT(offsetof(CIFSelectableArea, m_bSelected)            == 0x3EC);
C_ASSERT(offsetof(CIFSelectableArea, m_bDisabled)            == 0x3ED);

// 0x00EE96C0: the CIFSelectableArea runtime-class record (defined in CIFSelectableArea.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFSelectableAreaRuntimeClass;
