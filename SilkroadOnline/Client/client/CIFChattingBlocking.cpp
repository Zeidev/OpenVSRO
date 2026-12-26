#include "CIFChattingBlocking.h"
#include "CIFChattingBlockingSlot.h"
#include "CIFMessageBox.h"
#include "CIFStatic.h"
#include "CIFScrollManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // the name filter
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CTextStringManager.h"                 // g_TextStringManager
#include "BSLib/Util/StringCheck.h"             // CStringCheck::IsAllowedName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB570 (registered at 0xD6F440): "CIFChattingBlocking", sizeof 0x7F0, base CIFFrame.
SGWndRuntimeClass g_CIFChattingBlockingRuntimeClass("CIFChattingBlocking", CIFChattingBlocking::CreateObject,
                                                    CIFChattingBlocking::DestroyObject, &g_CIFFrameRuntimeClass,
                                                    sizeof(CIFChattingBlocking), 0);

// 0xDB1ED4: the CIFChattingBlocking message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFChattingBlocking, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFChattingBlocking::OnAddClicked)                  // 0x71D340
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CIFChattingBlocking::OnDeleteClicked)               // 0x71DBA0
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CIFChattingBlocking::OnSlotClicked)                 // 0x71EF00
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFChattingBlocking::OnNameInputResult) // 0x71F030
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFChattingBlocking::OnDeleteConfirmationResult) // 0x71F110
END_MSGMAP()

namespace
{
    const char* const s_szLayout   = "resinfo\\ifchattingblocking.txt";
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
    const DWORD BOX_TYPE_NAME_INPUT = 60;   // the "type" parameter
    const DWORD BOX_TYPE_DELETE     = 61;
    const BYTE  CONFIRM_BOX_BUTTONS = 1;
    const int   MSGBOX_ANSWER_YES   = 1;

    const wchar_t WILDCARD          = L'*';

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x71F5E0
CIFChattingBlocking::CIFChattingBlocking()   // : CIFFrame() (0x8151E0)
    : m_pNameInput(NULL)
    , m_pCount(NULL)
    , m_pHelp(NULL)
    , m_nMaxSlotIndex(0)
{
}

// 0x71F4E0 (scalar deleting 0x71F6D0): the rows map and the name, then ~CIFFrame (0x815210).
CIFChattingBlocking::~CIFChattingBlocking()
{
}

// 0x71F6F0
CIFChattingBlocking* CIFChattingBlocking::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChattingBlocking));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChattingBlocking();
}

// 0x71CE30
void CIFChattingBlocking::DestroyObject(CIFChattingBlocking* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChattingBlocking();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x71F5B0)
void* CIFChattingBlocking::GetClassMetadataAddress()
{
    return &g_CIFChattingBlockingRuntimeClass;
}

// slot 1 (0x71F5D0): the dword at record+0x0C (0xEEB57C).
INT_PTR CIFChattingBlocking::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChattingBlockingRuntimeClass.pParent;
}

// slot 3 (0x71CE50)
void* CIFChattingBlocking::GetSharedDispatchMetadata()
{
    return &g_CIFChattingBlockingMessageMap;
}

// slot 4 (0x71CE60)
int CIFChattingBlocking::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int nIndex = 0; nIndex <= m_nMaxSlotIndex; ++nIndex )
    {
        if ( nId == CONTROL_SLOT_BASE + nIndex )
            return CONTROL_SLOT_BASE;
    }
    return -1;
}

// 0x71CE90
void CIFChattingBlocking::CloseNameInput()
{
    if ( m_pNameInput )
    {
        CGWnd::ScheduleWindowDelete(m_pNameInput);
        m_pNameInput = NULL;
    }
}

// 0x71D150
void CIFChattingBlocking::UpdateBlockedCount()
{
    const int nCount = (int)m_mapSlots.size();
    m_pCount->SetTextFormatted(L": %d", nCount);
    if ( m_nMaxSlotIndex < nCount )
        m_nMaxSlotIndex = nCount;
}

// 0x71D190
void CIFChattingBlocking::OpenNameInput()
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

// 0x71D340
void CIFChattingBlocking::OnAddClicked()
{
    if ( !m_pNameInput )
        OpenNameInput();
}

// 0x71D5F0
void CIFChattingBlocking::ShowDeleteConfirmation(LWString strName)
{
    if ( strName.empty() )
        return;
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                             CONFIRM_BOX_BUTTONS, this);
    if ( !pBox )
        return;
    wchar_t szText[128];
    swprintf_s(szText, 128, Text(L"UIIT_STT_BLOCKMAN_DELETE_WND"), strName.c_str());
    pBox->SetMessageText(LWString(szText), 0xFFFFFFFF, 1);
    pBox->SetParam("type", BOX_TYPE_DELETE);
}

