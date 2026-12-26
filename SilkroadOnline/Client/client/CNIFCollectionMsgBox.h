#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

// CNIFCollectionMsgBox (RTTI .?AVCNIFCollectionMsgBox@@, sriflib): the confirmation box shown when a
// collection book item is used from the inventory (res_ui\nifcollectionmsgbox.2dt, a child of
// CNIFCollectionWnd): the item's picture and name; confirming uses the inventory item (request
// 0x704C through CGInterface::SendUseItemPacket). Own members +0x798..+0x7A3, sizeof 0x7A4 (factory
// CreateObject 0x5890A0 allocates 1956 bytes). Runtime-class record 0xEE81B0 (registered at 0xD66930),
// base CNIFMainFrame.
//
// Primary vtable 0xD8DD8C (CNIFMainFrame's layout); overrides:
//   0 0x588FB0 GetClassMetadataAddress   1 0x589090 GetClassMetadataValue
//   2 0x589110 ~CNIFCollectionMsgBox     3 0x588F70 GetSharedDispatchMetadata
// Message map 0xD8DD34, stored by its dynamic initializer: OnKeyDown (0x589060),
// OnBindControls (0x588FE0), OnConfirmClicked (0x589020), OnCancelClicked (0x589050).
class CNIFCollectionMsgBox : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x588FB0): the CNIFCollectionMsgBox runtime-class record (0xEE81B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x589090): the record's +0x0C dword (0xEE81BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x588FC0 (scalar deleting 0x589110 frees through MemCacheFree).
    virtual ~CNIFCollectionMsgBox();
    // slot 3 (0x588F70): the message map 0xD8DD34.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x588F80
    CNIFCollectionMsgBox();

    // 0x5890A0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A4) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionMsgBox* CreateObject();
    // 0x588F50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionMsgBox* pObject);

    // 0x589130 (CIFSlotWithHelp::ActivateInventoryItem): ask to use the inventory item of slot nSlot,
    // the collection book item of object dwObjectId: its picture and name, the box centred and shown
    // on top. Nothing when dwObjectId is not a collection book item.
    void ShowCollectionItem(DWORD dwObjectId, int nSlot);

    // --- message-map handlers ---
    // 0x588FE0: bind the picture and the name, no slot yet. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x589020: hide the box and use the inventory item of the stored slot.
    void OnConfirmClicked();
    // 0x589050: hide the box.
    void OnCancelClicked();
    // 0x589060: Esc hides the box (handled); other keys are not handled.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);

private:
    enum
    {
        CONTROL_ICON = 9,
        CONTROL_NAME = 270
    };

public:
    CNIFWnd* m_pIcon;   // +0x798 control 9
    CNIFWnd* m_pName;   // +0x79C control 270 (not set by the constructor)
    int      m_nSlot;   // +0x7A0 the inventory slot to use (-1: none; not set by the constructor)

private:
    CNIFCollectionMsgBox(const CNIFCollectionMsgBox&);            // not defined
    CNIFCollectionMsgBox& operator=(const CNIFCollectionMsgBox&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionMsgBox) == 0x7A4);
C_ASSERT(offsetof(CNIFCollectionMsgBox, m_pIcon) == 0x798);
C_ASSERT(offsetof(CNIFCollectionMsgBox, m_nSlot) == 0x7A0);

// 0x00EE81B0: the CNIFCollectionMsgBox runtime-class record (defined in CNIFCollectionMsgBox.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFCollectionMsgBoxRuntimeClass;
