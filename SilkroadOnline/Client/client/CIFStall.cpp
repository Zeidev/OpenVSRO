#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager->IsTown, NavPlace (winsock2.h before windows.h)
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CIFStall.h"
#include "CNIFEventWord.h"
#include "CIFSelectableArea.h"
#include "CIFScrollManager.h"
#include "CIFChatModule.h"
#include "CIFStallSlot.h"
#include "CIFSlotWithHelp.h"
#include "CIFMessageBox.h"                      // GetParam, SwitchBoxType, g_CIFMessageBoxRuntimeClass
#include "CIFButton.h"
#include "CIFEdit.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID, m_strStallMessage
#include "CIGIDObject.h"                        // GetGidObject / GetGidObjectChecked / GetGidObjectByName
#include "CGame.h"                              // m_pStringCheck
#include "CGFXMainFrame.h"                      // g_pMainFrame: GetFontHandle
#include "CControler.h"                         // g_pControler: the mouse position
#include "CNInterfaceResource.h"                // g_NInterfaceResource.GetInterface
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender: the stall requests
#include "Data/CItemData.h"                     // SItemRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA808 (registered at 0xD6C820): "CIFStall", sizeof 0x868, base CIFMainFrame.
SGWndRuntimeClass g_CIFStallRuntimeClass("CIFStall", CIFStall::CreateObject, CIFStall::DestroyObject,
                                         &g_CIFMainFrameRuntimeClass, sizeof(CIFStall), 0);

// 0xDA7CAC: the CIFStall message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFStall, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CIFStall::OnStartEndClicked)                          // 0x6B9940
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFStall::OnTitleChangeClicked)                       // 0x6BA8F0
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFStall::OnMessageChangeClicked)                     // 0x6BA910
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFStall::OnRowPriceClicked)                      // 0x6BA930
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFStall::OnInputBoxResult)          // 0x6BB0D0
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFStall::OnPriceBoxResult)          // 0x6B99A0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFStall::OnNetworkQuestionResult)   // 0x6B9A20
END_MSGMAP()

// --- unported callees ---
class CIFMainPopup;
class CStringCheck;
class CNIFWnd;
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

namespace
{
    const char* const s_szLayout       = "resinfo\\ifstall.txt";
    const char* const s_szRowPicture   = "interface\\stall\\stl_slot_02.ddj";
    const char* const s_szIconTrading  = "interface\\stall\\stl_condition_icon_01.ddj";
    const char* const s_szIconModify   = "interface\\stall\\stl_condition_icon_02.ddj";
    const char* const s_szTabOff       = "interface\\ifcommon\\com_long_tab_off.ddj";
    const char* const s_szTabOn        = "interface\\ifcommon\\com_long_tab_on.ddj";
    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\IFStall.cpp";

    const DWORD SLOT_KIND_INVENTORY    = 70;
    const int   NIF_ENCHANT            = 168;
    const int   NIF_ITEM_SEARCH        = 178;

    // The stall requests (g_InterfaceNetSender.SendStallUpdate types) and their flags.
    const BYTE  STALL_PRICE            = 1;
    const BYTE  STALL_OPEN_CLOSE       = 5;
    const BYTE  STALL_MESSAGE          = 6;
    const BYTE  STALL_TITLE            = 7;
    const WORD  STALL_FLAG_NETWORK     = 4;     // the price of a network stall
    const WORD  STALL_FLAG_JOIN_NETWORK = 1;
    const WORD  STALL_FLAG_CLOSE_NETWORK = 3;

    const int   SIMPLE_BOX_STALL_NETWORK = 1001;   // the simple box "type" of the network question

    const int   SYSMSG_TITLE_NOT_ALLOWED = 15416;
    const DWORD SYSMSG_COLOR             = 0xFFDBC99B;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    CIFInventory* InventoryWnd()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // UIIT_STT_STALL_DEFAULT_OWNERMSG with the local player's name.
    LWString DefaultOwnerMessage()
    {
        wchar_t szText[256];
        swprintf_s(szText, 256, Text(L"UIIT_STT_STALL_DEFAULT_OWNERMSG"), g_pLocalPlayer->m_strName.c_str());
        return LWString(szText);
    }
}

// 0x6BA9C0
CIFStall::CIFStall()   // : CIFMainFrame() (0x816F20)
    : m_byInputKind(INPUT_NONE),
      m_pInputBox(NULL),
      m_dwOwnerGID(0),
      m_bTrading(0),
      m_apTabs(NULL),
      m_bNetworkStall(0)
{
    // The controls and the rows are set by OnCreate; the strings start empty.
}

// 0x6BA1F0 (scalar deleting 0x6BA330): the item list and the strings free themselves; then
// ~CIFMainFrame (0x816F60).
CIFStall::~CIFStall()
{
    if ( m_apTabs )
    {
        delete[] m_apTabs;      // the original frees the operator-new block with free()
        m_apTabs = NULL;
    }
}

// 0x6BB530
CIFStall* CIFStall::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStall));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStall();
}

// 0x6B9630
void CIFStall::DestroyObject(CIFStall* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStall();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6BA300)
void* CIFStall::GetClassMetadataAddress()
{
    return &g_CIFStallRuntimeClass;
}

// slot 1 (0x6BA320): the dword at record+0x0C (0xEEA814).
INT_PTR CIFStall::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStallRuntimeClass.pParent;
}

// slot 3 (0x6B9660)
void* CIFStall::GetSharedDispatchMetadata()
{
    return &g_CIFStallMessageMap;
}

// slot 4 (0x6B9670)
int CIFStall::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < ROW_COUNT; ++i )
    {
        if ( nId == CONTROL_ROW + i )
            return CONTROL_ROW;
    }
    return -1;
}

// slot 43 (0x6B96A0)
char CIFStall::CloseWindow()
{
    if ( IsOwnStall() )
        g_InterfaceNetSender.SendStallClose();
    else
        g_InterfaceNetSender.SendStallLeave();
    return 1;
}

// 0x6B96D0
void CIFStall::ResetRows()
{
    m_pChat->ClearChat();
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i]->Clear();
    InventoryWnd()->SetAllSlotsEnabled(1);
    CIFSlotWithHelp::ResetAllSlotAlpha();
}

// slot 23 (0x6B9730)
int CIFStall::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        if ( g_NInterfaceResource.GetInterface(NIF_ENCHANT) )   // 0x799580
            g_pCGInterface->ToggleEnchantWnd(0);
        g_pCGInterface->ShowInventoryPanel();
    }
    else
    {
        InventoryWnd()->SetAllSlotsEnabled(1);
    }
    return CIFWnd::SetVisible(bVisible);
}

// 0x6B97C0
DWORD CIFStall::GetRowItemRefId(int nRow)
{
    return m_apRows[nRow]->GetItemRefId();
}

// 0x6B97E0
bool CIFStall::IsOwnStall() const
{
    return m_dwOwnerGID == g_dwLocalPlayerGID;
}

// 0x6B9850
void CIFStall::SetRowPrice(int nRow, __int64 n64Price, DWORD dwQuantity)
{
    m_apRows[nRow]->SetPrice(n64Price);
    m_apRows[nRow]->SetQuantity(dwQuantity);
}

// 0x6B9890
bool CIFStall::IsEmpty()
{
    for ( int i = 0; i < ROW_COUNT; ++i )
    {
        if ( m_apRows[i]->HasItem() )
            return false;
    }
    return true;
}

// 0x6B98C0
void CIFStall::ConsumeItemCharges()
{
    for ( int i = 0; i < ROW_COUNT; ++i )
    {
        CSOItem* pItem = m_apRows[i]->GetItemSlot()->GetSlotObject();
        if ( pItem && pItem->ConsumeReinforceCharge() )
            m_apRows[i]->GetItemSlot()->RefreshQuantityState();
    }
}

// 0x6B9910
void CIFStall::DestroyInputBox()
{
    if ( m_pInputBox )
    {
        m_byInputKind = INPUT_NONE;
        CGWnd::ScheduleWindowDelete(m_pInputBox);
        m_pInputBox = NULL;
    }
}

// 0x6B9940
void CIFStall::OnStartEndClicked()
{
    if ( !m_bTrading )
        g_InterfaceNetSender.SendStallUpdate(STALL_OPEN_CLOSE, 0, 0, 0, 0, 1, 0, L"", L"", 0);
    else if ( m_bNetworkStall )
        g_InterfaceNetSender.SendStallUpdate(STALL_OPEN_CLOSE, 0, 0, 0, 0, 0, 0, NULL, NULL, STALL_FLAG_CLOSE_NETWORK);
    else
        g_InterfaceNetSender.SendStallUpdate(STALL_OPEN_CLOSE, 0, 0, 0, 0, 0, 0, L"", L"", 0);
}

// 0x6B99A0
int CIFStall::OnPriceBoxResult(CIFMessageBox* /*pBox*/, int nResult)
{
    if ( nResult == 1 )
    {
        const WORD wFlags = m_bNetworkStall ? STALL_FLAG_NETWORK : 0;
        g_InterfaceNetSender.SendStallUpdate(STALL_PRICE, m_pInputBox->m_by8D8, 0, (WORD)m_pInputBox->m_nQuantity,
                                             m_pInputBox->m_nSecondValue, 0, 0, NULL, NULL, wFlags);
    }
    DestroyInputBox();
    return 1;
}

// 0x6B9A20
int CIFStall::OnNetworkQuestionResult(DWORD wParam, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(wParam));
    if ( (int)pBox->GetParam("type") == SIMPLE_BOX_STALL_NETWORK )
    {
        if ( nResult == 1 )
        {
            g_InterfaceNetSender.SendStallUpdate(STALL_OPEN_CLOSE, 0, 0, 0, 0, 1, 0, L"", L"", STALL_FLAG_JOIN_NETWORK);
            // CIObject +0x74 .. +0x8B is the local player's NavPlace.
            NavPlace place;
            place.dw00      = g_pLocalPlayer->m_dwUnknown74;
            place.dw04      = g_pLocalPlayer->m_dwUnknown78;
            place.wRegionID = g_pLocalPlayer->m_wRegionId;
            place.w0A       = g_pLocalPlayer->m_wPad7E;
            place.x         = g_pLocalPlayer->m_vLocalPos.x;
            place.y         = g_pLocalPlayer->m_vLocalPos.y;
            place.z         = g_pLocalPlayer->m_vLocalPos.z;
            m_bNetworkStall = g_pRegionManager->IsTown(&place) != 0;
            g_pCGInterface->CloseSimpleMsgBox(wParam);
            return 0;
        }
        g_InterfaceNetSender.SendStallUpdate(STALL_OPEN_CLOSE, 0, 0, 0, 0, 1, 0, L"", L"", 0);
        m_bNetworkStall = 0;
    }
    g_pCGInterface->CloseSimpleMsgBox(wParam);
    return 0;
}

// 0x6B9BE0
char CIFStall::PlaceItem(CIFSlotWithHelp* pSource, int nRow)
{
    if ( !IsOwnStall() )
        return 0;
    if ( pSource->GetSlotKind() == SLOT_KIND_INVENTORY && !IsTrading()
         && pSource->GetSlotObject()->CanTrade(1) == 1
         && m_pRowList->ContainsPoint(g_pControler->m_nMouseX, g_pControler->m_nMouseY)
         && !m_apRows[nRow]->HasItem() )
    {
        CIFSlotWithHelp::AddToDimmedList(pSource);
        m_pSellRow->TakeItemFromSlot(pSource);
        InventoryWnd()->OpenStallSellDialog(pSource, 0, (BYTE)nRow);
        CGWnd::SetDragWindow(NULL);
    }
    return 1;
}

// 0x6B9D90
void CIFStall::SetRowItem(int nRow, __int64 n64Price, CSOItem* pItem)
{
    CIFStallSlot* pRow = m_apRows[nRow];
    pRow->SetPrice(n64Price);
    pRow->SetQuantity(pItem->GetOverlapCount());
    pRow->SetItem(pItem);
    pRow->RefreshDisplay();
    pRow->SetInventorySlot((BYTE)pItem->GetSlot());
    if ( !m_bTrading && IsOwnStall() )
        pRow->SetButtonState(CIFStallSlot::BUTTON_ENABLED);
    else
        pRow->SetButtonState(CIFStallSlot::BUTTON_DISABLED);
}

// slot 28 (0x6B9EC0)
char CIFStall::DefaultReject(CGWnd* pSource, INT_PTR arg2, int /*nDepth*/)
{
    CIFStallSlot* pRow = reinterpret_cast<CIFStallSlot*>(arg2);
    if ( pRow && pRow->IsKindOf(&g_CIFStallSlotRuntimeClass) )
        PlaceItem(static_cast<CIFSlotWithHelp*>(pSource), pRow->m_nSlotIndex);
    return 1;
}

// 0x6BA0C0
void CIFStall::ClearItems()
{
    m_listItems.clear();
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i]->Clear();
}

// 0x6BA370
void CIFStall::AddChatUser(DWORD dwGID)
{
    CIGIDObject* pObject = CIGIDObject::GetGidObjectChecked(dwGID, s_szSourceFile, 422);
    const LWString strName(pObject->m_strName);
    m_pChat->AddUser(&strName);
}

// 0x6BA440
char CIFStall::OpenPriceBox(int nRow)
{
    RECT rcSelf;
    GetRect(&rcSelf);
    RECT rcBox = { (rcSelf.right - 308) / 2, (rcSelf.bottom - 124) / 2, 308, 148 };
    m_pInputBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, CONTROL_INPUT_BOX, 0));
    m_pInputBox->SwitchBoxType(2);
    m_pInputBox->SetVisible(1);
    m_pInputBox->SwitchBoxType(3);
    m_pInputBox->m_by8D8 = (BYTE)nRow;          // 0x63BE00
    m_pInputBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pInputBox, 0);

    CIFStallSlot* pRow  = m_apRows[nRow];
    CSOItem*      pItem = InventoryWnd()->GetItemAt(pRow->GetInventorySlot());
    if ( !pItem )
        return 0;

    SItemRecord* pRecord = pItem->GetRefObjData();
    m_pInputBox->m_dwItemRefId = pItem->GetRefItemId();
    m_pInputBox->m_pTotalLabel->SetVisible(0);
    m_pInputBox->SetMessageType(10);
    m_pInputBox->m_pStoreCaption->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
    m_pInputBox->m_pStoreIcon->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
    m_pInputBox->SetInputMode(2);

    // The quantity edit: 1 .. the stack.
    wchar_t szQuantity[256];
    swprintf_s(szQuantity, 256, L"%d", pRow->GetQuantity());
    CIFEdit* pQuantity = m_pInputBox->m_pQuantityEdit;
    pQuantity->AddEditStyle(0x23);
    pQuantity->SetText(szQuantity);
    pQuantity->SetHighlighted(0);
    pQuantity->SetClampToMin(0);
    pQuantity->SetClampToMax(1);
    pQuantity->SetNumericLowerBound(1);
    pQuantity->SetMaxNumber((int)pItem->GetOverlapCount());

    // The price edit: 1 .. 9 999 999 999, focused.
    CIFEdit* pPrice = m_pInputBox->m_pSecondEdit;
    pPrice->SetNumberText(pRow->GetPrice(), false);
    pPrice->SetVisible(1);
    pPrice->SetHighlighted(1);
    pPrice->AddEditStyle(3);
    pPrice->SetClampToMin(0);
    pPrice->SetClampToMax(1);
    pPrice->SetNumericLowerBound(1);
    pPrice->SetMaxNumber(9999999999LL);
    pPrice->SetFocusWindow();

    // A stacking item (TypeID 3 / 3) is limited to its stack again.
    if ( !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 3 )
        pQuantity->SetMaxNumber((int)pItem->GetOverlapCount());
    return 1;
}

// 0x6BA7D0
char CIFStall::OpenInputBox(BYTE byKind, int nArg)
{
    if ( m_byInputKind )
        DestroyInputBox();
    m_byInputKind = byKind;

    RECT rcBox     = { 0, 0, 0, 0 };
    int  nId       = byKind;      // the unused kinds: the original leaves the rectangle unset
    BYTE byLayout  = byKind;
    BYTE byInput   = (BYTE)nArg;
    switch ( byKind )
    {
    case INPUT_TITLE:
        rcBox.right = 280; rcBox.bottom = 144;
        nId = CONTROL_INPUT_BOX; byLayout = 4; byInput = 0;
        break;
    case INPUT_MESSAGE:
        rcBox.right = 420; rcBox.bottom = 144;
        nId = CONTROL_INPUT_BOX; byLayout = 4; byInput = 1;
        break;
    case INPUT_PRICE:
        return OpenPriceBox(nArg);
    }

    CGWnd* pParent = IsVisible() ? static_cast<CGWnd*>(this) : static_cast<CGWnd*>(g_pCGInterface);
    m_pInputBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(pParent, &g_CIFMessageBoxRuntimeClass, &rcBox, nId, 0));
    m_pInputBox->SwitchBoxType(byLayout);
    m_pInputBox->SetInputBoxLayout(byInput);
    m_pInputBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndAndSavePosition(nId, g_pCGInterface);
    m_pInputBox->SetVisible(1);
    return m_pInputBox->RequestTailReorder();
}

// 0x6BA8F0
void CIFStall::OnTitleChangeClicked()
{
    if ( !m_byInputKind )
        OpenInputBox(INPUT_TITLE, -1);
}

// 0x6BA910
void CIFStall::OnMessageChangeClicked()
{
    if ( !m_byInputKind )
        OpenInputBox(INPUT_MESSAGE, -1);
}

// 0x6BA930
void CIFStall::OnRowPriceClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    for ( int i = 0; i < ROW_COUNT; ++i )
    {
        if ( nSenderId == (int)m_apRows[i]->GetWindowId() && IsOwnStall() && !IsTrading() && !m_byInputKind
             && m_apRows[i]->HasItem() )
            OpenInputBox(INPUT_PRICE, m_apRows[i]->m_nSlotIndex);
    }
}

// 0x6BAAA0
void CIFStall::SetTitle(const LWString& strTitle, bool bLocal)
{
    if ( bLocal )
    {
        m_strTitle.assign(strTitle, 0, LWString::npos);
        m_pTitleText->SetText(strTitle.c_str());
    }
    else
    {
        g_InterfaceNetSender.SendStallUpdate(STALL_TITLE, 0, 0, 0, 0, 0, 0, L"", strTitle.c_str(), 0);
    }
}

// 0x6BAB20
void CIFStall::SetTrading(BYTE bTrading)
{
    m_bTrading = bTrading;
    const bool bOwn = IsOwnStall();
    if ( bTrading )
    {
        m_pTitleChangeButton->SetEnabled(false);
        m_pStartEndButton->SetText(Text(L"UIIT_STT_END_STALL"));
        for ( int i = 0; i < ROW_COUNT; ++i )
        {
            m_apRows[i]->GetItemSlot()->SetAlpha(255);
            m_apRows[i]->SetButtonState(m_apRows[i]->HasItem() ? CIFStallSlot::BUTTON_DISABLED
                                                               : CIFStallSlot::BUTTON_HIDDEN);
        }
        m_pStateIcon->SetPrimaryTextureName(LString(s_szIconTrading), 0, 0);
        m_pStateText->SetText(Text(L"UIIT_STT_TRADING_NOW"));
    }
    else
    {
        m_pTitleChangeButton->SetEnabled(bOwn);
        m_pStartEndButton->SetText(Text(L"UIIT_STT_START_STALL"));
        for ( int i = 0; i < ROW_COUNT; ++i )
        {
            // Another player's stall being modified shows its items half transparent.
            m_apRows[i]->GetItemSlot()->SetAlpha(bOwn ? 255 : 128);
            if ( m_apRows[i]->HasItem() )
                m_apRows[i]->SetButtonState(bOwn ? CIFStallSlot::BUTTON_ENABLED : CIFStallSlot::BUTTON_DISABLED);
            else
                m_apRows[i]->SetButtonState(CIFStallSlot::BUTTON_HIDDEN);
        }
        m_pStateIcon->SetPrimaryTextureName(LString(s_szIconModify), 0, 0);
        m_pStateText->SetText(Text(L"UIIT_STT_STALL_MODIFYING"));
    }
}

// 0x6BAE30
void CIFStall::SetMessage(const LWString& strMessage, bool bLocal)
{
    if ( bLocal )
    {
        m_strMessage.assign(strMessage, 0, LWString::npos);
        m_pMessageText->SetText(strMessage.c_str());
    }
    else
    {
        g_InterfaceNetSender.SendStallUpdate(STALL_MESSAGE, 0, 0, 0, 0, 0, 0, strMessage.c_str(), L"", 0);
    }
}

// 0x6BAEB0
void CIFStall::SetOwner(DWORD dwOwnerGID)
{
    m_dwOwnerGID = dwOwnerGID;
    if ( dwOwnerGID == g_dwLocalPlayerGID )
    {
        OpenInputBox(INPUT_TITLE, -1);
        m_pTitleChangeButton->SetEnabled(true);
        m_pMessageChangeButton->SetEnabled(true);
        m_pStartEndButton->SetEnabled(true);
        for ( int i = 0; i < ROW_COUNT; ++i )
            m_apRows[i]->GetItemSlot()->SetAlpha(255);
    }
    else
    {
        m_pTitleChangeButton->SetEnabled(false);
        m_pMessageChangeButton->SetEnabled(false);
        m_pStartEndButton->SetEnabled(false);
    }

    if ( m_dwOwnerGID == g_dwLocalPlayerGID )
    {
        for ( int i = 0; i < ROW_COUNT; ++i )
            m_apRows[i]->SetOwnerMode(1);
    }
    else
    {
        for ( int i = 0; i < ROW_COUNT; ++i )
            m_apRows[i]->SetOwnerMode(0);
        AddChatUser(dwOwnerGID);
    }
}

// 0x6BAFB0
void CIFStall::ResetStall()
{
    m_pRowList->ResetScroll();
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i]->Clear();
    m_listItems.clear();
    const LWString strEmpty(L"");
    SetTitle(strEmpty, true);
    SetMessage(strEmpty, true);
}

// 0x6BB0D0
int CIFStall::OnInputBoxResult(CIFMessageBox* pBox, int nResult)
{
    if ( nResult == 1 )
    {
        if ( m_byInputKind == INPUT_TITLE )
        {
            LWString strTitle(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
            CStringCheck* pCheck = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90
            if ( !pCheck->IsAllowedText(strTitle) )
            {
                g_pCGInterface->ShowSystemMessage(10, SYSMSG_TITLE_NOT_ALLOWED, SYSMSG_COLOR, 0, 1);
                DestroyInputBox();
                CloseWindow();
                g_pCGInterface->ToggleStallWnd(0);
                return 0;
            }
            if ( IsVisible() )
            {
                SetTitle(strTitle, false);
            }
            else
            {
                // The first title opens the stall.
                g_InterfaceNetSender.SendStallOpen(&strTitle);
                SetTitle(strTitle, true);
                if ( !g_pLocalPlayer->m_strStallMessage.empty() )
                    SetMessage(g_pLocalPlayer->m_strStallMessage, false);
                else
                    SetMessage(DefaultOwnerMessage(), false);
            }
        }
        else if ( m_byInputKind == INPUT_MESSAGE )
        {
            LWString strMessage(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
            SetMessage(strMessage, false);
        }
    }
    else if ( !IsVisible() )
    {
        g_pCGInterface->ToggleStallWnd(0);
    }
    DestroyInputBox();
    return 1;
}

// slot 10 (0x6BB5A0)
char CIFStall::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    m_pChat = static_cast<CIFChatModule*>(m_resource.FindValueByKey(CONTROL_CHAT, true));
    m_pChat->SetChatType(9);
    m_pChat->InitChatScrollBar(29, 0, 45, 1);
    m_pChat->InitUserScrollBar(52, 0, 68, 1);
    g_pCGInterface->SetWindowReference(m_pChat, 1);

    m_pStartEndButton      = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_START_END, true));
    m_pTitleChangeButton   = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_TITLE_CHANGE, true));
    m_pMessageChangeButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_MSG_CHANGE, true));
    LWString strTooltip(Text(L"UIIT_STT_TOGGLE_STORE_TITLE_CHANGE"));
    m_pTitleChangeButton->SetTooltipText(&strTooltip);
    m_pTitleChangeButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.assign(Text(L"UIIT_STT_TOGGLE_STORE_MASTER_MESSAGE"));
    m_pMessageChangeButton->SetTooltipText(&strTooltip);
    m_pMessageChangeButton->AddStyle(STYLE_TOOLTIP);

    m_pTitleText   = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pMessageText = m_resource.FindValueByKey(CONTROL_MESSAGE, true);
    m_pRowList     = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_ROW_LIST, true));
    m_pStateText   = m_resource.FindValueByKey(CONTROL_STATE_TEXT, true);
    m_pStateIcon   = m_resource.FindValueByKey(CONTROL_STATE_ICON, true);

    m_pRowList->ConfigureMargins(6, 6);
    m_pRowList->SetRowHeight(41);
    m_pRowList->SetColumnCount(2);
    m_pRowList->SetColumnWidth(206);
    m_pRowList->SetAlwaysShowScrollBar(0);
    m_pRowList->SetVisibleItemCount(10);

    RECT rcRow = { 0, 0, 208, 44 };
    for ( int i = 0; i < ROW_COUNT; ++i )
    {
        m_apRows[i] = static_cast<CIFStallSlot*>(
            CGWnd::CreateWnd(this, &g_CIFStallSlotRuntimeClass, &rcRow, CONTROL_ROW + i, 0));
        m_apRows[i]->SetPrimaryTextureName(LString(s_szRowPicture), 0, 0);
        m_apRows[i]->SetSlotIndex(i);
        m_pRowList->InsertItem(m_apRows[i], CIFScrollManager::INSERT_BACK, 0);
    }
    m_pSellRow = static_cast<CIFStallSlot*>(
        CGWnd::CreateWnd(this, &g_CIFStallSlotRuntimeClass, &rcRow, CONTROL_ROW + ROW_COUNT, 0));
    m_pSellRow->SetVisible(0);

    m_dwOwnerGID = g_dwLocalPlayerGID;
    SetMessage(DefaultOwnerMessage(), true);
    m_pStartEndButton->SetText(Text(L"UIIT_STT_START_STALL"));

    m_apTabs = new CIFSelectableArea*[TAB_COUNT];
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        RECT rcMargins = { 0, 10, 0, 5 };
        RECT rcTab = { 83 * i + 28, 86, 80, 24 };
        m_apTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB + i, 0));
        m_apTabs[i]->SetClientMargins(&rcMargins);
        m_apTabs[i]->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        m_apTabs[i]->SetFontOption(0);
        m_apTabs[i]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString());
        const wchar_t* pszKey;
        if ( i )
        {
            pszKey = L"UIIT_STT_BUY_GOODS";
            m_apTabs[i]->SetSelected(0);
        }
        else
        {
            pszKey = L"UIIT_STT_SELL_GOODS";
            m_apTabs[i]->SetSelected(1);
        }
        m_apTabs[i]->SetText(g_TextStringManager.GetText(LWString(pszKey))->c_str());
    }
    return 1;
}

