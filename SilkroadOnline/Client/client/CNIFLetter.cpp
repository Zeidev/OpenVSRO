#include "CNIFLetter.h"
#include "CNIFLetterSlot.h"
#include "CNIFMultiLetter.h"
#include "CNIFButton.h"
#include "CNIFEdit.h"
#include "CNIFStatic.h"
#include "CNIFScrollBar.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildInfo.h"
#include "SStoredEntry.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8830: "CNIFLetter", sizeof 0x7F8, base CNIFFrame (registered at 0xD68300).
SGWndRuntimeClass g_CNIFLetterRuntimeClass("CNIFLetter", CNIFLetter::CreateObject, CNIFLetter::DestroyObject,
                                           &g_CNIFFrameRuntimeClass, sizeof(CNIFLetter), 0);

// 0xD939D0: the CNIFLetter message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFLetter, CNIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFLetter::OnKeyDown)     // 0x5C49D0
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFLetter::OnBindControls)      // 0x5C4A70
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CNIFLetter::OnWriteClicked)                     // 0x5BFA30
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFLetter::OpenSelectedLetter)                 // 0x5C0D60
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFLetter::OnDeleteClicked)                    // 0x5C12D0
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CNIFLetter::SelectGuildLetter)                  // 0x5BEC10
    MSGMAP_ENTRY(0x1, 0x0, 57, 57, MSGSIG_V, CNIFLetter::SelectUnionLetter)                  // 0x5BEC40
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CNIFLetter::OnSendClicked)                    // 0x5C4B90
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CNIFLetter::CloseDetail)                      // 0x5C49A0
    MSGMAP_ENTRY(0x1, 0x0, 118, 118, MSGSIG_V, CNIFLetter::OnReplyClicked)                   // 0x5BFC40
    MSGMAP_ENTRY(0x1, 0x0, 119, 119, MSGSIG_V, CNIFLetter::OnDetailDeleteClicked)            // 0x5C49C0
    MSGMAP_ENTRY(0x1, 0x0, 120, 120, MSGSIG_V, CNIFLetter::CloseDetail)                      // 0x5C49A0
    MSGMAP_ENTRY(0x1, 0x0, 114, 114, MSGSIG_V, CNIFLetter::OnSortButtonClicked)              // 0x5C47B0
    MSGMAP_ENTRY(0x1, 0x0, 113, 113, MSGSIG_V, CNIFLetter::OnSortButtonClicked)              // 0x5C47B0
    MSGMAP_ENTRY(0x2, 0x1, 338, 338, MSGSIG_V_MESSAGE_HWND, CNIFLetter::OnScrollChanged)     // 0x5C3540
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFLetter::OnDeleteBoxResult)   // 0x5C2AA0
END_MSGMAP()

namespace
{
    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const char* const kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";

    // Guild levels of the guild / union letters.
    enum { GUILD_LETTER_MIN_LEVEL = 3, UNION_LETTER_MIN_LEVEL = 4 };
}

// 0x5C3B40
CNIFLetter::CNIFLetter()   // : CNIFFrame() (0x473600)
    : m_byComposeMode(COMPOSE_LETTER),
      m_pScrollBar(NULL),
      m_by7B0(0),
      m_bySortMode(SORT_BY_DATE),
      m_bDateDescending(1),
      m_pSelectedSlot(NULL),
      m_dwSelectedIndex(NO_SELECTION)
{
}

// 0x5C0A10: the containers free themselves; then ~CNIFFrame (0x473650).
CNIFLetter::~CNIFLetter()
{
}

// 0x5C3E30
CNIFLetter* CNIFLetter::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFLetter));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFLetter();
}

// 0x5BEB30
void CNIFLetter::DestroyObject(CNIFLetter* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFLetter();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5C0AF0)
void* CNIFLetter::GetClassMetadataAddress()
{
    return &g_CNIFLetterRuntimeClass;
}

// slot 1 (0x5C0B10): the dword at record+0x0C (0xEE883C).
INT_PTR CNIFLetter::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFLetterRuntimeClass.pParent;
}

// slot 3 (0x5BEB90)
void* CNIFLetter::GetSharedDispatchMetadata()
{
    return &g_CNIFLetterMessageMap;
}

// 0x5BEBA0 (inline)
bool CNIFLetter::IsDetailVisible() const
{
    return m_pDetail->IsVisible() != 0;
}

// 0x5BEBB0 (inline)
void CNIFLetter::ShowDetail(BYTE bShow)
{
    m_pDetail->SetVisible(bShow);
}

// 0x5BEBD0
void CNIFLetter::EnableSendButtons(BYTE bEnable)
{
    static_cast<CNIFButton*>(m_pDetail->FindChildById(CONTROL_SEND))->SetEnabled(bEnable != 0);
    static_cast<CNIFButton*>(m_pDetail->FindChildById(CONTROL_SEND2))->SetEnabled(bEnable != 0);
}

// 0x5BEC10
void CNIFLetter::SelectGuildLetter()
{
    m_pMultiLetter->SetVisible(1);
    m_pMultiLetter->SetListMode(0);
    m_byComposeMode = COMPOSE_GUILD;
}

// 0x5BEC40
void CNIFLetter::SelectUnionLetter()
{
    m_pMultiLetter->SetVisible(1);
    m_pMultiLetter->SetListMode(1);
    m_byComposeMode = COMPOSE_UNION;
}

// 0x5BEC70
void CNIFLetter::UpdateGuildLetterButtons()
{
    m_pMultiLetter->SetVisible(0);
    if ( g_charDependentData.IsGuildByte04Set() )
    {
        const SGuildInfo* pGuild = g_charDependentData.GetGuild();
        m_pGuildLetterButton->SetEnabled(pGuild->byLevel >= GUILD_LETTER_MIN_LEVEL);
        m_pUnionLetterButton->SetEnabled(pGuild->byLevel >= UNION_LETTER_MIN_LEVEL);
    }
    else
    {
        m_pGuildLetterButton->SetEnabled(false);
        m_pUnionLetterButton->SetEnabled(false);
    }
}

// 0x5BED20
void CNIFLetter::SetComposeMode(BYTE byComposeMode)
{
    m_byComposeMode = byComposeMode;
    m_pMultiLetter->SetVisible(0);
}

// slot 23 (0x5BF6D0)
int CNIFLetter::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        if ( !g_charDependentData.AreStoredEntriesLoaded() )
            g_InterfaceNetSender.SendLetterListRequest();
        if ( g_pCGInterface->GetWindow55() )
            g_pCGInterface->ToggleLetterAlarmIcon(0);
    }
    UpdateGuildLetterButtons();
    return CNIFWnd::SetVisible(bVisible);
}

// 0x5BFA30
void CNIFLetter::OnWriteClicked()
{
    m_pDetail->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_TITLE))->SetText(Text(L"UIIT_STT_LETTER_LETTERWRITE"));
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_NAME_LABEL))->SetText(Text(L"UIIT_STT_LETTER_ADDRESEE"));
    m_pName->SetText(L"");
    m_pName->SetFocusWindow();
    m_pText->SetText(L"");
    CGInterface::CenterNifWndOnScreen(m_pDetail);
    m_pText->RemoveEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
    if ( !m_pMultiLetter->CountSelectedNames(m_byComposeMode) )
        m_byComposeMode = COMPOSE_LETTER;

    // The guild / union modes show a fixed text in the read-only name line and start in the text.
    const wchar_t* pszFixedName = NULL;
    if ( m_byComposeMode == COMPOSE_GUILD )
        pszFixedName = Text(L"UIIT_MSG_LETTERERR_GUILD");
    else if ( m_byComposeMode == COMPOSE_UNION )
        pszFixedName = Text(L"UIIT_MSG_LETTERERR_UNION");
    if ( pszFixedName )
    {
        m_pName->SetText(pszFixedName);
        m_pName->AddEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
        m_pText->SetFocusWindow();
    }
    else
    {
        m_pName->SetText(L"");
        m_pName->RemoveEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
        m_pName->SetFocusWindow();
    }
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_SEND))->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_SEND2))->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_REPLY))->SetVisible(0);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DELETE))->SetVisible(0);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_CLOSE))->SetVisible(0);
    m_pDetail->AddToTopLevelList();
}

// 0x5BFC40: the selected row is not checked (the reply button is only shown in the read view).
void CNIFLetter::OnReplyClicked()
{
    m_pDetail->SetVisible(1);
    m_byComposeMode = COMPOSE_LETTER;
    m_pName->SetText(m_pSelectedSlot->m_pLetter->strSender.c_str());   // 0x5BEE90 (inline)
    m_pText->SetText(L"");
    m_pText->SetFocusWindow();
    m_pText->RemoveEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_TITLE))->SetText(Text(L"UIIT_STT_LETTER_LETTERWRITE"));
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_NAME_LABEL))->SetText(Text(L"UIIT_STT_LETTER_ADDRESEE"));
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_SEND))->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_SEND2))->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_REPLY))->SetVisible(0);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DELETE))->SetVisible(0);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_CLOSE))->SetVisible(0);
}

// 0x5C0D60
void CNIFLetter::OpenSelectedLetter()
{
    m_pMultiLetter->SetVisible(0);
    if ( m_pSelectedSlot )
    {
        const LWString strSender(m_pSelectedSlot->m_pLetter->strSender);   // 0x5BEE90 (inline)
        const LWString strText(m_pSelectedSlot->m_pLetter->strText);
        g_InterfaceNetSender.SendLetterRead(m_pSelectedSlot->m_byRowNumber);
        static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_TITLE))->SetText(Text(L"UIIT_STT_LETTER_READ"));
        static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_NAME_LABEL))->SetText(Text(L"UIIT_STT_LETTER_SENDER"));
        m_pName->SetText(strSender.c_str());
        m_pName->AddEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
        m_pText->SetText(strText.c_str());
        m_pText->AddEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
        m_pDetail->SetVisible(1);
        m_pDetail->SetFocusWindow();
        CGInterface::CenterNifWndOnScreen(m_pDetail);
        m_pDetail->RequestTailReorder();
        m_pDetail->AddToTopLevelList();
    }
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_SEND))->SetVisible(0);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_SEND2))->SetVisible(0);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_REPLY))->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DELETE))->SetVisible(1);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_CLOSE))->SetVisible(1);
}

// 0x5C1030
void CNIFLetter::OpenLetterByIndex(BYTE byIndex)
{
    const SStoredEntry* pLetter = g_charDependentData.GetStoredEntry(byIndex);
    const LWString strSender(pLetter->strSender);
    const LWString strText(pLetter->strText);
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_DETAIL_TITLE))->SetText(Text(L"UIIT_STT_LETTER_READ"));
    static_cast<CNIFWnd*>(m_pDetail->FindChildById(CONTROL_NAME_LABEL))->SetText(Text(L"UIIT_STT_LETTER_SENDER"));
    m_pName->SetText(strSender.c_str());
    m_pText->SetText(strText.c_str());
    m_pDetail->SetVisible(1);
    CGInterface::CenterNifWndOnScreen(m_pDetail);
    m_pDetail->RequestTailReorder();
}

// 0x5C12D0
void CNIFLetter::OnDeleteClicked()
{
    m_pMultiLetter->SetVisible(0);
    if ( !m_pSelectedSlot )
        return;
    const BYTE byIndex = m_pSelectedSlot->m_byRowNumber;
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBoxEx(
        this, LWString(Text(L"UIIT_MSG_LETTER_LETTERDELETE")), LWString(L"UIIT_STT_CONFIRM_BOX"),
        CIFMessageBox::LISTBUTTONS_YES_NO, this);
    if ( pBox )
    {
        pBox->SetParam("type", MSGBOX_KIND_DELETE_LETTER);
        pBox->SetParam("letter_index", byIndex);
        pBox->AddToTopLevelList();
    }
}

// 0x5C29C0
void CNIFLetter::SelectLetterSlot(CNIFLetterSlot* pSlot)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots[i]->SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    m_pSelectedSlot = pSlot;
    if ( pSlot )
    {
        m_dwSelectedIndex = pSlot->m_byRowNumber;
        pSlot->SetPrimaryTextureName(LString(kSelectedBarTexture), 0, 0);
    }
}

// 0x5C2AA0
int CNIFLetter::OnDeleteBoxResult(DWORD wParam, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(wParam));
    if ( pBox->GetParam("type") == MSGBOX_KIND_DELETE_LETTER && nResult == 1 )
    {
        g_InterfaceNetSender.SendLetterDelete((BYTE)pBox->GetParam("letter_index"));
        SelectLetterSlot(NULL);
    }
    g_pCGInterface->CloseSimpleMsgBox(wParam);
    return 1;
}

