#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFSlot.h"
#include "SUIEventInfo.h"

class CIFButton;
class CSOItem;
class CIFMessageBox;
class CIFSlotWithHelp;
struct SGWndRuntimeClass;

// CIFFortressMakeItemWndSlot (RTTI .?AVCIFFortressMakeItemWndSlot@@): one row of the fortress item-
// making window (CIFFortressMakeItemWnd): the item's icon slot (control 11, a CIFSlotWithHelp showing an
// owned preview CSOItem), its name (control 12) and the make button (control 13); controls 14 and 15 are
// hidden. Layout resinfo\iffortressmakeitemwndslot.txt (section "Create"); a message map of its own.
// sizeof 0x478 (the factory CreateObject 0x75BDF0 allocates 1144 bytes). Runtime-class record 0xEEBD78
// (registered at 0xD70850, deleter 0x75B880), base CIFSlot.
//
// Primary vtable 0xDB675C (CIFSlot's 49 slots); overrides:
//   0 0x75BCC0 GetClassMetadataAddress   1 0x75BCE0 GetClassMetadataValue
//   2 0x75BCF0 ~CIFFortressMakeItemWndSlot   3 0x75B8B0 GetSharedDispatchMetadata   10 0x75BB60 OnCreate
// Secondary (CTextBoard, 0xDB6714): only slot 0 0x75BCD0 (dtor thunk).
class CIFFortressMakeItemWndSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x75BCC0): the CIFFortressMakeItemWndSlot runtime-class record (0xEEBD78).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x75BCE0): the record's +0x0C dword (0xEEBD84, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x75BC40 (scalar deleting 0x75BCF0 frees through MemCacheFree): the
    // preview item (its deleting destructor), the request block.
    virtual ~CIFFortressMakeItemWndSlot();
    // slot 3 (0x75B8B0): the message map 0xDB66E0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x75BB60): the layout's children; controls 13 / 14 / 15 hidden. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x75BD10: the request block cleared, a preview CSOItem allocated (MemCacheAlloc 0x1D0).
    CIFFortressMakeItemWndSlot();

    // 0x75BDF0: factory create entry of the runtime-class record: MemCacheAlloc(0x478) + ctor; NULL
    // when the allocation fails.
    static CIFFortressMakeItemWndSlot* CreateObject();
    // 0x75B880: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressMakeItemWndSlot* pObject);

    // 0x75B8C0: the open quantity box (control BOX_ID) closed. FALSE when the box open is another one.
    char CloseQuantityBox();
    // 0x75B910 (only when no box is open or it could be closed): the make-item quantity box of
    // nType (BOX_TYPE_*) for the shown item, centred. 0.
    char OpenQuantityBox(int nType);
    // 0x75B9F0 (message map): the make button clicked: the quantity box of the forge window's mode.
    char OnMakeClicked();
    // 0x75B900: enable / disable the make button.
    void SetMakeButtonEnabled(bool bEnabled);
    // 0x75BA30: show the item dwRefItemId: its name, the preview item (id, kind flag 1, the stat rolls
    // of its type bits, the durability of its stats) in the icon slot with the item's icon, and the
    // make button. Only the id is stored while the layout has no name control. AL=1.
    char SetItem(DWORD dwRefItemId);

    // The quantity box: its control id, and its "type" for the two forge modes.
    enum { BOX_ID = 100, BOX_TYPE_SMITH = 100, BOX_TYPE_TRAINING = 101 };

    enum { CONTROL_ICON = 11, CONTROL_NAME = 12, CONTROL_MAKE = 13, CONTROL_EXTRA_A = 14,
           CONTROL_EXTRA_B = 15 };

public:
    CSOItem*     m_pItem;          // +0x36C the preview item (owned)
    CIFButton*   m_pMakeButton;    // +0x370 control 13
    CIFWnd*      m_pExtraA;        // +0x374 control 14 (hidden)
    CIFWnd*      m_pExtraB;        // +0x378 control 15 (hidden)
    CIFWnd*      m_pName;          // +0x37C control 12
    CIFSlotWithHelp* m_pIconSlot;  // +0x380 control 11
    CIFMessageBox* m_pQuantityBox; // +0x384 the open quantity box (ctor 0)
    SUIEventInfo m_request;        // +0x388 the make request
    DWORD        m_dwRefItemId;    // +0x470 the item shown (SetItem)
    DWORD        m_dw474;          // +0x474 (not initialized)

private:
    CIFFortressMakeItemWndSlot(const CIFFortressMakeItemWndSlot&);            // not defined
    CIFFortressMakeItemWndSlot& operator=(const CIFFortressMakeItemWndSlot&); // not defined
};

C_ASSERT(sizeof(CIFFortressMakeItemWndSlot) == 0x478);
C_ASSERT(offsetof(CIFFortressMakeItemWndSlot, m_pItem)       == 0x36C);
C_ASSERT(offsetof(CIFFortressMakeItemWndSlot, m_pMakeButton) == 0x370);
C_ASSERT(offsetof(CIFFortressMakeItemWndSlot, m_pName)       == 0x37C);
C_ASSERT(offsetof(CIFFortressMakeItemWndSlot, m_pIconSlot)   == 0x380);
C_ASSERT(offsetof(CIFFortressMakeItemWndSlot, m_request)     == 0x388);
C_ASSERT(offsetof(CIFFortressMakeItemWndSlot, m_dwRefItemId) == 0x470);

// 0x00EEBD78: the CIFFortressMakeItemWndSlot runtime-class record (defined in CIFFortressMakeItemWndSlot.cpp).
extern SGWndRuntimeClass g_CIFFortressMakeItemWndSlotRuntimeClass;
