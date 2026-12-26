#include "CNIFSocketWnd.h"
#include "CNIFButton.h"
#include "CNIFGauge.h"
#include "CIFSlotWithHelp.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam, m_dwPayloadWndId
#include "CIFDecoratedStatic.h"                 // g_CIFDecoratedStaticRuntimeClass
#include "CIFInventory.h"
#include "CIFMainPopup.h"                       // GetInventory
#include "CNIFUnderMenuBar.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CSOItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of an item slot
#include "TypeID.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CSkillData.h"                    // SSkillRecord
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8588: "CNIFSocketWnd", sizeof 0x7E0, base CNIFFrame (registered at 0xD67370).
SGWndRuntimeClass g_CNIFSocketWndRuntimeClass("CNIFSocketWnd", CNIFSocketWnd::CreateObject,
                                              CNIFSocketWnd::DestroyObject, &g_CNIFFrameRuntimeClass,
                                              sizeof(CNIFSocketWnd), 0);

// 0xD8ED14: the CNIFSocketWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFSocketWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSocketWnd::OnBindControls)         // 0x593760
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CNIFSocketWnd::OnMakeClicked)                         // 0x592BE0
    MSGMAP_ENTRY(0x1, 0x0, 57, 57, MSGSIG_V, CNIFSocketWnd::OnRemoveClicked)                       // 0x592C30
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSocketWnd::OnSimpleMsgBoxResult)   // 0x5939C0
END_MSGMAP()

namespace
{
    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFEnchantWnd.cpp";

    const DWORD kErrorColor        = 0xFFDBC99B;   // the error lines of the system messages
    const int   kSystemMessageType = 33;

    // The system message texts (CGInterface::ShowSystemMessage).
    enum
    {
        MSG_ITEM_NOT_SOCKETABLE = 27658,   // an equipment item without sockets
        MSG_SOCKET_NOT_OPEN     = 27659,   // make on a punched socket
        MSG_SOCKET_STONE_TWICE  = 27660,   // the stone is already in a socket
        MSG_SOCKET_CLOSED       = 27661,   // remove on a socket not punched
        MSG_STONE_WRONG_ITEM    = 27662,   // a weapon stone on armor or the reverse
        MSG_SOCKET_TAKEN        = 27663,   // the socket is not free
        MSG_SOCKET_EMPTY        = 27665,   // remove on an empty socket
        MSG_NOT_A_STONE         = 27667,   // neither an equipment item nor a socket stone
        MSG_SOCKET_CLOSED_DROP  = 6266,    // a stone dropped on a socket not punched
    };

    // The cursors (CGInterface::SetCursor) of the chosen operation.
    const int kCursorMake   = 174;
    const int kCursorRemove = 175;
    const int kCursorNone   = -1;

    // The stone kinds (SItemRecord::adwParamType[1] of a socket stone).
    const DWORD kStoneForWeapon = 1;
    const DWORD kStoneForArmor  = 2;
    // SItemRecord::adwParamType[19] (+0x300) of an equipment item: its socket count.
    const int kSocketCountParam = 19;
    const int kStoneKindParam   = 1;

    const int kMinSocketClass   = 11;   // the item class ((degree - 1) / 3 + 1) sockets need
    const int kEffectSize       = 128;
    const int kEffectLastFrame  = 23;
    const DWORD kMakeDurationMs   = 400;
    const DWORD kInsertDurationMs = 2000;
    const int kInventoryFirstSlot = 13;   // the result packet counts the 13 equipment slots too
    // The slot kinds: an inventory item (dropped here), the alchemy window's own item slots.
    const DWORD kSlotKindInventory = CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM;   // 70
    const DWORD kSlotKindAlchemy   = 168;

    // The colours of the item name (DefaultReject).
    const DWORD kSealRepairColor  = 0xFFFF75F2;
    const DWORD kSealColor        = 0xFFFFD953;
    const DWORD kMagicColor       = 0xFF00EAFF;
    const DWORD kPlainColor       = 0xFFFFFFFF;

    // The item slot of a CIFSlotWithHelpEx host.
    CIFSlotWithHelp* HostSlot(CGWndBase* pHost)
    {
        return static_cast<CIFSlotWithHelpEx*>(pHost)->m_pSlot;
    }

    // The main inventory (CIFMainPopup's first panel).
    CIFInventory* MainInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // The inventory holds an item of TypeID 3 / 3 / 11 / byTypeId4.
    bool InventoryHasTool(BYTE byTypeId4)
    {
        CIFInventory* pInventory = MainInventory();
        const BYTE byCount = pInventory->GetItemListSize();
        for ( int nSlot = 0; nSlot < byCount; ++nSlot )
        {
            CSOItem* pItem = pInventory->GetItemAt(nSlot);
            if ( !pItem || !pItem->IsValid() )
                continue;
            const STypeID type(pItem->GetRefObjData()->wTypeBits);
            if ( type.IsItem() && type.GetTID2() == 3 && type.GetTID3() == 11 && type.GetTID4() == byTypeId4 )
                return true;
        }
        return false;
    }

    void ShowError(int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(kSystemMessageType, nTextId, kErrorColor, 0, 1);
    }

    // The display name of the item record pRecord.
    const LWString* ItemName(const SItemRecord* pRecord)
    {
        return g_TextStringManager.GetText(pRecord->strNameStrID);
    }
}

// 0x591830
CNIFSocketWnd::CNIFSocketWnd()   // : CNIFFrame() (0x473600)
    : m_bBusy(0),
      m_bySelectedSocket(0xFF),
      m_pConfirmBox(NULL)
{
}

// 0x591880: ~CNIFFrame (0x473650).
CNIFSocketWnd::~CNIFSocketWnd()
{
}

// 0x592050
CNIFSocketWnd* CNIFSocketWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSocketWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSocketWnd();
}

// 0x591390
void CNIFSocketWnd::DestroyObject(CNIFSocketWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSocketWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x591870)
void* CNIFSocketWnd::GetClassMetadataAddress()
{
    return &g_CNIFSocketWndRuntimeClass;
}

// slot 1 (0x592040): the dword at record+0x0C (0xEE8594).
INT_PTR CNIFSocketWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSocketWndRuntimeClass.pParent;
}

// slot 3 (0x591820)
void* CNIFSocketWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFSocketWndMessageMap;
}

// 0x5918A0
void CNIFSocketWnd::ResetOperation()
{
    KillTimer(TIMER_PROGRESS);
    m_pGauge->m_fTarget = 0.0f;
    m_pGauge->m_fCurrent = 0.0f;
    m_nState = STATE_ABORT;
    KillTimer(TIMER_EFFECT);
    if ( m_pEffect->IsVisible() )
        m_pEffect->SetVisible(0);
    m_bBusy = 1;
    g_InterfaceNetSender.SendSocketCancel();
}

// 0x591910
void CNIFSocketWnd::SetSocketSlotState(BYTE bySocket, BYTE byState)
{
    CIFSlotWithHelp* pSlot = m_apSocketSlots[bySocket];
    pSlot->SetHelpTarget(0);
    switch ( byState )
    {
    case SOCKET_EMPTY:
        m_apSocketMarks[bySocket]->SetVisible(0);
        pSlot->ClearSlot();
        pSlot->SetFlag64(1);
        break;
    case SOCKET_FILLED:
        m_apSocketMarks[bySocket]->SetVisible(0);
        pSlot->SetFlag64(0);
        break;
    case SOCKET_CLOSED:
        m_apSocketMarks[bySocket]->SetVisible(1);
        pSlot->ClearSlot();
        pSlot->SetFlag64(0);
        break;
    default:
        if ( !BSAssertDialog(3415, s_szSourceFile, "") )
            __debugbreak();
        break;
    }
}

// 0x591A40
void CNIFSocketWnd::RemoveInterface850()
{
    g_NInterfaceResource.RemoveInterface(850);
}

// slot 5 (0x591A50)
void CNIFSocketWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_PROGRESS )
    {
        m_pGauge->m_fCurrent = (float)(50.0 / (double)m_dwDurationMs + m_pGauge->m_fCurrent);
        m_pGauge->m_fTarget = m_pGauge->m_fCurrent;
        if ( m_pGauge->m_fTarget >= 1.0f )
        {
            if ( m_nState == STATE_REMOVE )
                g_InterfaceNetSender.SendSocketRemove(m_bySelectedSocket, (BYTE)m_pItemSlot->GetSourceSlot(), 0);
            else if ( m_nState == STATE_MAKE )
                g_InterfaceNetSender.SendSocketCreate(m_bySelectedSocket, (BYTE)m_pItemSlot->GetSourceSlot(), 0);
            m_pGauge->m_fTarget = 1.0f;
            m_pGauge->m_fCurrent = 1.0f;
            KillTimer(TIMER_PROGRESS);
        }
    }
    else if ( dwTimerId == TIMER_EFFECT )
    {
        if ( m_pEffect->IsVisible() )
        {
            m_pEffect->AdvanceFrame();
            if ( m_pEffect->GetCurrentFrame() == kEffectLastFrame && !m_bBusy )
            {
                KillTimer(TIMER_EFFECT);
                m_pEffect->SetVisible(0);
            }
        }
    }
}

// 0x5921A0
bool CNIFSocketWnd::InventoryHasSocketRemover()
{
    return InventoryHasTool(9);
}

// 0x592240
bool CNIFSocketWnd::InventoryHasSocketPunch()
{
    return InventoryHasTool(10);
}

// 0x5922E0
void CNIFSocketWnd::UpdateSlotButtons()
{
    bool bCanMake = false;
    bool bCanRemove = false;
    m_pMakeButton->SetEnabled(false);
    m_pRemoveButton->SetEnabled(false);
    if ( m_bBusy )
        return;
    for ( int i = 0; i < SOCKET_COUNT; ++i )
    {
        if ( m_apSocketSlots[i]->HasNoIcon() )
        {
            if ( m_apSocketMarks[i]->IsVisible() && InventoryHasSocketPunch() )
                bCanMake = true;
        }
        else if ( InventoryHasSocketRemover() )
        {
            bCanRemove = true;
        }
    }
    if ( bCanMake )
        m_pMakeButton->SetEnabled(true);
    if ( bCanRemove )
        m_pRemoveButton->SetEnabled(true);
}

// 0x592A60
void CNIFSocketWnd::SetStatusMessage(BYTE byStatus)
{
    static const wchar_t* const s_apszKeys[] =
    {
        L"UIIT_STT_SOCKET_HELP_SOCKET_DEFAULT",
        L"UIIT_STT_SOCKET_HELP_SOCKET_ADD",
        L"UIIT_STT_SOCKET_HELP_SOCKET_MAKE",
        L"UIIT_STT_SOCKET_HELP_SOCKET_REMOVE",
    };
    if ( !m_pHelpText || byStatus > STATUS_REMOVE )
        return;
    m_pHelpText->SetText(g_TextStringManager.GetText(s_apszKeys[byStatus])->c_str());
}

// 0x592B70
void CNIFSocketWnd::CancelOperation()
{
    if ( (m_nState == STATE_MAKE || m_nState == STATE_REMOVE) && g_pCGInterface->m_nCursorOverride >= 0 )
        g_pCGInterface->SetCursor(kCursorNone);
    KillTimer(TIMER_PROGRESS);
    m_pGauge->m_fTarget = 0.0f;
    m_pGauge->m_fCurrent = 0.0f;
    m_nState = STATE_IDLE;
    SetStatusMessage(STATUS_DEFAULT);
}

// 0x592BE0
void CNIFSocketWnd::OnMakeClicked()
{
    if ( m_nState == STATE_IDLE && !m_pItemSlot->HasNoIcon() && g_pCGInterface->m_nCursorOverride < 0 )
    {
        m_nState = STATE_MAKE;
        g_pCGInterface->SetCursor(kCursorMake);
        SetStatusMessage(STATUS_ADD);
    }
}

// 0x592C30
void CNIFSocketWnd::OnRemoveClicked()
{
    if ( !m_pRemoveButton->m_bButtonEnabled )
        return;
    if ( m_bBusy && m_nState == STATE_INSERT )
    {
        m_bBusy = 1;
        g_InterfaceNetSender.SendSocketCancel();
    }
    else if ( m_nState == STATE_IDLE && !m_pItemSlot->HasNoIcon() && g_pCGInterface->m_nCursorOverride < 0 )
    {
        m_nState = STATE_REMOVE;
        g_pCGInterface->SetCursor(kCursorRemove);
        SetStatusMessage(STATUS_MAKE);
    }
}

// 0x593190
void CNIFSocketWnd::RefreshSocketSlots(CSOItem* pItem)
{
    for ( int i = 0; i < SOCKET_COUNT; ++i )
    {
        BYTE byState;
        if ( pItem->GetMagicOptionSlot(i)->dwId == (DWORD)-1 )
        {
            byState = SOCKET_CLOSED;
        }
        else
        {
            m_apSocketSlots[i]->SetEnabled(1);
            if ( pItem->GetMagicOptionSlot(i)->dwId )
            {
                SetSocketSlotState((BYTE)i, SOCKET_FILLED);
                SItemRecord* pStone = g_GlobalDataManager.GetItemData(pItem->GetMagicOptionSlot(i)->dwId);
                // Not in the original (fix): a stone missing from the client data is skipped, and its
                // skill is only preloaded (the original calls GetSkillData, which dereferences the
                // on-demand result unchecked, and does not use what it returns).
                if ( !pStone )
                    continue;
                g_GlobalDataManager.FindSkillDataOnDemand(pItem->GetMagicOptionSlot(i)->dwValue);
                CSOItem stone;
                stone.SetRefItemId(pStone->dwID);
                stone.SetQuantity(1);
                m_apSocketSlots[i]->SetSlotObjectFromValue(&stone);
                m_apSocketSlots[i]->SetPrimaryTextureName(LString(pStone->strAssocFileIcon), 0, 0);
                m_apSocketSlots[i]->SetHelpTarget(pItem->GetMagicOptionSlot(i)->dwValue);
                continue;
            }
            byState = SOCKET_EMPTY;
        }
        SetSocketSlotState((BYTE)i, byState);
    }
}

// 0x5933D0
void CNIFSocketWnd::OnSocketSlotSelected(CIFSlotWithHelp* pSlot)
{
    m_bySelectedSocket = 0xFF;
    int nSocket = 0;
    while ( m_apSocketSlots[nSocket] != pSlot )
    {
        if ( ++nSocket >= SOCKET_COUNT )
        {
            CancelOperation();
            return;
        }
    }
    m_bySelectedSocket = (BYTE)nSocket;

    if ( m_nState == STATE_MAKE )
    {
        if ( !m_apSocketMarks[nSocket]->IsVisible() )
        {
            ShowError(MSG_SOCKET_NOT_OPEN);
            CancelOperation();
            return;
        }
        m_dwOperationArg = m_bySelectedSocket;
        AddTimer(TIMER_PROGRESS, TIMER_TICK_MS);
        m_pGauge->m_fCurrent = 0.0f;
        m_dwDurationMs = kMakeDurationMs;
        m_bBusy = 1;
        g_pCGInterface->SetCursor(kCursorNone);
    }
    else if ( m_nState == STATE_REMOVE )
    {
        if ( m_apSocketMarks[nSocket]->IsVisible() )
        {
            ShowError(MSG_SOCKET_CLOSED);
            CancelOperation();
            return;
        }
        CIFSlotWithHelp* pSocket = m_apSocketSlots[m_bySelectedSocket];
        if ( pSocket->HasNoIcon() )
        {
            ShowError(MSG_SOCKET_EMPTY);
            CancelOperation();
            return;
        }
        const SItemRecord* pStone = g_GlobalDataManager.GetItemData(pSocket->GetSlotObject()->GetRefItemId());
        wchar_t szText[128];
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_STT_SOCKET_OUT")->c_str(),
                   ItemName(pStone)->c_str());
        m_pConfirmBox = g_pCGInterface->CreateSimpleMsgBoxEx(this, LWString(szText),
                                                             LWString(L"UIIS_CTL_CONFIRM"), 1, this);
        m_pConfirmBox->SetParam("SOCKET_JOB", STATE_REMOVE);
        m_pConfirmBox->SetVisible(1);
    }
}

// 0x593630
void CNIFSocketWnd::ResetUi()
{
    const int nCursor = g_pCGInterface->m_nCursorOverride;
    if ( nCursor == kCursorMake || nCursor == kCursorRemove )
    {
        m_nState = STATE_IDLE;
        g_pCGInterface->SetCursor(kCursorNone);
    }
    m_pItemSlot->SetSlotObject(NULL);
    m_pItemSlot->SetPrimaryTextureName(LString(""), 0, 0);
    for ( int i = 0; i < SOCKET_COUNT; ++i )
    {
        m_apSocketSlots[i]->SetSlotObject(NULL);
        m_apSocketSlots[i]->SetPrimaryTextureName(LString(""), 0, 0);
        m_apSocketSlots[i]->SetEnabled(1);
        m_apSocketSlots[i]->SetFlag64(0);
        m_apSocketMarks[i]->SetVisible(1);
        m_apSocketSlots[i]->SetHelpTarget(0);
    }
    m_pItemName->SetText(L" ");
    m_pMakeButton->SetEnabled(false);
    m_pRemoveButton->SetEnabled(false);
}

// 0x593760
int CNIFSocketWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static const int s_anMarkIds[SOCKET_COUNT] = { CONTROL_MARK_1, CONTROL_MARK_2, CONTROL_MARK_3 };

    m_pItemName = static_cast<CNIFWnd*>(FindChildById(CONTROL_ITEM_NAME));
    m_pHelpText = static_cast<CNIFWnd*>(FindChildById(CONTROL_HELP_TEXT));
    SIZE size;
    m_pHelpText->GetSize(&size);
    m_pHelpText->m_font.SetMaxWidth(size.cx);

    m_pItemSlot = HostSlot(FindChildById(CONTROL_ITEM_SLOT));
    m_pItemSlot->ClearSlot();
    m_pItemSlot->SetFlag64(1);
    m_pItemSlot->SetSlotKind(kSlotKindAlchemy);

    for ( int i = 0; i < SOCKET_COUNT; ++i )
        m_apSocketMarks[i] = static_cast<CNIFWnd*>(FindChildById(s_anMarkIds[i]));
    for ( int i = 0; i < SOCKET_COUNT; ++i )
    {
        m_apSocketSlots[i] = HostSlot(FindChildById(CONTROL_SOCKET_SLOT + i));
        m_apSocketSlots[i]->ClearSlot();
        m_apSocketSlots[i]->SetFlag64(0);
        m_apSocketSlots[i]->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_SKILL);
        m_apSocketSlots[i]->SetHelpTarget(0);
        m_apSocketSlots[i]->m_nSourceIndex = i;
        SetSocketSlotState((BYTE)i, SOCKET_CLOSED);
    }

    m_pGauge = static_cast<CNIFGauge*>(FindChildById(CONTROL_GAUGE));
    m_pGauge->m_fCurrent = 0.0f;
    m_pGauge->m_fTarget = 0.0f;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_282))->m_bConsumeMouse = 0;
    m_pMakeButton = static_cast<CNIFButton*>(FindChildById(CONTROL_MAKE));
    m_pRemoveButton = static_cast<CNIFButton*>(FindChildById(CONTROL_REMOVE));
    m_nState = STATE_IDLE;
    m_dw794 = 0;
    ResetUi();
    SetStatusMessage(STATUS_DEFAULT);

    RECT rcEffect = { 0, 0, kEffectSize, kEffectSize };
    m_pEffect = static_cast<CIFDecoratedStatic*>(CGWnd::CreateWnd(this, &g_CIFDecoratedStaticRuntimeClass,
                                                                  &rcEffect, CONTROL_EFFECT, 0));
    m_pEffect->SetVisible(0);
    m_pEffect->SetBlendMode(0);
    m_pEffect->SetFlag39D(1);
    m_pEffect->SetDecorationCellSize(kEffectSize, kEffectSize);
    m_pEffect->SetCellGrid(100);
    m_pEffect->SetFrameCount(24);
    m_pEffect->SetFollowGeometry(1);

    m_pMakeButton->AddStyle(CNIFWnd::STYLE_TOOLTIP);
    m_pRemoveButton->AddStyle(CNIFWnd::STYLE_TOOLTIP);
    m_pMakeButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_SOCKET_BUTTON_SOCKET_MAKE"));
    m_pRemoveButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_SOCKET_BUTTON_SOCKET_REMOVE"));
    return 1;
}

// 0x5939C0
int CNIFSocketWnd::OnSimpleMsgBoxResult(DWORD wParam, int nResult)
{
    if ( m_pConfirmBox->m_dwPayloadWndId != wParam )
    {
        CancelOperation();
        g_pCGInterface->CloseSimpleMsgBox(wParam);
        return 1;
    }

    const int nJob = (int)m_pConfirmBox->GetParam("SOCKET_JOB");
    if ( nJob == -1 || !nResult )
    {
        CancelOperation();
    }
    else if ( nJob == STATE_REMOVE || nJob == STATE_INSERT )
    {
        const char* pszEffect;
        if ( nJob == STATE_REMOVE )
        {
            AddTimer(TIMER_PROGRESS, TIMER_TICK_MS);
            m_pGauge->m_fCurrent = 0.0f;
            m_dwDurationMs = kMakeDurationMs;
            m_bBusy = 1;
            g_pCGInterface->SetCursor(kCursorNone);
            CIFSlotWithHelp* pSocket = m_apSocketSlots[m_bySelectedSocket];
            m_dwOperationArg = pSocket->GetSlotObject()->GetRefItemId();
            m_dwRemovedSkillId = pSocket->GetHelpTargetId();
            pszEffect = "interface\\alchemy\\alcm_socket_fx02.ddj";
        }
        else
        {
            m_dwOperationArg = (DWORD)m_pConfirmBox->GetParam("SOCKET_SEL");
            const DWORD dwStoneSlot = (DWORD)m_pConfirmBox->GetParam("TARGET_SLOT");
            g_InterfaceNetSender.SendSocketInsert(m_bySelectedSocket, (BYTE)m_pItemSlot->GetSourceSlot(),
                                                  (BYTE)dwStoneSlot, 0);
            AddTimer(TIMER_PROGRESS, TIMER_TICK_MS);
            m_pGauge->m_fCurrent = 0.0f;
            m_dwDurationMs = kInsertDurationMs;
            m_bBusy = 1;
            m_nState = STATE_INSERT;
            UpdateSlotButtons();
            m_pRemoveButton->SetText(
                g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX_BUTTON_DISMANTLING_CANCEL")->c_str());
            m_pRemoveButton->SetEnabled(true);
            pszEffect = "interface\\alchemy\\alcm_socket_fx01.ddj";
        }
        if ( m_pEffect )
        {
            // The effect plays centred over the mark of the chosen socket.
            RECT rcMark;
            m_apSocketMarks[m_bySelectedSocket]->GetRect(&rcMark);
            m_pEffect->MoveTo((rcMark.right - kEffectSize) / 2 + rcMark.left,
                              (rcMark.bottom - kEffectSize) / 2 + rcMark.top);
            m_pEffect->SetDecorationTexture(LString(pszEffect));
            m_pEffect->SetDecorationProgress(0);
            m_pEffect->SetVisible(1);
            AddTimer(TIMER_EFFECT, TIMER_TICK_MS);
        }
    }
    g_pCGInterface->CloseSimpleMsgBox(wParam);
    m_pConfirmBox = NULL;
    return 1;
}

// 0x593CB0
void CNIFSocketWnd::OnSocketResult(BYTE byInventorySlot)
{
    if ( !m_bBusy )
        return;

    if ( byInventorySlot == 0xFF )
    {
        RefreshSocketSlots(m_pItemSlot->GetSlotObject());
        m_nState = STATE_IDLE;
        m_bBusy = 0;
        if ( m_pEffect->IsVisible() )
            m_pEffect->SetVisible(0);
        KillTimer(TIMER_PROGRESS);
        m_pGauge->m_fTarget = 0.0f;
        m_pGauge->m_fCurrent = 0.0f;
        UpdateSlotButtons();
        m_pRemoveButton->SetText(g_TextStringManager.GetText(L"UIIT_CTL_SOCKET_BUTTON_REMOVE")->c_str());
        return;
    }

    wchar_t szText[128];
    switch ( m_nState )
    {
    case STATE_MAKE:
        g_pSoundBody->PlayUiSound(L"snd_socket_punch");
        SetSocketSlotState(m_bySelectedSocket, SOCKET_EMPTY);
        break;

    case STATE_INSERT:
    {
        g_pSoundBody->PlayUiSound(L"snd_socket_setin");
        SetSocketSlotState(m_bySelectedSocket, SOCKET_EMPTY);
        const CSOItem::SMagicOptionSlot* pSocket =
            m_pItemSlot->GetSlotObject()->GetMagicOptionSlot((int)m_dwOperationArg);
        const SItemRecord* pStone = g_GlobalDataManager.GetItemData(pSocket->dwId);
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pSocket->dwValue);
        // Not in the original (fix): a stone or skill missing from the client data.
        const int nSkillLevel = ( pSkill && pSkill->GetRecord() ) ? (int)pSkill->GetRecord()->byBasicLevel : 0;
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_SOCKET_ALCHEMY_SUCCESS")->c_str(),
                   pStone ? ItemName(pStone)->c_str() : L"", nSkillLevel);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        m_pEffect->SetVisible(0);
        KillTimer(TIMER_EFFECT);
        m_pRemoveButton->SetText(g_TextStringManager.GetText(L"UIIT_CTL_SOCKET_BUTTON_REMOVE")->c_str());
        break;
    }

    case STATE_REMOVE:
    {
        const SItemRecord* pStone = g_GlobalDataManager.GetItemData(m_dwOperationArg);
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_SOCKET_DELETE_SUCCESS")->c_str(),
                   pStone ? ItemName(pStone)->c_str() : L"");   // Not in the original (fix): the NULL test
        g_pCGInterface->ShowSystemMessageByType(0, szText);

        // The skill of the removed stone leaves the quick bar unless another inventory item still has
        // a socket with it.
        CIFInventory* pInventory = MainInventory();
        bool bStillGranted = false;
        for ( int nSlot = 0; nSlot < pInventory->GetItemListSize() && !bStillGranted; ++nSlot )
        {
            CSOItem* pItem = pInventory->GetItemAt(nSlot);
            if ( !pItem->m_bValid || !pItem->HasMagicOptions() )
                continue;
            for ( int i = 0; i < SOCKET_COUNT; ++i )
            {
                if ( pItem->GetMagicOptionSlot(i)->dwValue == m_dwRemovedSkillId )
                {
                    bStillGranted = true;
                    break;
                }
            }
        }
        if ( !bStillGranted )
            g_pCGInterface->GetUnderMenuBar()->UpdateSkillShortcuts(m_dwRemovedSkillId, 0);
        g_pSoundBody->PlayUiSound(L"snd_socket_remove");
        SetSocketSlotState(m_bySelectedSocket, SOCKET_EMPTY);
        break;
    }
    }

    KillTimer(TIMER_PROGRESS);
    m_pGauge->m_fTarget = 0.0f;
    m_pGauge->m_fCurrent = 0.0f;
    SetStatusMessage(m_nState == STATE_INSERT ? STATUS_REMOVE : STATUS_DEFAULT);
    m_nState = STATE_IDLE;
    m_bBusy = 0;
    CIFSlotWithHelp* pInventorySlot = MainInventory()->GetSlotWnd(byInventorySlot - kInventoryFirstSlot);
    ResetUi();
    // The item is dropped on the page again: the sockets show its new state.
    DefaultReject(pInventorySlot, (INT_PTR)m_pItemSlot, 0);
}

