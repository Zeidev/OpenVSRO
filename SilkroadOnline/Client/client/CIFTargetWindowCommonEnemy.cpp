#include "CIFTargetWindowCommonEnemy.h"
#include "CIFGauge.h"
#include "CGFontTexture.h"
#include "CICharactor.h"                        // GetClampedHealth, m_dwMaxHealth, m_pCharRecord
#include "CICNPC.h"                             // g_CICNPCRuntimeClass
#include "CICGuard.h"                           // g_CICGuardRuntimeClass
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "TypeID.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA59C (registered at 0xD6C090): "CIFTargetWindowCommonEnemy", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFTargetWindowCommonEnemyRuntimeClass("CIFTargetWindowCommonEnemy",
                                                           CIFTargetWindowCommonEnemy::CreateObject,
                                                           CIFTargetWindowCommonEnemy::DestroyObject,
                                                           &g_CIFWndRuntimeClass, sizeof(CIFTargetWindowCommonEnemy), 0);

namespace
{
    // The frame sizes: with the health gauge (monster / NPC) and without it (pets, a bionic NPC).
    const int FRAME_WIDTH           = 236;
    const int FRAME_HEIGHT          = 51;
    const int FRAME_HEIGHT_NO_GAUGE = 35;
    const int GAUGE_WIDTH           = 208;
    const int GAUGE_HEIGHT          = 4;
    const int NAME_WIDTH            = 177;
    const int NAME_WIDTH_NO_GAUGE   = 162;
    const int NAME_HEIGHT           = 12;

    // The health of pCharactor as a fill (no guard against a zero maximum).
    float HealthRatio(CICharactor* pCharactor)
    {
        return (float)((double)pCharactor->GetClampedHealth() / (double)pCharactor->m_dwMaxHealth);
    }
}

// 0x69A370
CIFTargetWindowCommonEnemy::CIFTargetWindowCommonEnemy()   // : CIFWnd() (0x654520)
{
}

// 0x69A3A0 (scalar deleting 0x69A530): ~CIFWnd (0x653720).
CIFTargetWindowCommonEnemy::~CIFTargetWindowCommonEnemy()
{
}

// 0x69A4C0
CIFTargetWindowCommonEnemy* CIFTargetWindowCommonEnemy::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTargetWindowCommonEnemy));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTargetWindowCommonEnemy();
}

// 0x69A350
void CIFTargetWindowCommonEnemy::DestroyObject(CIFTargetWindowCommonEnemy* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTargetWindowCommonEnemy();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69A390)
void* CIFTargetWindowCommonEnemy::GetClassMetadataAddress()
{
    return &g_CIFTargetWindowCommonEnemyRuntimeClass;
}

// slot 1 (0x69A4B0): the dword at record+0x0C (0xEEA5A8).
INT_PTR CIFTargetWindowCommonEnemy::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTargetWindowCommonEnemyRuntimeClass.pParent;
}

// slot 10 (0x69AAA0)
char CIFTargetWindowCommonEnemy::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\iftw_commonenemy.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pHealthGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HEALTH, true));
    m_pHealthGauge->m_fEaseSpeed = 0.1f;
    return 1;
}

// slot 12 (0x69A550)
void CIFTargetWindowCommonEnemy::UpdateChildrenAndOrder()
{
    if ( !IsVisible() )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwTargetId);
    if ( !pObject )
        return;
    CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
    if ( pObject->IsKindOf(&g_CICNPCRuntimeClass) )
    {
        m_pHealthGauge->m_fTarget = 1.0f;
        m_pHealthGauge->m_fCurrent = 1.0f;
        if ( !pObject->IsKindOf(&g_CICGuardRuntimeClass) )
            return;
    }
    else if ( STypeID(pCharactor->m_pCharRecord->wTypeBits).IsTypeId_1_2_3_Tier34() )
    {
        m_pHealthGauge->m_fTarget = 0.0f;
        m_pHealthGauge->m_fCurrent = 0.0f;
        return;
    }
    m_pHealthGauge->m_fTarget = HealthRatio(pCharactor);
    if ( !pCharactor->m_dwMaxHealth )
        m_pHealthGauge->m_fTarget = 0.0f;
}

// 0x69A6C0
void CIFTargetWindowCommonEnemy::SetTarget(DWORD dwTargetId)
{
    m_dwTargetId = dwTargetId;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pObject )
        return;
    CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
    m_pHealthGauge->m_fTarget = HealthRatio(pCharactor);
    m_pHealthGauge->m_fCurrent = m_pHealthGauge->m_fTarget;

    if ( !pObject->IsKindOf(&g_CICNPCRuntimeClass) )
    {
        const STypeID type(pCharactor->m_pCharRecord->wTypeBits);
        if ( !type.IsTypeId_1_2_3_Tier34() && !type.IsTypeId_1_2_3_5() )
        {
            // A monster.
            SetUVRect(0.530273f, 0.0f, 0.72168f, 0.0f, 0.72168f, 0.0996094f, 0.530273f, 0.0996094f);
            SetExtentAlias(FRAME_WIDTH, FRAME_HEIGHT);
            m_pHealthGauge->SetVisible(1);
            m_pHealthGauge->SetExtentAlias(GAUGE_WIDTH, GAUGE_HEIGHT);
            m_pName->SetExtentAlias(NAME_WIDTH, NAME_HEIGHT);
            return;
        }
        // A pet: no gauge.
        SetUVRect(0.492187f, 0.716796f, 0.722656f, 0.716796f, 0.722656f, 0.785156f, 0.492187f, 0.785156f);
    }
    else
    {
        // An NPC; a bionic 1 / 2 / 2 one has no gauge.
        SetUVRect(0.723633f, 0.220703f, 0.954102f, 0.220703f, 0.954102f, 0.320313f, 0.723633f, 0.320313f);
        SetExtentAlias(FRAME_WIDTH, FRAME_HEIGHT);
        m_pHealthGauge->SetVisible(1);
        m_pHealthGauge->SetExtentAlias(GAUGE_WIDTH, GAUGE_HEIGHT);
        m_pName->SetExtentAlias(NAME_WIDTH, NAME_HEIGHT);
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pObject->m_dwRefObjId);
        if ( !pRecord || !STypeID(pRecord->wTypeBits).IsTypeId_Flag1_1_2_2() )
            return;
        SetUVRect(0.7236f, 0.8847f, 0.9541f, 0.8847f, 0.9541f, 0.955f, 0.7236f, 0.955f);
    }
    SetExtentAlias(FRAME_WIDTH, FRAME_HEIGHT_NO_GAUGE);
    m_pHealthGauge->SetVisible(0);
    m_pName->SetExtentAlias(NAME_WIDTH_NO_GAUGE, NAME_HEIGHT);
}

// 0x69AA10
void CIFTargetWindowCommonEnemy::SetTargetName(const LWString& strName, DWORD dwColor)
{
    m_pName->FontTexture().SetAllColorSlots(dwColor);
    m_pName->SetText(strName.c_str());
}

// 0x69AA50
void CIFTargetWindowCommonEnemy::SetIconTexture(const LString& strIcon)
{
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetPrimaryTextureName(strIcon, 0, 0);
}
