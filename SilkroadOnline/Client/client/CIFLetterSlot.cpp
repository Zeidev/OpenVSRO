#include "CIFLetterSlot.h"
#include "CIFStatic.h"                          // the title / date labels
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.FindCharacterDataOnDemand
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CCharacterDependentData.h"            // GetKindredIconPath (0x98CAA0)
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB468 (registered at 0xD6F0D0): "CIFLetterSlot", sizeof 0x378, base CIFSlot.
SGWndRuntimeClass g_CIFLetterSlotRuntimeClass("CIFLetterSlot", CIFLetterSlot::CreateObject,
                                              CIFLetterSlot::DestroyObject, &g_CIFSlotRuntimeClass,
                                              sizeof(CIFLetterSlot), 0);

namespace
{
    const char* const    s_szLayout      = "resinfo\\ifletterslot.txt";
    const char* const    s_szRowSelected = "interface\\guild\\gil_bar02_select.ddj";
    const char* const    s_szRowNormal   = "interface\\guild\\gil_bar02_deselect.ddj";
    const wchar_t* const s_szForenoon    = L"UIIT_STT_LETTER_FORENOON";    // off_D93DCC
    const wchar_t* const s_szAfternoon   = L"UIIT_STT_LETTER_AFTEMOON";    // off_D93E00
    const int            STYLE_SLOT      = 0;   // CGFontTexture mask slot of the read style
    const DWORD          STYLE_UNREAD    = 2;   // the style bit of an unread letter
    const int            KINDRED_ICON_OPTION = 1;
    const DWORD          HOURS_HALF_DAY  = 12;
}

// 0x711AF0
CIFLetterSlot::CIFLetterSlot()   // : CIFSlot() (0x64D490)
{
    m_bLetterSet = 0;
}

// 0x711B30 (scalar deleting 0x711C70, CTextBoard thunk 0x711BE0)
CIFLetterSlot::~CIFLetterSlot()
{
    // ~CIFSlot (0x64D4C0) - implicit.
}

// 0x711C00
CIFLetterSlot* CIFLetterSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFLetterSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFLetterSlot();
}

// 0x711AD0
void CIFLetterSlot::DestroyObject(CIFLetterSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFLetterSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x711B20)
void* CIFLetterSlot::GetClassMetadataAddress()
{
    return &g_CIFLetterSlotRuntimeClass;
}

// slot 1 (0x711BF0): the dword at record+0x0C (0xEEB474).
INT_PTR CIFLetterSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFLetterSlotRuntimeClass.pParent;
}

// slot 10 (0x711C90)
char CIFLetterSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTitle = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TITLE, true));
    m_pDate  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_DATE, true));
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetVisible(0);
    m_bLetterSet = 0;
    return 1;
}

// 0x711B50
void CIFLetterSlot::ApplyReadStyle(BYTE byReadState)
{
    if ( byReadState == READ_STATE_UNREAD )
    {
        m_pTitle->FontTexture().AddMaskSlot(STYLE_SLOT, STYLE_UNREAD);
        m_pDate->FontTexture().AddMaskSlot(STYLE_SLOT, STYLE_UNREAD);
    }
    else if ( byReadState == READ_STATE_READ )
    {
        m_pTitle->FontTexture().ClearMaskSlot(STYLE_SLOT, STYLE_UNREAD);
        m_pDate->FontTexture().ClearMaskSlot(STYLE_SLOT, STYLE_UNREAD);
    }
    m_pTitle->FontTexture().SelectState(0);
    m_pDate->FontTexture().SelectState(0);
}

// 0x711D20
void CIFLetterSlot::SetLetter(LWString strTitle, DWORD dwSenderRefObjId, DWORD dwPackedTime, BYTE byReadState)
{
    ApplyReadStyle(byReadState);

    CIFWnd* pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    pIcon->SetVisible(1);
    LString strIcon;
    CCharacterData* pSender = g_GlobalDataManager.FindCharacterDataOnDemand(dwSenderRefObjId);
    if ( pSender )
        strIcon = GetKindredIconPath(pSender->GetRecord()->byCountry, KINDRED_ICON_OPTION);
    pIcon->SetPrimaryTextureName(strIcon, 0, 0);

    m_pTitle->SetText(strTitle.c_str());

    DWORD dwHour = (dwPackedTime >> 15) & 0x1F;
    const wchar_t* pszHalfKey = s_szForenoon;
    if ( dwHour > HOURS_HALF_DAY )
    {
        dwHour -= HOURS_HALF_DAY;
        pszHalfKey = s_szAfternoon;
    }
    LWString strHalf = *g_TextStringManager.GetText(pszHalfKey);
    m_pDate->SetTextFormatted(L"%0.2d-%0.2d-%0.2d %s %0.2d:%0.2d",
                              dwPackedTime & 0x3F, (dwPackedTime >> 6) & 0x0F, (dwPackedTime >> 10) & 0x1F,
                              strHalf.c_str(), dwHour, (dwPackedTime >> 20) & 0x3F);
    m_bLetterSet = 1;
}

// 0x711FC0
void CIFLetterSlot::SetSelected(bool bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szRowSelected : s_szRowNormal), 0, 0);
}
