#include "CIFFortressBusiness.h"
#include "CGInterface.h"                        // g_pCGInterface (ToggleFortressBusinessWnd)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "WStringFormat.h"               // FormatWString (0x653A20)

// --- runtime-class record ---
// 0x00EEBAF8 (registered at 0xD70670): "CIFFortressBusiness", sizeof 0x8A8, base CIFMainFrame.
SGWndRuntimeClass g_CIFFortressBusinessRuntimeClass("CIFFortressBusiness",
                                                    CIFFortressBusiness::CreateObject,
                                                    CIFFortressBusiness::DestroyObject,
                                                    &g_CIFMainFrameRuntimeClass,
                                                    sizeof(CIFFortressBusiness), 0);

// 0xDB5E18: the CIFFortressBusiness message map (static data of the original).
BEGIN_MSGMAP(CIFFortressBusiness, CIFMainFrame)
END_MSGMAP()


namespace
{
    const char* const s_szLayout          = "resinfo\\iffortressbusiness.txt";
    const char* const s_szAppliedPicture  = "interface\\guild\\gil_application_on.ddj";
    const char* const s_szNoApplyPicture  = "interface\\guild\\gil_application_off.ddj";
    // The weekday names by SYSTEMTIME::wDayOfWeek (0 = Sunday).
    const wchar_t* const s_apszWeekdays[7] =
    {
        L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_SUN", L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_MON",
        L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_TUS", L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_WED",
        L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_THU", L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_FRI",
        L"UIIT_STT_FORT_MANAGER_WAR_SCHEDULE_SAT",
    };
}

// 0x7554B0
CIFFortressBusiness::CIFFortressBusiness()   // : CIFMainFrame() (0x816F20), m_info (0x565EC0)
{
}

// 0x755430 (scalar deleting 0x755490)
CIFFortressBusiness::~CIFFortressBusiness()
{
    // m_info (0x565C70) and ~CIFMainFrame (0x816F60) - implicit.
}

// 0x755520
CIFFortressBusiness* CIFFortressBusiness::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressBusiness));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressBusiness();
}

// 0x754CD0
void CIFFortressBusiness::DestroyObject(CIFFortressBusiness* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressBusiness();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x755460)
void* CIFFortressBusiness::GetClassMetadataAddress()
{
    return &g_CIFFortressBusinessRuntimeClass;
}

// slot 1 (0x755480): the dword at record+0x0C (0xEEBB04).
INT_PTR CIFFortressBusiness::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressBusinessRuntimeClass.pParent;
}

// slot 3 (0x754CF0)
void* CIFFortressBusiness::GetSharedDispatchMetadata()
{
    return &g_CIFFortressBusinessMessageMap;
}

// slot 10 (0x755190)
char CIFFortressBusiness::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// slot 43 (0x754D10)
char CIFFortressBusiness::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ToggleFortressBusinessWnd(0);
    return 1;
}

// 0x755590
void CIFFortressBusiness::OnBusinessInfoReceived(const SUIEventInfo* pInfo)
{
    m_info = *pInfo;   // operator= 0x644790
    RefreshBusinessInfo();
}

// 0x7551F0
void CIFFortressBusiness::RefreshBusinessInfo()
{
    LWString strTime = FormatScheduleTime(0);
    m_resource.FindValueByKey(CONTROL_SCHEDULE_1, true)->SetText(strTime.c_str());
    strTime = FormatScheduleTime(1);
    m_resource.FindValueByKey(CONTROL_SCHEDULE_2, true)->SetText(strTime.c_str());

    // Whether a guild applied for the war.
    const BYTE bApplied = m_info.byField7A;
    if ( bApplied != 0 && bApplied != 1 )
        return;
    m_resource.FindValueByKey(CONTROL_APPLY_TEXT, true)->SetText(
        g_TextStringManager.GetText(bApplied ? L"UIIT_STT_FORT_MANAGER_WAR_APPLYGUILD_EXIST"
                                             : L"UIIT_STT_FORT_MANAGER_WAR_APPLYGUILD_NONEXIST")->c_str());
    m_resource.FindValueByKey(CONTROL_APPLY_PICTURE, true)
        ->SetPrimaryTextureName(LString(bApplied ? s_szAppliedPicture : s_szNoApplyPicture), 0, 0);
}

// 0x754D30
LWString CIFFortressBusiness::FormatScheduleTime(BYTE bySchedule)
{
    LWString strResult(L"");
    LWString strWeekday(L"");
    // (The original leaves the time unset for a bySchedule above 1; it is zero here.)
    SYSTEMTIME st = { 0 };
    if ( bySchedule < SCHEDULE_COUNT )
        st = m_info.aSchedule[bySchedule];
    if ( st.wDayOfWeek < 7 )
    {
        LWString strFormatted;
        FormatWString(&strFormatted, g_TextStringManager.GetText(s_apszWeekdays[st.wDayOfWeek])->c_str());
        strWeekday = strFormatted;
    }
    LWString strFormatted;
    FormatWString(&strFormatted, g_TextStringManager.GetText(L"UIIT_STT_SCHEDULE_WEEKDAY")->c_str(), st.wMonth,
                  st.wDay, strWeekday.c_str(), st.wHour, st.wMinute);
    strResult = strFormatted;
    return strResult;
}
