#include "CNIFMiniQuestSlot.h"
#include "CNIFMiniQuestWnd.h"
#include "CNIFStatic.h"
#include "CQuestData.h"                         // the quest's title key
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SQuest.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list (the objective parameters)
#include <stdio.h>                              // swprintf_s / vswprintf_s

// --- runtime-class record ---
// 0x00EE8870 (registered at 0xD685A0): "CNIFMiniQuestSlot", sizeof 0x374, base CNIFSlot.
SGWndRuntimeClass g_CNIFMiniQuestSlotRuntimeClass("CNIFMiniQuestSlot", CNIFMiniQuestSlot::CreateObject,
                                                  CNIFMiniQuestSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                  sizeof(CNIFMiniQuestSlot), 0);

// 0xD93F04: the CNIFMiniQuestSlot message map (OnBindControls 0x5C8BF0, OnToggleQuestList 0x5C8C60),
// walked by CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFMiniQuestSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFMiniQuestSlot::OnBindControls)   // 0x5C8BF0
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CNIFMiniQuestSlot::OnToggleQuestList)               // 0x5C8C60
END_MSGMAP()

namespace
{
    const char* const kCloseButtonTexture = "interface\\quest\\qst_list_close_button.ddj";
    const char* const kOpenButtonTexture  = "interface\\quest\\qst_list_open_button.ddj";

    // The title prefix by the quest's kind (SQuestInfo::m_byte09).
    enum { QUEST_KIND_PARTY = 1, QUEST_KIND_GUILD = 2 };

    // The objective colours: in progress / done.
    const DWORD kColorObjectiveInProgress = 0xFFEFDAA4;
    const DWORD kColorObjectiveDone       = 0xFFFF9C68;
}

// 0x5C7DF0
CNIFMiniQuestSlot::CNIFMiniQuestSlot()   // : CNIFSlot() (0x47F770)
    : m_pToggleButton(NULL),
      m_pQuest(NULL),
      m_bListOpen(1)
{
    m_bConsumeMouse = 0;
    // m_sizeCollapsed / m_sizeExpanded are set by OnBindControls / ShowQuestEntryDetail.
}

// 0x5C6170: m_vecEntryWnds, then ~CNIFSlot (0x47F7C0) - implicit.
CNIFMiniQuestSlot::~CNIFMiniQuestSlot()
{
}

// 0x5C80C0
CNIFMiniQuestSlot* CNIFMiniQuestSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMiniQuestSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMiniQuestSlot();
}

// 0x5C4E80
void CNIFMiniQuestSlot::DestroyObject(CNIFMiniQuestSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMiniQuestSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5C61D0)
void* CNIFMiniQuestSlot::GetClassMetadataAddress()
{
    return &g_CNIFMiniQuestSlotRuntimeClass;
}

// slot 1 (0x5C61F0): the dword at record+0x0C (0xEE887C).
INT_PTR CNIFMiniQuestSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMiniQuestSlotRuntimeClass.pParent;
}

// slot 3 (0x5C4ED0)
void* CNIFMiniQuestSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFMiniQuestSlotMessageMap;
}

// 0x5C6EC0
void CNIFMiniQuestSlot::SetQuestListOpenState(bool bOpen)
{
    m_bListOpen = bOpen;
    CNIFWnd* pButton = static_cast<CNIFWnd*>(FindChildById(CONTROL_TOGGLE_BUTTON));
    pButton->SetPrimaryTextureName(LString(bOpen ? kCloseButtonTexture : kOpenButtonTexture), 0, 0);
}

// 0x5C81A0
void CNIFMiniQuestSlot::DestroyQuestEntryWnds()
{
    for ( size_t i = 0; i < m_vecEntryWnds.size(); ++i )
        CGWnd::ScheduleWindowDelete(m_vecEntryWnds[i]);
    m_vecEntryWnds.clear();
    SetVisible(0);
}

// 0x5C8320
void CNIFMiniQuestSlot::ShowQuestEntryDetail(SQuest* pQuest)
{
    m_pQuest = pQuest;
    if ( !pQuest )
    {
        SetVisible(0);
        return;
    }
    if ( !m_bListOpen )
        return;

    // The title: the quest's name, "[party] " / "[guild] " prefixed by its kind.
    LWString strPrefix(L"");
    if ( pQuest->m_byte09 == QUEST_KIND_PARTY )
        strPrefix.assign(*g_TextStringManager.GetText(L"UIIT_STT_PARTY"), 0, LWString::npos);
    else if ( pQuest->m_byte09 == QUEST_KIND_GUILD )
        strPrefix.assign(*g_TextStringManager.GetText(L"UIIT_STT_GUILDVIEW"), 0, LWString::npos);

    // CQuestData::GetData (0x97E460) is the record part; its name key is m_str1.
    const LWString* pTitle = g_TextStringManager.GetText(pQuest->m_questData->m_str1);
    CNIFWnd* pTitleWnd = static_cast<CNIFWnd*>(FindChildById(CONTROL_TITLE));
    if ( strPrefix.empty() )
    {
        pTitleWnd->SetText(pTitle->c_str());
    }
    else
    {
        wchar_t szTitle[512];
        swprintf_s(szTitle, 512, L"[%s] %s", strPrefix.c_str(), pTitle->c_str());
        pTitleWnd->SetText(szTitle);
    }

    // One window per objective, each one title height further down.
    int nRow = 1;
    DestroyQuestEntryWnds();
    m_sizeExpanded = m_sizeCollapsed;
    int nControlId = ENTRY_ID_FIRST;
    for ( SQuestInfo::ContentsMap::iterator it = pQuest->m_contents.begin(); it != pQuest->m_contents.end(); ++it )
    {
        __SQuestContents* pContents = it->second;

        RECT rcEntry;
        static_cast<CGWnd*>(FindChildById(CONTROL_TITLE))->GetRect(&rcEntry);   // {x, y, cx, cy}
        POINT ptTitle;
        static_cast<CGWnd*>(FindChildById(CONTROL_TITLE))->GetPosition(&ptTitle);
        rcEntry.left = 0;
        rcEntry.top  = 0;
        const int y = ptTitle.y + nRow * rcEntry.bottom + ENTRY_GAP;
        CNIFStatic* pEntry = static_cast<CNIFStatic*>(
            CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcEntry, nControlId, 0));
        pEntry->SetLayoutValue1(0);
        pEntry->MoveTo(ptTitle.x, y);
        SIZE sizeEntry;
        pEntry->GetSize(&sizeEntry);
        m_sizeExpanded.cy += sizeEntry.cy;
        m_vecEntryWnds.push_back(pEntry);

        // The objective text: the key's text-table format with the objective's parameters.
        LWString strObjective;
        if ( pContents->m_entryCount40 )
        {
            // The original fills the buffer's 3-DWORD header with {szText, 4096, format}, copies the
            // header and the parameters onto the stack and calls swprintf_s: the parameters are the
            // variadic arguments.
            wchar_t szText[4096];
            const LWString* pFormat = g_TextStringManager.GetText(pContents->m_text1);
            vswprintf_s(szText, 4096, pFormat->c_str(), reinterpret_cast<va_list>(pContents->m_buffer44->entries));
            strObjective.assign(szText, wcslen(szText));
        }
        else
        {
            const wchar_t* pszText = g_TextStringManager.GetText(pContents->m_text1)->c_str();
            strObjective.assign(pszText, wcslen(pszText));
        }

        wchar_t szLine[1024];
        if ( pContents->m_flag04 == 1 )
        {
            swprintf_s(szLine, 1024, L"[%s] %s", g_TextStringManager.GetText(L"UIIT_STT_QUEST_ING")->c_str(),
                       strObjective.c_str());
            pEntry->m_font.SetAllColorSlots(kColorObjectiveInProgress);
        }
        else
        {
            swprintf_s(szLine, 1024, L"[%s] %s", g_TextStringManager.GetText(L"UIIT_STT_QUEST_END")->c_str(),
                       strObjective.c_str());
            pEntry->m_font.SetAllColorSlots(kColorObjectiveDone);
        }
        pEntry->SetText(szLine);

        ++nRow;
        nControlId += ENTRY_ID_STEP;
    }

    m_sizeExpanded.cy += EXPANDED_BOTTOM_GAP;
    SetExtentAlias(m_sizeExpanded.cx, m_sizeExpanded.cy);
    SetVisible(1);
}

// 0x5C8BF0
int CNIFMiniQuestSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pToggleButton = static_cast<CNIFWnd*>(FindChildById(CONTROL_TOGGLE_BUTTON));
    SetVisible(0);
    static_cast<CNIFMiniQuestWnd*>(GetParent())->RegisterSlot(this);
    GetSize(&m_sizeCollapsed);
    return 0;
}

// 0x5C8C60
int CNIFMiniQuestSlot::OnToggleQuestList()
{
    const bool bOpen = !m_bListOpen;
    SetQuestListOpenState(bOpen);
    for ( size_t i = 0; i < m_vecEntryWnds.size(); ++i )
        m_vecEntryWnds[i]->SetVisible(bOpen);
    if ( bOpen )
        SetExtentAlias(m_sizeExpanded.cx, m_sizeExpanded.cy);
    else
        SetExtentAlias(m_sizeCollapsed.cx, m_sizeCollapsed.cy);
    // The original tail-jumps into RefreshQuestEntries; its eax residue is the handler's result.
    static_cast<CNIFMiniQuestWnd*>(GetParent())->RefreshQuestEntries();
    return 0;
}
