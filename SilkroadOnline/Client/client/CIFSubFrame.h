#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

class CIFStatic;

// CIFSubFrame (RTTI .?AVCIFSubFrame@@): a CIFFrame with a title line: OnCreate puts a CIFStatic child
// across the top (10 px in, 7 px down, 12 px high) and the window text goes to it. Own member +0x7B0,
// sizeof 0x7B4 (factory CreateObject 0x81A670 allocates 1972 bytes). Runtime-class record 0xEECBB4
// (registered at 0xD742C0 under CIFFrame's 0xEECB14).
//
// Primary vtable 0xDD2294 (50 slots, CIFFrame's layout); overrides:
//   0 0x81A500 GetClassMetadataAddress   1 0x81A660 GetClassMetadataValue   2 0x81A6E0 ~CIFSubFrame
//  10 0x81A530 OnCreate                 45 0x81A610 SetText
// Secondary (CTextBoard): only slot 0 0x81A650 (dtor thunk).
class CIFSubFrame : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x81A500): the CIFSubFrame runtime-class record (0xEECBB4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x81A660): the record's +0x0C dword (0xEECBC0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x81A510 (scalar deleting 0x81A6E0 frees through MemCacheFree).
    virtual ~CIFSubFrame();
    // slot 10 (0x81A530): create the title static (system font 0, layout values 1 / 0), then
    // CIFFrame::OnCreate; AL=1.
    virtual char OnCreate(int nParam);
    // slot 45 (0x81A610): the text goes to the title static.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x81A490: CIFFrame(), no title yet, tile flag cleared.
    CIFSubFrame();

    // 0x81A670: factory create entry of the runtime-class record: MemCacheAlloc(0x7B4) + ctor; NULL
    // when the allocation fails.
    static CIFSubFrame* CreateObject();
    // 0x81A470: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSubFrame* pObject);

    // 0x81A620: the title static is the window under the cursor.
    bool IsTitleHovered();

public:
    CIFStatic* m_pTitle;   // +0x7B0 the title line (a child window; the window tree owns it)

private:
    CIFSubFrame(const CIFSubFrame&);            // not defined
    CIFSubFrame& operator=(const CIFSubFrame&); // not defined
};

C_ASSERT(sizeof(CIFSubFrame) == 0x7B4);
C_ASSERT(offsetof(CIFSubFrame, m_pTitle) == 0x7B0);

// 0x00EECBB4: the CIFSubFrame runtime-class record (defined in CIFSubFrame.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFSubFrameRuntimeClass;
