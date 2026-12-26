#include "CICGuard.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // MultiToLWString
#include "Data/CCharacterData.h"                // SCharacterRecord (m_pCharRecord)
#include "SGuildRecord.h"
#include "CGuildManager.h"
#include "CCharacterDependentData.h"

// The runtime-class record and class id of CICGuard (data of the class registration).
// 0x00EEF710 (registered at 0xD76430): "CICGuard", sizeof 0x7C4, base CICNPC.
SGWndRuntimeClass g_CICGuardRuntimeClass("CICGuard", CICGuard::CreateObject, CICGuard::DestroyObject,
                                         &g_CICNPCRuntimeClass, sizeof(CICGuard), 0);

extern BYTE  g_bHideSiegeAllies;         // 0x00EEF5F6  no guards of relation 201 / 203 are drawn
extern BYTE  g_bHideSiegeEnemies;        // 0x00EEF5F7  no guards of relation 202 / 204 are drawn

namespace
{
    // Guild relations of CCharacterDependentData::GetGuildRelationshipCode.
    enum
    {
        RELATION_201 = 201,
        RELATION_202 = 202,
        RELATION_203 = 203,
        RELATION_204 = 204,
    };

    const int    kUnscaledPercent  = 100;
    const double kPercent          = 100.0;
    const double kGuildLabelRaise  = 20.0;    // dbl_E1B830: the guild line sits 20 px above the name
    const int    kLabelAlpha       = 255;
    const int    kLabelBufferChars = 64;

    // The record type of a guard: bionic, TypeID 1/2/4 (the inlined STypeID::IsTidItemEquip4).
    bool IsGuardRecord(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2
            && pRecord->GetTID3() == 4;
    }
}

// 0x9C6F40
CICGuard::CICGuard()
{
    m_dwGuildId = 0;
    m_pGuild = NULL;
}

// 0x9C6FA0; scalar deleting dtor 0x9C70C0.
CICGuard::~CICGuard()
{
    if (m_pGuild)
        g_guildManager.ReleaseGuild(m_pGuild);
    // m_strGuildName, then ~CICNPC (0x9D4460).
}

// 0x9C7050
CICGuard* CICGuard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICGuard));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICGuard();
}

// 0x9C6E80
void CICGuard::DestroyObject(CICGuard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICGuard();
        MemCacheFree(pObject);
    }
}

// 0x9C6F80 (slot 0)
void* CICGuard::GetClassMetadataAddress()
{
    return &g_CICGuardRuntimeClass;
}

// 0x9C6F90 (slot 1)
INT_PTR CICGuard::GetClassMetadataValue()
{
    return (INT_PTR)g_CICGuardRuntimeClass.pParent;
}

// 0x9C6EB0
bool CICGuard::ShouldDisplay()
{
    if (!m_dwGuildId)
        return true;
    int nRelation = g_charDependentData.GetGuildRelationshipCode(m_dwGuildId);
    if (g_bHideSiegeAllies && (nRelation == RELATION_201 || nRelation == RELATION_203))
        return false;
    if (g_bHideSiegeEnemies && (nRelation == RELATION_202 || nRelation == RELATION_204))
        return false;
    return true;
}

// 0x9C6F00 (slot 10)
void CICGuard::Render()
{
    if (ShouldDisplay())
        CICharactor::Render();
}

// 0x9C7260 (slot 15)
void CICGuard::OnTransformChanged(int nKind, INT_PTR /*nParam*/)
{
    if (nKind != TRANSFORM_STATUS)
        return;

    m_vLabelPos.y = (float)(m_vLabelPos.y - kGuildLabelRaise);
    if (!IsGuardRecord(m_pCharRecord) || m_strGuildName.empty() || !m_dwGuildId || !m_pGuild)
        return;

    wchar_t szLabel[kLabelBufferChars];
    swprintf_s(szLabel, kLabelBufferChars, L"[%s]", m_pGuild->strName.c_str());
    LWString strLabel(szLabel);
    m_pGuild->pNameLabel->SetTextWithDefaultFont(&strLabel);
    m_pGuild->pNameLabel->RenderBackground(&m_vLabelPos, kLabelAlpha);
}

// 0x9C6F20 (slot 20)
bool CICGuard::IsVisible()
{
    if (!ShouldDisplay())
        return false;
    return CICharactor::IsVisible();
}

// 0x9C70E0 (slot 25)
void CICGuard::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    LoadReferenceData(pMsg);                    // slot 22
    ReadSpawnPosition(pMsg);                    // slot 23
    ReadCustomData(pMsg);                       // slot 34

    pMsg->ReadBytes(&m_dwGuildId, sizeof(m_dwGuildId));
    LString strNarrow;
    *pMsg >> strNarrow;     // 0x4F7A70
    m_strGuildName = MultiToLWString(strNarrow);
    // The previous record (a second spawn of the same object) is not released.
    m_pGuild = g_guildManager.AcquireGuild(&m_strGuildName, m_dwGuildId);

    LoadReferenceModel(1);                      // slot 24
    float fScale = 1.0f;
    int nScalePercent = (int)m_pCharRecord->dwScale;
    if (nScalePercent != kUnscaledPercent)
        fScale = (float)(nScalePercent / kPercent);
    SetScale(fScale);
    UpdateModelHeight();                        // slot 28
    ApplySpawnPosition();                       // slot 27
    UpdateNameColor();
}
