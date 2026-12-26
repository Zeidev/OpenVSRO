#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFButton.h"

// CIFDropDownButton (RTTI .?AVCIFDropDownButton@@, vftable 0xD9ED6C, CTextBoard vftable 0xD9ED24;
// sizeof 0x42C -- the factory CreateObject 0x657350 allocates 1068 bytes). Direct base CIFButton at +0.
// A toggle button (the expand / collapse button of the quest and world-map guide lists): every click
// flips m_bExpanded and the button shows the expanded or the collapsed picture.
//
// Vtable overrides: 0 0x657320 GetClassMetadataAddress   1 0x657340 GetClassMetadataValue
//   2 0x6576A0 ~CIFDropDownButton   17 0x6571E0 DispatchInputTree
// CTextBoard: 0 0x657330 (dtor thunk)   13 0x657490 SetPrimaryTextureName
class CIFDropDownButton : public CIFButton
{
public:
    // slot 0 (0x657320): the CIFDropDownButton runtime-class record (0x00EE9888).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x657340): the record's +0x0C dword (0x00EE9894, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x657570 (the pictures emptied, ~CIFButton); scalar deleting thunk
    // 0x6576A0 frees through MemCacheFree.
    virtual ~CIFDropDownButton();
    // slot 17 (0x6571E0): a left press captures the mouse and shows the pressed picture; the release
    // over the button flips m_bExpanded, restores the normal picture and reports the click to the
    // parents. 1 for the two button messages, 0 for the others.
    virtual char DispatchInputTree(MSG* pMsg);
    // CTextBoard slot 13 (0x657490): the CIFButton picture; any picture other than the expanded one
    // becomes the collapsed picture.
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x6572C0: CIFButton ctor, the empty pictures, collapsed.
    CIFDropDownButton();

    // 0x657350: factory create entry: MemCacheAlloc(0x42C) + ctor; NULL when the allocation fails.
    static CIFDropDownButton* CreateObject();
    // 0x6571C0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDropDownButton* pObject);

    // 0x6573C0: expanded / collapsed: the matching picture.
    void SetExpanded(BYTE bExpanded);
    // 0x657420: the picture of the expanded state.
    void SetExpandedPicture(LString strPicture);

    BYTE IsExpanded() const { return m_bExpanded; }

public:
    LString     m_strExpandedPicture;    // +0x3D4
    LString     m_strUnused3F0;          // +0x3F0 emptied by the constructor / destructor only
    LString     m_strCollapsedPicture;   // +0x40C
    BYTE        m_bExpanded;             // +0x428
    BYTE        abReserved429[3];

private:
    CIFDropDownButton(const CIFDropDownButton&);              // not defined
    CIFDropDownButton& operator=(const CIFDropDownButton&);   // not defined
};

// 0x00EE9888: the CIFDropDownButton runtime-class record (defined in CIFDropDownButton.cpp).
extern SGWndRuntimeClass g_CIFDropDownButtonRuntimeClass;

C_ASSERT(offsetof(CIFDropDownButton, m_strExpandedPicture)  == 0x3D4);
C_ASSERT(offsetof(CIFDropDownButton, m_strCollapsedPicture) == 0x40C);
C_ASSERT(offsetof(CIFDropDownButton, m_bExpanded)           == 0x428);
C_ASSERT(sizeof(CIFDropDownButton)                          == 0x42C);
