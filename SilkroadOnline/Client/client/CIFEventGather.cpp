#include "CIFEventGather.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFMainPopup.h"                       // GetInventory
#include "CIFInventory.h"
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord (wTypeBits, strCodeName)
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <string.h>                             // memcpy

// --- runtime-class record ---
// 0x00EEC8A8 (registered at 0xD73AF0): "CIFEventGather", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFEventGatherRuntimeClass("CIFEventGather", CIFEventGather::CreateObject,
                                               CIFEventGather::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFEventGather), 0);

namespace
{
    const char* const s_szLayout        = "resinfo\\ifeventfestival.txt";
    const char* const s_szEffectTexture = "icon\\item\\etc\\chanelring_event_effect.ddj";
    const char* const s_szCompleteSound = "prim\\snd\\ui\\eventcomplete.wav";

    // The eight letters in display order (icon control ids 1..8).
    const wchar_t* const s_aszLetterCodes[] =
    {
        L"ITEM_ETC_E060823_FESTIVAL_F", L"ITEM_ETC_E060823_FESTIVAL_E", L"ITEM_ETC_E060823_FESTIVAL_S",
        L"ITEM_ETC_E060823_FESTIVAL_T", L"ITEM_ETC_E060823_FESTIVAL_I", L"ITEM_ETC_E060823_FESTIVAL_V",
        L"ITEM_ETC_E060823_FESTIVAL_A", L"ITEM_ETC_E060823_FESTIVAL_L",
    };
    const int LETTER_COUNT = 8;

    const DWORD TIMER_EFFECT       = 1;     // the completion effect's frame timer
    const DWORD EFFECT_INTERVAL_MS = 150;
    const int   EFFECT_FRAME_COUNT = 2;     // the texture holds two frames side by side
    const float EFFECT_FRAME_WIDTH = 0.5f;  // texture u of one frame
    const float EFFECT_V_BOTTOM    = 0.71875f;

    // The event letter items: not bionic, TypeID1 3 (item), TypeID2 3 (etc), TypeID3 9 (event).
    const WORD  TYPE_BIONIC        = 0x0002;
    const WORD  TYPE_TID1_MASK     = 0x001C;
    const WORD  TYPE_TID1_ITEM     = 0x000C;  // 3 << 2
    const WORD  TYPE_TID2_MASK     = 0x0060;
    const WORD  TYPE_TID2_ETC      = 0x0060;  // 3 << 5
    const WORD  TYPE_TID3_MASK     = 0x0780;
    const WORD  TYPE_TID3_EVENT    = 0x0480;  // 9 << 7
}

// 0x7F99F0
CIFEventGather::CIFEventGather()   // : CIFWnd() (0x654520)
{
    m_bComplete      = 0;
    m_bEffectActive  = 0;
    m_pEffectTexture = NULL;
}

// 0x7F9530 (scalar deleting 0x7F9A70)
CIFEventGather::~CIFEventGather()
{
    ReleaseCachedTextureByName(LString(s_szEffectTexture));
    // m_items destroyed by the member; ~CIFWnd (0x653720) - implicit.
}

// 0x7F9E10
CIFEventGather* CIFEventGather::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEventGather));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEventGather();
}

// 0x7F8380
void CIFEventGather::DestroyObject(CIFEventGather* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEventGather();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F9640)
void* CIFEventGather::GetClassMetadataAddress()
{
    return &g_CIFEventGatherRuntimeClass;
}

// slot 1 (0x7F9660): the dword at record+0x0C (0xEEC8B4).
INT_PTR CIFEventGather::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEventGatherRuntimeClass.pParent;
}

// slot 5 (0x7F83A0)
void CIFEventGather::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_EFFECT )
    {
        ++m_nEffectFrame;
        m_nEffectFrame = m_nEffectFrame >= EFFECT_FRAME_COUNT ? 0 : m_nEffectFrame;
    }
}

// 0x7F83D0
void CIFEventGather::ResetCompletionEffect()
{
    m_bEffectActive = 0;
    m_nEffectFrame  = 0;
    KillTimer(TIMER_EFFECT);
}

// 0x7F8EE0
int CIFEventGather::FindItemIndex(CSOItem* pItem)
{
    if ( !pItem )
        return -1;
    const WORD wType = pItem->GetRefObjData()->wTypeBits;
    if ( (wType & TYPE_BIONIC) != 0 )
        return -1;
    if ( (wType & TYPE_TID1_MASK) != TYPE_TID1_ITEM )
        return -1;
    if ( (wType & TYPE_TID2_MASK) != TYPE_TID2_ETC )
        return -1;
    if ( (wType & TYPE_TID3_MASK) != TYPE_TID3_EVENT )
        return -1;

    for ( int nIndex = 0; nIndex < m_nItemCount; ++nIndex )
    {
        if ( m_items[nIndex].strCode == pItem->GetRefObjData()->strCodeName )
            return nIndex;
    }
    return -1;
}

// 0x7F8FB0
int CIFEventGather::FindItemIndexByCode(LWString strCode)
{
    for ( int nIndex = 0; nIndex < m_nItemCount; ++nIndex )
    {
        if ( m_items[nIndex].strCode == strCode )
            return nIndex;
    }
    return -1;
}

