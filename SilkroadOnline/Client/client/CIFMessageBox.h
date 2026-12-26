#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString / LWString / LHashMap
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CIFFrame.h"
#include "SUIEventInfo.h"

class CIFStatic;
class CIFButton;
class CIFEdit;
class CIFTextBox;

// CIFMessageBox (RTTI .?AVCIFMessageBox@@, source IFMessageBox.cpp): the general message / question
// box of the game. A framed window (resinfo\ifmessagebox.txt section "Create", frame
// interface\messagebox\msgbox2_window_) with a title and a drag area. Two independent switches shape
// it: SwitchBoxType loads one control layout ("MsgBoxINIF", "MsgBoxStore", ... sections of the
// layout file), SetupMessageBox fills it for one message type (the texts, sizes and button
// positions). The buttons notify a target window (m_pNotifyTarget, else the parent) with commands
// 0x8074 .. 0x8077. sizeof 0xCA0: the factory CreateObject (0x644960) allocates 3232 bytes.
// Runtime-class record 0xEE95A0 (registered at 0xD6ABF0 under CIFFrame's 0xEECB14).
//
// Primary vtable 0xD9B9CC (50 slots = CIFFrame's); overrides:
//   0 0x640EE0 GetClassMetadataAddress   1 0x640F00 GetClassMetadataValue   2 0x641380 ~CIFMessageBox
//   3 0x63B410 GetSharedDispatchMetadata 5 0x63BF40 OnTimer                 10 0x63E380 OnCreate
//  12 0x63D340 UpdateChildrenAndOrder   21 0x63B5E0 SetExtentAlias         23 0x63B630 SetVisible
//  45 0x63B600 SetText
// Secondary (CTextBoard, 0xD9B984): only slot 0 0x640EF0 (dtor thunk).
class CIFMessageBox : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x640EE0): the CIFMessageBox runtime-class record (0xEE95A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x640F00): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x640D60 (scalar deleting 0x641380 frees through MemCacheFree).
    virtual ~CIFMessageBox();
    // slot 3 (0x63B410): the CIFMessageBox message map (0xD9B174).
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x640F10: control 52: show the confirm point.
    void OnConfirmPointClicked();
    // 0x63BFA0: the extra text (300): an empty handler.
    void OnExtraTextClicked();
    // 0x63BFB0: control 301: an empty handler.
    void OnControl301Clicked();
    // slot 5 (0x63BF40): timer 10 (the auto-close / answer timeout): kill it, then answer a party
    // join request (type 14) with "yes" or close the box.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x63E380): build the box: the "Create" layout, the frame, the title (child 1000) and
    // the drag area (child 1001). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x63D340): per-frame update of the input layouts: read the numbers typed in the
    // edits (clamped to their limits) and show the resulting total. Replaces the CIFWnd fade update.
    virtual void UpdateChildrenAndOrder();
    // slot 21 (0x63B5E0): CIFTileWnd's resize, then LayoutChildren.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 23 (0x63B630): show: quantity 1, the open sound, bring to front; hide: the close sound.
    virtual int SetVisible(unsigned char bVisible);
    // slot 45 (0x63B600): the title text.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x6442B0
    CIFMessageBox();

    // 0x644960: factory create entry of the runtime-class record: MemCacheAlloc(0xCA0) + ctor; NULL
    // when the allocation fails.
    static CIFMessageBox* CreateObject();
    // 0x63B3B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMessageBox* pObject);

    // --- layout / message type ---
    // 0x643C20: remove the controls of the current layout, reset the dialog state and load layout
    // byLayout (LAYOUT_*; 0 = none).
    void  SwitchBoxType(BYTE byLayout);
    // 0x644C90: fill the box for message type nType (MSGBOX_*). dwParam is kept as the "default"
    // parameter; its meaning depends on the type (flags, a record pointer, the plain function a
    // MSGBOX_NO_ACCOUNT box calls, ...).
    void  SetupMessageBox(int nType, DWORD_PTR dwParam);
    // 0x63B4D0: forget the current layout's controls and values.
    void  ResetDialogState();
    // 0x63B420: place the title and the drag area, size the layout's main child (child 0).
    void  LayoutChildren();
    // 0x63BA10: stretch the three labels over the box and centre the visible buttons in a row.
    void  LayoutButtons();
    // 0x63E650: show (load "ConfirmPoint", child 400) or remove the confirm-point controls.
    void  ShowConfirmPoint(char bShow);

    // --- named parameters ---
    // 0x644410: params[strName] = dwValue.
    void  SetParam(const char* pszName, DWORD_PTR dwValue);
    // 0x641DB0: params[strName], -1 when absent.
    DWORD_PTR GetParam(const char* pszName);
    // 0x644650: start the close timer 10: 10 s for "simple_msgbox_type" 4, 15 s for 8, else 30 s.
    void  StartAutoCloseTimer();

    // --- setters ---
    // 0x63B5B0: the window notified by the buttons (NULL: the parent); a target brings the box to
    // the top-level list.
    void  SetNotifyTarget(CGWnd* pTarget);
    // 0x63B980
    void  SetUserParams(DWORD dwParam1, DWORD dwParam2);
    // 0x63BD30
    void  SetUnitPrice(__int64 nUnitPrice) { m_nUnitPrice = nUnitPrice; }
    // 0x63C240: the price of lump-buy row nIndex (SetMessageType 21; 0 hides the row).
    void  SetRowPrice(int nIndex, __int64 nPrice);
    // 0x63E6E0: the maximum quantity; hides the confirm-point controls.
    void  SetMaximumQuantity(int nMaximum);
    // 0x63BC00: the number shown in the third label.
    void  SetNumber(int nNumber);
    // 0x63BC80: input mode 2 shows the two quantity edits; 3 hides them (and the second pair).
    void  SetInputMode(int nMode);
    // 0x63BEA0: the layout values of the simple layout's text box.
    void  SetTextBoxLayout(int nLayoutValue1, int nLayoutValue2);
    // 0x63BD60: quantity * unit price, minus the discount (m_fDiscountRate).
    unsigned __int64 CalculateTotalPrice() const;
    // 0x63C1C0: the checked radio box of the mentor layout: 1 or 2, 0 for none.
    int   GetSelectedRadio();
    // 0x63C8A0 (CIFFriend, CNIFFriendWnd): the input edit (+0x8F8) shows strText.
    void  SetInputText(const LWString& strText);
    // 0x63D1C0: a copy of the typed text.
    LWString GetInputText() const { return m_wstrInputText; }

    // --- button handlers (message-map entries) ---
    // 0x63BFD0: OK: command 0x8074 to the target, hide.
    void  OnButtonOk();
    // 0x63BC50: same as OnButtonOk (numeric boxes).
    void  CancelNumericMessage();
    // 0x63BE30: command 0x8075 (no argument), hide.
    void  CancelStringMessage();
    // 0x63BE60: hide, then command 0x8076.
    void  CancelSecondNumericMessage();
    // 0x63BEE0: command 0x8077 with the payload window id (+0x914), hide.
    void  CancelPayloadMessage();
    // 0x63C190: command 0x8077, hide.
    void  OnButtonYes();
    // 0x63DDF0: copy the text of child 513 into the input text, command 0x8077 with 1.
    void  OnButtonYesText();
    // 0x6444C0: params["string"] = the input edit's text pointer; command 0x8075 with 1, hide.
    void  AcceptStringMessage();
    // 0x63C010: copy the selection value into the request and send command 0x8075 with 1 to the
    // interface's window 300 when it is not 0; hide.
    void  AcceptSelectionMessage();
    // 0x63C060 / 0x63C0C0: command 0x8075 with 0 to the interface's window 300, hide.
    void  CancelSelectionMessage();
    void  CancelSimpleSelectionMessage();
    // 0x63C090: command 0x8075 with 1 to the interface's window 300, hide.
    void  AcceptSimpleSelectionMessage();
    // 0x63C0F0 / 0x63C120: command 0x8075 with 0 to the interface's window 304, hide.
    void  OnButtonCancel();
    void  OnButtonCancel2();
    // 0x63C150 / 0x63C170: the mentor radio buttons (children 507 / 508): the clicked one checked, the
    // other one cleared.
    void  OnSelectFirstMentorOption();
    void  OnSelectSecondMentorOption();
    // 0x6434A0: request type 15 / 19 (param "type" 400 / 401) to the interface's window 304.
    void  ConfirmAction();
    // 0x643310: the typed count as request value, type 14 / 18 (param "type" 100 / 101).
    void  ConfirmNumericAction();
    // 0x63B8B0: the "no" answer (answer 0) per type: command 0x8077 to the parent (type 43), the
    // game handler with 0 (type 5, and every other type after a debug line), with 1 (type 14), or
    // command 0x8075 to the interface's window 301 (fortress aide / structure boxes).
    void  CancelMessageBox();
    // 0x63D7F0 / 0x63DCC0: in input mode 2 take the typed quantity (answer 0), else answer 1;
    // command 0x8074 with the answer, hide.
    void  AcceptNumericMessage();
    void  OnButtonOkWithNumber();
    // 0x63D920: take the divide count (child 17), hide, command 0x8076.
    void  AcceptSecondNumericMessage();
    // 0x63DA40 / 0x63DB90: the quantity edit's number plus / minus one (limited to the edit's
    // maximum / to 0), written back to the edit.
    void  OnNumberUp();
    void  OnNumberDown();
    // 0x641EB0: the alternate (third) button: answer 2, then per type: the quit process
    // (MSGBOX_NETOFF), the "default" function (MSGBOX_NO_ACCOUNT) or command 0x8077 (type 44).
    void  HandleAlternateAction();
    // 0x63B6E0: the "yes" answer (answer 1) per type: command 0x8077 to the parent (type 43), the
    // game handler with 1 (after a pet-item request for type 12, after stopping the interface's timer
    // 22 for types 2 / 4), command 0x8075 to the interface's window 301 (fortress aide / structure
    // boxes); a rebirth box (type 3) of a flag-war player also opens the "go to the zone" countdown.
    void  AcceptMessageBox();
    // 0x63B9A0: answer 3: hide the box and show the world map (interface window 28) in destination
    // mode for this message type.
    void  OnButtonToggleInterface();
    // 0x644510: command 0x8077 with the payload window id and 1, hide; a quest-instance box
    // ("simple_msgbox_type" 4) of a dead player only shows UIIT_MSG_QUEST_INS_DEATH.
    void  AcceptPayloadMessage();
    // 0x6449D0 (message-map key handler): Enter / Escape press the visible button the layout maps
    // them to. Returns 1 when the key belongs to the layout.
    int   HandleMessageBoxKey(UINT nKey, UINT nRepeat, UINT nFlags);
    // 0x648810: HandleMessageBoxKey(VK_RETURN, 1, 0).
    int   SimulateAcceptKey();

    // --- message texts ---
    // 0x648820: the request the confirm handlers send (copied into m_request).
    void  SetContext(SUIEventInfo info);
    // 0x63CDD0: the text (child 9) of a fortress aide repair / construction / upgrade box
    // (MSGBOX_FORT_AIDE_REPAIR .. MSGBOX_FORT_STRUCTURE2) with the structure name and costs.
    void  SetFortressActionMessage(LWString strName, int nValue1, int nValue2);
    // 0x643250: the text of the simple layout: an SML2 text goes to a CIFPML (SetListMessageText),
    // anything else is one text-box line in colour dwColor; then the box is fitted to it.
    void  SetMessageText(LWString strText, DWORD dwColor, int nLineOption);
    // 0x6419F0: an SML2 text in a CIFPML (child 300) above the text box, padded with blank lines.
    void  SetListMessageText(const LWString& strText);
    // 0x6413A0: fit the box and the text box to the lines and the CIFPML text, then place the buttons
    // for m_byListButtons.
    void  LayoutListMessageBox();
    // 0x643E50: the simple layout as a text dialog: size cx x cy, the title from the text table key
    // strTitleKey, the text strText (if any) and the buttons byListButtons (LISTBUTTONS_*).
    void  ConfigureTextDialog(LWString strText, LWString strTitleKey, BYTE byListButtons, int cx, int cy);
    // 0x641F40: the insert-msg layout for one kind of input (INPUTBOX_*): prompt, edit limits and
    // positions; the tax / make-item kinds fill their own layouts' text lines.
    void  SetInputBoxLayout(BYTE byType);
    // 0x63EA80: the store layouts for one kind of money / item question (STOREMSG_*): title, button
    // texts, icon and the visible controls. Also selects what UpdateChildrenAndOrder shows.
    void  SetMessageType(int nType);

    // --- layout builders (SwitchBoxType) ---
    void  CreateInformationLayout();        // 0x63E570 LAYOUT_INFORMATION "MsgBoxINIF"
    void  CreateStoreLayout();              // 0x63E700 LAYOUT_STORE "MsgBoxStore"
    void  CreateStoreMoneyLayout();         // 0x63E940 LAYOUT_STORE_MONEY "MsgBoxStoreMoney"
    void  CreateTextInputLayout();          // 0x63FF90 LAYOUT_INSERT_MSG "MsgBoxInsertMsg"
    void  CreateDivideCountLayout();        // 0x640020 LAYOUT_DIVIDE_COUNT "MsgBoxDivideCount"
    void  CreateStoreConfirmLayout();       // 0x640300 LAYOUT_STORE_CONFIRM "MsgBoxStoreConfirm"
    void  CreateCouponNumberLayout();       // 0x640210 LAYOUT_COUPON "MsgBoxInsertCouponNumber"
    void  CreateMentorMatchRegisterLayout();// 0x640660 LAYOUT_MENTOR "MentorMatchRegister"
    void  CreateSimpleLayout();             // 0x640120 LAYOUT_SIMPLE "MsgBoxSimple"
    void  CreateTaxModifyLayout();          // 0x640540 LAYOUT_TAX_MODIFY "MsgBoxTaxModify"
    void  CreateTaxLevyLayout();            // 0x640420 LAYOUT_TAX_LEVY "MsgBoxTaxLevy"
    void  CreateMakeItemLayout();           // 0x6405D0 LAYOUT_MAKE_ITEM "MsgBoxMakeItem"
    void  InitializeItemCancelDialog();     // 0x6433B0 LAYOUT_MAKE_ITEM_CANCEL "MsgBoxMakeItemCancel"

    // The plain function a MSGBOX_NO_ACCOUNT box runs from its alternate button (param "default").
    typedef void (*PFN_ACTION)();

    // Control layouts (SwitchBoxType, m_byLayout).
    enum
    {
        LAYOUT_NONE             = 0,
        LAYOUT_INFORMATION      = 1,
        LAYOUT_STORE            = 2,
        LAYOUT_STORE_MONEY      = 3,
        LAYOUT_INSERT_MSG       = 4,
        LAYOUT_DIVIDE_COUNT     = 5,
        LAYOUT_STORE_CONFIRM    = 6,
        LAYOUT_COUPON           = 7,
        LAYOUT_MENTOR           = 8,
        LAYOUT_SIMPLE           = 9,
        LAYOUT_TAX_MODIFY       = 10,
        LAYOUT_TAX_LEVY         = 11,
        LAYOUT_MAKE_ITEM        = 12,
        LAYOUT_MAKE_ITEM_CANCEL = 13,
    };

    // Message types of SetupMessageBox (m_nMsgType), named after their texts.
    enum
    {
        MSGBOX_NETOFF                 = 1,
        MSGBOX_NO_ACCOUNT             = 2,
        MSGBOX_REBIRTH                = 3,
        MSGBOX_SKILL_RESURRECTION     = 4,
        MSGBOX_SET_REBIRTH_POINT      = 5,
        MSGBOX_PARTY_PROPOSAL         = 6,
        MSGBOX_DEAL_ASK               = 7,
        MSGBOX_PARTY_PROPOSAL2        = 8,
        MSGBOX_SKILL_POINT_SHORT      = 9,
        MSGBOX_SKILL_POINT_RECOVER    = 10,
        MSGBOX_SKILL_POINT_RECOVER2   = 11,
        MSGBOX_REPAIR_ALL             = 12,
        MSGBOX_COS_CLEAN              = 13,
        MSGBOX_PARTYMATCH_JOIN        = 14,
        MSGBOX_GUILD_JOIN_REQUEST     = 15,
        MSGBOX_GUILD_NAME_CONFIRM     = 17,
        MSGBOX_GUILD_CREATE           = 18,
        MSGBOX_GUILD_BREAK            = 19,
        MSGBOX_GUILD_SECESSION        = 20,
        MSGBOX_GUILD_CREST_REGISTER   = 21,
        MSGBOX_GUILD_CREST_DELETE     = 22,
        MSGBOX_GUILD_NAME_GRANT       = 23,
        MSGBOX_UNION_CREST_REGISTER   = 24,
        MSGBOX_UNION_CREST_DELETE     = 25,
        MSGBOX_GUILD_CREST_DONE       = 26,
        MSGBOX_UNION_CREST_DONE       = 27,
        MSGBOX_GUILD_RECALL           = 28,
        MSGBOX_GUILD_ALLY_JOIN        = 29,
        MSGBOX_SILKMALL_ENTER         = 30,
        MSGBOX_SILKMALL_ITEM_USE      = 31,
        MSGBOX_SILKMALL_ITEM_CANCEL   = 32,
        MSGBOX_REVERSE_PORTAL         = 33,
        MSGBOX_FRIEND_CONCLUSION      = 34,
        MSGBOX_FRIEND_REQUEST         = 35,
        MSGBOX_REVERSE_PORTAL2        = 36,
        MSGBOX_FORT_GUARD_SET         = 37,
        MSGBOX_FORT_SUMMON_SET        = 38,
        MSGBOX_FORT_AIDE_REPAIR       = 39,
        MSGBOX_FORT_STRUCTURE         = 40,
        MSGBOX_FORT_STRUCTURE2        = 41,
        MSGBOX_FLAGWAR_JOIN           = 42,
        MSGBOX_HIDE_THIRD_BUTTON      = 43,
        MSGBOX_HIDE_BUTTONS           = 44,
        MSGBOX_NASRUN_START           = 45,
        MSGBOX_MAGIC_HOLE_GATE        = 46,
    };

    // Commands sent to the notify target (wParam = this box unless noted).
    enum
    {
        CMD_MSGBOX_OK       = 0x8074,
        CMD_MSGBOX_ANSWER   = 0x8075,
        CMD_MSGBOX_SECOND   = 0x8076,
        CMD_MSGBOX_YES      = 0x8077,
    };

    enum
    {
        CONTROL_TITLE       = 1000,
        CONTROL_DRAG_AREA   = 1001,
        CONTROL_EXTRA_TEXT  = 300,    // the CIFPML text created by some message types
        CONTROL_RETURN      = 203,    // the reverse-portal "return" button
        TIMER_CLOSE         = 10,
        LABEL_COUNT         = 5,
        LIST_ROW_COUNT      = 10,
        COUPON_EDIT_COUNT   = 4,
        INFO_LABEL_COUNT    = 3,
    };

    // Kinds of store question of SetMessageType (m_nTotalMode), named after their texts.
    enum
    {
        STOREMSG_BUY                = 1,
        STOREMSG_SELL               = 2,
        STOREMSG_DEPOSIT_MONEY      = 3,    // also 18
        STOREMSG_WITHDRAW_MONEY     = 4,    // also 19
        STOREMSG_DEPOSIT            = 5,    // also 16
        STOREMSG_WITHDRAW           = 6,    // also 17
        STOREMSG_CONFIRM            = 7,
        STOREMSG_AMOUNT_MONEY       = 8,
        STOREMSG_AMOUNT_MONEY2      = 9,
        STOREMSG_STALL_REGISTER     = 10,
        STOREMSG_STALL_BUY          = 11,
        STOREMSG_SILKMALL_BUY       = 12,
        STOREMSG_SILKMALL_WISH      = 13,
        STOREMSG_SILKMALL_WISH_DEL  = 14,
        STOREMSG_SILKMALL_LUMP_BUY  = 15,
        STOREMSG_DEPOSIT2           = 16,
        STOREMSG_WITHDRAW2          = 17,
        STOREMSG_DEPOSIT_MONEY2     = 18,
        STOREMSG_WITHDRAW_MONEY2    = 19,
        STOREMSG_REBUY              = 20,
        STOREMSG_AVATAR_LUMP_BUY    = 21,
    };

    // Kinds of input of SetInputBoxLayout (m_byInputBoxType), named after their prompts.
    enum
    {
        INPUTBOX_STALL_NAME         = 0,
        INPUTBOX_STALL_MESSAGE      = 1,
        INPUTBOX_GUILD_NAME         = 2,
        INPUTBOX_GUILD_NAME_GRANT   = 3,
        INPUTBOX_FRIEND_NAME        = 4,
        INPUTBOX_MENTOR_ID          = 5,
        INPUTBOX_PET_NAME           = 6,
        INPUTBOX_BLOCK_ENTRY        = 7,
        INPUTBOX_TAX_CHANGE         = 8,
        INPUTBOX_TAX_LEVY           = 9,
        INPUTBOX_MAKE_ITEM          = 10,
        INPUTBOX_MAKE_ITEM_CANCEL   = 11,
    };

    // The buttons of a text dialog (ConfigureTextDialog, m_byListButtons).
    enum
    {
        LISTBUTTONS_CONFIRM = 0,    // the first button as "confirm"
        LISTBUTTONS_YES_NO  = 1,
        LISTBUTTONS_CANCEL  = 2,    // the second button as "cancel"
    };