// slot 12 (0x6BBD80)
void CIFStall::UpdateChildrenAndOrder()
{
    int nRow = 0;
    for ( LList<SStallItem>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it, ++nRow )
    {
        if ( CSOItem* pShown = m_apRows[nRow]->GetItemSlot()->GetSlotObject() )
        {
            it->item.SetQuantity(pShown->GetOverlapCount());
            m_apRows[nRow]->SetQuantity(pShown->GetOverlapCount());
        }
    }
}

// 0x6BBE80
void CIFStall::RemoveChatUser(DWORD dwGID)
{
    if ( CIGIDObject* pObject = CIGIDObject::GetGidObject(dwGID) )
    {
        const LWString strName(pObject->m_strName);
        m_pChat->RemoveUser(&strName);
        return;
    }

    // Unknown player: forget every user who is not around any more.
    LVector<LWString>::Type vecNames;
    m_pChat->CollectUsers(&vecNames);
    for ( size_t i = 0; i < vecNames.size(); ++i )
    {
        if ( !CIGIDObject::GetGidObjectByName(vecNames[i]) )
            m_pChat->RemoveUser(&vecNames[i]);
    }
}

// 0x6BBFF0
void CIFStall::RemoveRow(int nRow)
{
    if ( m_apRows[nRow]->HasItem() )
    {
        for ( LList<SStallItem>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it )
        {
            if ( it->byInventorySlot == m_apRows[nRow]->GetInventorySlot() )
            {
                m_listItems.erase(it);
                break;
            }
        }
    }
    m_apRows[nRow]->Clear();
}

// 0x6BC0C0
void CIFStall::ShowRowItem(int nRow)
{
    CIFInventory* pInventory = InventoryWnd();
    CSOItem item(*m_apRows[nRow]->GetItemSlot()->GetSlotObject());
    item.m_bValid = 1;
    pInventory->RefreshSlot(-1, &item);
    const LWString strCode(item.GetRefObjData()->strCodeName);
    static_cast<CNIFEventWord*>(g_NInterfaceResource.GetInterface(NIF_ITEM_SEARCH))->AddLetterByCodeName(strCode);   // 0x5A2F10
}