// 0x7F9110
void CIFEventGather::RefreshItemIcons()
{
    for ( int nIndex = 0; nIndex < m_nItemCount; ++nIndex )
        m_resource.FindValueByKey(nIndex + 1, true)->SetVisible(m_items[nIndex].nCount != 0);
}

// 0x7F9180
char CIFEventGather::CheckCollectionComplete()
{
    m_bComplete = 0;
    for ( int nIndex = 0; nIndex < m_nItemCount; ++nIndex )
    {
        if ( !m_items[nIndex].nCount )
            return 0;
    }
    m_bComplete = 1;
    return 1;
}

// 0x7F91E0
void CIFEventGather::AddItemCount(int nIndex, int nAdd)
{
    if ( nIndex < 0 )
        return;
    SEventGatherItem& item = m_items[nIndex];
    if ( item.nCount )
    {
        item.nCount += nAdd;
        return;
    }
    item.nCount += nAdd;
    if ( CheckCollectionComplete() )
        UpdateCompletionState();
    else if ( !m_bEffectActive )
        m_resource.FindValueByKey(nIndex + 1, true)->SetVisible(1);
}

// 0x7F92B0
void CIFEventGather::HideItemIcons(bool bResetCounts)
{
    for ( int nIndex = 0; nIndex < m_nItemCount; ++nIndex )
    {
        if ( bResetCounts )
            m_items[nIndex].nCount = 0;
        m_resource.FindValueByKey(nIndex + 1, true)->SetVisible(0);
    }
}

// 0x7F9670
void CIFEventGather::RefreshFromInventory()
{
    HideItemIcons(true);
    ResetCompletionEffect();
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    const int nSlots = pInventory->GetItemListSize();
    for ( int nSlot = 0; nSlot < nSlots; ++nSlot )
    {
        CSOItem* pItem = pInventory->GetItemAt(nSlot);
        if ( pItem && pItem->m_bValid )
            AddItemCount(FindItemIndex(pItem), (int)pItem->GetOverlapCount());
    }
}

// 0x7F9760
void CIFEventGather::StartCompletionEffect()
{
    HideItemIcons(false);
    m_bEffectActive = 1;
    m_nEffectFrame  = 1;
    AddTimer(TIMER_EFFECT, EFFECT_INTERVAL_MS);
    const LString strSound(s_szCompleteSound);
    g_pSoundBody->PlayOneShotSound(strSound, reinterpret_cast<const Vector3*>(&g_pLocalPlayer->m_vWorldPos), 1.0f);
}

// 0x7F9840
void CIFEventGather::RemoveItemCount(int nIndex, int nRemove)
{
    if ( nIndex < 0 )
        return;
    SEventGatherItem& item = m_items[nIndex];
    if ( item.nCount - nRemove < 0 )
    {
        RefreshFromInventory();
        return;
    }
    item.nCount -= nRemove;
    if ( item.nCount > 0 )
        return;
    if ( m_bEffectActive )
    {
        ResetCompletionEffect();
        RefreshItemIcons();
    }
    else
    {
        m_resource.FindValueByKey(nIndex + 1, true)->SetVisible(0);
    }
}

// 0x7F9900
void CIFEventGather::UpdateCompletionState()
{
    if ( m_bComplete )
    {
        if ( !m_bEffectActive )
        {
            StartCompletionEffect();
            HideItemIcons(false);
        }
    }
    else if ( m_bEffectActive )
    {
        ResetCompletionEffect();
        RefreshFromInventory();
    }
}

// 0x7F9E80
void CIFEventGather::RenderCompletionEffect()
{
    SIFVertex aQuad[4];
    memcpy(aQuad, m_aVertices, sizeof(aQuad));   // the window's fill quad
    if ( m_nEffectFrame < 0 )
        return;

    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, m_pEffectTexture);

    const float fLeft  = (float)m_nEffectFrame * EFFECT_FRAME_WIDTH;
    const float fRight = EFFECT_FRAME_WIDTH * (float)(m_nEffectFrame + 1);
    aQuad[0].u = fLeft;   aQuad[0].v = 0.0f;
    aQuad[1].u = fRight;  aQuad[1].v = 0.0f;
    aQuad[2].u = fRight;  aQuad[2].v = EFFECT_V_BOTTOM;
    aQuad[3].u = fLeft;   aQuad[3].v = EFFECT_V_BOTTOM;
    IFDraw::DrawQuadFan(aQuad);
}

// slot 13 (0x7FA070)
int CIFEventGather::DispatchEnabledPhases()
{
    const int nResult = CIFWnd::DispatchEnabledPhases();
    if ( m_bEffectActive )
        RenderCompletionEffect();
    return nResult;
}

// slot 10 (0x7FA120)
char CIFEventGather::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int nLetter = 0; nLetter < LETTER_COUNT; ++nLetter )
        m_items.push_back(SEventGatherItem(LWString(s_aszLetterCodes[nLetter])));
    m_nItemCount = LETTER_COUNT;

    m_pEffectTexture = AcquireCachedTextureByName(LString(s_szEffectTexture));

    for ( int nIndex = 0; nIndex < m_nItemCount; ++nIndex )
        m_resource.FindValueByKey(nIndex + 1, true)->SetVisible(0);
    return 1;
}
