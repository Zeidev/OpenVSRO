#include "CIFMentorMatchSlot.h"
#include "CIFHelperBubbleWindow.h"
#include "CIFTextBox.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBF44 (registered at 0xD71000): "CIFMentorMatchSlot", sizeof 0x3CC, base CIFSlot.
SGWndRuntimeClass g_CIFMentorMatchSlotRuntimeClass("CIFMentorMatchSlot", CIFMentorMatchSlot::CreateObject,
                                                   CIFMentorMatchSlot::DestroyObject, &g_CIFSlotRuntimeClass,
                                                   sizeof(CIFMentorMatchSlot), 0);

namespace
{
    const char* const s_szLayout        = "resinfo\\ifmentormatchslot.txt";
    const char* const s_szBarSelected   = "interface\\ifcommon\\com_bar01select_";
    const char* const s_szBar           = "interface\\ifcommon\\com_bar01_";
    const char* const s_szHonorIcon     = "interface\\ifcommon\\com_honor_level_%d.ddj";
    const DWORD COLOR_OWN               = 0xFF87E9FF;
    const DWORD COLOR_OTHER             = 0xFFFFFFFF;
    const DWORD STYLE_TOOLTIP           = 0x80;
    const int   TOOLTIP_WIDTH           = 200;
    const int   MESSAGE_WIDTH           = 302;      // pixels of the text before it is cut
    const int   CAMP_MEMBERS_MAX        = 8;        // the master, two guardians, five students

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x772FD0
CIFMentorMatchSlot::CIFMentorMatchSlot()   // : CIFSlot() (0x64D490)
{
    // m_entry is built by its constructor (0x772F00). m_bValid / m_bSelected are not written by the
    // original constructor; OnCreate sets them before any use. They start at 0 here.
    m_bValid = 0;
    m_bSelected = 0;
}

// 0x772F70 (scalar deleting 0x773040, CTextBoard thunk 0x772FB0): the entry (0x76E290), then ~CIFSlot
// (0x64D4C0).
CIFMentorMatchSlot::~CIFMentorMatchSlot()
{
}

// 0x773060
CIFMentorMatchSlot* CIFMentorMatchSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMentorMatchSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMentorMatchSlot();
}

// 0x772D30
void CIFMentorMatchSlot::DestroyObject(CIFMentorMatchSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMentorMatchSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x772FA0)
void* CIFMentorMatchSlot::GetClassMetadataAddress()
{
    return &g_CIFMentorMatchSlotRuntimeClass;
}

// slot 1 (0x772FC0): the dword at record+0x0C (0xEEBF50).
INT_PTR CIFMentorMatchSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMentorMatchSlotRuntimeClass.pParent;
}

// slot 10 (0x773840)
char CIFMentorMatchSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetSelected(0);
    SetEntry(NULL, 0);
    AddStyle(STYLE_TOOLTIP);
    return 1;
}

// slot 48 (0x772D70)
void CIFMentorMatchSlot::ShowTooltip()
{
    if ( !m_bValid || !m_entry.dwRegId )
        return;
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();   // 0x798DB0
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(TOOLTIP_WIDTH, 1);
    RECT rc;
    GetRect(&rc);
    pBubble->m_pTargetWnd = this;
    pBubble->ResetBubble();
    pBubble->SetItemSignsVisible(0, 0);
    if ( m_entry.byRecruitKind == SMentorRegEntry::RECRUIT_STUDENT )
        pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_TC_STUDENT_INVITATION"), 0, 0xFFFFFFFF, 0, 1);
    else if ( m_entry.byRecruitKind == SMentorRegEntry::RECRUIT_GUARDIAN )
        pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_TC_SECOND_GUARDIAN_INVITATION"), 0,
                             0xFFFFFFFF, 0, 1);
    pBubble->ResizeToText();
    pBubble->PositionNear(&rc, 0);
    pBubble->SetVisible(1);
    pBubble->RequestTailReorder();
    if ( !pBubble->m_nTextWidth )
        pBubble->SetVisible(0);
}