// 0x5C32B0
void CNIFLetter::RefreshLetterRows()
{
    size_t nLetter = (size_t)m_pScrollBar->m_nPos;
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nLetter )
    {
        CNIFLetterSlot* pSlot = m_vecSlots.at(nRow);
        if ( nLetter < m_vecLetters.size() )
        {
            SStoredEntry* pLetter = m_vecSortedLetters.at(nLetter);
            pSlot->SetLetter(pLetter);
            // The row keeps the letter's index in the stored letter list (the server's index).
            LList<SStoredEntry*>::Type listLetters;
            g_charDependentData.CopyStoredEntries(listLetters);
            BYTE byIndex = 0;
            for ( LList<SStoredEntry*>::Type::iterator it = listLetters.begin(); it != listLetters.end();
                  ++it, ++byIndex )
            {
                if ( *it == pLetter )
                    pSlot->m_byRowNumber = byIndex;
            }
        }
        else
        {
            pSlot->SetLetter(NULL);
            pSlot->m_byRowNumber = NO_SELECTION;
        }
    }
    m_pCount->SetTextFormatted(L": %d / %d", (int)m_vecLetters.size(), (int)MAX_LETTERS);
}

// 0x5C3540
void CNIFLetter::OnScrollChanged(int /*nArg1*/, int /*nArg2*/)
{
    if ( !m_pScrollBar )
        return;
    RefreshLetterRows();
    size_t nRow = 0;
    for ( ; nRow < m_vecSlots.size(); ++nRow )
    {
        if ( m_dwSelectedIndex != NO_SELECTION && m_dwSelectedIndex == m_vecSlots[nRow]->m_byRowNumber )
        {
            SelectLetterSlot(m_vecSlots.at(nRow));
            break;
        }
    }
    // The selected letter scrolled out of view: every row plain (the selection itself stays).
    if ( nRow == m_vecSlots.size() )
    {
        for ( size_t i = 0; i < m_vecSlots.size(); ++i )
            m_vecSlots[i]->SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
}

// slot 36 (0x5C3670)
int CNIFLetter::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    OnScrollChanged(0, 0);
    return 1;
}

// 0x5C3FC0
void CNIFLetter::RegisterSlot(CNIFLetterSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFLetterSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5C41F0: another mode leaves the order empty.
void CNIFLetter::SortLetters(BYTE bySortMode)
{
    m_vecSortedLetters.clear();
    if ( bySortMode == SORT_BY_SENDER )
    {
        LMultiMap<LWString, SStoredEntry*>::Type mapBySender;
        for ( size_t i = 0; i < m_vecLetters.size(); ++i )
        {
            SStoredEntry* pLetter = m_vecLetters[i];
            mapBySender.insert(LMultiMap<LWString, SStoredEntry*>::Type::value_type(pLetter->strSender, pLetter));
        }
        for ( LMultiMap<LWString, SStoredEntry*>::Type::iterator it = mapBySender.begin(); it != mapBySender.end(); ++it )
            m_vecSortedLetters.push_back(it->second);
    }
    else if ( bySortMode == SORT_BY_DATE )
    {
        // The key is the date text "yy-mm-dd hh:mm" (the same order as the packed time).
        LMultiMap<LWString, SStoredEntry*>::Type mapByDate;
        for ( size_t i = 0; i < m_vecLetters.size(); ++i )
        {
            SStoredEntry* pLetter = m_vecLetters[i];
            const DWORD dwTime = pLetter->dwPackedTime;
            wchar_t szDate[128];
            swprintf_s(szDate, 128, L"%0.2d-%0.2d-%0.2d %0.2d:%0.2d", dwTime & 0x3F, (dwTime >> 6) & 0xF,
                       (dwTime >> 10) & 0x1F, (dwTime >> 15) & 0x1F, (dwTime >> 20) & 0x3F);
            mapByDate.insert(LMultiMap<LWString, SStoredEntry*>::Type::value_type(LWString(szDate), pLetter));
        }
        if ( m_bDateDescending )
        {
            for ( LMultiMap<LWString, SStoredEntry*>::Type::reverse_iterator it = mapByDate.rbegin();
                  it != mapByDate.rend(); ++it )
                m_vecSortedLetters.push_back(it->second);
        }
        else
        {
            for ( LMultiMap<LWString, SStoredEntry*>::Type::iterator it = mapByDate.begin(); it != mapByDate.end(); ++it )
                m_vecSortedLetters.push_back(it->second);
        }
    }
    m_bySortMode = bySortMode;
    RefreshLetterRows();
}

// 0x5C47B0
void CNIFLetter::OnSortButtonClicked()
{
    const int nControl = CGWnd::GetMessageSenderControlId();
    if ( nControl == CONTROL_SORT_SENDER )
    {
        SortLetters(SORT_BY_SENDER);
    }
    else if ( nControl == CONTROL_SORT_DATE )
    {
        m_bDateDescending = !m_bDateDescending;
        SortLetters(SORT_BY_DATE);
    }
}

// 0x5C47F0
void CNIFLetter::RebuildLetterList()
{
    LList<SStoredEntry*>::Type listLetters;
    g_charDependentData.CopyStoredEntries(listLetters);
    m_vecLetters.clear();
    for ( LList<SStoredEntry*>::Type::iterator it = listLetters.begin(); it != listLetters.end(); ++it )
        m_vecLetters.push_back(*it);
    SortLetters(m_bySortMode);

    const int nOverflow = (int)m_vecLetters.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
}

// 0x5C49A0
void CNIFLetter::CloseDetail()
{
    m_pDetail->SetVisible(0);
    RebuildLetterList();
}

// 0x5C49C0
void CNIFLetter::OnDetailDeleteClicked()
{
    CloseDetail();
    OnDeleteClicked();
}

// 0x5C49D0
int CNIFLetter::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( !m_pDetail->IsVisible() )
        return 0;
    switch ( nKey )
    {
    case VK_TAB:
        if ( m_pName->IsFocused() )
            m_pText->SetFocusWindow();
        else
            m_pName->SetFocusWindow();
        return 1;
    case VK_RETURN:
        if ( m_pName->IsFocused() )
            m_pText->SetFocusWindow();
        return 1;
    case VK_ESCAPE:
        CloseDetail();
        return 1;
    }
    return 0;
}

