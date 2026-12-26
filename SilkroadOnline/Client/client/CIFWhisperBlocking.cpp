#include "CIFWhisperBlocking.h"
#include "CIFWhisperBlockingSlot.h"
#include "CIFMessageBox.h"
#include "CIFButton.h"
#include "CIFStatic.h"
#include "CIFScrollManager.h"
#include "CGFontTexture.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // the name filter
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "BSLib/Util/StringCheck.h"             // CStringCheck::IsAllowedName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB5B0 (registered at 0xD6F560): "CIFWhisperBlocking", sizeof 0x7F0, base CIFFrame.
SGWndRuntimeClass g_CIFWhisperBlockingRuntimeClass("CIFWhisperBlocking", CIFWhisperBlocking::CreateObject,
                                                   CIFWhisperBlocking::DestroyObject, &g_CIFFrameRuntimeClass,
                                                   sizeof(CIFWhisperBlocking), 0);

// 0xDB218C: the CIFWhisperBlocking message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFWhisperBlocking, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFWhisperBlocking::OnAddClicked)                   // 0x7200C0
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CIFWhisperBlocking::OnDeleteClicked)                // 0x720B60
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFWhisperBlocking::OnSlotClicked)                // 0x7217F0
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFWhisperBlocking::OnNameInputResult) // 0x720590
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFWhisperBlocking::OnDeleteConfirmationResult) // 0x720380
END_MSGMAP()

namespace
{
    const char* const s_szLayout   = "resinfo\\ifwhisperblocking.txt";
    const char* const s_szRowImage = "interface\\guild\\gil_bar02_deselect.ddj";

    // The list (CIFScrollManager) of the rows: 312 x 24, 23 pixels apart, 10 visible.
    const int   ROW_HEIGHT          = 23;
    const int   SLOT_CX             = 312;
    const int   SLOT_CY             = 24;
    const int   LIST_INSERT_TOP     = 1;    // CIFScrollManager::InsertItem modes
    const int   LIST_INSERT_AT      = 4;

    // The message boxes.
    const int   NAME_INPUT_CX       = 306;
    const int   NAME_INPUT_CY       = 151;
    const BYTE  NAME_INPUT_LAYOUT   = 4;
    const BYTE  NAME_INPUT_KIND     = 7;
    const DWORD BOX_TYPE_NAME_INPUT = 81;   // the "type" parameter
    const DWORD BOX_TYPE_DELETE     = 82;
    const BYTE  CONFIRM_BOX_BUTTONS = 1;
    const int   MSGBOX_ANSWER_YES   = 1;

    // SInterfaceNetSender::SendChatBlockRequest operations.
    const BYTE  BLOCK_REQUEST_ADD    = 1;
    const BYTE  BLOCK_REQUEST_DELETE = 2;
}

// 0x721D50
CIFWhisperBlocking::CIFWhisperBlocking()   // : CIFFrame() (0x8151E0)
    : m_pNameInput(NULL)
    , m_pHelp(NULL)
{
}

// 0x721C20 (scalar deleting 0x721E10): the rows map and the name, then ~CIFFrame (0x815210). The
// command button table is never freed (original).
CIFWhisperBlocking::~CIFWhisperBlocking()
{
}

// 0x721E30
CIFWhisperBlocking* CIFWhisperBlocking::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWhisperBlocking));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWhisperBlocking();
}

// 0x71FBB0
void CIFWhisperBlocking::DestroyObject(CIFWhisperBlocking* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWhisperBlocking();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x721D20)
void* CIFWhisperBlocking::GetClassMetadataAddress()
{
    return &g_CIFWhisperBlockingRuntimeClass;
}

// slot 1 (0x721D40): the dword at record+0x0C (0xEEB5BC).
INT_PTR CIFWhisperBlocking::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWhisperBlockingRuntimeClass.pParent;
}

// slot 3 (0x71FBD0)
void* CIFWhisperBlocking::GetSharedDispatchMetadata()
{
    return &g_CIFWhisperBlockingMessageMap;
}

// slot 4 (0x71FBE0)
int CIFWhisperBlocking::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId < CONTROL_SLOT_BASE || nId >= CONTROL_SLOT_BASE + MAX_BLOCKED )
        return -1;
    return CONTROL_SLOT_BASE;
}

// slot 10 (0x7208E0)
char CIFWhisperBlocking::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("WhisperBlockingList"), this);
    m_resource.CreateControlsFromLayout(LString("CommandButton"), this);

    m_pCount = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_COUNT, true));
    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(ROW_HEIGHT);
    m_pList->SetVisibleItemCount(VISIBLE_ROWS);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
    for ( int i = 0; i < VISIBLE_ROWS; ++i )
        m_resource.FindValueByKey(CONTROL_ROW_FIRST + i, true)->SetPrimaryTextureName(LString(s_szRowImage), 0, 0);

    m_ppCommandButtons = new CIFButton*[COMMAND_COUNT];
    for ( int i = 0; i < COMMAND_COUNT; ++i )
    {
        m_ppCommandButtons[i] = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_COMMAND_FIRST + i, true));
        m_ppCommandButtons[i]->FontTexture().AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
    }

    m_pHelp = m_resource.FindValueByKey(CONTROL_HELP, true);
    m_pHelp->AddStyle(CIFWnd::STYLE_TOOLTIP);
    const LWString strHelp(*g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_SERVER_HELP"));
    m_pHelp->SetTooltipText(&strHelp);
    m_nSelectedId = -1;
    UpdateBlockedCount();
    return 1;
}

// 0x71FC10
void CIFWhisperBlocking::CloseNameInput()
{
    if ( m_pNameInput )
    {
        CGWnd::ScheduleWindowDelete(m_pNameInput);
        m_pNameInput = NULL;
    }
}

