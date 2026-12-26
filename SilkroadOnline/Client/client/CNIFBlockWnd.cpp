#include "CNIFBlockWnd.h"
#include "CNIFBlockSlot.h"
#include "CNIFStatic.h"
#include "CNIFScrollBar.h"
#include "CNIFTabButton.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam, g_CIFMessageBoxRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // m_pStringCheck
#include "CGFXMainFrame.h"                      // g_pMainFrame, m_szProgramDir
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "StringConvert.h"                      // WideToLString / MultiToLWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s, sprintf_s, fopen_s
#include <string.h>                             // memset, strlen
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8150: "CNIFBlockWnd", sizeof 0x7F8, base CNIFFrame (registered at 0xD666A0).
SGWndRuntimeClass g_CNIFBlockWndRuntimeClass("CNIFBlockWnd", CNIFBlockWnd::CreateObject,
                                             CNIFBlockWnd::DestroyObject, &g_CNIFFrameRuntimeClass,
                                             sizeof(CNIFBlockWnd), 0);

// 0xD8D6D4: the CNIFBlockWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFBlockWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBlockWnd::OnBindControls)         // 0x587A50
    MSGMAP_ENTRY(0x1, 0x0, 395, 395, MSGSIG_V, CNIFBlockWnd::OnTabClicked)                        // 0x587830
    MSGMAP_ENTRY(0x1, 0x0, 396, 396, MSGSIG_V, CNIFBlockWnd::OnTabClicked)                        // 0x587830
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFBlockWnd::OnAddClicked)                          // 0x5855E0
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFBlockWnd::OnDeleteClicked)                       // 0x585F90
    MSGMAP_ENTRY(0x2, 0x1, 338, 338, MSGSIG_V_MESSAGE_HWND, CNIFBlockWnd::OnScrollChanged)        // 0x587550
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBlockWnd::OnInputBoxResult)       // 0x588AC0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBlockWnd::OnSimpleMsgBoxResult)   // 0x5880D0
END_MSGMAP()

// --- unported callees ---
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

namespace
{
    const char* const kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";

    const char* const kBlockListFile      = "%s\\Setting\\SRChattingBlockingList.dat";
    const DWORD       kBlockListVersion   = 1;

    // 0x4F9C90 (inline): the main frame's abuse filter.
    CStringCheck* NameFilter()
    {
        return static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;
    }

    bool IsAllowedName(const LWString& strName)
    {
        return NameFilter()->IsAllowedName(strName);
    }

    void ShowTextMessage(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(pszKey)->c_str());
    }

    // The text pszKey formatted with strName, as a system message.
    void ShowNameMessage(const wchar_t* pszKey, const LWString& strName)
    {
        wchar_t szText[256];
        swprintf_s(szText, 256, g_TextStringManager.GetText(pszKey)->c_str(), strName.c_str());
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
}

// 0x587980: the input box pointer starts NULL (the original leaves +0x798 uninitialised).
CNIFBlockWnd::CNIFBlockWnd()   // : CNIFFrame() (0x473600)
    : m_pScrollBar(NULL),
      m_pInputBox(NULL),
      m_pSelectedSlot(NULL)
{
}

// 0x5865B0: the containers and the name free themselves; then ~CNIFFrame (0x473650).
CNIFBlockWnd::~CNIFBlockWnd()
{
}

// 0x588060
CNIFBlockWnd* CNIFBlockWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBlockWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBlockWnd();
}

// 0x5852B0
void CNIFBlockWnd::DestroyObject(CNIFBlockWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBlockWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x586670)
void* CNIFBlockWnd::GetClassMetadataAddress()
{
    return &g_CNIFBlockWndRuntimeClass;
}

// slot 1 (0x586690): the dword at record+0x0C (0xEE815C).
INT_PTR CNIFBlockWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBlockWndRuntimeClass.pParent;
}

// slot 3 (0x5852F0)
void* CNIFBlockWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFBlockWndMessageMap;
}

// slot 36 (0x587740): only the low word of nDelta is tested.
int CNIFBlockWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    OnScrollChanged(0, 0);
    return 1;
}

