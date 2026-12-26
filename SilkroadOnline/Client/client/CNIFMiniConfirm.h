#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

class CIFSlotWithHelp;
class CNIFTextBox;
struct SGWndRuntimeClass;

// CNIFMiniConfirm (RTTI .?AVCNIFMiniConfirm@@, sriflib): the alchemy confirmation box (dismantling /
// special reinforcement) with the item slot (control 9, a CIFSlotWithHelpEx host, slot kind 168), a
// notice text box (8) and ok (3) / cancel (4) buttons; the answer goes to the parent as command
// 0x8074 (this box, 1 ok / 0 cancel or close). sizeof 0x7B4 (factory CreateObject 0x591FD0 allocates
// 1972 bytes). Runtime-class record 0xEE8548 (registered at 0xD67210), base CNIFMainFrame.
//
// Primary vtable 0xD8EE94 (CNIFMainFrame's layout); overrides:
//   0 0x591710 GetClassMetadataAddress   1 0x591FC0 GetClassMetadataValue
//   2 0x592160 ~CNIFMiniConfirm          3 0x5916D0 GetSharedDispatchMetadata
//  43 0x591740 CloseWindow
// Message map 0xD8ED04 (stored by its dynamic initializer 0xD67220): OnBindControls (0x592840),
// OnOkClicked (0x591760), OnCancelClicked (0x591780).
class CNIFMiniConfirm : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x591710): the CNIFMiniConfirm runtime-class record (0xEE8548).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x591FC0): the record's +0x0C dword (0xEE8554, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x591720 (scalar deleting 0x592160 frees through MemCacheFree).
    virtual ~CNIFMiniConfirm();
    // slot 3 (0x5916D0): the message map 0xD8ED04.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x591740): command 0x8074 (this box, 0) to the box's own message map; 1.
    virtual char CloseWindow();

public:
    // 0x5916E0
    CNIFMiniConfirm();

    // 0x591FD0: factory create entry of the runtime-class record: MemCacheAlloc(0x7B4) + ctor; NULL
    // when the allocation fails.
    static CNIFMiniConfirm* CreateObject();
    // 0x591290: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMiniConfirm* pObject);

    // --- message-map handlers ---
    // 0x592840: the title's layout, the cancel text, the item slot emptied (kind 168), the notice box
    // in black. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x591760 / 0x591780: command 0x8074 (this box, 1 / 0) to the box's own message map.
    void OnOkClicked();
    void OnCancelClicked();

    // 0x592940 (the alchemy window): MODE_DISMANTLING / MODE_REINFORCE titles, the ok text and the
    // notice; another mode only stores it.
    void SetMode(BYTE byMode);
    // 0x5917A0 (inline): the window that opened the box (CNIFAlchemyWnd::OnActionClicked).
    void SetOwner(CNIFWnd* pOwner) { m_pOwner = pOwner; }
    // 0x59EFA0 (CNIFAlchemyWnd::OnActionClicked): the item slot shows a copy of pSource's item (stack,
    // reference id, source slot, tooltip, icon, kinds, help target); the notice shows "<name> + <plus>".
    void ShowAlchemyItem(CIFSlotWithHelp* pSource);

    enum { MODE_DISMANTLING = 1, MODE_REINFORCE = 3 };
    enum { CMD_MSGBOX_RESULT = 0x8074 };

private:
    enum { CONTROL_OK = 3, CONTROL_CANCEL = 4, CONTROL_NOTICE = 8, CONTROL_ITEM_SLOT = 9 };
    enum { SLOT_KIND_ALCHEMY = 168 };

public:
    CIFSlotWithHelp* m_pSlot;          // +0x798 control 9's item slot (ctor NULL)
    DWORD            m_adw79C[3];      // +0x79C (not touched)
    CNIFWnd*         m_pOwner;         // +0x7A8 the alchemy pane that opened the box (ctor NULL; SetOwner)
    CNIFTextBox*     m_pNotice;        // +0x7AC control 8
    BYTE             m_byMode;         // +0x7B0 MODE_*
    BYTE             abyReserved7B1[3];

private:
    CNIFMiniConfirm(const CNIFMiniConfirm&);            // not defined
    CNIFMiniConfirm& operator=(const CNIFMiniConfirm&); // not defined
};

C_ASSERT(sizeof(CNIFMiniConfirm) == 0x7B4);
C_ASSERT(offsetof(CNIFMiniConfirm, m_pSlot)   == 0x798);
C_ASSERT(offsetof(CNIFMiniConfirm, m_pOwner)  == 0x7A8);
C_ASSERT(offsetof(CNIFMiniConfirm, m_pNotice) == 0x7AC);
C_ASSERT(offsetof(CNIFMiniConfirm, m_byMode)  == 0x7B0);

// 0x00EE8548: the CNIFMiniConfirm runtime-class record (defined in CNIFMiniConfirm.cpp).
extern SGWndRuntimeClass g_CNIFMiniConfirmRuntimeClass;