// 0x772E60
void CIFMentorMatchSlot::SetRaceText(BYTE byRace)
{
    if ( byRace == 0 )
        m_resource.FindValueByKey(CONTROL_RACE, true)->SetText(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_CH"));
    else if ( byRace == 1 )
        m_resource.FindValueByKey(CONTROL_RACE, true)->SetText(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_EU"));
}

// 0x7730D0
char CIFMentorMatchSlot::SetSelected(char bSelected)
{
    if ( !m_bValid )
        return 0;
    m_bSelected = bSelected;
    m_resource.FindValueByKey(CONTROL_SELECT_BAR, true)->SetPrimaryTextureName(
        LString(bSelected ? s_szBarSelected : s_szBar), 0, 0);
    return 1;
}

// 0x7731E0
void CIFMentorMatchSlot::SetHonorIcon(BYTE byHonorLevel)
{
    char szPath[256];
    _snprintf_s(szPath, sizeof(szPath), _TRUNCATE, s_szHonorIcon, byHonorLevel);
    m_resource.FindValueByKey(CONTROL_HONOR_ICON, true)->SetPrimaryTextureName(LString(szPath), 0, 0);
}

// 0x773320
void CIFMentorMatchSlot::SetEntry(const SMentorRegEntry* pEntry, char bOwn)
{
    if ( !pEntry )
    {
        static const int s_anTextControls[] =
        {
            CONTROL_NUMBER, CONTROL_LEVEL, CONTROL_RACE, CONTROL_MASTER, CONTROL_MESSAGE, CONTROL_VALUE14,
            CONTROL_MEMBERS,
        };
        m_entry.Reset();
        if ( m_bSelected )
            SetSelected(0);
        for ( int i = 0; i < (int)(sizeof(s_anTextControls) / sizeof(s_anTextControls[0])); ++i )
            m_resource.FindValueByKey(s_anTextControls[i], true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_HONOR_ICON, true)->SetPrimaryTextureName(LString(""), 0, 0);
        m_resource.FindValueByKey(CONTROL_HONOR, true)->SetText(L"");
        m_bValid = 0;
        return;
    }

    const DWORD dwColor = bOwn ? COLOR_OWN : COLOR_OTHER;
    for ( int nControl = CONTROL_NUMBER; nControl <= CONTROL_HONOR; ++nControl )
        m_resource.FindValueByKey(nControl, true)->FontTexture().SetAllColorSlots(dwColor);
    m_entry = *pEntry;
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(FormatToStaticWString(L"%d", pEntry->dwRegId));
    m_resource.FindValueByKey(CONTROL_MASTER, true)->SetText(pEntry->strName.c_str());
    if ( pEntry->byMaxLevel == pEntry->byLevel )
        m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(FormatToStaticWString(L"%d", pEntry->byMaxLevel));
    else
        m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(
            FormatToStaticWString(L"%d(%d)", pEntry->byLevel, pEntry->byMaxLevel));
    m_resource.FindValueByKey(CONTROL_MESSAGE, true)->SetText(L"1");
    m_resource.FindValueByKey(CONTROL_MESSAGE, true)->FontTexture().SetTruncatedText(pEntry->strMessage.c_str(),
                                                                                      MESSAGE_WIDTH, 1);
    m_resource.FindValueByKey(CONTROL_MEMBERS, true)->SetText(
        FormatToStaticWString(L"%d/%d", pEntry->dwStudentCount + pEntry->dwGuardianCount + 1, CAMP_MEMBERS_MAX));
    SetRaceText(pEntry->byCountry);
    m_resource.FindValueByKey(CONTROL_VALUE14, true)->SetText(FormatToStaticWString(L"%d", pEntry->dwValue14));
    SetHonorIcon(pEntry->byHonorLevel);
    m_resource.FindValueByKey(CONTROL_HONOR, true)->SetText(FormatToStaticWString(L"(%d)", pEntry->byHonorLevel));
    m_bValid = 1;
}
