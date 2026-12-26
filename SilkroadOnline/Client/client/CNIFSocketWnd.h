#pragma once

#include <stddef.h>           // offsetof
#include "CNIFFrame.h"

struct SGWndRuntimeClass;
class CNIFButton;
class CNIFGauge;
class CIFSlotWithHelp;
class CIFMessageBox;
class CIFDecoratedStatic;
class CSOItem;

// CNIFSocketWnd (RTTI .?AVCNIFSocketWnd@@, sriflib; source NIFEnchantWnd.cpp): the socket page of the
// alchemy window (CNIFEnchantWnd control 72). An equipment item dropped on the item slot (control 70)
// shows its three sockets (slots 83 .. 85, marks 73 / 79 / 80): "make" punches an open socket (cursor
// 174, a socket punch tool 3/3/11/10 in the inventory), "remove" empties a filled socket (cursor 175,
// a socket remover 3/3/11/9, confirmation box job 2), a socket stone (3/3/11/8) dropped on an empty
// socket inserts it (confirmation box job 3). Every operation runs the progress gauge (control 211,
// timer 1) before its request 0x716A is sent; the result packet (0x872FA0) calls OnSocketResult.
// sizeof 0x7E0 (the factory CreateObject 0x592050 allocates 2016 bytes). Runtime-class record
// 0xEE8588 (registered at 0xD67370, deleter 0x591390), base CNIFFrame.
//
// Primary vtable 0xD8EFAC (CNIFFrame's layout); overrides:
//   0 0x591870 GetClassMetadataAddress   1 0x592040 GetClassMetadataValue
//   2 0x592180 ~CNIFSocketWnd            3 0x591820 GetSharedDispatchMetadata
//   5 0x591A50 OnTimer                  28 0x59F3E0 DefaultReject (an item dropped)
// Message map 0xD8ED14 (entries stored by the dynamic initializer 0xD67380): OnBindControls
// (0x593760), OnMakeClicked (0x592BE0), OnRemoveClicked (0x592C30), OnSimpleMsgBoxResult (0x5939C0).
class CNIFSocketWnd : public CNIFFrame
{
public:
    enum
    {
        SOCKET_COUNT = 3,
    };
    // m_nState: the operation chosen / running.
    enum
    {
        STATE_IDLE   = 0,
        STATE_MAKE   = 1,   // punch an open socket (the make button)
        STATE_REMOVE = 2,   // empty a filled socket (the remove button)
        STATE_INSERT = 3,   // a socket stone goes into an empty socket
        STATE_ABORT  = 4,   // ResetOperation: the running insert is cancelled
    };
    // SetSocketSlotState states.
    enum
    {
        SOCKET_EMPTY  = 0,      // an open socket without a stone
        SOCKET_FILLED = 1,      // a stone sits in it
        SOCKET_CLOSED = 0xFF,   // not punched (its mark shows)
    };
    // SetStatusMessage texts.
    enum
    {
        STATUS_DEFAULT = 0,
        STATUS_ADD     = 1,
        STATUS_MAKE    = 2,
        STATUS_REMOVE  = 3,
    };

    // --- CNIFFrame slot overrides ---
    // slot 0 (0x591870): the CNIFSocketWnd runtime-class record (0xEE8588).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x592040): the record's +0x0C dword (0xEE8594, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x591880 (scalar deleting 0x592180 frees through MemCacheFree).
    virtual ~CNIFSocketWnd();
    // slot 3 (0x591820): the message map 0xD8ED14.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x591A50): timer 1 fills the gauge (50 ms ticks over m_dwDurationMs); when full the
    // make / remove request is sent. Timer 2 animates the effect until its frame 23 once the
    // operation is over.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 28 (0x59F3E0): an item dropped on the page (pSource: its slot, arg2: the target window): an
    // equipment item of class 11 or more with sockets goes into the item slot; a socket stone on an
    // empty, open socket asks for the insert (box job 3). Error lines in the system messages.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x591830
    CNIFSocketWnd();

    // 0x592050: factory create entry of the runtime-class record: MemCacheAlloc(0x7E0) + ctor; NULL
    // when the allocation fails.
    static CNIFSocketWnd* CreateObject();
    // 0x591390: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSocketWnd* pObject);

    // --- message-map handlers ---
    // 0x593760: the controls, the item / socket slots (kinds 168 / 25), the gauge, the effect window
    // (CIFDecoratedStatic 82, 128 x 128, 24 frames), the button tooltips. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x592BE0: "make": with an item and no cursor action, choose a socket to punch (cursor 174).
    void OnMakeClicked();
    // 0x592C30: "remove" (enabled only): during an insert it cancels it; idle with an item and no
    // cursor action, choose a socket to empty (cursor 175).
    void OnRemoveClicked();
    // 0x5939C0: the confirmation box answered: job 2 starts the removal, job 3 sends the insert; a
    // refusal cancels. The box is closed. 1.
    int  OnSimpleMsgBoxResult(DWORD wParam, int nResult);