// 0x59F250
void CNIFSocketWnd::CopySlotItem(CIFSlotWithHelp* pSource, CIFSlotWithHelp* pTarget)
{
    if ( pSource == pTarget )
        return;
    CSOItem copy;
    copy = *pSource->GetSlotObject();
    copy.SetQuantity(pSource->GetSlotObject()->GetOverlapCount());
    copy.SetRefItemId(pSource->GetSlotObject()->GetRefItemId());
    pTarget->SetSlotObject(pSource->GetSlotObject());
    pTarget->m_slotItem = copy;
    pTarget->m_slotItem.SetRefItemId(copy.GetRefItemId());
    pTarget->SetSourceSlot(pSource->GetSourceIndex());
    pTarget->SetPrimaryTextureName(LString(pSource->m_primaryTextureName), 0, 0);
    pTarget->SetSubKind(pSource->GetSlotKind());
    pTarget->SetHelpTarget(pSource->GetHelpTargetId());
    pTarget->SetHelpKind(pSource->GetHelpKind());
}

// slot 28 (0x59F3E0)
char CNIFSocketWnd::DefaultReject(CGWnd* pSourceWnd, INT_PTR arg2, int /*nDepth*/)
{
    CIFSlotWithHelp* pSource = static_cast<CIFSlotWithHelp*>(pSourceWnd);
    CIFSlotWithHelp* pTarget = reinterpret_cast<CIFSlotWithHelp*>(arg2);
    const SItemRecord* pRecord = pSource->m_slotItem.GetRefObjData();

    if ( pSource->GetSlotKind() != kSlotKindInventory )
        return 1;
    if ( m_nState == STATE_MAKE || m_nState == STATE_REMOVE
      || pSource->GetSlotKind() == kSlotKindAlchemy )
        return 1;
    if ( m_nState != STATE_IDLE )
        return 0;

    // An equipment item: it goes into the item slot.
    if ( pRecord->IsEquipment() )
    {
        if ( ((int)pRecord->byExt1D0 - 1) / 3 + 1 < kMinSocketClass )
        {
            g_pCGInterface->ShowSystemMessageByType(5,
                g_TextStringManager.GetText(L"UIIT_MSG_SOCKET_LEVEL_MISMATCH")->c_str());
            return 1;
        }
        const STypeID type(pRecord->wTypeBits);
        if ( !(type.IsArmor() || pRecord->IsWeapon()) || !pRecord->adwParamType[kSocketCountParam] )
        {
            ShowError(MSG_ITEM_NOT_SOCKETABLE);
            return 1;
        }

        ResetUi();
        CopySlotItem(pSource, m_pItemSlot);
        LWString strName(ItemName(pRecord)->c_str());
        CSOItem* pItem = pSource->GetSlotObject();
        if ( pItem->GetOptLevel() )
        {
            wchar_t szName[128];
            swprintf_s(szName, 128, L"%s + %d", strName.c_str(), (int)pItem->GetOptLevel());
            strName = szName;
        }
        DWORD dwColor;
        if ( CSOItem::IsRarity2Or6(pRecord) )
            dwColor = pItem->HasRepairParam() ? kSealRepairColor : kSealColor;
        else if ( pItem->GetMagicParamNum() )
            dwColor = kMagicColor;
        else
            dwColor = kPlainColor;
        m_pItemName->m_font.SetAllColorSlots(dwColor);
        m_pItemName->SetText(strName.c_str());
        RefreshSocketSlots(pItem);
        UpdateSlotButtons();
        return 1;
    }

    // A socket stone dropped on a socket.
    if ( !STypeID(pRecord->wTypeBits).IsTypeId_3_3_11_8() )
    {
        ShowError(MSG_NOT_A_STONE);
        return 1;
    }
    if ( m_pItemSlot->HasNoIcon() || !pTarget )
        return 0;

    const SItemRecord* pEquipment = m_pItemSlot->GetSlotObject()->GetRefObjData();
    const DWORD dwStoneKind = pRecord->adwParamType[kStoneKindParam];
    if ( !((STypeID(pEquipment->wTypeBits).IsArmor() && dwStoneKind == kStoneForArmor)
        || (pEquipment->IsWeapon() && dwStoneKind == kStoneForWeapon)) )
    {
        ShowError(MSG_STONE_WRONG_ITEM);
        return 1;
    }
    if ( !(pTarget->HasNoIcon() && pTarget->m_bEnabled) )
    {
        ShowError(MSG_SOCKET_TAKEN);
        return 1;
    }
    if ( (int)pRecord->adwParamType[kSocketCountParam] > SOCKET_COUNT && !BSAssertDialog(3542, s_szSourceFile, "") )
        __debugbreak();
    for ( int i = 0; i < SOCKET_COUNT; ++i )
    {
        const CSOItem::SMagicOptionSlot* pSocket = m_pItemSlot->GetSlotObject()->GetMagicOptionSlot(i);
        if ( pSocket && pSocket->dwId == pRecord->dwID )
        {
            ShowError(MSG_SOCKET_STONE_TWICE);
            return 1;
        }
    }

    const int nSockets = (int)pEquipment->adwParamType[kSocketCountParam];
    int nSocket = 0;
    if ( nSockets <= 0 )
        return 1;
    while ( m_apSocketSlots[nSocket] != pTarget )
    {
        if ( ++nSocket >= nSockets )
            return 1;
    }
    m_bySelectedSocket = (BYTE)nSocket;
    if ( m_apSocketMarks[m_bySelectedSocket]->IsVisible() )
    {
        g_pCGInterface->ShowSystemMessage(1, MSG_SOCKET_CLOSED_DROP, kErrorColor, 0, 1);
        return 1;
    }
    if ( !m_pConfirmBox )
    {
        wchar_t szText[128];
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_STT_SOCKET_IN")->c_str(),
                   ItemName(pSource->GetSlotObject()->GetRefObjData())->c_str());
        m_pConfirmBox = g_pCGInterface->CreateSimpleMsgBoxEx(this, LWString(szText),
                                                             LWString(L"UIIS_CTL_CONFIRM"), 1, this);
        m_pConfirmBox->SetParam("SOCKET_JOB", STATE_INSERT);
        m_pConfirmBox->SetParam("SOCKET_SEL", nSocket);
        m_pConfirmBox->SetParam("TARGET_SLOT", pSource->GetSourceIndex());
    }
    return 1;
}
