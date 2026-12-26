#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LWString
#include "CIFMainFrame.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFStallSlot;
class CIFSelectableArea;
class CIFScrollManager;
class CIFChatModule;
class CIFSlotWithHelp;
class CIFMessageBox;
class CIFButton;

// CIFStall (RTTI .?AVCIFStall@@, IFStall.cpp): the stall window (resinfo\ifstall.txt), the own stall or
// the one of another player: ten rows of CIFStallSlot (controls 200..209) in a scroll list (12), the
// title (10) and the owner message (11), the stall chat (3), the start / end button (4), the title and
// message change buttons (5 / 6), the trading state icon (15) and text (14), one "sell goods" tab
// (50). The owner drops inventory items on the rows and prices them through an input box; the
// changes go to the server as stall requests 0x70BA. sizeof 0x868 (the factory CreateObject 0x6BB530
// allocates 2152 bytes). Runtime-class record 0xEEA808 (registered at 0xD6C820, deleter 0x6B9630),
// base CIFMainFrame.
//
// Primary vtable 0xDA7D14 (CIFMainFrame's 50 slots); overrides:
//   0 0x6BA300 GetClassMetadataAddress   1 0x6BA320 GetClassMetadataValue   2 0x6BA330 ~CIFStall
//   3 0x6B9660 GetSharedDispatchMetadata 4 0x6B9670 ReturnMinusOneForArgument (row ids)
//  10 0x6BB5A0 OnCreate                 12 0x6BBD80 UpdateChildrenAndOrder 23 0x6B9730 SetVisible
//  28 0x6B9EC0 DefaultReject            43 0x6B96A0 CloseWindow
// Secondary (CTextBoard, 0xDA7CCC): only slot 0 (dtor thunk).
// Message map 0xDA7CAC (entries filled by the dynamic initializer 0xD6C830): OnStartEndClicked
// (0x6B9940), OnTitleChangeClicked (0x6BA8F0), OnMessageChangeClicked (0x6BA910), OnRowPriceClicked
// (0x6BA930, rows 200..), OnInputBoxResult (0x6BB0D0), OnPriceBoxResult (0x6B99A0),
// OnNetworkQuestionResult (0x6B9A20).
class CIFStall : public CIFMainFrame
{
public:
    enum { ROW_COUNT = 10, TAB_COUNT = 1 };

    // One item of the stall (an entry of m_listItems, 0x1E0 bytes): the item and its inventory slot.
    struct SStallItem
    {
        CSOItem item;               // +0x000
        DWORD   dwReserved1D0;      // +0x1D0
        DWORD   dwReserved1D4;      // +0x1D4
        BYTE    byInventorySlot;    // +0x1D8 compared with CIFStallSlot::GetInventorySlot
        BYTE    abyReserved1D9[7];
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6BA300): the CIFStall runtime-class record (0xEEA808).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6BA320): the record's +0x0C dword (0xEEA814, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6BA1F0 (scalar deleting 0x6BA330 frees through MemCacheFree).
    virtual ~CIFStall();
    // slot 3 (0x6B9660): the message map 0xDA7CAC.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6B9670): the row ids 200..209 share the message-map id 200; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6BB5A0): CIFMainFrame's, the layout and its controls, the ten rows in the scroll
    // list, the hidden sell row (210), the default owner message, the "sell goods" tab. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6BBD80): the stall items take the stack counts the rows show (CIFWnd's is not
    // called).
    virtual void UpdateChildrenAndOrder();
    // slot 23 (0x6B9730): shown: the enchant window closes and the inventory opens; hidden: the
    // inventory slots are released. Then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x6B9EC0): an item dropped on a row (arg2, a CIFStallSlot) is placed there.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x6B96A0): close the own stall (request 0x70B2) or leave another one (0x70B5); 1.
    virtual char CloseWindow();

