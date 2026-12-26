#include "client/CIGIDObject.h"               // GetGidObject (winsock2.h before windows.h)
#include "CIFPetMiniInfo.h"
#include "CIFSelectableArea.h"
#include "CIFGauge.h"
#include "CIFPlayerMiniInfo.h"                  // the blink clock (m_dwBlinkTime)
#include "CGInterface.h"                        // g_pCGInterface
#include "CICharactor.h"                        // g_CICharactorRuntimeClass, CollectAttachedEffectInfos
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCOSDataMgr.h"
#include "SCOSInfo.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EEC228 (registered at 0xD71CE0): "CIFPetMiniInfo", sizeof 0x3A4, base CIFStatic.
SGWndRuntimeClass g_CIFPetMiniInfoRuntimeClass("CIFPetMiniInfo", CIFPetMiniInfo::CreateObject,
                                               CIFPetMiniInfo::DestroyObject, &g_CIFStaticRuntimeClass,
                                               sizeof(CIFPetMiniInfo), 0);

namespace
{
    const char* const s_szPetMiniInfoLayout = "resinfo\\ifpetminiinfo.txt";
    const char* const s_szPetFacePicture    = "interface\\playerminiinfo\\pmi_pet_face.ddj";

    const wchar_t* const s_szDefaultTitle = L"UIIT_STT_COSNEWUI_TITLE";   // 0xDA4744
    const wchar_t* const s_szLevelFormat  = L"UIIT_STT_LV_LEVEL";         // 0xD8C838

    const int   WND_PLAYER_MINI_INFO = 11;      // CGInterface child: CIFPlayerMiniInfo
    const BYTE  COS_TYPE_GROWTH_PET  = 3;       // SCOSInfo::byType with a hunger value
    const double HUNGER_FULL         = 10000.0;
    const float WARNING_RATIO        = 0.3f;    // flt_D82F00
    const DWORD BUFF_REFRESH_TIME    = 1000;

    const int   BUFF_ROWS            = 1;
    const int   BUFF_COLUMNS         = 7;
    const int   BUFF_CELL            = 17;
    const int   BUFF_ICON            = 14;
}

// 0x7B4190
CIFPetMiniInfo::CIFPetMiniInfo()   // : CIFStatic() (0x64D5F0)
{
    m_dwCosId      = 0;
    m_pName        = NULL;
    m_pLevel       = NULL;
    m_pHPGauge     = NULL;
    m_pHungerGauge = NULL;
    m_pBuffViewer  = NULL;
    m_bHPWarning   = 0;
    m_pHPWarning   = NULL;
    // m_pPortrait is set by OnCreate.
}

// 0x7B43D0 (scalar deleting 0x7B4630)
CIFPetMiniInfo::~CIFPetMiniInfo()
{
    ReleaseCachedTextureByName(LString(s_szPetFacePicture));
    // ~CIFStatic (0x64D690) - implicit.
}

// 0x7B4360
CIFPetMiniInfo* CIFPetMiniInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPetMiniInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPetMiniInfo();
}

// 0x7B4170
void CIFPetMiniInfo::DestroyObject(CIFPetMiniInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPetMiniInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B41E0)
void* CIFPetMiniInfo::GetClassMetadataAddress()
{
    return &g_CIFPetMiniInfoRuntimeClass;
}

// slot 1 (0x7B4350): the dword at record+0x0C (0xEEC234).
INT_PTR CIFPetMiniInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPetMiniInfoRuntimeClass.pParent;
}

// slot 10 (0x7B4490)
char CIFPetMiniInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szPetMiniInfoLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName        = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pLevel       = m_resource.FindValueByKey(CONTROL_LEVEL, true);
    m_pHPGauge     = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP_GAUGE, true));
    m_pHungerGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HUNGER_GAUGE, true));
    m_pBuffViewer  = static_cast<CIFBuffViewer*>(m_resource.FindValueByKey(CONTROL_BUFFS, true));
    m_pPortrait    = static_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_PORTRAIT, true));
    m_pPortrait->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szPetFacePicture));

    m_pHungerGauge->m_fTarget  = 0.0f;
    m_pHungerGauge->m_fCurrent = 0.0f;
    m_pHPGauge->m_fTarget      = 0.0f;
    m_pHPGauge->m_fCurrent     = 0.0f;
    m_pHPWarning = m_resource.FindValueByKey(CONTROL_HP_WARNING, true);
    return 1;
}

// slot 12 (0x7B41F0)
void CIFPetMiniInfo::UpdateChildrenAndOrder()
{
    if ( g_pLocalPlayer && m_dwCosId )
    {
        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwCosId);
        if ( pCos )
        {
            if ( pCos->byType == COS_TYPE_GROWTH_PET )
                m_pHungerGauge->m_fTarget = (float)(pCos->wHunger / HUNGER_FULL);
            CCharacterData* pData = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
            // record +0x1C8: the maximum HP.
            if ( pData && pData->GetRecord()->dwExt1C8 )
                m_pHPGauge->m_fTarget = (float)((double)pCos->dwField08 / (double)(int)pData->GetRecord()->dwExt1C8);
        }
    }

    CIFPlayerMiniInfo* pMiniInfo = static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO));
    if ( !pMiniInfo )
        return;
    // The warning blinks (in step with the player mini info) below 30 % HP, not at 0.
    if ( m_pHPGauge->m_fTarget > WARNING_RATIO || m_pHPGauge->m_fTarget == 0.0f )
    {
        m_bHPWarning = 0;
        m_pHPWarning->StopAnimationTimers();
    }
    else
    {
        if ( !m_bHPWarning )
            m_bHPWarning = 1;
        m_pHPWarning->SeekAnimationTime(pMiniInfo->m_dwBlinkTime);
    }
}

// slot 5 (0x7B4650)
void CIFPetMiniInfo::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_BUFFS )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwCosId);
    if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
    {
        CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
        CIFBuffViewer::EffectVector vecEffects;
        pCharacter->CollectAttachedEffectInfos(&vecEffects);
        m_pBuffViewer->SynchronizeBuffs(&vecEffects, pCharacter->m_dwAbnormalMask, NULL);
        m_pBuffViewer->RefreshCOSBuffDurations(m_dwCosId);
    }
    else
    {
        m_pBuffViewer->ClearBuffViewerEntries();
    }
}

// 0x7B4730
void CIFPetMiniInfo::UpdateStatusEffects(CIFBuffViewer::EffectVector* pEffects, DWORD dwStateMask)
{
    m_pBuffViewer->ClearBuffViewerEntries();
    m_pBuffViewer->SetRowLimits(BUFF_ROWS, BUFF_ROWS);
    m_pBuffViewer->SetColumnCount(BUFF_COLUMNS);
    m_pBuffViewer->SetSlotSpacing(BUFF_CELL, BUFF_CELL);
    m_pBuffViewer->SetSlotSize(BUFF_ICON, BUFF_ICON);
    for ( CIFBuffViewer::EffectVector::iterator it = pEffects->begin(); it != pEffects->end(); ++it )
        m_pBuffViewer->AddSkillBuff(&*it, 0);
    for ( DWORD dwBit = 1; dwBit != 0; dwBit <<= 1 )
    {
        if ( dwStateMask & dwBit )
            m_pBuffViewer->AddAbnormalState(dwBit, 0, NULL);
    }
    m_pBuffViewer->ArrangeBuffSlots();
}

// 0x7B4800
void CIFPetMiniInfo::BindPet(DWORD dwCosId)
{
    m_dwCosId = dwCosId;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( !pCos )
        return;

    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
    if ( pData )
        m_pPortrait->SetPrimaryTextureName(pData->GetRecord()->strAssocFileIcon, 0, 0);

    if ( !pCos->strName.empty() )
        m_pName->SetText(pCos->strName.c_str());
    else
        m_pName->SetText(g_TextStringManager.GetText(s_szDefaultTitle)->c_str());
    m_pLevel->SetText(FormatToStaticWString(g_TextStringManager.GetText(s_szLevelFormat)->c_str(), pCos->byField12));

    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwCosId);
    if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
    {
        CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
        CIFBuffViewer::EffectVector vecEffects;
        pCharacter->CollectAttachedEffectInfos(&vecEffects);
        UpdateStatusEffects(&vecEffects, pCharacter->m_dwAbnormalMask);
        AddTimer(TIMER_BUFFS, BUFF_REFRESH_TIME);
    }
}