// slot 10 (0x71D980)
char CIFChattingBlocking::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ChattingBlockingList"), this);
    m_resource.CreateControlsFromLayout(LString("CommandButton"), this);

    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(ROW_HEIGHT);
    m_pList->SetVisibleItemCount(VISIBLE_ROWS);
    m_pList->SetTopOffset(0);
    for ( int i = 0; i < VISIBLE_ROWS; ++i )
        m_resource.FindValueByKey(CONTROL_ROW_FIRST + i, true)->SetPrimaryTextureName(LString(s_szRowImage), 0, 0);

    m_pCount = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_COUNT, true));
    m_pHelp = m_resource.FindValueByKey(CONTROL_HELP, true);
    m_pHelp->AddStyle(CIFWnd::STYLE_TOOLTIP);
    const LWString strHelp(*g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_PC_HELP"));
    m_pHelp->SetTooltipText(&strHelp);
    UpdateBlockedCount();
    return 1;
}

// 0x71DBA0
void CIFChattingBlocking::OnDeleteClicked()
{
    // The original tests the name's buffer pointer, which is never NULL.
    ShowDeleteConfirmation(m_strSelected);
}

// 0x71DF90
int CIFChattingBlocking::FindUnusedSlotId()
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

// 0x71E8C0
void CIFChattingBlocking::AddBlockedName(const LWString* pName)
{
    if ( pName->empty() )
        return;

    // The name filter; a leading '*' is a wildcard, the rest of the name must pass the filter.
    CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
    if ( pName->find(&WILDCARD, 0, 1) != 0 )
    {
        if ( !pFilter->IsAllowedName(*pName) )
        {
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING"));
            return;
        }
    }
    else
    {
        const LWString strRest = pName->substr(1);
        if ( !pFilter->IsAllowedName(strRest) || strRest.empty() )
        {
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING"));
            return;
        }
    }

    // Already listed.
    for ( SlotMap::iterator it = m_mapSlots.begin(); it != m_mapSlots.end(); ++it )
    {
        if ( it->second->GetBlockedName() == *pName )
        {
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_COSPETERR_PETNAME_SUMENESS"));
            return;
        }
    }

    const RECT rcSlot = { 0, 0, SLOT_CX, SLOT_CY };
    const int nSlotId = FindUnusedSlotId();
    CIFChattingBlockingSlot* pSlot = static_cast<CIFChattingBlockingSlot*>(
        CGWnd::CreateWnd(this, &g_CIFChattingBlockingSlotRuntimeClass, &rcSlot, nSlotId + CONTROL_SLOT_BASE, 0));
    m_mapSlots.insert(SlotMap::value_type(nSlotId, pSlot));
    if ( (int)m_mapSlots.size() >= VISIBLE_ROWS )
        m_pList->InsertItem(pSlot, LIST_INSERT_TOP, 0);
    else
        m_pList->InsertItem(pSlot, LIST_INSERT_AT, (int)m_mapSlots.size());
    pSlot->SetBlockedName(*pName);
    UpdateBlockedCount();

    wchar_t szLine[256];
    swprintf_s(szLine, 256, Text(L"UIIT_MSG_CHAT_BLOCK_MSG"), pName->c_str());
    g_pCGInterface->ShowSystemMessageByType(0, szLine);
}

// 0x71EC80
void CIFChattingBlocking::RemoveBlockedName(LWString strName)
{
    for ( SlotMap::iterator it = m_mapSlots.begin(); it != m_mapSlots.end(); ++it )
    {
        if ( it->second->GetBlockedName() != strName )
            continue;
        CIFChattingBlockingSlot* pSlot = it->second;
        pSlot->ClearBlockedName();
        CGWnd::ScheduleWindowDelete(pSlot);
        m_pList->RemoveItem(pSlot);
        m_strSelected.assign(L"", (size_t)0);
        m_mapSlots.erase(it);
        UpdateBlockedCount();

        wchar_t szLine[256];
        swprintf_s(szLine, 256, Text(L"UIIT_MSG_CHAT_ADMISSION"), strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szLine);
        return;
    }
}

// 0x71EF00
void CIFChattingBlocking::OnSlotClicked()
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

// 0x71F030
int CIFChattingBlocking::OnNameInputResult(int /*nParam1*/, int nAnswer)
{
    if ( m_pNameInput->GetParam("type") == BOX_TYPE_NAME_INPUT && nAnswer == MSGBOX_ANSWER_YES )
    {
        const LWString strName(reinterpret_cast<const wchar_t*>(m_pNameInput->GetParam("string")));
        if ( !strName.empty() )
            AddBlockedName(&strName);
    }
    CloseNameInput();
    return 1;
}

// 0x71F110
int CIFChattingBlocking::OnDeleteConfirmationResult(DWORD dwBoxId, int nAnswer)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( !pBox )
        return 1;
    if ( pBox->GetParam("type") == BOX_TYPE_DELETE && nAnswer == MSGBOX_ANSWER_YES )
        RemoveBlockedName(m_strSelected);
    g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
    return 1;
}
