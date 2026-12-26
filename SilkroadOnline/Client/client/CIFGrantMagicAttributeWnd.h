#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"
#include "BSLib/PoolStl.h"    // LMap

class CIFGrantMagicAttributeSlot;
class CIFSlotWithHelp;
class CIFScrollManager;
class CSOItem;

// CIFGrantMagicAttributeWnd (RTTI .?AVCIFGrantMagicAttributeWnd@@): the avatar magic attribute window
// (interface window 156, resinfo\ifgrantmagicattributewnd.txt). An avatar item (TypeID 3/1/13, not the
// attribute items 13/4) dropped from the inventory onto its item slot (8) lists the attributes still
// grantable to it (CIFGrantMagicAttributeSlot, control ids 60.., in the scroll list 32); the selected
// one is requested with 0x34A9. sizeof 0x7DC (the factory CreateObject 0x80ACF0 allocates 2012 bytes).
// Runtime-class record 0xEEC9E8 (registered at 0xD73E50, deleter 0x808C30), base CIFMainFrame.
//
// Primary vtable 0xDD107C (CIFMainFrame's 50 slots); overrides:
//   0 0x80AC10 GetClassMetadataAddress   1 0x80AC30 GetClassMetadataValue
//   2 0x80ACD0 ~CIFGrantMagicAttributeWnd   3 0x808C50 GetSharedDispatchMetadata (message map 0xDD0F3C)
//   4 0x808C60 ReturnMinusOneForArgument (attribute slot ids 60..79 -> 60)   10 0x80A190 OnCreate
//   28 0x80A320 DefaultReject (an inventory item dropped)   43 0x808C90 CloseWindow
// Secondary (CTextBoard): only the dtor thunk 0x80AC20.
class CIFGrantMagicAttributeWnd : public CIFMainFrame
{
public:
    typedef LMap<int, CIFGrantMagicAttributeSlot*>::Type AttributeSlotMap;

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x80AC10): the CIFGrantMagicAttributeWnd runtime-class record (0xEEC9E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x80AC30): the record's +0x0C dword (0xEEC9F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x80AB70 (scalar deleting 0x80ACD0 frees through MemCacheFree).
    virtual ~CIFGrantMagicAttributeWnd();
    // slot 3 (0x808C50): the message map 0xDD0F3C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x808C60): the attribute slot ids 60..79 share the message-map entry of 60; -1 else.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x80A190): CIFMainFrame::OnCreate, the layouts "Create" / "OptionList", the item slot,
    // the description, the scroll list and its five row bars. AL=1.
    virtual char OnCreate(int nParam);
    // slot 28 (0x80A320): an inventory item dropped on the window: an avatar item lists its grantable
    // attributes, anything else is reported. AL=1.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x808C90): close through the interface toggle and end the NPC talk. AL=0.
    virtual char CloseWindow();

public:
    // 0x80AC40
    CIFGrantMagicAttributeWnd();

    // 0x80ACF0: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFGrantMagicAttributeWnd* CreateObject();
    // 0x808C30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGrantMagicAttributeWnd* pObject);

    // 0x8092F0: the description: the avatar part ("<hat / dress / attachment> - ") and the attributes
    // still grantable ("<count text>: <n><unit>").
    void RefreshItemDescription();
    // 0x809C10: delete every attribute slot and empty the list.
    void ClearAttributeSlots();
    // 0x80A6A0 (CIFInventory::DefaultReject): pSlot was taken away: an emptied item slot clears the
    // attribute list; the description is emptied.
    void OnItemRemoved(CGWnd* pSlot);
    // 0x80A6F0 (the 0x34A9 answer): the selected attribute of the item dwRefItemId was granted: its
    // slot goes; the description is refreshed.
    void OnAttributeRemoved(DWORD dwRefItemId);

    // --- message-map handlers ---
    // 0x808CB0: CloseWindow.
    char OnCancel();
    // 0x808CC0: Escape closes. 1 when handled.
    int  OnKeyDown(int nKey, int nParam2, int nParam3);
    // 0x80A810: select the clicked attribute slot (the message's control id).
    void OnAttributeSelected();
    // 0x80A8C0: request the selected attribute for the item (0x34A9) while it has a free attribute
    // place; reported otherwise.
    void RequestAttributeGrant();

public:
    AttributeSlotMap    m_slots;            // +0x7BC the attribute slots by control id (60..)
    CIFSlotWithHelp*    m_pItemSlot;        // +0x7C8 control 8 (slot kind 156)
    CIFScrollManager*   m_pScroll;          // +0x7CC control 32
    CIFWnd*             m_pDescription;     // +0x7D0 control 9
    int                 m_nSelectedId;      // +0x7D4 the selected slot's control id (-1: none)
    CSOItem*            m_pItem;            // +0x7D8 the dropped inventory item

private:
    CIFGrantMagicAttributeWnd(const CIFGrantMagicAttributeWnd&);            // not defined
    CIFGrantMagicAttributeWnd& operator=(const CIFGrantMagicAttributeWnd&); // not defined
};

C_ASSERT(sizeof(CIFGrantMagicAttributeWnd) == 0x7DC);
C_ASSERT(offsetof(CIFGrantMagicAttributeWnd, m_slots) == 0x7BC);
C_ASSERT(offsetof(CIFGrantMagicAttributeWnd, m_pItemSlot) == 0x7C8);
C_ASSERT(offsetof(CIFGrantMagicAttributeWnd, m_pScroll) == 0x7CC);
C_ASSERT(offsetof(CIFGrantMagicAttributeWnd, m_pDescription) == 0x7D0);
C_ASSERT(offsetof(CIFGrantMagicAttributeWnd, m_nSelectedId) == 0x7D4);
C_ASSERT(offsetof(CIFGrantMagicAttributeWnd, m_pItem) == 0x7D8);

// 0x00EEC9E8: the CIFGrantMagicAttributeWnd runtime-class record (defined in CIFGrantMagicAttributeWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGrantMagicAttributeWndRuntimeClass;
