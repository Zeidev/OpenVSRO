#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LWString
#include "CNIFWnd.h"

class CIFWnd;
class CIFDropDownButton;
class CNIFStatic;
class CNIFWorldMapGuideSubSlot;

// CNIFWorldMapGuideMainSlot (RTTI .?AVCNIFWorldMapGuideMainSlot@@, sriflib): one category of the world
// map guide (CNIFWorldMapGuide): a background (93), the category title (91) and an open / close button
// (92, a CIFDropDownButton); its entries (CNIFWorldMapGuideSubSlot) are kept in a list. A click tells
// the parent (message 0x2806C). sizeof 0x364 (the factory CreateObject 0x6299A0 allocates 868 bytes).
// Runtime-class record 0xEE937C (registered at 0xD6A310), base CNIFWnd.
//
// Primary vtable 0xD9A0B4 (CNIFWnd's layout); overrides:
//   0 0x6298C0 GetClassMetadataAddress   1 0x6298E0 GetClassMetadataValue   2 0x6298F0 ~CNIFWorldMapGuideMainSlot
//   3 0x6295E0 GetSharedDispatchMetadata 10 0x6295F0 OnCreate              17 0x629800 DispatchInputTree
// Secondary (CNIFTextBoard): only the destructor thunk (0x6298D0).
// Message map 0xD99F3C (no handler of its own).
class CNIFWorldMapGuideMainSlot : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x6298C0): the CNIFWorldMapGuideMainSlot runtime-class record (0xEE937C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6298E0): the record's +0x0C dword (0xEE9388, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x629880 (scalar deleting 0x6298F0 frees through MemCacheFree).
    virtual ~CNIFWorldMapGuideMainSlot();
    // slot 3 (0x6295E0): the message map 0xD99F3C.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x629600: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // slot 10 (0x6295F0): no layout of its own. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x629800): a left button press captures the mouse; its release over the captured slot
    // is a click (NotifyClicked). Handled 1, else 0.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x629910
    CNIFWorldMapGuideMainSlot();

    // 0x6299A0: factory create entry of the runtime-class record: MemCacheAlloc(0x364) + ctor; NULL
    // when the allocation fails.
    static CNIFWorldMapGuideMainSlot* CreateObject();
    // 0x6295A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFWorldMapGuideMainSlot* pObject);

    // 0x629A10 (CNIFWorldMapGuide): the background, the title (the text of strTitleKey) and the button.
    void InitializeContents(LWString strTitleKey);
    // 0x629C10: open / close the category (the button picture follows).
    void SetExpanded(bool bExpanded);
    // 0x629610 (inlined): m_bExpanded.
    bool IsExpanded() const                  { return m_bExpanded != 0; }
    // 0x629E50: pSubSlot (NULL ignored) joins the category's entries.
    void AddSubSlot(CNIFWorldMapGuideSubSlot* pSubSlot);
    // 0x6297C0: tell the parent the category was clicked (message 0x2806C).
    void NotifyClicked();

private:
    enum
    {
        CONTROL_BACKGROUND   = 93,
        CONTROL_TITLE        = 91,
        CONTROL_BUTTON       = 92,
        MSG_MAINSLOT_CLICKED = 0x2806C,
    };

    CNIFWorldMapGuideMainSlot(const CNIFWorldMapGuideMainSlot&);            // not defined
    CNIFWorldMapGuideMainSlot& operator=(const CNIFWorldMapGuideMainSlot&); // not defined

public:
    LList<CNIFWorldMapGuideSubSlot*>::Type m_listSubSlots;   // +0x348 the category's entries
    CNIFStatic*  m_pBackground;   // +0x354 control 93 (ctor NULL)
    CNIFStatic*  m_pTitle;        // +0x358 control 91 (ctor NULL)
    CIFDropDownButton* m_pButton; // +0x35C control 92 (ctor NULL)
    BYTE         m_bExpanded;     // +0x360 (ctor 0)
    BYTE         m_pad361[3];
};

C_ASSERT(sizeof(CNIFWorldMapGuideMainSlot) == 0x364);
C_ASSERT(offsetof(CNIFWorldMapGuideMainSlot, m_listSubSlots) == 0x348);
C_ASSERT(offsetof(CNIFWorldMapGuideMainSlot, m_pBackground)  == 0x354);
C_ASSERT(offsetof(CNIFWorldMapGuideMainSlot, m_pTitle)       == 0x358);
C_ASSERT(offsetof(CNIFWorldMapGuideMainSlot, m_pButton)      == 0x35C);
C_ASSERT(offsetof(CNIFWorldMapGuideMainSlot, m_bExpanded)    == 0x360);

// 0x00EE937C: the CNIFWorldMapGuideMainSlot runtime-class record (defined in CNIFWorldMapGuideMainSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFWorldMapGuideMainSlotRuntimeClass;