    // --- members (also called by the enchant window, the interface and the result packet) ---
    // 0x5918A0 (CNIFEnchantWnd::CloseWindow): stop the gauge and the effect, the state becomes
    // STATE_ABORT, the cancel request is sent.
    void ResetOperation();
    // 0x591910: socket nSocket shows byState (SOCKET_*); its help target is dropped.
    void SetSocketSlotState(BYTE bySocket, BYTE byState);
    // 0x591A40 (CGInterface, closing the alchemy window): remove the NIF interface 850.
    void RemoveInterface850();
    // 0x5922E0: the make / remove buttons by the sockets and the tools in the inventory.
    void UpdateSlotButtons();
    // 0x592A60: the help line STATUS_*.
    void SetStatusMessage(BYTE byStatus);
    // 0x592B70: the chosen operation is dropped (the cursor too); the gauge empties.
    void CancelOperation();
    // 0x593190: the three sockets of pItem: closed, empty, or the stone (icon, help target = its
    // skill).
    void RefreshSocketSlots(CSOItem* pItem);
    // 0x5933D0 (CIFSlotWithHelp::OnSlotAction): socket pSlot was clicked: a make starts on an open
    // socket, a remove asks (box job 2) on a filled one; otherwise an error line.
    void OnSocketSlotSelected(CIFSlotWithHelp* pSlot);
    // 0x593630: the empty page (no item, no stones, the marks shown, the buttons disabled).
    void ResetUi();
    // 0x593CB0 (the socket result packet): byInventorySlot (0xFF: failure) holds the item after the
    // operation: the success line and sound, then the item is dropped on the page again.
    void OnSocketResult(BYTE byInventorySlot);

    // 0x5921A0 / 0x592240: the inventory holds a socket remover (3/3/11/9) / a socket punch tool
    // (3/3/11/10).
    static bool InventoryHasSocketRemover();
    static bool InventoryHasSocketPunch();
    // 0x59F250: pTarget shows a copy of pSource's item, icon, kind and help target.
    static void CopySlotItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget);

private:
    enum
    {
        CONTROL_ITEM_NAME   = 68,
        CONTROL_HELP_TEXT   = 354,
        CONTROL_ITEM_SLOT   = 70,
        CONTROL_MARK_1      = 73,
        CONTROL_MARK_2      = 79,
        CONTROL_MARK_3      = 80,
        CONTROL_SOCKET_SLOT = 83,   // 83 .. 85
        CONTROL_GAUGE       = 211,
        CONTROL_282         = 282,
        CONTROL_MAKE        = 56,
        CONTROL_REMOVE      = 57,
        CONTROL_EFFECT      = 82,   // created
    };
    enum
    {
        TIMER_PROGRESS = 1,
        TIMER_EFFECT   = 2,
        TIMER_TICK_MS  = 50,
    };

public:
    int                 m_nState;                           // +0x78C STATE_*
    DWORD               m_bBusy;                            // +0x790 an operation runs / waits for its result (ctor 0)
    DWORD               m_dw794;                            // +0x794 (OnBindControls 0)
    CNIFWnd*            m_pItemName;                        // +0x798 control 68
    CNIFWnd*            m_pHelpText;                        // +0x79C control 354
    CIFSlotWithHelp*    m_pItemSlot;                        // +0x7A0 the slot of host 70
    CIFSlotWithHelp*    m_apSocketSlots[SOCKET_COUNT];      // +0x7A4 the slots of hosts 83 .. 85
    CNIFWnd*            m_apSocketMarks[SOCKET_COUNT];      // +0x7B0 controls 73, 79, 80 (shown: not punched)
    CNIFButton*         m_pMakeButton;                      // +0x7BC control 56
    CNIFButton*         m_pRemoveButton;                    // +0x7C0 control 57
    CNIFGauge*          m_pGauge;                           // +0x7C4 control 211
    BYTE                m_bySelectedSocket;                 // +0x7C8 0xFF: none (ctor)
    BYTE                m_abyPad7C9[3];
    DWORD               m_dwDurationMs;                     // +0x7CC the gauge's run time
    DWORD               m_dwOperationArg;                   // +0x7D0 insert: the socket; remove: the stone's item id
    DWORD               m_dwRemovedSkillId;                 // +0x7D4 remove: the skill of the stone
    CIFMessageBox*      m_pConfirmBox;                      // +0x7D8 (ctor NULL)
    CIFDecoratedStatic* m_pEffect;                          // +0x7DC control 82

private:
    CNIFSocketWnd(const CNIFSocketWnd&);            // not defined
    CNIFSocketWnd& operator=(const CNIFSocketWnd&); // not defined
};

C_ASSERT(sizeof(CNIFSocketWnd) == 0x7E0);
C_ASSERT(offsetof(CNIFSocketWnd, m_nState)           == 0x78C);
C_ASSERT(offsetof(CNIFSocketWnd, m_bBusy)            == 0x790);
C_ASSERT(offsetof(CNIFSocketWnd, m_pItemName)        == 0x798);
C_ASSERT(offsetof(CNIFSocketWnd, m_pItemSlot)        == 0x7A0);
C_ASSERT(offsetof(CNIFSocketWnd, m_apSocketSlots)    == 0x7A4);
C_ASSERT(offsetof(CNIFSocketWnd, m_apSocketMarks)    == 0x7B0);
C_ASSERT(offsetof(CNIFSocketWnd, m_pMakeButton)      == 0x7BC);
C_ASSERT(offsetof(CNIFSocketWnd, m_pGauge)           == 0x7C4);
C_ASSERT(offsetof(CNIFSocketWnd, m_bySelectedSocket) == 0x7C8);
C_ASSERT(offsetof(CNIFSocketWnd, m_dwDurationMs)     == 0x7CC);
C_ASSERT(offsetof(CNIFSocketWnd, m_pConfirmBox)      == 0x7D8);
C_ASSERT(offsetof(CNIFSocketWnd, m_pEffect)          == 0x7DC);

// 0x00EE8588: the CNIFSocketWnd runtime-class record (defined in CNIFSocketWnd.cpp).
extern SGWndRuntimeClass g_CNIFSocketWndRuntimeClass;