// 0x71FED0
void CIFWhisperBlocking::OpenNameInput()
{
    CloseNameInput();
    const RECT rcBox = { 0, 0, NAME_INPUT_CX, NAME_INPUT_CY };
    m_pNameInput = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(GetParent(), &g_CIFMessageBoxRuntimeClass, &rcBox, CONTROL_NAME_INPUT, 0));
    m_pNameInput->SwitchBoxType(NAME_INPUT_LAYOUT);
    m_pNameInput->SetInputBoxLayout(NAME_INPUT_KIND);
    m_pNameInput->SetVisible(1);
    m_pNameInput->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pNameInput, 0);
    m_pNameInput->RequestTailReorder();
    m_pNameInput->SetParam("type", BOX_TYPE_NAME_INPUT);
}

// 0x71FF90
void CIFWhisperBlocking::UpdateBlockedCount()
{
    m_pCount->SetTextFormatted(L": %d / %d", (int)m_mapSlots.size(), (int)MAX_BLOCKED);
}

// 0x720400
void CIFWhisperBlocking::ShowDeleteConfirmation(LWString strName)
{
    if ( strName.empty() )
        return;
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                             CONFIRM_BOX_BUTTONS, this);
    if ( !pBox )
        return;
    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_STT_BLOCKMAN_DELETE_WND")->c_str(), strName.c_str());
    pBox->SetMessageText(LWString(szText), 0xFFFFFFFF, 1);
    pBox->SetParam("type", BOX_TYPE_DELETE);
}

// 0x721010
int CIFWhisperBlocking::FindUnusedSlotId()
{
    int nPrevious = 0;
    bool bAny = false;
    for ( SlotMap::iterator it = m_mapSlots.begin(); it != m_mapSlots.end(); ++it )
    {
        if ( (unsigned int)(it->first - nPrevious) > 1 )
            return nPrevious + 1;
        nPrevious = it->first;
        bAny = true;
    }
    return bAny ? nPrevious + 1 : 0;
}

// 0x721560
void CIFWhisperBlocking::AddBlockedName(const LWString* pName)
{
    const RECT rcSlot = { 0, 0, SLOT_CX, SLOT_CY };
    const int nSlotId = FindUnusedSlotId();
    CIFWhisperBlockingSlot* pSlot = static_cast<CIFWhisperBlockingSlot*>(
        CGWnd::CreateWnd(this, &g_CIFWhisperBlockingSlotRuntimeClass, &rcSlot, nSlotId + CONTROL_SLOT_BASE, 0));
    m_mapSlots.insert(SlotMap::value_type(nSlotId, pSlot));
    if ( (int)m_mapSlots.size() >= VISIBLE_ROWS )
        m_pList->InsertItem(pSlot, LIST_INSERT_TOP, 0);
    else
        m_pList->InsertItem(pSlot, LIST_INSERT_AT, (int)m_mapSlots.size());
    pSlot->SetBlockedName(*pName);
    UpdateBlockedCount();
}

// 0x721620
void CIFWhisperBlocking::RemoveBlockedName(LWString strName)
{
    for ( SlotMap::iterator it = m_mapSlots.begin(); it != m_mapSlots.end(); ++it )
    {
        if ( it->second->GetBlockedName() != strName )
            continue;
        CIFWhisperBlockingSlot* pSlot = it->second;
        pSlot->ClearBlockedName();
        CGWnd::ScheduleWindowDelete(pSlot);
        m_pList->RemoveItem(pSlot);
        m_strSelected.assign(L"", (size_t)0);
        m_mapSlots.erase(it);
        UpdateBlockedCount();
        return;
    }
}

// 0x7200C0
void CIFWhisperBlocking::OnAddClicked()
{
    if ( !m_pNameInput )
        OpenNameInput();
}

// 0x720B60
void CIFWhisperBlocking::OnDeleteClicked()
{
    // The original tests the name's buffer pointer, which is never NULL.
    ShowDeleteConfirmation(m_strSelected);
}

// 0x7217F0
void CIFWhisperBlocking::OnSlotClicked()
{
    m_nSelectedId = CGWnd::GetMessageSenderControlId();
    for ( SlotMap::iterator it = m_mapSlots.begin(); it != m_mapSlots.end(); ++it )
        it->second->SetSelected(false);
    SlotMap::iterator it = m_mapSlots.find(m_nSelectedId - CONTROL_SLOT_BASE);
    if ( it == m_mapSlots.end() )
        return;
    it->second->SetSelected(true);
    m_strSelected = it->second->GetBlockedName();
}

// 0x720590
int CIFWhisperBlocking::OnNameInputResult(int /*nParam1*/, int nAnswer)
{
    if ( m_pNameInput->GetParam("type") == BOX_TYPE_NAME_INPUT && nAnswer == MSGBOX_ANSWER_YES )
    {
        const LWString strName(reinterpret_cast<const wchar_t*>(m_pNameInput->GetParam("string")));
        if ( !strName.empty() )
        {
            CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
            if ( pFilter->IsAllowedName(strName) )
                g_InterfaceNetSender.SendChatBlockRequest(BLOCK_REQUEST_ADD, strName);
            else
                g_pCGInterface->ShowSystemMessageByType(0,
                    g_TextStringManager.GetText(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING")->c_str());
        }
    }
    CloseNameInput();
    return 1;
}

// 0x720380
int CIFWhisperBlocking::OnDeleteConfirmationResult(DWORD dwBoxId, int nAnswer)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( !pBox )
        return 1;
    if ( pBox->GetParam("type") == BOX_TYPE_DELETE && nAnswer == MSGBOX_ANSWER_YES )
        g_InterfaceNetSender.SendChatBlockRequest(BLOCK_REQUEST_DELETE, m_strSelected);
    g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
    return 1;
}
