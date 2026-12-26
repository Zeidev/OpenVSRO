#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFGauge;
class CIFButton;
class CIFMessageBox;

// CIFTargetWindowFortressStructure (RTTI .?AVCIFTargetWindowFortressStructure@@; original
// D:\vss-od\Silkroad\Client\client\IFTargetWindowFortressStructure.cpp): the target window page of a
// fortress structure or a fortress guard / summoned monster (layout resinfo\iftw_fortressstructure.txt):
// the name (control 0), the health gauge (control 1) and the action button (control 11, a window-close
// cross). The button is shown to the owning guild's master / allowed members; it asks (a simple
// message box) to delete the structure or dismiss the summoned monster and sends the request.
// sizeof 0x388 (the factory CreateObject 0x564BA0 allocates 904 bytes). Runtime-class record 0xEE7B00
// (registered at 0xD65E60, deleter 0x5647A0), base CIFWnd. Message map 0xD8A29C (handlers registered at
// 0xD65E71 OnActionButtonClick, 0xD65E7D OnSimpleMsgBoxResult).
//
// Primary vtable 0xD8A2F4 (CIFWnd's layout); overrides: 0 0x564860 GetClassMetadataAddress,
// 1 0x564B90 GetClassMetadataValue, 2 0x564C50 ~CIFTargetWindowFortressStructure,
// 3 0x564800 GetSharedDispatchMetadata, 10 0x565480 OnCreate, 12 0x564890 UpdateChildrenAndOrder.
class CIFTargetWindowFortressStructure : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME    = 0,
        CONTROL_HEALTH  = 1,
        CONTROL_ICON    = 10,
        CONTROL_ACTION  = 11,
    };

    // m_dwActionId (SetActionId, CIFTargetWindow::SetTarget).
    enum
    {
        ACTION_NONE                 = 0,
        ACTION_DELETE_STRUCTURE     = 1,
        ACTION_DELETE_STRUCTURE_2   = 2,
        ACTION_DISMISS_SUMMONED     = 3,
    };

    // The "simple_msgbox_type" parameter of the confirm box (ShowSimpleMsgBox).
    enum
    {
        MSGBOX_DELETE_STRUCTURE     = 100,
        MSGBOX_DELETE_STRUCTURE_2   = 101,
        MSGBOX_DISMISS_SUMMONED     = 102,
    };

    // SUIEventInfo::byType of the confirmed request.
    enum
    {
        REQUEST_REMOVE_STRUCTURE    = 22,
        REQUEST_REMOVE_STRUCTURE_2  = 23,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x564860): the CIFTargetWindowFortressStructure runtime-class record (0xEE7B00).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x564B90): the record's +0x0C dword (0xEE7B0C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x564870 (scalar deleting 0x564C50 frees through MemCacheFree).
    virtual ~CIFTargetWindowFortressStructure();
    // slot 3 (0x564800): the message map 0xD8A29C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x565480): the layout, the name, the gauge (ease 0.1) and the hidden action button with
    // its close-cross pictures. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x564890): while shown: the gauge follows the target's health. CIFWnd's update is not
    // called.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x564810
    CIFTargetWindowFortressStructure();

    // 0x564BA0: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFTargetWindowFortressStructure* CreateObject();
    // 0x5647A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTargetWindowFortressStructure* pObject);

    // 0x564920: close the confirm box: through the interface when it has a simple-box id (asserting
    // it is ours), else schedule its delete.
    void CloseMessageBox();
    // 0x5649D0: the action the button offers (ACTION_*).
    void SetActionId(DWORD dwActionId) { m_dwActionId = dwActionId; }
    // 0x564CA0: the name strName in the colour dwColor.
    void SetTargetName(const LWString& strName, DWORD dwColor);
    // 0x564DF0 (CIFTargetWindow::SetTarget): show the structure dwTargetId: its health, the frame, and
    // the action button when the local player's guild may act on it.
    void SetTargetObject(DWORD dwTargetId);
    // 0x5653E0 (CIFTargetWindow::SetTarget; stdcall in the original, this in ECX): the icon picture
    // strIcon.
    void SetIconTexture(const LString& strIcon);
    // 0x565590: open the confirm box of byType (MSGBOX_*) about the target; returns the box.
    CIFMessageBox* ShowSimpleMsgBox(BYTE byType);

    // --- message-map handlers ---
    // 0x565980: the action button: the confirm box of m_dwActionId.
    void OnActionButtonClick();
    // 0x565F90: the confirm box's answer: on OK send the remove / dismiss request; then close the box.
    // AL=1.
    char OnSimpleMsgBoxResult(DWORD dwBoxId, int nResult);

public:
    DWORD               m_dwTargetId;           // +0x36C the target's GID (SetTargetObject)
    CIFWnd*             m_pName;                // +0x370 control 0
    CIFGauge*           m_pHealthGauge;         // +0x374 control 1
    CIFButton*          m_pActionButton;        // +0x378 control 11
    CIFMessageBox*      m_pMsgBox;              // +0x37C the confirm box (ShowSimpleMsgBox)
    DWORD               m_dwSimpleMsgBoxID;     // +0x380 its simple-box id (CIFMessageBox::m_dwPayloadWndId)
    DWORD               m_dwActionId;           // +0x384 ACTION_*

private:
    CIFTargetWindowFortressStructure(const CIFTargetWindowFortressStructure&);            // not defined
    CIFTargetWindowFortressStructure& operator=(const CIFTargetWindowFortressStructure&); // not defined
};

C_ASSERT(sizeof(CIFTargetWindowFortressStructure) == 0x388);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_dwTargetId)       == 0x36C);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_pName)            == 0x370);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_pHealthGauge)     == 0x374);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_pActionButton)    == 0x378);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_pMsgBox)          == 0x37C);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_dwSimpleMsgBoxID) == 0x380);
C_ASSERT(offsetof(CIFTargetWindowFortressStructure, m_dwActionId)       == 0x384);

// 0x00EE7B00: the CIFTargetWindowFortressStructure runtime-class record (defined in
// CIFTargetWindowFortressStructure.cpp).
extern SGWndRuntimeClass g_CIFTargetWindowFortressStructureRuntimeClass;
