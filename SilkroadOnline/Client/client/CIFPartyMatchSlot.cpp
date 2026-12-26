#include "CIFPartyMatchSlot.h"
#include "CIFHelperBubbleWindow.h"
#include "CIFTextBox.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB94C (registered at 0xD6FE10): "CIFPartyMatchSlot", sizeof 0x3B8, base CIFSlot.
SGWndRuntimeClass g_CIFPartyMatchSlotRuntimeClass("CIFPartyMatchSlot", CIFPartyMatchSlot::CreateObject,
                                                  CIFPartyMatchSlot::DestroyObject, &g_CIFSlotRuntimeClass,
                                                  sizeof(CIFPartyMatchSlot), 0);

namespace
{
    const char* const s_szLayout        = "resinfo\\ifpartymatchslot.txt";
    const char* const s_szBarSelected   = "interface\\ifcommon\\com_bar01select_";
    const char* const s_szBar           = "interface\\ifcommon\\com_bar01_";
    const char* const s_szAssociation   = "interface\\party\\pt_association.ddj";
    const char* const s_szEachOne       = "interface\\party\\pt_eachone.ddj";
    const DWORD COLOR_OWN               = 0xFF87E9FF;
    const DWORD COLOR_OTHER             = 0xFFFFFFFF;
    const DWORD STYLE_TOOLTIP           = 0x80;
    const int   TOOLTIP_WIDTH           = 200;
    const int   TITLE_WIDTH             = 302;      // pixels of the title before it is cut
    const BYTE  MODE_EXP_SHARED         = 0x01;     // SPartyRegEntry::byPartyMode
    const BYTE  MODE_ITEM_SHARED        = 0x02;
    const int   MAX_MEMBERS_SHARED      = 8;
    const int   MAX_MEMBERS_EACH        = 4;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x740B10
CIFPartyMatchSlot::CIFPartyMatchSlot()   // : CIFSlot() (0x64D490)
    : m_bValid(0)
    , m_bSelected(0)
{
    m_entry.Reset();
}

// 0x740AB0 (scalar deleting 0x740BA0, CTextBoard thunk 0x740AF0): the entry (0x737320), then ~CIFSlot
// (0x64D4C0).
CIFPartyMatchSlot::~CIFPartyMatchSlot()
{
}

// 0x740BC0
CIFPartyMatchSlot* CIFPartyMatchSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartyMatchSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartyMatchSlot();
}

// 0x740710
void CIFPartyMatchSlot::DestroyObject(CIFPartyMatchSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartyMatchSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x740AE0)
void* CIFPartyMatchSlot::GetClassMetadataAddress()
{
    return &g_CIFPartyMatchSlotRuntimeClass;
}

// slot 1 (0x740B00): the dword at record+0x0C (0xEEB958).
INT_PTR CIFPartyMatchSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartyMatchSlotRuntimeClass.pParent;
}

// slot 10 (0x741250)
char CIFPartyMatchSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetSelected(0);
    SetEntry(NULL, 0);
    AddStyle(STYLE_TOOLTIP);
    return 1;
}

// slot 48 (0x740750)
void CIFPartyMatchSlot::ShowTooltip()
{
    if ( !m_bValid || !m_entry.dwRegId )
        return;
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->m_pHelperBubble;   // inlined getter 0x798DB0
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(TOOLTIP_WIDTH, 1);
    RECT rc;
    GetRect(&rc);
    pBubble->m_pTargetWnd = this;
    pBubble->ResetBubble();
    pBubble->SetItemSignsVisible(0, 0);
    pBubble->AddTextLine(*g_TextStringManager.GetText((m_entry.byPartyMode & MODE_EXP_SHARED)
                                                          ? L"UIIT_STT_PARTY_EXP_SHARE"
                                                          : L"UIIT_STT_PARTY_EXP_SELF"),
                         0, 0xFFFFFFFF, 0, 1);
    pBubble->AddTextLine(*g_TextStringManager.GetText((m_entry.byPartyMode & MODE_ITEM_SHARED)
                                                          ? L"UIIT_STT_PARTY_ITEM_SHARE"
                                                          : L"UIIT_STT_PARTY_ITEM_SELF"),
                         0, 0xFFFFFFFF, 0, 1);
    pBubble->ResizeToText();
    pBubble->PositionNear(&rc, 0);
    pBubble->SetVisible(1);
    pBubble->RequestTailReorder();
    if ( !pBubble->m_nTextWidth )
        pBubble->SetVisible(0);
}

// 0x740870
void CIFPartyMatchSlot::SetRaceText(BYTE byRace)
{
    if ( byRace == 0 )
        m_resource.FindValueByKey(CONTROL_RACE, true)->SetText(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_CH"));
    else if ( byRace == 1 )
        m_resource.FindValueByKey(CONTROL_RACE, true)->SetText(Text(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_EU"));
}

// 0x740910
void CIFPartyMatchSlot::SetPurposeText(BYTE byPurpose)
{
    static const wchar_t* const s_aszPurpose[] =
    {
        L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTCOMBAT",
        L"UIIT_STT_QUEST",
        L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTRADER",
        L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTHIEF",
    };
    if ( byPurpose < sizeof(s_aszPurpose) / sizeof(s_aszPurpose[0]) )
        m_resource.FindValueByKey(CONTROL_PURPOSE, true)->SetText(Text(s_aszPurpose[byPurpose]));
}

// 0x740CA0
char CIFPartyMatchSlot::SetSelected(char bSelected)
{
    if ( !m_bValid )
        return 0;
    m_bSelected = bSelected;
    m_resource.FindValueByKey(CONTROL_SELECT_BAR, true)->SetPrimaryTextureName(
        LString(bSelected ? s_szBarSelected : s_szBar), 0, 0);
    return 1;
}

// 0x740D30
void CIFPartyMatchSlot::SetEntry(const SPartyRegEntry* pEntry, char bOwn)
{
    static const int s_anTextControls[] =
    {
        CONTROL_NUMBER, CONTROL_RACE, CONTROL_MASTER, CONTROL_TITLE, CONTROL_PURPOSE, CONTROL_MEMBERS,
        CONTROL_LEVELS,
    };
    const int nTextControls = sizeof(s_anTextControls) / sizeof(s_anTextControls[0]);
    if ( !pEntry )
    {
        m_entry.Reset();
        if ( m_bSelected )
            SetSelected(0);
        for ( int i = 0; i < nTextControls; ++i )
            m_resource.FindValueByKey(s_anTextControls[i], true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_MODE_ICON, true)->SetPrimaryTextureName(LString(""), 0, 0);
        m_bValid = 0;
        return;
    }

    const DWORD dwColor = bOwn ? COLOR_OWN : COLOR_OTHER;
    for ( int i = 0; i < nTextControls; ++i )
        m_resource.FindValueByKey(s_anTextControls[i], true)->FontTexture().SetAllColorSlots(dwColor);
    m_resource.FindValueByKey(CONTROL_MODE_ICON, true)->FontTexture().SetAllColorSlots(dwColor);
    m_entry = *pEntry;
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(FormatToStaticWString(L"%d", pEntry->dwRegId));
    // A trader / thief party hides the master's name.
    if ( pEntry->byPurpose == 2 || pEntry->byPurpose == 3 )
        m_resource.FindValueByKey(CONTROL_MASTER, true)->SetText(
            FormatToStaticWString(L"*%s", pEntry->strTitle.c_str()));
    else
        m_resource.FindValueByKey(CONTROL_MASTER, true)->SetText(pEntry->strTitle.c_str());
    m_resource.FindValueByKey(CONTROL_TITLE, true)->SetText(L"1");
    m_resource.FindValueByKey(CONTROL_TITLE, true)->FontTexture().SetTruncatedText(pEntry->strLeader.c_str(),
                                                                                    TITLE_WIDTH, 1);
    m_resource.FindValueByKey(CONTROL_LEVELS, true)->SetText(
        FormatToStaticWString(L"%d~%d", pEntry->byMinLevel, pEntry->byMaxLevel));
    if ( pEntry->byPartyMode & MODE_EXP_SHARED )
    {
        m_resource.FindValueByKey(CONTROL_MEMBERS, true)->SetText(
            FormatToStaticWString(L"%d/%d", pEntry->byMemberCount, MAX_MEMBERS_SHARED));
        m_resource.FindValueByKey(CONTROL_MODE_ICON, true)->SetPrimaryTextureName(LString(s_szAssociation), 0, 0);
    }
    else
    {
        m_resource.FindValueByKey(CONTROL_MEMBERS, true)->SetText(
            FormatToStaticWString(L"%d/%d", pEntry->byMemberCount, MAX_MEMBERS_EACH));
        m_resource.FindValueByKey(CONTROL_MODE_ICON, true)->SetPrimaryTextureName(LString(s_szEachOne), 0, 0);
    }
    SetRaceText(pEntry->byCountry);
    SetPurposeText(pEntry->byPurpose);
    m_bValid = 1;
}