public:
    CClassLink<CIFMessageBox> m_link;   // +0x7B0 entry in the CIFMessageBox list (statics 0xEB5E2C..)
    CGWnd*        m_pNotifyTarget;      // +0x7C0 receiver of the button commands (NULL: the parent)
    CIFWnd*       m_pDragArea;          // +0x7C4 CIFDragableArea, child 1001
    CIFStatic*    m_pTitle;             // +0x7C8 CIFStatic, child 1000
    BYTE          m_byLayout;           // +0x7CC LAYOUT_* of SwitchBoxType
    BYTE          m_pad7CD[3];          // +0x7CD
    LHashMap<LString, DWORD_PTR>::Type m_params;   // +0x7D0 named parameters (SetParam / GetParam)
    BYTE          m_by7F8;              // +0x7F8 (second argument of the dead setter 0x63B610)
    BYTE          m_pad7F9[3];          // +0x7F9
    int           m_nInputMode;         // +0x7FC SetInputMode (ResetDialogState: 3)
    CIFButton*    m_pButtonOk;          // +0x800 first button of the layout
    CIFButton*    m_pButtonCancel;      // +0x804 second button
    CIFButton*    m_pButtonThird;       // +0x808 third button
    CIFButton*    m_pButtonReturn;      // +0x80C reverse-portal "return" button (child 203)
    CIFWnd*       m_pExtraText;         // +0x810 CIFPML text (child 300) of some message types
    CIFWnd*       m_pStoreIcon;         // +0x814 money icon (store 12, divide 11, confirm 73; SetMessageType)
    CIFWnd*       m_pStoreCaption;      // +0x818 caption of the amount (store 1, divide 12, confirm 79)
    LWString      m_wstrName;           // +0x81C name / text argument of the message (%s)
    int           m_nMsgType;           // +0x838 MSGBOX_* (-1 for an unknown type)
    int           m_nAnswer;            // +0x83C answer: 1 yes, 0 no, 2 alternate, 3 toggle
    CIFStatic*    m_apLabel[LABEL_COUNT];   // +0x840 the text lines of the layout
    DWORD         m_dwTargetId;         // +0x854 object id of the message (guild join request)
    int           m_nNumber;            // +0x858 number shown in the third label (SetNumber)
    CIFWnd*       m_pConfirmPoint;      // +0x85C "ConfirmPoint" child 400 (ShowConfirmPoint)
    DWORD         m_dw860;              // +0x860
    DWORD         m_dw864;              // +0x864
    DWORD         m_dw868;              // +0x868 (store layouts: 0)
    DWORD         m_dw86C;              // +0x86C (store layouts: 0)
    __int64       m_nUnitPrice;         // +0x870 SetUnitPrice
    DWORD         m_dwItemRefId;        // +0x878 item of a make-item box (SetInputBoxLayout); ConfirmAction
                                        //        copies it into the request
    CIFWnd*       m_pStoreMessage;      // +0x87C store layouts: child 9, the question line
    CIFStatic*    m_pTotalLabel;        // +0x880 store layouts: child 2, the total / number
    DWORD         m_dw884;              // +0x884
    CIFEdit*      m_pQuantityEdit;      // +0x888 store child 3 / store-confirm 80: the quantity
    CIFWnd*       m_pQuantityFrame;     // +0x88C store child 4: shown / hidden with the quantity edit
    CIFWnd*       m_pStoreCtl890;       // +0x890 store-confirm child 75
    CIFWnd*       m_pStoreCtl894;       // +0x894 store-confirm child 77
    CIFWnd*       m_pTotalCaption;      // +0x898 store child 8, store-confirm 86: caption of the total
    CIFWnd*       m_pCurrencyLabel;     // +0x89C store child 7, store-confirm 87: the unit ("roll of cloth")
    CIFWnd*       m_pMaximumUnit;       // +0x8A0 store child 52: shown beside the maximum edit
    CIFWnd*       m_pMaximumCaption;    // +0x8A4 store child 50: shown beside the maximum edit
    DWORD         m_dw8A8;              // +0x8A8
    CIFEdit*      m_pSecondEdit;        // +0x8AC store-money child 11: the second value
    CIFEdit*      m_pMaximumEdit;       // +0x8B0 store child 51: limits the maximum
    DWORD         m_dw8B4;              // +0x8B4
    __int64       m_nQuantity;          // +0x8B8 the typed quantity (SetVisible: 1)
    __int64       m_nSecondValue;       // +0x8C0 the second typed value
    __int64       m_nSelectionValue;    // +0x8C8 the typed value of the tax-levy layout
    DWORD         m_dw8D0;              // +0x8D0
    int           m_nTotalMode;         // +0x8D4 what UpdateChildrenAndOrder shows in the total label
    BYTE          m_by8D8;              // +0x8D8
    BYTE          m_pad8D9[3];          // +0x8D9
    DWORD         m_dw8DC;              // +0x8DC
    __int64       m_nMaximumQuantity;   // +0x8E0 SetMaximumQuantity
    DWORD         m_dwUserParam1;       // +0x8E8 SetUserParams
    DWORD         m_dwUserParam2;       // +0x8EC
    BYTE          m_bShowMaximum;       // +0x8F0 SetMessageType 15 / 21 show the maximum edit (OnCreate: 0)
    BYTE          m_pad8F1[3];          // +0x8F1
    CIFWnd*       m_pInputPrompt;       // +0x8F4 insert-msg child 10: the prompt above the input edit
    CIFEdit*      m_pInputEdit;         // +0x8F8 insert-msg 15, tax-levy 94, make-item 111
    BYTE          m_byInputBoxType;     // +0x8FC INPUTBOX_* of SetInputBoxLayout
    BYTE          m_pad8FD[3];          // +0x8FD
    CIFEdit*      m_pDivideCtl900;      // +0x900 divide child 17 (an edit: its number is the quantity)
    CIFWnd*       m_pDivideCtl904;      // +0x904 divide child 15
    BYTE          m_byListButtons;      // +0x908 LISTBUTTONS_* of ConfigureTextDialog
    BYTE          m_pad909[3];          // +0x909
    CIFTextBox*   m_pTextBox;           // +0x90C the text box of the simple layout, child 251
    DWORD         m_dw910;              // +0x910
    DWORD         m_dwPayloadWndId;     // +0x914 wParam of CancelPayloadMessage
    CIFEdit*      m_apCouponEdit[COUPON_EDIT_COUNT];   // +0x918 coupon children 325..328
    LString       m_astrLabels[4];      // +0x928
    DWORD         m_adw998[4];          // +0x998 .. +0x9A7 (ResetDialogState: 0; no reader in the class)
    SUIEventInfo  m_request;            // +0x9A8 request sent by the confirm handlers (SetContext)
    // +0xA90 the text lines of the tax-modify (104..106), make-item (114) and item-cancel (124)
    // layouts, filled by SetInputBoxLayout.
    CIFWnd*       m_apInfoLabel[INFO_LABEL_COUNT];
    DWORD         m_dwA9C;              // +0xA9C
    DWORD         m_dwAA0;              // +0xAA0
    CIFWnd*       m_pMakeItemCtlAA4;    // +0xAA4 make-item 115 / item-cancel 125
    DWORD         m_dwAA8;              // +0xAA8
    CIFEdit*      m_pMentorEdit;        // +0xAAC mentor child 513
    CIFWnd*       m_pMentorRadio1;      // +0xAB0 CIFCheckBox, mentor child 507
    CIFWnd*       m_pMentorRadio2;      // +0xAB4 CIFCheckBox, mentor child 508
    LWString      m_wstrInputText;      // +0xAB8 the typed text (OnButtonYesText / GetInputText)
    DWORD         m_dwRequestParam1;    // +0xAD4 party-match join request: record +0x2C
    DWORD         m_dwRequestParam2;    // +0xAD8 party-match join request: record +0x30
    int           m_nRowCount;          // +0xADC rows of the lump-buy list (SetMessageType 21)
    __int64       m_anRowPrice[LIST_ROW_COUNT];         // +0xAE0 SetRowPrice; 0 hides the row
    LWString      m_awstrRowTexts[LIST_ROW_COUNT];      // +0xB30 the row names
    CIFStatic*    m_apRowValue[LIST_ROW_COUNT];         // +0xC48 store rows: value labels 190..199
    CIFStatic*    m_apRowName[LIST_ROW_COUNT];          // +0xC70 store rows: name labels 180..189
    float         m_fDiscountRate;      // +0xC98 CalculateTotalPrice: total * (1 - rate)
    DWORD         m_dwC9C;              // +0xC9C

