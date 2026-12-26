#pragma once

#include <stddef.h>           // offsetof
#include "CNIFButton.h"

class CNIFWnd;

// CNIFMenuButton (RTTI .?AVCNIFMenuButton@@): a CNIFButton whose caption is a child label (control id
// 200, bound when its children have been created): SetText goes to that label, and the menu measures how
// far the label's text overflows the button. sizeof 0x3C0 (the factory CreateObject 0x60AF50 allocates
// 960 bytes; registration at 0xD6A010 records 0x3C0). Runtime-class record 0xEE92F8 (registered under
// CNIFButton's 0x115DEC0).
//
// Primary vtable 0xD985D4 (51 slots = CNIFButton's); overrides:
//   0 0x60ABF0 GetClassMetadataAddress   1 0x60AF40 GetClassMetadataValue   2 0x60B320 ~CNIFMenuButton
//   3 0x60ABB0 GetSharedDispatchMetadata 47 0x60AC40 SetText
// Secondary (CNIFTextBoard, 0xD9858C): 0 0x60AE00 (dtor thunk).
//
// Message map 0xD98380 {base CNIFButton's 0xE15F30, entries 0xEB53B8; handler filled by the dynamic
// initializer 0xD6A020}: message 0x8065 -> OnChildrenCreated (0x60AC20).
class CNIFMenuButton : public CNIFButton
{
public:
    // --- CNIFButton slot overrides ---
    // slot 0 (0x60ABF0): the CNIFMenuButton runtime-class record (0xEE92F8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x60AF40): the record's +0x0C dword (0xEE9304, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x60AC00 (scalar deleting 0x60B320 frees through MemCacheFree).
    virtual ~CNIFMenuButton();
    // slot 3 (0x60ABB0): the message map 0xD98380.
    virtual void* GetSharedDispatchMetadata();
    // slot 47 (0x60AC40): the text of the caption label (none: nothing). 1.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x60ABC0
    CNIFMenuButton();

    // 0x60AF50: factory create entry of the runtime-class record: MemCacheAlloc(0x3C0) + ctor; NULL
    // when the allocation fails.
    static CNIFMenuButton* CreateObject();
    // 0x60A550: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMenuButton* pObject);

    // 0x60AC20 (message 0x8065): bind the caption label, the child with control id 200. 0.
    int  OnChildrenCreated(int wParam, int lParam);
    // 0x60AC70: how many pixels the caption's laid-out text is wider than the button (0 when it fits
    // or there is no label).
    int  GetCaptionOverflow();

    enum { CONTROL_CAPTION = 200 };

public:
    CNIFWnd* m_pCaption;      // +0x3BC the caption label (ctor NULL)

private:
    CNIFMenuButton(const CNIFMenuButton&);            // not defined
    CNIFMenuButton& operator=(const CNIFMenuButton&); // not defined
};

C_ASSERT(sizeof(CNIFMenuButton) == 0x3C0);
C_ASSERT(offsetof(CNIFMenuButton, m_pCaption) == 0x3BC);

// 0x00EE92F8: the CNIFMenuButton runtime-class record (defined in CNIFMenuButton.cpp).
extern SGWndRuntimeClass g_CNIFMenuButtonRuntimeClass;
