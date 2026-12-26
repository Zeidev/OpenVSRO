#include "CIFCosInfoSlot.h"
#include "CGInterface.h"                        // g_pCGInterface: the COS window
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC0A8 (registered at 0xD71410): "CIFCosInfoSlot", sizeof 0x36C, base CIFWnd.
SGWndRuntimeClass g_CIFCosInfoSlotRuntimeClass("CIFCosInfoSlot", CIFCosInfoSlot::CreateObject,
                                               CIFCosInfoSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFCosInfoSlot), 0);

namespace
{
    const char* const    s_szLayout        = "resinfo\\ifcosinfoslot.txt";
    const char* const    s_szSectionCreate = "Create";
    const wchar_t* const s_szSkill         = L"UIIT_STT_SKILL";         // off_D9674C
    const wchar_t* const s_szInventory     = L"UIIT_STT_INVENTORY";     // off_D9676C
    const wchar_t* const s_szDay           = L"PARAM_DAY";              // off_DA2A60
    const wchar_t* const s_szHour          = L"PARAM_HOUR";             // off_D90028
    const wchar_t* const s_szMinute        = L"PARAM_MINUTE";           // off_D824E8
    const wchar_t* const s_szSecond        = L"PARAM_SECOND";           // off_D82514

    const int WND_COS            = 120;     // CIFCOS (0x799350)
    const int SECONDS_PER_DAY    = 86400;
    const int SECONDS_PER_HOUR   = 3600;
    const int SECONDS_PER_MINUTE = 60;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The days / hours / minutes / seconds of nSeconds.
    struct SDuration
    {
        int nDays;
        int nHours;
        int nMinutes;
        int nSeconds;

        explicit SDuration(int nTotal)
            : nDays(nTotal / SECONDS_PER_DAY)
            , nHours(nTotal % SECONDS_PER_DAY / SECONDS_PER_HOUR)
            , nMinutes(nTotal % SECONDS_PER_DAY % SECONDS_PER_HOUR / SECONDS_PER_MINUTE)
            , nSeconds(nTotal % SECONDS_PER_DAY % SECONDS_PER_HOUR % SECONDS_PER_MINUTE)
        {
        }
    };
}

// 0x7A5DB0
CIFCosInfoSlot::CIFCosInfoSlot()   // : CIFWnd() (0x654520)
{
}

// 0x7A5DE0 (scalar deleting 0x7A5ED0, CTextBoard thunk 0x7A5E40): ~CIFWnd (0x653720).
CIFCosInfoSlot::~CIFCosInfoSlot()
{
}

// 0x7A5E60
CIFCosInfoSlot* CIFCosInfoSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCosInfoSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCosInfoSlot();
}

// 0x7A5D90
void CIFCosInfoSlot::DestroyObject(CIFCosInfoSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCosInfoSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A5DD0)
void* CIFCosInfoSlot::GetClassMetadataAddress()
{
    return &g_CIFCosInfoSlotRuntimeClass;
}

// slot 1 (0x7A5E50): the dword at record+0x0C (0xEEC0B4).
INT_PTR CIFCosInfoSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCosInfoSlotRuntimeClass.pParent;
}

// slot 10 (0x7A66E0)
char CIFCosInfoSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    return 1;
}

// 0x7A5EF0
void CIFCosInfoSlot::SetStatusDuration(int nKind, int nSeconds)
{
    const SDuration time(nSeconds);
    CIFWnd* pLabel = m_resource.FindValueByKey(CONTROL_LABEL, true);
    if ( nKind == STATUS_SKILL_COOLDOWN )
    {
        pLabel->SetText(Text(s_szSkill));
    }
    else if ( nKind == STATUS_INVENTORY )
    {
        if ( !g_pCGInterface->m_windows.FindValueByKey(WND_COS, true) )
            return;
        pLabel->SetText(Text(s_szInventory));
    }
    else
    {
        return;
    }
    m_resource.FindValueByKey(CONTROL_LABEL, true)->SetVisible(1);

    CIFWnd* pTime = m_resource.FindValueByKey(CONTROL_TIME, true);
    if ( time.nDays != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s %d%s %d%s", time.nDays, Text(s_szDay), time.nHours,
                                             Text(s_szHour), time.nMinutes, Text(s_szMinute)));
    else if ( time.nHours != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s %d%s", time.nHours, Text(s_szHour), time.nMinutes,
                                             Text(s_szMinute)));
    else if ( time.nMinutes != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s", time.nMinutes, Text(s_szMinute)));
    else if ( time.nSeconds != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s", time.nSeconds, Text(s_szSecond)));
    m_resource.FindValueByKey(CONTROL_TIME, true)->SetVisible(1);
}

// 0x7A62B0
void CIFCosInfoSlot::UpdateRemainingDuration(int nKind, int nSeconds)
{
    const SDuration time(nSeconds);
    if ( nKind == STATUS_INVENTORY )
    {
        if ( !g_pCGInterface->m_windows.FindValueByKey(WND_COS, true) )
            return;
    }
    else if ( nKind != STATUS_SKILL_COOLDOWN )
    {
        return;
    }

    CIFWnd* pTime = m_resource.FindValueByKey(CONTROL_TIME, true);
    if ( time.nDays != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s %d%s %d%s", time.nDays, Text(s_szDay), time.nHours,
                                             Text(s_szHour), time.nMinutes, Text(s_szMinute)));
    else if ( time.nHours != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s %d%s", time.nHours, Text(s_szHour), time.nMinutes,
                                             Text(s_szMinute)));
    // (The original has this step only for the inventory row, kind 1.)
    else if ( time.nMinutes != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s", time.nMinutes, Text(s_szMinute)));
    else if ( time.nSeconds != 0 )
        pTime->SetText(FormatToStaticWString(L"%d%s", time.nSeconds, Text(s_szSecond)));
    m_resource.FindValueByKey(CONTROL_TIME, true)->SetVisible(1);
}