// 0x5C4A70
int CNIFLetter::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pCount             = static_cast<CNIFStatic*>(FindChildById(CONTROL_COUNT));
    m_pGuildLetterButton = static_cast<CNIFButton*>(FindChildById(CONTROL_GUILD_LETTER));
    m_pUnionLetterButton = static_cast<CNIFButton*>(FindChildById(CONTROL_UNION_LETTER));
    m_pDetail            = static_cast<CNIFWnd*>(FindChildById(CONTROL_DETAIL));
    m_pDetail->SetVisible(0);
    m_pMultiLetter       = static_cast<CNIFMultiLetter*>(FindChildById(CONTROL_MULTI_LETTER));
    m_pScrollBar         = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pName              = static_cast<CNIFEdit*>(m_pDetail->FindChildById(CONTROL_NAME));   // children of the detail page
    m_pText              = static_cast<CNIFEdit*>(m_pDetail->FindChildById(CONTROL_TEXT));
    m_pName->SetMaxLength(NAME_MAX_LENGTH);
    m_pName->AddEditStyle(CNIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    m_pText->SetMaxLength(TEXT_MAX_LENGTH);
    m_pText->AddEditStyle(CNIFEdit::EDIT_STYLE_MULTILINE | CNIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    RECT rcText;
    m_pText->GetRect(&rcText);
    m_pText->SetWidth(rcText.right);   // GetRect: right holds the width
    m_pName->SetFocusWindow();
    m_pScrollBar->SetPos(0);
    RebuildLetterList();
    UpdateGuildLetterButtons();
    return 0;
}

// 0x5C4B90
void CNIFLetter::OnSendClicked()
{
    LWString strName(m_pName->GetText());
    LWString strText(m_pText->GetText());
    if ( strName.empty() )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_LETTERERR_IDWRITE"));
        return;
    }
    if ( strText.empty() )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_LETTERERR_MESSAGEWRITE"));
        return;
    }

    if ( m_byComposeMode == COMPOSE_LETTER )
    {
        g_InterfaceNetSender.SendLetter(&strName, &strText);
        EnableSendButtons(0);
        g_pCGInterface->KillTimer(SEND_TIMER_ID);
        g_pCGInterface->AddTimer(SEND_TIMER_ID, SEND_TIMER_MS);
    }
    else if ( m_byComposeMode == COMPOSE_GUILD || m_byComposeMode == COMPOSE_UNION )
    {
        m_pMultiLetter->CountSelectedNames(m_byComposeMode);   // the result is not used
        const BYTE byKind = m_byComposeMode;
        const LWString strLetter(m_pText->GetText());
        g_InterfaceNetSender.SendMultiLetter(m_pMultiLetter->CollectSelectedNames(m_byComposeMode), strLetter, byKind);
        EnableSendButtons(0);
        g_pCGInterface->KillTimer(SEND_TIMER_ID);
        g_pCGInterface->AddTimer(SEND_TIMER_ID, SEND_TIMER_MS);
        if ( m_byComposeMode == COMPOSE_GUILD )
            SelectGuildLetter();
        else
            SelectUnionLetter();
    }
    CloseDetail();
}