public:
    // 0x6BA9C0
    CIFStall();

    // 0x6BB530: factory create entry of the runtime-class record: MemCacheAlloc(0x868) + ctor; NULL
    // when the allocation fails.
    static CIFStall* CreateObject();
    // 0x6B9630: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStall* pObject);

    // 0x6B97E0 (also CIFSlotWithHelp, CIFInventory, packets): the stall belongs to the local player.
    bool IsOwnStall() const;
    // 0x6B9AF0 (inlined by CGInterface 0x793B00): the open input box (INPUT_*).
    BYTE GetInputKind() const                 { return m_byInputKind; }
    // 0x6B9800 (inlined): the stall is open for trade.
    BYTE IsTrading() const                    { return m_bTrading; }

    // 0x6B96D0 (CGInterface::ToggleStallWnd): the chat and the rows empty, the inventory slots
    // released, the dimmed slots restored.
    void ResetRows();
    // 0x6B97C0 (packet 0x87A260): the item id of row nRow.
    DWORD GetRowItemRefId(int nRow);
    // 0x6B9850 (packet 0x878230): row nRow costs n64Price for dwQuantity.
    void SetRowPrice(int nRow, __int64 n64Price, DWORD dwQuantity);
    // 0x6B9890 (packet 0x87A260): no row holds an item.
    bool IsEmpty();
    // 0x6B98C0 (CGInterface::OnTimer): the reinforce charges of the shown items run down.
    void ConsumeItemCharges();
    // 0x6B9D90 (packets 0x872290 / 0x873FF0): row nRow shows pItem at n64Price; the price button is
    // enabled for the own stall while it is not trading.
    void SetRowItem(int nRow, __int64 n64Price, CSOItem* pItem);
    // 0x6BA0C0 (packet 0x872290): the stall items and the rows empty.
    void ClearItems();
    // 0x6BA370 (packets): the stall chat greets the player dwGID.
    void AddChatUser(DWORD dwGID);
    // 0x6BAAA0: the title strTitle: bLocal shows it, else it is sent (request 0x70BA type 7).
    void SetTitle(const LWString& strTitle, bool bLocal);
    // 0x6BAB20 (packets): trading starts / stops: the buttons, the rows, the state icon and text.
    void SetTrading(BYTE bTrading);
    // 0x6BAE30: the owner message strMessage: bLocal shows it, else it is sent (type 6).
    void SetMessage(const LWString& strMessage, bool bLocal);
    // 0x6BAEB0 (CGInterface, packet 0x873FF0): the owner dwOwnerGID; the own stall asks for the title
    // and enables the owner buttons, another one sets the chat target.
    void SetOwner(DWORD dwOwnerGID);
    // 0x6BAFB0 (CGInterface, packet 0x873FF0): no rows, items, title or message.
    void ResetStall();
    // 0x6BBE80 (packet 0x87A260): the player dwGID left: the chat forgets him (or every player who is
    // not around any more).
    void RemoveChatUser(DWORD dwGID);
    // 0x6BBFF0 (packet 0x87A260): drop the item of row nRow.
    void RemoveRow(int nRow);
    // 0x6BC0C0 (packet 0x872500): the item of row nRow in the inventory view and the item code in the
    // item search panel (NIF 178).
    void ShowRowItem(int nRow);

    // --- message-map handlers ---
    // 0x6B9940: the start / end button: open the stall (request type 5) or close it.
    void OnStartEndClicked();
    // 0x6B99A0: the price box closed: "ok" sends the row's price and quantity (type 1).
    int  OnPriceBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x6B9A20: the stall network question (simple box "type" 1001) closed.
    int  OnNetworkQuestionResult(DWORD wParam, int nResult);
    // 0x6BA8F0 / 0x6BA910: the title / message change buttons: the input box.
    void OnTitleChangeClicked();
    void OnMessageChangeClicked();
    // 0x6BA930: a row's price button: the price box of that row (own stall, not trading).
    void OnRowPriceClicked();
    // 0x6BB0D0: the title / message input box closed.
    int  OnInputBoxResult(CIFMessageBox* pBox, int nResult);

    enum
    {
        CONTROL_CHAT          = 3,
        CONTROL_START_END     = 4,
        CONTROL_TITLE_CHANGE  = 5,
        CONTROL_MSG_CHANGE    = 6,
        CONTROL_TITLE         = 10,
        CONTROL_MESSAGE       = 11,
        CONTROL_ROW_LIST      = 12,
        CONTROL_STATE_TEXT    = 14,
        CONTROL_STATE_ICON    = 15,
        CONTROL_TAB           = 50,
        CONTROL_ROW           = 200,     // 200 .. 209, the sell row 210
        CONTROL_INPUT_BOX     = 1000
    };
    enum { INPUT_NONE = 0, INPUT_TITLE = 1, INPUT_MESSAGE = 2, INPUT_PRICE = 3 };

