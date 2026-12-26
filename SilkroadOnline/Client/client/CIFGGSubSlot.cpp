#include "CIFGGSubSlot.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/GameGuideData.h"                 // CGameGuideData / SGameGuideRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBF00 (registered at 0xD70E40): "CIFGGSubSlot", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFGGSubSlotRuntimeClass("CIFGGSubSlot",
                                             CIFGGSubSlot::CreateObject,
                                             CIFGGSubSlot::DestroyObject,
                                             &g_CIFWndRuntimeClass,
                                             sizeof(CIFGGSubSlot), 0);

namespace
{
    const char* const s_szLayout        = "resinfo\\ifggsubslot.txt";
    const char* const s_szLampPicture   = "interface\\guide\\gd_contents_lamp.ddj";
    const char* const s_szEventPicture  = "interface\\guide\\gd_contents_event.ddj";
    const char* const s_szEntryPicture  = "interface\\guide\\gd_contents.ddj";
    const int   EVENT_LAMP_X     = 8;     // event entries: lamp / title offsets and title width
    const int   EVENT_TITLE_X    = 18;
    const int   EVENT_TITLE_W    = 132;
    const int   ENTRY_LAMP_X     = 33;    // other entries
    const int   ENTRY_TITLE_X    = 43;
    const int   ENTRY_TITLE_W    = 107;
    const int   TITLE_HEIGHT     = 12;
    const int   QUEST_TITLE_W    = 90;    // quest guide titles are truncated to this width

    // The argument block of the entry's notification (the menu's handler reads neither).
    struct SEntrySelectMessage
    {
        const void* pInfo;
        const void* pArgument;
    };
}

// 0x768D80
CIFGGSubSlot::CIFGGSubSlot()   // : CIFWnd() (0x654520)
{
    // The other members are set by OnCreate / SetGuideData.
}

// 0x768DF0 (scalar deleting 0x768EC0)
CIFGGSubSlot::~CIFGGSubSlot()
{
    // m_strDescription and ~CIFWnd (0x653720) - implicit.
}

// 0x768E50
CIFGGSubSlot* CIFGGSubSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGGSubSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGGSubSlot();
}

// 0x768C90
void CIFGGSubSlot::DestroyObject(CIFGGSubSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGGSubSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x768DC0)
void* CIFGGSubSlot::GetClassMetadataAddress()
{
    return &g_CIFGGSubSlotRuntimeClass;
}

// slot 1 (0x768DE0): the dword at record+0x0C (0xEEBF0C).
INT_PTR CIFGGSubSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGGSubSlotRuntimeClass.pParent;
}

// slot 10 (0x768F20)
char CIFGGSubSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pLamp = m_resource.FindValueByKey(CONTROL_LAMP, true);
    m_pLamp->SetVisible(0);
    m_pLamp->SetPrimaryTextureName(LString(s_szLampPicture), 0, 0);
    m_bSelected = 0;
    return 1;
}

// slot 30 (0x768D70)
int CIFGGSubSlot::StubReturnZero30(int /*nFlags*/, int /*x*/, int /*y*/)
{
    SetSelected(1);
    return 1;
}

// 0x768CF0
void CIFGGSubSlot::SetSelected(BYTE bSelected)
{
    m_bSelected = bSelected;
    if ( !bSelected )
    {
        m_pLamp->SetVisible(0);
        return;
    }
    BYTE byArgument;
    SEntrySelectMessage msg;
    msg.pInfo = &bSelected;
    msg.pArgument = &byArgument;
    BubbleMessage(GetControlId(), MSG_ENTRY_SELECTED, reinterpret_cast<const MSG*>(&msg), NULL);
    m_pLamp->SetVisible(1);
}

// 0x768FE0
void CIFGGSubSlot::SetGuideData(DWORD dwGuideId, DWORD dwColor)
{
    m_dwGuideId = dwGuideId;
    m_pRecord = g_GlobalDataManager.FindGameGuide(dwGuideId)->GetData();
    SetParentGuideId(m_pRecord->dwColumn5);

    // The picture and the lamp / title places (their own heights kept) by the kind of entry.
    const bool bEvent = m_pRecord->dwColumn5 == EVENT_PARENT_ID;
    SetPrimaryTextureName(LString(bEvent ? s_szEventPicture : s_szEntryPicture), 0, 0);
    POINT ptSelf, ptControl;
    GetPosition(&ptSelf);
    m_pLamp->GetPosition(&ptControl);
    m_pLamp->MoveTo(ptSelf.x + (bEvent ? EVENT_LAMP_X : ENTRY_LAMP_X), ptControl.y);
    GetPosition(&ptSelf);
    m_pTitle->GetPosition(&ptControl);
    m_pTitle->MoveTo(ptSelf.x + (bEvent ? EVENT_TITLE_X : ENTRY_TITLE_X), ptControl.y);
    m_pTitle->SetExtentAlias(bEvent ? EVENT_TITLE_W : ENTRY_TITLE_W, TITLE_HEIGHT);

    m_pTitle->FontTexture().SetAllColorSlots(dwColor);
    const LWString strTitle(g_TextStringManager.GetText(m_pRecord->strTitleStrID)->c_str());
    if ( dwGuideId >= QUEST_GUIDE_FIRST )
    {
        m_strDescription = strTitle;
        m_pTitle->FontTexture().SetTruncatedText(strTitle.c_str(), QUEST_TITLE_W, 1);
    }
    else
        m_pTitle->SetText(strTitle.c_str());
}

// 0x768EE0
LWString CIFGGSubSlot::GetDescription() const
{
    return m_strDescription;
}
