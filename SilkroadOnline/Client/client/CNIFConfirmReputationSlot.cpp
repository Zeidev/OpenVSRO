#include "CNIFConfirmReputationSlot.h"
#include "CNIFStatic.h"
#include "CNIFBothSidesGauge.h"
#include "CNGFontTexture.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _itow_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE82B0: "CNIFConfirmReputationSlot", sizeof 0x360, base CNIFSlot (registered at 0xD66E10).
SGWndRuntimeClass g_CNIFConfirmReputationSlotRuntimeClass("CNIFConfirmReputationSlot",
                                                          CNIFConfirmReputationSlot::CreateObject,
                                                          CNIFConfirmReputationSlot::DestroyObject,
                                                          &g_CNIFSlotRuntimeClass,
                                                          sizeof(CNIFConfirmReputationSlot), 0);

// 0xD8E8E0: the CNIFConfirmReputationSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFConfirmReputationSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFConfirmReputationSlot::OnBindControls)   // 0x5908D0
END_MSGMAP()

namespace
{
    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }

    // "[ <text of pszKey> ]"
    LWString BracketTitle(const wchar_t* pszKey)
    {
        return LWString(L"[ ") + Text(pszKey) + L" ]";
    }

    // "<n>pt"
    LWString PointsText(int nValue)
    {
        wchar_t szNumber[20];
        _itow_s(nValue, szNumber, 20, 10);
        LWString strText(szNumber);
        strText.append(L"pt", 2);
        return strText;
    }

    const char kLeftGaugeTexture[]  = "interface\\ifcommon\\com_green_grad_gage.ddj";
    const char kRightGaugeTexture[] = "interface\\ifcommon\\com_orange_grad_gage.ddj";
}

// 0x590870
CNIFConfirmReputationSlot::CNIFConfirmReputationSlot()   // : CNIFSlot() (0x47F770)
{
    // The controls are bound by InitializeControls.
}

// 0x5908A0: ~CNIFSlot (0x47F7C0).
CNIFConfirmReputationSlot::~CNIFConfirmReputationSlot()
{
}

// 0x590920
CNIFConfirmReputationSlot* CNIFConfirmReputationSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFConfirmReputationSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFConfirmReputationSlot();
}

// 0x590840
void CNIFConfirmReputationSlot::DestroyObject(CNIFConfirmReputationSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFConfirmReputationSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x590890)
void* CNIFConfirmReputationSlot::GetClassMetadataAddress()
{
    return &g_CNIFConfirmReputationSlotRuntimeClass;
}

// slot 1 (0x590910): the dword at record+0x0C (0xEE82BC).
INT_PTR CNIFConfirmReputationSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFConfirmReputationSlotRuntimeClass.pParent;
}

// slot 3 (0x590860)
void* CNIFConfirmReputationSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFConfirmReputationSlotMessageMap;
}

// slot 10 (0x5908C0)
char CNIFConfirmReputationSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x5909B0
void CNIFConfirmReputationSlot::SetReputation(int nReputationA, int nReputationB)
{
    m_pValueA->SetText(PointsText(nReputationA).c_str());
    m_pValueB->SetText(PointsText(nReputationB).c_str());
    m_pGauge->SetValues(nReputationA, nReputationB);
}

// 0x590B30
LWString CNIFConfirmReputationSlot::BuildUnionText(BYTE byUnionKind)
{
    LWString strText(L"");
    switch ( byUnionKind )
    {
    case UNION_NONE:
        strText = Text(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_UNION_EMPTY");
        break;
    case UNION_MERCHANT_HUNTER:
        strText = Text(L"UIIT_PAG_COMPANY_MERCHANT") + L" / " + Text(L"UIIT_PAG_COMPANY_HENTER");
        break;
    case UNION_THIEF:
        strText = Text(L"UIIT_PAG_COMPANY_THIEF");
        break;
    case UNION_ALL:
        strText = Text(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_UNION_ALL");
        break;
    }
    return strText;
}

// 0x590C70
void CNIFConfirmReputationSlot::InitializeControls()
{
    CNIFStatic* pUnionTitle = static_cast<CNIFStatic*>(FindChildById(CONTROL_UNION_TITLE));
    pUnionTitle->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    pUnionTitle->SetText(BracketTitle(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_UNION").c_str());
    m_pUnion = static_cast<CNIFStatic*>(FindChildById(CONTROL_UNION));

    CNIFStatic* pTimeTitle = static_cast<CNIFStatic*>(FindChildById(CONTROL_TIME_TITLE));
    pTimeTitle->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    pTimeTitle->SetText(BracketTitle(L"UIIT_STT_EGYPT_SHRINE_ENTRANCE_TIME").c_str());
    m_pTime = static_cast<CNIFStatic*>(FindChildById(CONTROL_TIME));

    CNIFStatic* pPeriodTitle = static_cast<CNIFStatic*>(FindChildById(CONTROL_PERIOD_TITLE));
    pPeriodTitle->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    pPeriodTitle->SetText(BracketTitle(L"UIIT_STT_EGYPT_SHRINE_REPUTATION_PERIOD").c_str());
    m_pPeriod = static_cast<CNIFStatic*>(FindChildById(CONTROL_PERIOD));

    m_pGauge = static_cast<CNIFBothSidesGauge*>(FindChildById(CONTROL_GAUGE));
    m_pGauge->SetLeftTexture(LString(kLeftGaugeTexture));
    m_pGauge->SetRightTexture(LString(kRightGaugeTexture));
    m_pGauge->SetRatioLimits(GAUGE_MIN_FILL_PERCENT, GAUGE_MIN_FILL_PERCENT);
    m_pValueA = static_cast<CNIFStatic*>(FindChildById(CONTROL_VALUE_A));
    m_pValueB = static_cast<CNIFStatic*>(FindChildById(CONTROL_VALUE_B));
}

// 0x591010
void CNIFConfirmReputationSlot::SetShrineSchedule(BYTE byUnionKind, const BYTE* pbyEntranceTime,
                                                  const BYTE* pbyPeriodStart)
{
    m_pUnion->SetText(BuildUnionText(byUnionKind).c_str());

    const wchar_t* pszFormat = Text(L"UIIT_STT_SCHEDULE").c_str();
    wchar_t szEntrance[128];
    swprintf_s(szEntrance, 128, pszFormat, pbyEntranceTime[0], pbyEntranceTime[1], pbyEntranceTime[2],
               pbyEntranceTime[3]);
    m_pTime->SetText(szEntrance);

    wchar_t szPeriodStart[128];
    swprintf_s(szPeriodStart, 128, Text(L"UIIT_STT_SCHEDULE").c_str(), pbyPeriodStart[0], pbyPeriodStart[1],
               pbyPeriodStart[2], pbyPeriodStart[3]);
    LWString strPeriod(szPeriodStart);
    strPeriod.append(L" ~ ", 3);
    strPeriod.append(szEntrance);
    m_pPeriod->SetText(strPeriod.c_str());
}

// 0x5908D0
int CNIFConfirmReputationSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
