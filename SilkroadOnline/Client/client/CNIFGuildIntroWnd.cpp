#include "CNIFGuildIntroWnd.h"
#include "CNIFEdit.h"
#include "CNIFStatic.h"
#include "CNIFButton.h"
#include "CICPlayer.h"                          // g_pLocalPlayer (SetIntroduction)
#include "CCharacterDependentData.h"            // g_charDependentData (SetIntroduction)
#include "SUIEventInfo.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // m_pStringCheck
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE87B0: "CNIFGuildIntroWnd", sizeof 0x7A8, base CNIFMainFrame (registered at 0xD68060).
SGWndRuntimeClass g_CNIFGuildIntroWndRuntimeClass("CNIFGuildIntroWnd", CNIFGuildIntroWnd::CreateObject,
                                                  CNIFGuildIntroWnd::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                                  sizeof(CNIFGuildIntroWnd), 0);

// 0xD92368: the CNIFGuildIntroWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildIntroWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildIntroWnd::OnBindControls)   // 0x5B9960
    MSGMAP_ENTRY(0x1, 0x0, 1228, 1228, MSGSIG_V, CNIFGuildIntroWnd::OnConfirmClicked)            // 0x5B7210
END_MSGMAP()

// --- unported callees ---
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

// 0x5B3E60
CNIFGuildIntroWnd::CNIFGuildIntroWnd()   // : CNIFMainFrame() (0x4799C0)
{
}

// 0x5B95F0: then ~CNIFMainFrame (0x479A30).
CNIFGuildIntroWnd::~CNIFGuildIntroWnd()
{
    // ~SUIEventInfo (0x565C70) + free.
    delete m_pEventInfo;
}

// 0x5B45B0
CNIFGuildIntroWnd* CNIFGuildIntroWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildIntroWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildIntroWnd();
}

// 0x5B3B00
void CNIFGuildIntroWnd::DestroyObject(CNIFGuildIntroWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildIntroWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5B3E80)
void* CNIFGuildIntroWnd::GetClassMetadataAddress()
{
    return &g_CNIFGuildIntroWndRuntimeClass;
}

// slot 1 (0x5B45A0): the dword at record+0x0C (0xEE87BC).
INT_PTR CNIFGuildIntroWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildIntroWndRuntimeClass.pParent;
}

// slot 3 (0x5B3E50)
void* CNIFGuildIntroWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildIntroWndMessageMap;
}

// slot 12 (0x5B4AA0): the length is the edit's text in the IME code page (bytes).
void CNIFGuildIntroWnd::UpdateChildrenAndOrder()
{
    const int nLength = (int)m_pEdit->m_strMultiByte.size();
    m_pCounter->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_STT_GUILD_INTRODUCE_LIMIT")->c_str(),
                                 nLength, (int)INTRODUCE_MAX_LENGTH);
    CNIFWnd::UpdateChildrenAndOrder();
}

// 0x5B9960
int CNIFGuildIntroWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pEventInfo = new SUIEventInfo();
    SetText(g_TextStringManager.GetText(L"UIIT_PAG_GUILD_INTRODUCE")->c_str());
    m_dw7A4 = 0;

    m_pEdit = static_cast<CNIFEdit*>(FindChildById(CONTROL_EDIT));
    m_pEdit->AddEditStyle(CNIFEdit::EDIT_STYLE_MULTILINE);
    m_pEdit->SetMaxLength(INTRODUCE_MAX_LENGTH);
    RECT rcEdit;
    m_pEdit->GetRect(&rcEdit);
    m_pEdit->SetWidth(rcEdit.right);   // GetRect: right holds the width

    m_pCounter = static_cast<CNIFStatic*>(FindChildById(CONTROL_COUNTER));
    CNIFWnd* pTip = static_cast<CNIFWnd*>(FindChildById(CONTROL_TIP));
    pTip->SetText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_INTRODUCE_TIP")->c_str());
    static_cast<CNIFWnd*>(FindChildById(CONTROL_TIP))->SetLayoutValue1(0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_CONFIRM))->SetText(
        g_TextStringManager.GetText(L"UIIT_CTL_CONFIRM")->c_str());
    return 0;
}

// 0x5B7210
void CNIFGuildIntroWnd::OnConfirmClicked()
{
    m_pEventInfo->byType = UI_EVENT_GUILD_INTRODUCE;
    LWString& strText = m_pEventInfo->strText;
    strText = m_pEdit->m_text.c_str();
    if ( strText.find_first_not_of(L' ') == LWString::npos )
        strText.clear();   // only spaces (leading spaces of a real text are kept)

    CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
    if ( pFilter->IsBannedText(strText) )
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_CHATWND_MESSAGE_FILTER")->c_str());
    else
        g_InterfaceNetSender.SendUIEvent(m_pEventInfo);
    SetVisible(0);
}

// 0x5B7440
void CNIFGuildIntroWnd::SetIntroduction(const SUIEventInfo* pInfo)
{
    m_pEventInfo->dwField00  = pInfo->dwField00;
    m_pEventInfo->strText    = pInfo->strText;
    m_pEventInfo->dwSenderId = pInfo->dwSenderId;

    const bool bMaster = g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName());
    if ( bMaster )
        m_pEdit->RemoveEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
    else
        m_pEdit->AddEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY);
    static_cast<CNIFButton*>(FindChildById(CONTROL_CONFIRM))->SetEnabled(bMaster);

    m_pEdit->SetText(m_pEventInfo->strText.c_str());
    m_pEdit->SyncTextFromBuffer();
    m_pEdit->SetFocusWindow();
}