private:
    // 0x6B9910: delete the open input box.
    void DestroyInputBox();
    // 0x6B9BE0: the owner placed pSource (an inventory slot) on row nRow: the sell dialog of the
    // inventory asks for the price.
    char PlaceItem(CIFSlotWithHelp* pSource, int nRow);
    // 0x6BA440: the price box of row nRow (quantity and price edits).
    char OpenPriceBox(int nRow);
    // 0x6BA7D0: the input box byKind (title 280 x 144, message 420 x 144, price: OpenPriceBox(nArg)).
    char OpenInputBox(BYTE byKind, int nArg);

public:
    BYTE                m_byInputKind;          // +0x7BC INPUT_* of the open input box
    BYTE                abyReserved7BD[3];
    CIFMessageBox*      m_pInputBox;            // +0x7C0
    LWString            m_strTitle;             // +0x7C4
    LWString            m_strMessage;           // +0x7E0
    DWORD               m_dwOwnerGID;           // +0x7FC
    BYTE                m_bTrading;             // +0x800
    BYTE                abyReserved801[3];
    CIFButton*          m_pStartEndButton;      // +0x804 control 4
    CIFButton*          m_pTitleChangeButton;   // +0x808 control 5
    CIFButton*          m_pMessageChangeButton; // +0x80C control 6
    CIFWnd*             m_pTitleText;           // +0x810 control 10
    CIFWnd*             m_pMessageText;         // +0x814 control 11
    CIFWnd*             m_pStateIcon;           // +0x818 control 15
    CIFWnd*             m_pStateText;           // +0x81C control 14
    CIFChatModule*      m_pChat;                // +0x820 control 3
    CIFScrollManager*   m_pRowList;             // +0x824 control 12
    CIFStallSlot*       m_apRows[ROW_COUNT];    // +0x828 controls 200 .. 209
    CIFStallSlot*       m_pSellRow;             // +0x850 control 210 (hidden): the item being priced
    LList<SStallItem>::Type m_listItems;        // +0x854
    CIFSelectableArea** m_apTabs;               // +0x860 new [TAB_COUNT]
    BYTE                m_bNetworkStall;        // +0x864 the stall is listed in the stall network
    BYTE                abyReserved865[3];

private:
    CIFStall(const CIFStall&);            // not defined
    CIFStall& operator=(const CIFStall&); // not defined
};

C_ASSERT(sizeof(CIFStall::SStallItem) == 0x1E0);
C_ASSERT(offsetof(CIFStall::SStallItem, byInventorySlot) == 0x1D8);
C_ASSERT(sizeof(CIFStall) == 0x868);
C_ASSERT(offsetof(CIFStall, m_byInputKind)         == 0x7BC);
C_ASSERT(offsetof(CIFStall, m_pInputBox)           == 0x7C0);
C_ASSERT(offsetof(CIFStall, m_strTitle)            == 0x7C4);
C_ASSERT(offsetof(CIFStall, m_strMessage)          == 0x7E0);
C_ASSERT(offsetof(CIFStall, m_dwOwnerGID)          == 0x7FC);
C_ASSERT(offsetof(CIFStall, m_bTrading)            == 0x800);
C_ASSERT(offsetof(CIFStall, m_pStartEndButton)     == 0x804);
C_ASSERT(offsetof(CIFStall, m_pTitleText)          == 0x810);
C_ASSERT(offsetof(CIFStall, m_pStateIcon)          == 0x818);
C_ASSERT(offsetof(CIFStall, m_pChat)               == 0x820);
C_ASSERT(offsetof(CIFStall, m_pRowList)            == 0x824);
C_ASSERT(offsetof(CIFStall, m_apRows)              == 0x828);
C_ASSERT(offsetof(CIFStall, m_pSellRow)            == 0x850);
C_ASSERT(offsetof(CIFStall, m_listItems)           == 0x854);
C_ASSERT(offsetof(CIFStall, m_apTabs)              == 0x860);
C_ASSERT(offsetof(CIFStall, m_bNetworkStall)       == 0x864);

// 0x00EEA808: the CIFStall runtime-class record (defined in CIFStall.cpp).
extern SGWndRuntimeClass g_CIFStallRuntimeClass;