// 0x587A50
int CNIFBlockWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_bConsumeMouse = TRUE;
    m_pCount        = static_cast<CNIFStatic*>(FindChildById(CONTROL_COUNT));
    m_pScrollBar    = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetPos(0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_HELP))->AddStyle(STYLE_TOOLTIP);
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_SESSION))->SetActive(1);
    m_byTab = TAB_SESSION;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_HELP))->SetTooltipText(
        g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_SERVER_HELP"));
    UpdateScrollRange();
    return 0;
}

// 0x587830
void CNIFBlockWnd::OnTabClicked()
{
    const LWString* pHelp = NULL;
    if ( CGWnd::GetMessageSenderControlId() == CONTROL_TAB_SESSION )
    {
        m_byTab = TAB_SESSION;
        pHelp = g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_SERVER_HELP");
    }
    else if ( CGWnd::GetMessageSenderControlId() == CONTROL_TAB_PC )
    {
        m_byTab = TAB_PC;
        pHelp = g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_PC_HELP");
    }
    if ( pHelp )
        static_cast<CNIFWnd*>(FindChildById(CONTROL_HELP))->SetTooltipText(pHelp);
    SetSelectedSlot(NULL);
    UpdateScrollRange();
}

// 0x585300
void CNIFBlockWnd::DestroyInputBox()
{
    if ( m_pInputBox )
    {
        CGWnd::ScheduleWindowDelete(m_pInputBox);
        m_pInputBox = NULL;
    }
}

// 0x5855E0: a 306 x 151 CIFMessageBox input box, centred, on top, notifying this window. The session
// box is this window's child, the PC box its parent's.
void CNIFBlockWnd::OnAddClicked()
{
    DestroyInputBox();
    RECT rcBox = { 0, 0, 306, 151 };
    int nKind;
    if ( m_byTab == TAB_SESSION )
    {
        nKind = BOX_KIND_ADD_SESSION;
        m_pInputBox = static_cast<CIFMessageBox*>(
            CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, nKind, 0));
    }
    else if ( m_byTab == TAB_PC )
    {
        nKind = BOX_KIND_ADD_PC;
        m_pInputBox = static_cast<CIFMessageBox*>(
            CGWnd::CreateWnd(GetParent(), &g_CIFMessageBoxRuntimeClass, &rcBox, nKind, 0));
    }
    else
    {
        return;
    }
    m_pInputBox->SetParam("type", nKind);
    m_pInputBox->SwitchBoxType(4);
    m_pInputBox->SetInputBoxLayout(7);
    m_pInputBox->SetVisible(1);
    m_pInputBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pInputBox, 0);
    m_pInputBox->RequestTailReorder();
    m_pInputBox->AddToTopLevelList();
}

// 0x585F90: "UIIT_STT_BLOCKMAN_DELETE_WND" with the selected name in a confirmation box of kind 1
// owned by this window.
void CNIFBlockWnd::OnDeleteClicked()
{
    if ( m_strSelectedName.empty() )
        return;

    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""),
                                                           LWString(L"UIIT_STT_CONFIRM_BOX"), 1, this);
    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_STT_BLOCKMAN_DELETE_WND")->c_str(),
               m_strSelectedName.c_str());
    pBox->SetMessageText(LWString(szText), (DWORD)-1, 1);
    if ( m_byTab == TAB_SESSION )
        pBox->SetParam("type", BOX_KIND_DELETE_SESSION);
    else if ( m_byTab == TAB_PC )
        pBox->SetParam("type", BOX_KIND_DELETE_PC);
}

