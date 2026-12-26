#include "CIFTargetWindowJobPlayer.h"
#include "CIGIDObject.h"                        // GetGidObject, m_strName, m_pRefObj
#include "CICUser.h"                            // GetJobLevel; CICharactor::GetObjectKind
#include "CCharacterDependentData.h"            // GetKindredIconPath
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/SObjectDefinition.h"             // byCountry
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA5BC (registered at 0xD6C0C0): "CIFTargetWindowJobPlayer", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFTargetWindowJobPlayerRuntimeClass("CIFTargetWindowJobPlayer",
                                                         CIFTargetWindowJobPlayer::CreateObject,
                                                         CIFTargetWindowJobPlayer::DestroyObject,
                                                         &g_CIFWndRuntimeClass, sizeof(CIFTargetWindowJobPlayer), 0);

namespace
{
    // The job pictures and the job name keys (by the target's country: 0 the Chinese, 1 the European
    // name), per job kind 1 .. 3 (CICharactor::GetObjectKind).
    struct SJobInfo
    {
        const char*    pszIcon;
        const wchar_t* apszNameFormat[2];
    };
    const SJobInfo s_aJobs[3] =
    {
        { "interface\\targetwindow\\tw_job_merchant.ddj",
          { L"UIIT_STT_CLASS_MERCHANT_%d", L"UIIT_STT_CLASS_EU_MERCHANT_%d" } },
        { "interface\\targetwindow\\tw_job_thief.ddj",
          { L"UIIT_STT_CLASS_THIEF_%d",    L"UIIT_STT_CLASS_EU_THIEF_%d" } },
        { "interface\\targetwindow\\tw_job_hunter.ddj",
          { L"UIIT_STT_CLASS_HUNTER_%d",   L"UIIT_STT_CLASS_EU_HUNTER_%d" } },
    };
}

// 0x69AB40
CIFTargetWindowJobPlayer::CIFTargetWindowJobPlayer()   // : CIFWnd() (0x654520)
{
}

// 0x69AB70 (scalar deleting 0x69AC20): ~CIFWnd (0x653720).
CIFTargetWindowJobPlayer::~CIFTargetWindowJobPlayer()
{
}

// 0x69ABB0
CIFTargetWindowJobPlayer* CIFTargetWindowJobPlayer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTargetWindowJobPlayer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTargetWindowJobPlayer();
}

// 0x69AB20
void CIFTargetWindowJobPlayer::DestroyObject(CIFTargetWindowJobPlayer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTargetWindowJobPlayer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69AB60)
void* CIFTargetWindowJobPlayer::GetClassMetadataAddress()
{
    return &g_CIFTargetWindowJobPlayerRuntimeClass;
}

// slot 1 (0x69ABA0): the dword at record+0x0C (0xEEA5C8).
INT_PTR CIFTargetWindowJobPlayer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTargetWindowJobPlayerRuntimeClass.pParent;
}

// slot 10 (0x69AC40)
char CIFTargetWindowJobPlayer::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\iftw_jobplayer_trijob2.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x69AC90
void CIFTargetWindowJobPlayer::SetTarget(DWORD dwTargetId)
{
    m_dwTargetId = dwTargetId;
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget )
        return;
    CICUser* pUser = static_cast<CICUser*>(pTarget);
    const BYTE byCountry = pTarget->m_pRefObj->byCountry;

    m_resource.FindValueByKey(CONTROL_KINDRED, true)->SetPrimaryTextureName(GetKindredIconPath(byCountry, FALSE), 0, 0);
    wchar_t szName[256];
    swprintf_s(szName, 256, L"*%s", pTarget->m_strName.c_str());
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(szName);

    const BYTE byJobKind = pUser->GetObjectKind();
    if ( byJobKind < 1 || byJobKind > 3 )
        return;
    const SJobInfo& job = s_aJobs[byJobKind - 1];
    m_resource.FindValueByKey(CONTROL_JOB_ICON, true)->SetPrimaryTextureName(LString(job.pszIcon), 0, 0);
    wchar_t szNameKey[256] = L"";   // empty for a country other than 0 / 1
    if ( byCountry <= 1 )
        swprintf_s(szNameKey, 256, job.apszNameFormat[byCountry], pUser->GetJobLevel());
    m_resource.FindValueByKey(CONTROL_JOB_NAME, true)->SetText(g_TextStringManager.GetText(szNameKey)->c_str());
    m_resource.FindValueByKey(CONTROL_JOB_GRADE, true)->SetText(
        FormatToStaticWString(L"%d %s", pUser->GetJobLevel(), g_TextStringManager.GetText(L"UIIT_STT_GRADE")->c_str()));
}