private:
    CIFMessageBox(const CIFMessageBox&);            // not defined
    CIFMessageBox& operator=(const CIFMessageBox&); // not defined
};

C_ASSERT(sizeof(CIFMessageBox) == 0xCA0);
C_ASSERT(sizeof(CClassLink<CIFMessageBox>) == 0x10);
C_ASSERT(sizeof(LHashMap<LString, DWORD>::Type) == 0x28);
C_ASSERT(offsetof(CIFMessageBox, m_link)            == 0x7B0);
C_ASSERT(offsetof(CIFMessageBox, m_pNotifyTarget)   == 0x7C0);
C_ASSERT(offsetof(CIFMessageBox, m_pTitle)          == 0x7C8);
C_ASSERT(offsetof(CIFMessageBox, m_byLayout)        == 0x7CC);
C_ASSERT(offsetof(CIFMessageBox, m_params)          == 0x7D0);
C_ASSERT(offsetof(CIFMessageBox, m_by7F8)           == 0x7F8);
C_ASSERT(offsetof(CIFMessageBox, m_nInputMode)      == 0x7FC);
C_ASSERT(offsetof(CIFMessageBox, m_pButtonOk)       == 0x800);
C_ASSERT(offsetof(CIFMessageBox, m_pExtraText)      == 0x810);
C_ASSERT(offsetof(CIFMessageBox, m_wstrName)        == 0x81C);
C_ASSERT(offsetof(CIFMessageBox, m_nMsgType)        == 0x838);
C_ASSERT(offsetof(CIFMessageBox, m_nAnswer)         == 0x83C);
C_ASSERT(offsetof(CIFMessageBox, m_apLabel)         == 0x840);
C_ASSERT(offsetof(CIFMessageBox, m_dwTargetId)      == 0x854);
C_ASSERT(offsetof(CIFMessageBox, m_pConfirmPoint)   == 0x85C);
C_ASSERT(offsetof(CIFMessageBox, m_nUnitPrice)      == 0x870);
C_ASSERT(offsetof(CIFMessageBox, m_dwItemRefId)     == 0x878);
C_ASSERT(offsetof(CIFMessageBox, m_pStoreMessage)   == 0x87C);
C_ASSERT(offsetof(CIFMessageBox, m_pTotalLabel)     == 0x880);
C_ASSERT(offsetof(CIFMessageBox, m_pQuantityEdit)   == 0x888);
C_ASSERT(offsetof(CIFMessageBox, m_pQuantityFrame)  == 0x88C);
C_ASSERT(offsetof(CIFMessageBox, m_pTotalCaption)   == 0x898);
C_ASSERT(offsetof(CIFMessageBox, m_pCurrencyLabel)  == 0x89C);
C_ASSERT(offsetof(CIFMessageBox, m_pMaximumUnit)    == 0x8A0);
C_ASSERT(offsetof(CIFMessageBox, m_pMaximumCaption) == 0x8A4);
C_ASSERT(offsetof(CIFMessageBox, m_pSecondEdit)     == 0x8AC);
C_ASSERT(offsetof(CIFMessageBox, m_nQuantity)       == 0x8B8);
C_ASSERT(offsetof(CIFMessageBox, m_nSelectionValue) == 0x8C8);
C_ASSERT(offsetof(CIFMessageBox, m_nTotalMode)      == 0x8D4);
C_ASSERT(offsetof(CIFMessageBox, m_nMaximumQuantity)== 0x8E0);
C_ASSERT(offsetof(CIFMessageBox, m_dwUserParam1)    == 0x8E8);
C_ASSERT(offsetof(CIFMessageBox, m_bShowMaximum)    == 0x8F0);
C_ASSERT(offsetof(CIFMessageBox, m_pInputPrompt)    == 0x8F4);
C_ASSERT(offsetof(CIFMessageBox, m_pInputEdit)      == 0x8F8);
C_ASSERT(offsetof(CIFMessageBox, m_byInputBoxType)  == 0x8FC);
C_ASSERT(offsetof(CIFMessageBox, m_byListButtons)   == 0x908);
C_ASSERT(offsetof(CIFMessageBox, m_pTextBox)        == 0x90C);
C_ASSERT(offsetof(CIFMessageBox, m_dwPayloadWndId)  == 0x914);
C_ASSERT(offsetof(CIFMessageBox, m_apCouponEdit)    == 0x918);
C_ASSERT(offsetof(CIFMessageBox, m_astrLabels)      == 0x928);
C_ASSERT(offsetof(CIFMessageBox, m_adw998)          == 0x998);
C_ASSERT(offsetof(CIFMessageBox, m_request)         == 0x9A8);
C_ASSERT(offsetof(CIFMessageBox, m_apInfoLabel)     == 0xA90);
C_ASSERT(offsetof(CIFMessageBox, m_pMakeItemCtlAA4) == 0xAA4);
C_ASSERT(offsetof(CIFMessageBox, m_pMentorEdit)     == 0xAAC);
C_ASSERT(offsetof(CIFMessageBox, m_wstrInputText)   == 0xAB8);
C_ASSERT(offsetof(CIFMessageBox, m_dwRequestParam1) == 0xAD4);
C_ASSERT(offsetof(CIFMessageBox, m_nRowCount)       == 0xADC);
C_ASSERT(offsetof(CIFMessageBox, m_anRowPrice)      == 0xAE0);
C_ASSERT(offsetof(CIFMessageBox, m_awstrRowTexts)   == 0xB30);
C_ASSERT(offsetof(CIFMessageBox, m_apRowValue)      == 0xC48);
C_ASSERT(offsetof(CIFMessageBox, m_apRowName)       == 0xC70);
C_ASSERT(offsetof(CIFMessageBox, m_fDiscountRate)   == 0xC98);

// 0x00EE95A0: the CIFMessageBox runtime-class record (defined in CIFMessageBox.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFMessageBoxRuntimeClass;
