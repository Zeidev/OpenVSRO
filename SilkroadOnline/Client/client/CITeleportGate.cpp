#include "CITeleportGate.h"
#include "CTextStringManager.h"                 // g_TextStringManager (0x00EEDE90): the UI text table
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <wchar.h>                              // wcslen
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // WideToLString
#include "CCObjAnimation.h"                     // the model
#include "CICPlayer.h"                          // g_pLocalPlayer (owner name test)
#include "Data/CTeleportBuilding.h"             // STeleportBuildingRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager, SItemRecord
#include "CCharacterDependentData.h"             // g_charDependentData (the local party)

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CITeleportGate (data of the class registration).
// 0x00EF1DAC (registered at 0xD768B0): "CITeleportGate", sizeof 0x364, base CIRuntimeStruct.
SGWndRuntimeClass g_CITeleportGateRuntimeClass("CITeleportGate", CITeleportGate::CreateObject, CITeleportGate::DestroyObject,
                                               &g_CIRuntimeStructRuntimeClass, sizeof(CITeleportGate), 0);
// The text table (unported).

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
// The text of a text-table key (free; receiver = the table).

namespace
{
    const float kEmptyBoundsExtent = 1.0e38f;   // flt_E1B85C / flt_E1B858 (+/-)

    // Tooltip text keys (off_DE4778 / off_DE473C and the inline literals of ReadSpawnData).
    const wchar_t s_szGateTitle[]       = L"UIIT_STT_GOD_TELTOPRT_GATE_1";
    const wchar_t s_szGateFooter[]      = L"UIIT_STT_GOD_TELTOPRT_GATE_2";
    const wchar_t s_szPartyMaster[]     = L"UIIT_STT_GOD_PARTY_MASTER";
    const wchar_t s_szLevelExtent[]     = L"UIIT_STT_GOD_LV_EXTENT";
    const wchar_t s_szItemClass[]       = L"UIIT_STT_GOD_CLASS";
    const wchar_t s_szItemClass1[]      = L"UIIT_STT_GOD_CLASS_1";
    const wchar_t s_szItemClass2[]      = L"UIIT_STT_GOD_CLASS_2";
    const wchar_t s_szItemClass3[]      = L"UIIT_STT_GOD_CLASS_3";
    const wchar_t s_szItemClass4[]      = L"UIIT_STT_GOD_CLASS_4";
    const wchar_t s_szLevelRangeFormat[] = L"%d - %d";    // aD_38

    const int kNameBufferChars  = 64;
    const int kLineBufferChars  = 256;
    const int kShortBufferChars = 32;
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x9EA6B0
CITeleportGate::CITeleportGate()
{
    m_pickBounds.min.x = kEmptyBoundsExtent;
    m_pickBounds.min.y = kEmptyBoundsExtent;
    m_pickBounds.min.z = kEmptyBoundsExtent;
    m_pickBounds.max.x = -kEmptyBoundsExtent;
    m_pickBounds.max.y = -kEmptyBoundsExtent;
    m_pickBounds.max.z = -kEmptyBoundsExtent;
    D3DXMatrixIdentity(&m_matWorld);
    // m_texts and m_entries start empty (member constructors).
}

// 0x9EA610; scalar deleting dtor 0x9EA7F0.
CITeleportGate::~CITeleportGate()
{
    // m_entries (element range 0x9E9E60), m_texts (0x9E9CF0), then ~CIRuntimeStruct (0x56DEC0).
}

// 0x9EA810
CITeleportGate* CITeleportGate::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CITeleportGate));
    if (!pBlock)
        return NULL;
    return new (pBlock) CITeleportGate();
}

// 0x9E9AD0
void CITeleportGate::DestroyObject(CITeleportGate* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CITeleportGate();
        MemCacheFree(pObject);
    }
}

// 0x9EA690 (slot 0)
void* CITeleportGate::GetClassMetadataAddress()
{
    return &g_CITeleportGateRuntimeClass;
}

// 0x9EA6A0 (slot 1)
INT_PTR CITeleportGate::GetClassMetadataValue()
{
    return (INT_PTR)g_CITeleportGateRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0x9E9EB0 (slot 25)
void CITeleportGate::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    CIRuntimeStruct::ReadSpawnData(pMsg);

    if (m_bHasOwner == 1)
    {
        if (m_byOwnerKind == OWNER_PARTY_MASTER)
        {
            // Only the local party's gate is set up.
            if (m_dwOwnerId != g_charDependentData.m_party.dwPartyId)
                return;
            const SPartyMember* pMaster = g_charDependentData.FindPartyPlayerById(g_charDependentData.m_party.dwLeaderId);
            wchar_t szLine[kNameBufferChars];
            swprintf_s(szLine, kNameBufferChars, g_TextStringManager.GetText(s_szPartyMaster)->c_str(),
                       pMaster->strName.c_str());
            m_texts.strPartyMaster.assign(szLine, wcslen(szLine));
        }
        else if (m_byOwnerKind == OWNER_NAMED)
        {
            // Only the local character's gate is set up.
            if (m_strOwnerName != WideToLString(g_pLocalPlayer->GetCharName()))
                return;
        }
    }

    if (m_dwRequiredItemId)
    {
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(m_dwRequiredItemId);
        if (pItem)
        {
            wchar_t szValue[kShortBufferChars];
            wchar_t szLine[kLineBufferChars];
            swprintf_s(szValue, kShortBufferChars, s_szLevelRangeFormat, pItem->adwParamType[2], pItem->adwParamType[3]);
            swprintf_s(szLine, kLineBufferChars, g_TextStringManager.GetText(s_szLevelExtent)->c_str(), szValue);
            m_texts.strLevelRange.assign(szLine, wcslen(szLine));

            const wchar_t* pszClassKey = NULL;
            switch (pItem->adwParamType[0])
            {
            case 1: pszClassKey = s_szItemClass1; break;
            case 2: pszClassKey = s_szItemClass2; break;
            case 3: pszClassKey = s_szItemClass3; break;
            case 4: pszClassKey = s_szItemClass4; break;
            default: break;   // another class has no class line
            }
            if (pszClassKey)
            {
                swprintf_s(szValue, kShortBufferChars, L"%s", g_TextStringManager.GetText(pszClassKey)->c_str());
                swprintf_s(szLine, kLineBufferChars, g_TextStringManager.GetText(s_szItemClass)->c_str(), szValue);
                m_texts.strItemClass.assign(szLine, wcslen(szLine));
            }
        }
    }

    // The pick box: the building's BC radius around the position, its BC height up and down.
    STeleportBuildingRecord* pBuilding = g_GlobalDataManager.GetTeleportBuildingRecord(m_dwRefObjId);
    m_fBCRadius = (float)(int)pBuilding->dwBCRadius;
    m_fBCHeight = (float)(int)pBuilding->dwBCHeight;
    m_pickBounds.min.x = -m_fBCRadius;
    m_pickBounds.min.y = -m_fBCHeight;
    m_pickBounds.min.z = -m_fBCRadius;
    m_pickBounds.max.x = m_fBCRadius;
    m_pickBounds.max.y = m_fBCHeight;
    m_pickBounds.max.z = m_fBCRadius;

    m_wRegionId = m_wSpawnRegionId;
    m_vLocalPos = m_vSpawnPos;

    if (!pBuilding->strModelFile.empty())
    {
        m_pAnimation = new CCObjAnimation();
        m_pAnimation->LoadAnimationByName(&pBuilding->strModelFile, 1);
        m_pAnimation->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);   // slot 3
    }
    UpdateWorldPosition(1);
    D3DXMatrixIdentity(&m_matWorld);
}

// 0x9E9B60 (slot 33)
float CITeleportGate::IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir)
{
    m_matWorld._41 = m_vWorldPos.x;
    m_matWorld._42 = m_vWorldPos.y;
    m_matWorld._43 = m_vWorldPos.z;
    return (float)RayDistanceToBounds(pOrigin, pDir, &m_pickBounds, &m_matWorld);
}

// --- tooltip -------------------------------------------------------------------------------------------

// 0x9EA880
void CITeleportGate::BuildTooltip(LVector<LWString>::Type* pLines)
{
    LWString strBlank;
    strBlank.clear();
    LWString strTitle(*g_TextStringManager.GetText(s_szGateTitle), 0, LWString::npos);
    LWString strFooter(*g_TextStringManager.GetText(s_szGateFooter), 0, LWString::npos);

    pLines->push_back(strTitle);
    pLines->push_back(strBlank);
    if (!m_texts.strPartyMaster.empty())
        pLines->push_back(m_texts.strPartyMaster);
    if (!m_texts.strUnknown1C.empty())
        pLines->push_back(m_texts.strUnknown1C);
    if (!m_texts.strLevelRange.empty())
        pLines->push_back(m_texts.strLevelRange);
    if (!m_texts.strItemClass.empty())
        pLines->push_back(m_texts.strItemClass);
    pLines->push_back(strBlank);
    pLines->push_back(strFooter);
}