// 0x588AC0: the type is read from the open box, the name from the box that sent the result.
int CNIFBlockWnd::OnInputBoxResult(CIFMessageBox* pBox, int nResult)
{
    const int nKind = (int)m_pInputBox->GetParam("type");
    if ( nKind == BOX_KIND_ADD_PC )
    {
        if ( nResult == 1 )
        {
            // The "string" parameter holds the address of the typed name.
            const LWString strName(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
            if ( !strName.empty() )
            {
                AddPermanentName(strName);
                SavePermanentList();
            }
        }
    }
    else if ( nKind == BOX_KIND_ADD_SESSION && nResult == 1 )
    {
        const LWString strName(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
        if ( !strName.empty() )
        {
            if ( IsAllowedName(strName) )
                g_InterfaceNetSender.SendChatBlockRequest(BLOCK_OP_BLOCK, strName);
            else
                ShowTextMessage(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING");
        }
    }
    DestroyInputBox();
    return 1;
}

// 0x5880D0
int CNIFBlockWnd::OnSimpleMsgBoxResult(DWORD wParam, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(wParam));
    if ( !pBox )
        return 1;

    const int nKind = (int)pBox->GetParam("type");
    if ( nKind == BOX_KIND_DELETE_PC )
    {
        if ( nResult == 1 )
        {
            RemovePermanentName(m_strSelectedName);
            SavePermanentList();
        }
    }
    else if ( nKind == BOX_KIND_DELETE_SESSION && nResult == 1 )
    {
        g_InterfaceNetSender.SendChatBlockRequest(BLOCK_OP_UNBLOCK, m_strSelectedName);
    }
    g_pCGInterface->CloseSimpleMsgBox(wParam);
    m_strSelectedName.assign(L"");
    return 1;
}

// 0x587550: the selected name stays highlighted on the row now showing it; when no row shows it, every
// row gets the plain bar (the selection itself is kept).
void CNIFBlockWnd::OnScrollChanged(int /*nUnused1*/, int /*nUnused2*/)
{
    if ( !m_pScrollBar )
        return;

    RefreshRows();
    size_t nRow = 0;
    for ( ; nRow < m_vecSlots.size(); ++nRow )
    {
        if ( !m_strSelectedName.empty() && m_strSelectedName == m_vecSlots.at(nRow)->GetBlockedName() )
        {
            SetSelectedSlot(m_vecSlots.at(nRow));
            break;
        }
    }
    if ( nRow == m_vecSlots.size() )
    {
        for ( size_t i = 0; i < m_vecSlots.size(); ++i )
            m_vecSlots[i]->SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
}

// 0x587080
void CNIFBlockWnd::SetSelectedSlot(CNIFBlockSlot* pSlot)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots[i]->SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    m_pSelectedSlot = pSlot;
    if ( !pSlot )
    {
        m_strSelectedName.assign(L"");
        return;
    }
    m_strSelectedName = pSlot->GetBlockedName();
    pSlot->SetPrimaryTextureName(LString(kSelectedBarTexture), 0, 0);
}

// 0x588210
void CNIFBlockWnd::RegisterSlot(CNIFBlockSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFBlockSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x586AA0: past the end of the list the remaining rows are cleared.
void CNIFBlockWnd::RefreshRows()
{
    const LVector<LWString>::Type& vecNames = m_byTab ? m_vecPermanentNames : m_vecSessionNames;
    size_t nName = (size_t)m_pScrollBar->GetPos();
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nName )
    {
        if ( nName < vecNames.size() )
            m_vecSlots.at(nRow)->SetBlockedName(vecNames.at(nName));
        else
            m_vecSlots.at(nRow)->SetBlockedName(LWString());
    }

    CNIFWnd* pTitle = static_cast<CNIFWnd*>(FindChildById(CONTROL_LIST_TITLE));
    if ( m_byTab )
    {
        pTitle->SetText(g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_PC")->c_str());
        m_pCount->SetTextFormatted(L": %d", (int)m_vecPermanentNames.size());
    }
    else
    {
        pTitle->SetText(g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_SERVER")->c_str());
        m_pCount->SetTextFormatted(L": %d / %d", (int)m_vecSessionNames.size(), (int)MAX_SESSION_NAMES);
    }
}

// 0x5877A0
void CNIFBlockWnd::UpdateScrollRange()
{
    const size_t nNames = m_byTab ? m_vecPermanentNames.size() : m_vecSessionNames.size();
    const int nOverflow = (int)nNames - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    RefreshRows();
}

// 0x5871D0
bool CNIFBlockWnd::IsPermanentlyBlocked(const LWString& strName) const
{
    for ( size_t i = 0; i < m_vecPermanentNames.size(); ++i )
    {
        if ( m_vecPermanentNames[i] == strName )
            return true;
    }
    return false;
}

// 0x5887E0
void CNIFBlockWnd::OnServerBlockResult(BYTE byOp, const LWString* pName)
{
    if ( byOp == BLOCK_OP_BLOCK )
    {
        for ( size_t i = 0; i < m_vecSessionNames.size(); ++i )
        {
            if ( m_vecSessionNames[i] == *pName )
                return;
        }
        AddSessionName(*pName);
    }
    else if ( byOp == BLOCK_OP_UNBLOCK )
    {
        RemoveSessionName(*pName);
    }
}

// 0x5883A0
void CNIFBlockWnd::AddSessionName(LWString strName)
{
    m_vecSessionNames.push_back(strName);
    UpdateScrollRange();
}

// 0x587AF0
void CNIFBlockWnd::RemoveSessionName(LWString strName)
{
    for ( LVector<LWString>::Type::iterator it = m_vecSessionNames.begin(); it != m_vecSessionNames.end(); ++it )
    {
        if ( *it == strName )
        {
            m_vecSessionNames.erase(it);
            break;
        }
    }
    UpdateScrollRange();
}

// 0x588410: a name starting with '*' is checked without it but stored as it is.
void CNIFBlockWnd::AddPermanentName(LWString strName)
{
    if ( strName.empty() )
        return;

    if ( strName.find(L'*') != 0 )
    {
        if ( !IsAllowedName(strName) )
        {
            ShowTextMessage(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING");
            return;
        }
    }
    else
    {
        const LWString strChecked = strName.substr(1);
        if ( !IsAllowedName(strChecked) || strChecked.empty() )
        {
            ShowTextMessage(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING");
            return;
        }
    }

    for ( size_t i = 0; i < m_vecPermanentNames.size(); ++i )
    {
        if ( m_vecPermanentNames[i] == strName )
        {
            ShowTextMessage(L"UIIT_MSG_COSPETERR_PETNAME_SUMENESS");
            return;
        }
    }
    m_vecPermanentNames.push_back(strName);
    ShowNameMessage(L"UIIT_MSG_CHAT_BLOCK_MSG", strName);
    UpdateScrollRange();
}

// 0x587CF0
void CNIFBlockWnd::RemovePermanentName(LWString strName)
{
    for ( LVector<LWString>::Type::iterator it = m_vecPermanentNames.begin(); it != m_vecPermanentNames.end(); ++it )
    {
        if ( *it == strName )
        {
            m_vecPermanentNames.erase(it);
            break;
        }
    }
    ShowNameMessage(L"UIIT_MSG_CHAT_ADMISSION", strName);
    SetSelectedSlot(NULL);
    UpdateScrollRange();
}

// 0x586EC0: DWORD version 1, DWORD count, then per name a BYTE length and the narrow characters.
void CNIFBlockWnd::SavePermanentList()
{
    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), kBlockListFile, g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "wb+");
    if ( !pFile )
        return;

    const DWORD dwVersion = kBlockListVersion;
    fwrite(&dwVersion, sizeof(dwVersion), 1, pFile);
    const DWORD dwCount = (DWORD)m_vecPermanentNames.size();
    fwrite(&dwCount, sizeof(dwCount), 1, pFile);
    for ( size_t i = 0; i < m_vecPermanentNames.size(); ++i )
    {
        const LString strNarrow = WideToLString(m_vecPermanentNames.at(i));
        const BYTE byLength = (BYTE)strNarrow.size();
        fwrite(&byLength, 1, 1, pFile);
        fwrite(strNarrow.c_str(), byLength, 1, pFile);
    }
    fclose(pFile);
}

// 0x588900: a file of another version is ignored.
void CNIFBlockWnd::LoadPermanentList()
{
    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), kBlockListFile, g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rb+");
    if ( !pFile )
        return;

    DWORD dwVersion = 0;
    fread(&dwVersion, sizeof(dwVersion), 1, pFile);
    if ( dwVersion == kBlockListVersion )
    {
        int nCount = 0;
        fread(&nCount, sizeof(nCount), 1, pFile);
        LString strNarrow;
        for ( int i = 0; i < nCount; ++i )
        {
            BYTE byLength = 0;
            fread(&byLength, 1, 1, pFile);
            char szName[256];
            memset(szName, 0, sizeof(szName));
            fread(szName, byLength, 1, pFile);
            strNarrow.assign(szName, strlen(szName));
            if ( !strNarrow.empty() )
                AddPermanentName(MultiToLWString(strNarrow));
        }
    }
    fclose(pFile);
}
