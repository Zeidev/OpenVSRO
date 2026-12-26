#include "CIFBlocking.h"
#include "CIFSelectableArea.h"                  // g_CIFSelectableAreaRuntimeClass
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB550 (registered at 0xD6F3B0): "CIFBlocking", sizeof 0x7C0, base CIFFrame.
SGWndRuntimeClass g_CIFBlockingRuntimeClass("CIFBlocking", CIFBlocking::CreateObject, CIFBlocking::DestroyObject,
                                            &g_CIFFrameRuntimeClass, sizeof(CIFBlocking), 0);

// 0xDB1CD4: the CIFBlocking message map (OnTabClicked 0x71CAB0 for both tabs, stored by the dynamic
// initializer 0xD6F3B0).
BEGIN_MSGMAP(CIFBlocking, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFBlocking::OnTabClicked)                        // 0x71CAB0
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFBlocking::OnTabClicked)                        // 0x71CAB0
END_MSGMAP()

namespace
{
    const char* const s_szLayout    = "resinfo\\ifblocking.txt";
    const char* const s_szTabOff    = "interface\\guild\\gil_subj_tab_off.ddj";
    const char* const s_szTabOn     = "interface\\guild\\gil_subj_tab_on.ddj";

    const wchar_t* const s_apszTabText[CIFBlocking::TAB_COUNT] =
    {
        L"UIIT_STT_GET_WHISPER",
        L"UIIT_CTL_WARENETWORK_DETAIL_TOTAL",
    };

    const int TAB_LEFT      = 12;
    const int TAB_TOP       = 7;
    const int TAB_WIDTH     = 76;   // also the step between the tabs
    const int TAB_HEIGHT    = 28;
    const int TAB_TEXT_TOP  = 8;    // the client margin above the tab text
}

// 0x71C9B0
CIFBlocking::CIFBlocking()   // : CIFFrame() (0x8151E0)
    : m_pWhisperPage(NULL)
    , m_pChatPage(NULL)
{
}

// 0x71C9F0: ~CIFFrame (0x815210).
CIFBlocking::~CIFBlocking()
{
}

// 0x71CB40
CIFBlocking* CIFBlocking::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFBlocking));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFBlocking();
}

// 0x71C980
void CIFBlocking::DestroyObject(CIFBlocking* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFBlocking();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x71C9E0)
void* CIFBlocking::GetClassMetadataAddress()
{
    return &g_CIFBlockingRuntimeClass;
}

// slot 1 (0x71CB30): the dword at record+0x0C.
INT_PTR CIFBlocking::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFBlockingRuntimeClass.pParent;
}

// slot 3 (0x71C9A0)
void* CIFBlocking::GetSharedDispatchMetadata()
{
    return &g_CIFBlockingMessageMap;
}

// 0x71CA10
void CIFBlocking::SelectTab(BYTE byTab)
{
    switch ( byTab )
    {
    case TAB_WHISPER:
        m_apTab[TAB_WHISPER]->SetSelected(1);
        m_apTab[TAB_CHAT]->SetSelected(0);
        m_pWhisperPage->SetVisible(1);
        m_pChatPage->SetVisible(0);
        break;

    case TAB_CHAT:
        m_apTab[TAB_WHISPER]->SetSelected(0);
        m_apTab[TAB_CHAT]->SetSelected(1);
        m_pWhisperPage->SetVisible(0);
        m_pChatPage->SetVisible(1);
        break;
    }
}

// 0x71CAB0
void CIFBlocking::OnTabClicked()
{
    const DWORD dwSenderId = GetMessageSenderId();
    for ( int nTab = 0; nTab < TAB_COUNT; ++nTab )
    {
        if ( m_apTab[nTab] && m_apTab[nTab]->GetWindowId() == dwSenderId )
        {
            SelectTab((BYTE)nTab);
            return;
        }
    }
}

// slot 10 (0x71CBD0)
char CIFBlocking::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pWhisperPage = m_resource.FindValueByKey(CONTROL_WHISPER_PAGE, true);
    m_pChatPage    = m_resource.FindValueByKey(CONTROL_CHAT_PAGE, true);

    const RECT rcMargins = { 0, TAB_TEXT_TOP, 0, 0 };
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        RECT rcTab = { TAB_WIDTH * i + TAB_LEFT, TAB_TOP, TAB_WIDTH, TAB_HEIGHT };   // {x, y, cx, cy}
        m_apTab[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB + i, 0));
        m_apTab[i]->SetVisible(1);
        m_apTab[i]->SetClientMargins(&rcMargins);
        m_apTab[i]->SetFontOption(0);
        m_apTab[i]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(""));
        m_apTab[i]->SetLayoutValue1(1);
        m_apTab[i]->SetLayoutValue2(0);
        m_apTab[i]->SetText(g_TextStringManager.GetText(s_apszTabText[i])->c_str());
    }

    SelectTab(TAB_WHISPER);
    return 1;
}
