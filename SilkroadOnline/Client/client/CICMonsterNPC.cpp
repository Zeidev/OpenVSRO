#include "CICMonsterNPC.h"
#include "CIFQuickStateHalfWnd.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "Data/CCharacterData.h"                // CCharacterData / SCharacterRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "CGWnd.h"                              // the quick-state window
#include "CIFWnd.h"                             // the quick-state windows are CIFWnd-derived
#include "CGInterface.h"

// The client links every object of the list in its constructor (auto-link flag 1, as the other entity lists).
template <> BOOL CClassLink<CICMonsterNPC>::ms_bAutoLink = TRUE;

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// The runtime-class record and class id of CICMonsterNPC (data of the class registration).
// 0x00EE77AC (registered at 0xD65670): "CICMonsterNPC", sizeof 0x7CC, base CICMonster.
SGWndRuntimeClass g_CICMonsterNPCRuntimeClass("CICMonsterNPC", CICMonsterNPC::CreateObject, CICMonsterNPC::DestroyObject,
                                              &g_CICMonsterRuntimeClass, sizeof(CICMonsterNPC), 0);

// The game interface singleton.

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------

namespace
{
    const char   s_szPandoraCodeName[] = "MOB_EVENT_PANDORA";
    const BYTE   kCustomFlagMonster    = 5;      // the custom flag CICMonster's ctor sets
    const float  kStatusBarRaise       = 25.0f;  // dbl_E1B8A0
    const D3DRENDERSTATETYPE    kRenderStateFog       = D3DRS_FOGENABLE;
    const D3DRENDERSTATETYPE    kRenderStateBlend     = D3DRS_ALPHABLENDENABLE;

}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x534B20
CICMonsterNPC::CICMonsterNPC()
{
    // m_monsterNpcLink: CClassLink<CICMonsterNPC> ctor 0x5349D0.
    m_byNpcFlags = 0;
}

// 0x534B80; scalar deleting dtor 0x534C50.
CICMonsterNPC::~CICMonsterNPC()
{
    // m_monsterNpcLink unlinks itself (0x534920), then ~CICMonster (0x9D32F0).
}

// 0x534BE0
CICMonsterNPC* CICMonsterNPC::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICMonsterNPC));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICMonsterNPC();
}

// 0x534710
void CICMonsterNPC::DestroyObject(CICMonsterNPC* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICMonsterNPC();
        MemCacheFree(pObject);
    }
}

// 0x534B60 (slot 0)
void* CICMonsterNPC::GetClassMetadataAddress()
{
    return &g_CICMonsterNPCRuntimeClass;
}

// 0x534B70 (slot 1)
INT_PTR CICMonsterNPC::GetClassMetadataValue()
{
    return (INT_PTR)g_CICMonsterNPCRuntimeClass.pParent;
}

// --- members -----------------------------------------------------------------------------------------

// 0x534750
bool CICMonsterNPC::IsTargetable()
{
    return (m_byNpcFlags & NPC_NOT_TARGETABLE) == 0;
}

// 0x534740 (slot 55)
bool CICMonsterNPC::IsSelectableForLocalJob()
{
    return (m_byNpcFlags & NPC_NOT_SELECTABLE) == 0;
}

// 0x535390 (slot 25)
void CICMonsterNPC::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    CICMonster::ReadSpawnData(pMsg);

    LString strCodeName(s_szPandoraCodeName);
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByNarrowName(strCodeName);
    if (!pData)
        return;
    m_dwRefObjId = pData->GetRecord()->dwID;
    if (!m_dwRefObjId)
        return;

    m_byNpcFlags = NPC_PANDORA;
    SetMaxHealth(pData->GetRecord()->dwExt1C8);         // slot 39
    LSet<BYTE>::Type::iterator it = m_customFlags.find(kCustomFlagMonster);
    if (it != m_customFlags.end())
        m_customFlags.erase(it);
}

// 0x534F80 (slot 38)
void CICMonsterNPC::DrawStatusBars()
{
    if (!(m_byNpcFlags & NPC_SHOW_HEALTH))
        return;
    CGWnd* pWnd = g_pCGInterface->m_pQuickStateHalfWnd;
    if (!pWnd)
        return;

    m_vLabelPos.y = m_vLabelPos.y - kStatusBarRaise;
    int nWidth = pWnd->m_nExtentX;   // CGWnd::GetSize 0xB8F480
    static_cast<CIFWnd*>(pWnd)->SetGeometryDepthRecursively(m_vLabelPos.z);
    DWORD dwMax = m_dwMaxHealth;
    if (!dwMax || !GetClampedHealth())
        return;
    DWORD dwHealth = GetClampedHealth() < dwMax ? GetClampedHealth() : dwMax;
    static_cast<CIFQuickStateHalfWnd*>(pWnd)->SetFill((float)((double)dwHealth / (double)dwMax));

    // Draw without fog, centred over the label position.
    DWORD dwFog = 0;
    g_RStateMgr.GetRenderState(kRenderStateFog, &dwFog);
    if (dwFog)
        g_RStateMgr.SetRenderState(kRenderStateFog, 0);
    g_RStateMgr.SetRenderState(kRenderStateBlend, 0);
    int nY = (int)m_vLabelPos.y;
    int nX = (int)m_vLabelPos.x - nWidth / 2;
    pWnd->RedrawAtReferenceOffset(nX, nY);
    if (dwFog)
        g_RStateMgr.SetRenderState(kRenderStateFog, 1);
}
