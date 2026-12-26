#include "CIFTargetWindowPlayer.h"
#include "CIGIDObject.h"                        // GetGidObject, m_strName, m_pRefObj
#include "CCharacterDependentData.h"            // GetKindredIconPath
#include "Data/SObjectDefinition.h"             // byCountry
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA5DC (registered at 0xD6C0F0): "CIFTargetWindowPlayer", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFTargetWindowPlayerRuntimeClass("CIFTargetWindowPlayer", CIFTargetWindowPlayer::CreateObject,
                                                      CIFTargetWindowPlayer::DestroyObject, &g_CIFWndRuntimeClass,
                                                      sizeof(CIFTargetWindowPlayer), 0);

// 0x69AFD0
CIFTargetWindowPlayer::CIFTargetWindowPlayer()   // : CIFWnd() (0x654520)
{
}

// 0x69B000 (scalar deleting 0x69B0B0): ~CIFWnd (0x653720).
CIFTargetWindowPlayer::~CIFTargetWindowPlayer()
{
}

// 0x69B040
CIFTargetWindowPlayer* CIFTargetWindowPlayer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTargetWindowPlayer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTargetWindowPlayer();
}

// 0x69AFB0
void CIFTargetWindowPlayer::DestroyObject(CIFTargetWindowPlayer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTargetWindowPlayer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69AFF0)
void* CIFTargetWindowPlayer::GetClassMetadataAddress()
{
    return &g_CIFTargetWindowPlayerRuntimeClass;
}

// slot 1 (0x69B030): the dword at record+0x0C (0xEEA5E8).
INT_PTR CIFTargetWindowPlayer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTargetWindowPlayerRuntimeClass.pParent;
}

// slot 10 (0x69B180)
char CIFTargetWindowPlayer::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\iftw_player.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x69B0D0
void CIFTargetWindowPlayer::SetTarget(DWORD dwTargetId)
{
    m_dwTargetId = dwTargetId;
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget )
        return;
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(FormatToStaticWString(L"%s", pTarget->m_strName.c_str()));
    m_resource.FindValueByKey(CONTROL_KINDRED, true)->SetPrimaryTextureName(
        GetKindredIconPath(pTarget->m_pRefObj->byCountry, FALSE), 0, 0);
}
