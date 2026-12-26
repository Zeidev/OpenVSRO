#include "CIFSlotWithHelpForPackage.h"
#include "CIFMainPopup.h"
#include "CIFSlotWithHelp.h"
#include "CIFHelperBubbleWindow.h"
#include "CIFTextBox.h"
#include "CIFStoreForPackage.h"
#include "CIFInventory.h"                        // the inventory's purchase package
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCOSDataMgr.h"                        // IsCurrentCosType
#include "CSOPackageItem.h"
#include "CSOItem.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData / GetCharacterData
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, CalculateAtlasCoordinates
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // rand

// --- runtime-class record ---
// 0x00EEA518 (registered at 0xD6BE10): "CIFSlotWithHelpForPackage", sizeof 0x3AC, base CIFWnd.
SGWndRuntimeClass g_CIFSlotWithHelpForPackageRuntimeClass("CIFSlotWithHelpForPackage",
                                                          CIFSlotWithHelpForPackage::CreateObject,
                                                          CIFSlotWithHelpForPackage::DestroyObject,
                                                          &g_CIFWndRuntimeClass,
                                                          sizeof(CIFSlotWithHelpForPackage), 0);

// --- unported callees ---
class CIFMainPopup;

namespace
{
    const char* const s_szNewBadge   = "interface\\mall\\mall_new.ddj";
    const char* const s_szHotBadge   = "interface\\mall\\mall_hot.ddj";
    const char* const s_szRareEdge   = "icon\\item\\etc\\icon_edge_rare.ddj";
    const char* const s_szDefaultIcon = "icon\\icon_default.ddj";

    const DWORD TIMER_INTERVAL_MS   = 40;
    const int   BADGE_FRAMES        = 10;    // the badge frame runs 0..9; frames 5..9 show the second picture
    const int   SPARKLE_FRAMES      = 32;
    const int   STORE_SLOTS_PER_PAGE = 30;
    const int   STORE_PAGES_PER_TAB  = 8;

    // The interface window and areas of the Ctrl + click purchase.
    const int   WND_SPECIALTY_STORE = 15;    // CIFStoreForPackage (0x7994A0 / 0x7994B0)
    const int   AREA_STORE          = 15;
    const int   AREA_INVENTORY      = 70;
    const int   AREA_COS            = 122;
    const BYTE  COS_TYPE_TRADE      = 1;

    // The colours of the tooltip lines.
    const DWORD COLOR_WHITE       = 0xFFFFFFFF;
    const DWORD COLOR_HEADER      = 0xFFECDB9C;
    const DWORD COLOR_RARE        = 0xFFFFD953;
    const DWORD COLOR_FOREIGN     = 0xFFFF4A4A;

    // The text of a text key, as a C string.
    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    // The scrap's item record.
    SItemRecord* ScrapItem(const SRefScrapOfPackageItemData* pScrap)
    {
        return g_GlobalDataManager.GetItemData(pScrap->nScrapItemID);
    }

    // The first item of a package.
    CSOItem* FirstItem(CSOPackageItem* pPackage)
    {
        return pPackage->GetItems()->front();
    }
}

// 0x68C260: no package, no badges, the interaction on; the mouse is not consumed.
CIFSlotWithHelpForPackage::CIFSlotWithHelpForPackage()   // : CIFWnd() (0x654520)
    : m_nItemId(0),
      m_nSlotMode(0),
      m_nParentWindowKind(0),
      m_pPackage(NULL),
      m_byBadgeKind(0),
      m_pNewTexture(NULL),
      m_pHotTexture(NULL),
      m_pRareTexture(NULL),
      m_nNewBadgeFrame(-1),
      m_nHotBadgeFrame(-1),
      m_nSparkleFrame(0),
      m_bShowNewBadge(0),
      m_bShowHotBadge(0),
      m_bInteractionEnabled(1),
      m_pItemSlot(NULL)
{
    // m_nItemId / m_nSlotMode / m_nParentWindowKind and the pictures are left to the owner and
    // OnCreate in the original.
    SetFlag64(1);
    m_bConsumeMouse = 0;
}

// 0x68BFB0 (scalar deleting 0x68C360, CTextBoard thunk 0x68C180): the three badge pictures go back to
// the cache, the scraps are forgotten, then ~CIFWnd (0x653720).
CIFSlotWithHelpForPackage::~CIFSlotWithHelpForPackage()
{
    ReleaseCachedTextureByName(LString(s_szNewBadge));
    ReleaseCachedTextureByName(LString(s_szHotBadge));
    ReleaseCachedTextureByName(LString(s_szRareEdge));
    m_mapScraps.clear();
    m_pPackage = NULL;
}

// 0x68C380
CIFSlotWithHelpForPackage* CIFSlotWithHelpForPackage::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSlotWithHelpForPackage));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSlotWithHelpForPackage();
}

// 0x687E70
void CIFSlotWithHelpForPackage::DestroyObject(CIFSlotWithHelpForPackage* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSlotWithHelpForPackage();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x68C170)
void* CIFSlotWithHelpForPackage::GetClassMetadataAddress()
{
    return &g_CIFSlotWithHelpForPackageRuntimeClass;
}

// slot 1 (0x68C190): the dword at record+0x0C (0xEEA524).
INT_PTR CIFSlotWithHelpForPackage::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSlotWithHelpForPackageRuntimeClass.pParent;
}

// slot 5 (0x687FF0)
void CIFSlotWithHelpForPackage::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_NEW_BADGE:
        if ( ++m_nNewBadgeFrame >= BADGE_FRAMES )
            m_nNewBadgeFrame = 0;
        break;
    case TIMER_HOT_BADGE:
        if ( ++m_nHotBadgeFrame >= BADGE_FRAMES )
            m_nHotBadgeFrame = 0;
        break;
    case TIMER_SPARKLE:
        if ( --m_nSparkleFrame <= 0 )
            m_nSparkleFrame = SPARKLE_FRAMES;
        break;
    }
}

// slot 10 (0x6887D0)
char CIFSlotWithHelpForPackage::OnCreate(int /*nParam*/)
{
    const int anHitAdjust[4] = { -2, -2, 2, 2 };
    SetHitAdjust(anHitAdjust);
    m_pNewTexture  = AcquireCachedTextureByName(LString(s_szNewBadge));
    m_pHotTexture  = AcquireCachedTextureByName(LString(s_szHotBadge));
    m_pRareTexture = AcquireCachedTextureByName(LString(s_szRareEdge));
    m_nNewBadgeFrame = -1;
    m_nHotBadgeFrame = -1;
    m_nSparkleFrame = 0;
    return 1;
}

// slot 13 (0x68BEB0)
int CIFSlotWithHelpForPackage::DispatchEnabledPhases()
{
    int nResult = CIFWnd::DispatchEnabledPhases();
    if ( CGWnd::GetHoverWindow() )
        RenderItemBadges();
    RenderRarityAnimation();
    return nResult;
}

// slot 19 (0x68A900)
void CIFSlotWithHelpForPackage::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message == 0x4009 )   // hover enter
    {
        if ( !m_pPackage )
            return;                  // (CIFWnd's handling is skipped)
        if ( m_pPackage->HasSeveralItems() && !HasNoIcon() && m_bInteractionEnabled )
        {
            ShowTooltip();
        }
        else
        {
            if ( !m_pItemSlot )
            {
                RECT rcNone = { 0, 0, 0, 0 };
                m_pItemSlot = static_cast<CIFSlotWithHelp*>(
                    CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcNone, 1, 0));
                m_pItemSlot->SetVisible(0);
            }
            CSOItem* pItem = FirstItem(m_pPackage);
            if ( HasNoIcon() )
            {
                m_pItemSlot->SetPackageObject(NULL);
                m_pItemSlot->SetSlotObject(NULL);
            }
            else if ( m_bInteractionEnabled )
            {
                m_pItemSlot->SetSlotKind(GetParentWindowKind());
                m_pItemSlot->SetPackageObject(m_pPackage);
                m_pItemSlot->SetSlotObject(pItem);
            }
        }
    }
    else if ( pMsg->message == 0x400A )   // hover leave
    {
        g_pCGInterface->GetHelperBubble()->SetVisible(0);
        g_pCGInterface->GetWindow103()->SetVisible(0);
    }
    CIFWnd::OnWndMessage(pMsg);
}

// slot 25 (0x688510)
char CIFSlotWithHelpForPackage::OnDragBegin(INT_PTR /*nParam*/)
{
    if ( HasNoIcon() )
        return 0;
    return m_pParent->OnDragBegin((INT_PTR)this);
}

// slot 26 (0x687F60)
void CIFSlotWithHelpForPackage::OnDragEnd(INT_PTR /*nParam*/)
{
    m_pParent->OnDragEnd((INT_PTR)this);
}

// slot 28 (0x687F30)
char CIFSlotWithHelpForPackage::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int nDepth)
{
    return m_pParent->DefaultReject(pSource, (INT_PTR)this, nDepth + 1);
}

// slot 29 (0x68A6C0)
int CIFSlotWithHelpForPackage::StubReturnZero29(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    if ( !m_pPackage )
        return 0;
    if ( HasNoIcon() || !m_nSlotMode || GetKeyState(VK_CONTROL) >= 0 || !g_pCGInterface->m_by7B5
         || GetParentWindowKind() != WND_SPECIALTY_STORE )
        return 1;

    CIFStoreForPackage* pStore =
        static_cast<CIFStoreForPackage*>(g_pCGInterface->m_windows.FindValueByKey(WND_SPECIALTY_STORE, true));
    const int nIndex = pStore->FindPackageIndex(pStore->m_nCurTab, pStore->m_nCurPage, m_pPackage);
    const int nSourceSlot = nIndex + STORE_SLOTS_PER_PAGE
                            * (pStore->m_nCurPage + STORE_PAGES_PER_TAB * pStore->m_anTabIds[pStore->m_nCurTab]);
    SItemRecord* pRecord = FirstItem(m_pPackage)->GetRefObjData();

    if ( !pRecord->IsTypeId_3_3_8() )
    {
        // Into the inventory, which remembers the package bought.
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        pInventory->m_pPurchasePackage = m_pPackage;
        int nQuantity;
        if ( m_pPackage->HasSeveralItems() )
        {
            nQuantity = 1;
        }
        else
        {
            nQuantity = (int)pRecord->dwExt1C0;            // the stack size
            if ( pRecord->IsCashTypeId1_3() )
                nQuantity = 1;
        }
        g_pCGInterface->SendItemMovePacket(AREA_STORE, nSourceSlot, AREA_INVENTORY, -1, nQuantity, 0);
        return 1;
    }

    // A specialty good (3/3/8): only into a trade pet.
    if ( !g_pLocalPlayer->GetCosDataMgr()->IsCurrentCosType(COS_TYPE_TRADE) )
    {
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_COS_CANNOT_BUY_SPECIALTY_TO_INVENTORY"));
        return 1;
    }
    const int nQuantity = m_pPackage->HasSeveralItems() ? 1 : (int)pRecord->dwExt1C0;
    g_pCGInterface->SendItemMovePacket(AREA_STORE, nSourceSlot, AREA_COS, -1, nQuantity, 0);
    return 1;
}

// slot 32 (0x687F10)
int CIFSlotWithHelpForPackage::StubReturnZero32(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    return 1;
}

// slot 33 (0x687F20)
int CIFSlotWithHelpForPackage::StubReturnZero33(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    return 1;
}

// slot 48 (0x68C1A0)
void CIFSlotWithHelpForPackage::ShowTooltip()
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(200, 1);
    RECT rcSlot;
    GetRect(&rcSlot);
    AppendPackagePaymentType(pBubble);
    pBubble->m_pTargetWnd = this;
    pBubble->ResetBubble();
    if ( !m_wstrTooltip.empty() )
        pBubble->SetTipText(m_wstrTooltip, 0, COLOR_WHITE, 1);
    BuildPackageTooltip(pBubble);
    pBubble->ResizeToText();
    pBubble->PositionNear(&rcSlot, 0);
    pBubble->SetVisible(1);
    pBubble->RequestTailReorder();
    if ( !pBubble->m_nTextWidth )
        pBubble->SetVisible(0);
}

// secondary slot 13 (0x688950)
void CIFSlotWithHelpForPackage::SetPrimaryTextureName(LString nameByValue, int option1, int option2)
{
    CTextBoard::SetPrimaryTextureName(nameByValue, option1, option2);
    if ( !nameByValue.empty() && !m_currentPrimaryTexture )
        CTextBoard::SetPrimaryTextureName(LString(s_szDefaultIcon), 0, 0);
}

// 0x68AEA0
void CIFSlotWithHelpForPackage::SetPackage(CSOPackageItem* pPackage)
{
    m_pPackage = NULL;
    KillTimer(TIMER_SPARKLE);
    m_mapScraps.clear();
    if ( !pPackage )
        return;

    m_pPackage = pPackage;
    if ( pPackage->HasSeveralItems() )
    {
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = pPackage->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
            m_mapScraps.insert(ScrapMap::value_type((*it)->m_Data.nScrapItemID, *it));
    }
    else if ( CSOItem::IsRarity2Or6(FirstItem(pPackage)->GetRefObjData()) )
    {
        StartSparkleTimer();
    }

    if ( m_pPackage->GetObjectFlags() != CSObject::OBJECT_FLAG_PACKAGE )
        return;
    SRefPackageItemData* pData = m_pPackage->GetPackage()->GetData();
    SetPrimaryTextureName(pData->strAssocFileIcon, 0, 0);
    // The sale tag bits 1 / 2 / 4 animate the badge of badge kind 0 / 1 / 2.
    if ( (pData->wSaleTag & 1) && m_byBadgeKind == 0 )
        StartBadgeAnimation(1);
    if ( (pData->wSaleTag & 2) && m_byBadgeKind == 1 )
        StartBadgeAnimation(2);
    if ( (pData->wSaleTag & 4) && m_byBadgeKind == 2 )
        StartBadgeAnimation(4);
}

// 0x687FA0
void CIFSlotWithHelpForPackage::StartBadgeAnimation(WORD wKind)
{
    KillTimer(TIMER_NEW_BADGE);
    KillTimer(TIMER_HOT_BADGE);
    m_nHotBadgeFrame = -1;
    m_nNewBadgeFrame = -1;
    if ( wKind == 1 )
        AddTimer(TIMER_NEW_BADGE, TIMER_INTERVAL_MS);
    else if ( wKind == 2 )
        AddTimer(TIMER_HOT_BADGE, TIMER_INTERVAL_MS);
}

// 0x688070
void CIFSlotWithHelpForPackage::StartSparkleTimer()
{
    m_nSparkleFrame = rand() % SPARKLE_FRAMES;
    AddTimer(TIMER_SPARKLE, TIMER_INTERVAL_MS);
}

// 0x68B920
void CIFSlotWithHelpForPackage::RenderRarityAnimation()
{
    if ( !m_pPackage )
        return;
    SIFVertex quad[4];
    for ( int i = 0; i < 4; ++i )
        quad[i] = m_aVertices[i];
    if ( m_pPackage->HasSeveralItems() )
        return;
    if ( !CSOItem::IsRarity2Or6(FirstItem(m_pPackage)->GetRefObjData()) || m_nSparkleFrame <= 0 )
        return;
    // 32 frames, 8 x 4 of 32 pixels in the 256 x 128 sheet.
    const int nFrame = SPARKLE_FRAMES - m_nSparkleFrame;
    CalculateAtlasCoordinates(256.0f, 128.0f, 32.0f, 32.0f, nFrame % 8, nFrame / 8,
                              &quad[0].u, &quad[1].u, &quad[2].u, &quad[3].u);
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, m_pRareTexture);
    IFDraw::DrawQuadFan(quad);
}

void CIFSlotWithHelpForPackage::RenderBadge(IDirect3DTexture9* pTexture, int nFrame, float fLeft, float fTop)
{
    SIFVertex quad[4];
    for ( int i = 0; i < 4; ++i )
        quad[i] = m_aVertices[i];
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, pTexture);
    // A 15-pixel badge (-0.5 texel alignment).
    quad[0].x = fLeft - 0.5f;  quad[0].y = fTop - 0.5f;
    quad[1].x = fLeft + 14.5f; quad[1].y = fTop - 0.5f;
    quad[2].x = fLeft + 14.5f; quad[2].y = fTop + 14.5f;
    quad[3].x = fLeft - 0.5f;  quad[3].y = fTop + 14.5f;
    CalculateAtlasCoordinates(32.0f, 32.0f, 13.0f, 13.0f, (nFrame % BADGE_FRAMES) >= 5 ? 1 : 0, 0,
                              &quad[0].u, &quad[1].u, &quad[2].u, &quad[3].u);
    IFDraw::DrawQuadFan(quad);
}

// 0x68BAE0
void CIFSlotWithHelpForPackage::RenderItemBadges()
{
    RECT rcSlot;   // {x, y, cx, cy}
    GetRect(&rcSlot);
    const float fLeft = (float)(rcSlot.left + 2);
    const float fTop  = (float)(rcSlot.top + 2);
    if ( !m_pPackage )
        return;
    if ( m_bShowNewBadge && m_nNewBadgeFrame >= 0 )
        RenderBadge(m_pNewTexture, m_nNewBadgeFrame, fLeft, fTop);
    if ( m_bShowHotBadge && m_nHotBadgeFrame >= 0 )
        RenderBadge(m_pHotTexture, m_nHotBadgeFrame, fLeft, fTop);
}

// 0x688A20: the original walks the six payment devices of the package (a fresh copy of the prices
// and the device kinds for each) but adds no line.
void CIFSlotWithHelpForPackage::AppendPackagePaymentType(CIFHelperBubbleWindow* /*pBubble*/)
{
}

// 0x68BED0
void CIFSlotWithHelpForPackage::BuildPackageTooltip(CIFHelperBubbleWindow* pBubble)
{
    AppendPackageName(pBubble);
    AppendPackageContents(pBubble);
    AppendPackageDescription(pBubble);
    AppendPackageItemDetails(pBubble);
    AppendPackagePrice(pBubble);
}

// 0x6895A0
void CIFSlotWithHelpForPackage::AppendPackageName(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pPackage )
        return;
    wchar_t szLine[128];
    swprintf_s(szLine, 128, L"%s", Text(m_pPackage->GetPackage()->GetData()->strNameStrID));
    pBubble->AddTextLine(LWString(szLine), 0, COLOR_WHITE, 1, 3);
}

// 0x68B0C0
void CIFSlotWithHelpForPackage::AppendPackageContents(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pPackage )
        return;
    int nNumber = 1;
    int nLastItemId = 0;
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_PACKAGE_ELEMENT"));
    const LWString strHeader(szLine);
    pBubble->AddTextLine(LWString(L" "), 0, COLOR_WHITE, 0, 1);
    pBubble->AddTextLine(strHeader, 0, COLOR_HEADER, 0, 2);

    for ( ScrapMap::iterator it = m_mapScraps.begin(); it != m_mapScraps.end(); ++it )
    {
        const SRefScrapOfPackageItemData* pScrap = &it->second->m_Data;
        SItemRecord* pRecord = ScrapItem(pScrap);
        // An expendable (3/3) with its own quantity: "n. name(quantity unit) count unit".
        if ( !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 3 && pScrap->nB
             && pScrap->nScrapItemID != nLastItemId )
        {
            swprintf_s(szLine, 256, L"%d. %s(%d%s) %d%s", nNumber, Text(pRecord->strNameStrID), pScrap->nB,
                       Text(L"UIIT_STT_UNIT"), (int)m_mapScraps.count(pScrap->nScrapItemID), Text(L"UIIT_STT_UNIT"));
            nLastItemId = pScrap->nScrapItemID;
            ++nNumber;
            pBubble->AddTextLine(LWString(szLine), 0, COLOR_WHITE, 0, 1);
            continue;
        }
        if ( pScrap->nScrapItemID == nLastItemId )
            continue;

        // Any other item: "n. name(1 unit) count unit".
        std::pair<ScrapMap::iterator, ScrapMap::iterator> range = m_mapScraps.equal_range(pScrap->nScrapItemID);
        int nCount = 0;
        for ( ScrapMap::iterator itSame = range.first; itSame != range.second; ++itSame )
            ++nCount;
        swprintf_s(szLine, 256, L"%d. %s(%d%s) %d%s", nNumber, Text(pRecord->strNameStrID), 1,
                   Text(L"UIIT_STT_UNIT"), nCount, Text(L"UIIT_STT_UNIT"));
        nLastItemId = pScrap->nScrapItemID;
        ++nNumber;
        pBubble->AddTextLine(LWString(szLine), 0, COLOR_WHITE, 0, 1);

        // A rare item: its degree class and its rare tier.
        if ( !CSOItem::IsRarity2Or6(pRecord) )
            continue;
        if ( pRecord->byExt1D0 )   // the degree
        {
            const int nClass = (pRecord->byExt1D0 - 1) / 3 + 1;
            swprintf_s(szLine, 256, L"%d%s", nClass, Text(L"UIIT_STT_CLASS"));
            pBubble->AddTextLine(LWString(szLine), 0, COLOR_RARE, 0, 1);
        }
        const wchar_t* pszTierKey;
        switch ( CSOItem::GetDegreeStep(pRecord) )
        {
        case 0:  pszTierKey = L"PARAM_RARE_FIRST";  break;
        case 1:  pszTierKey = L"PARAM_RARE_SECOND"; break;
        case 2:  pszTierKey = L"PARAM_RARE_THIRD";  break;
        default:
            // A rare item of degree 0 (step -1) has no tier line (the original ends the whole contents
            // list here).
            continue;
        }
        swprintf_s(szLine, 255, L"%s", Text(pszTierKey));
        pBubble->AddTextLine(LWString(szLine), 0, COLOR_RARE, 0, 1);
    }
}

// 0x6893B0
void CIFSlotWithHelpForPackage::AppendPackageDescription(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pPackage || m_pPackage->GetPackage()->GetData()->strDescStrID.empty() )
        return;
    const LWString strDescription(Text(m_pPackage->GetPackage()->GetData()->strDescStrID));
    wchar_t szLine[128];
    swprintf_s(szLine, 128, L"%s", Text(L"UIIT_STT_PACKAGE_EXPLAIN"));
    const LWString strExplain(szLine);
    if ( !strDescription.empty() )
    {
        pBubble->AddTextLine(LWString(L" "), 0, COLOR_WHITE, 0, 1);
        pBubble->AddTextLine(strExplain, 0, COLOR_HEADER, 0, 2);
        pBubble->AddTextLine(strDescription, 0, COLOR_WHITE, 0, 1);
    }
}

// 0x68AAB0
void CIFSlotWithHelpForPackage::AppendPackageItemDetails(CIFHelperBubbleWindow* pBubble)
{
    LWString strLast;
    pBubble->AddTextLine(LWString(L" "), 0, COLOR_WHITE, 0, 1);
    if ( !m_pPackage )
        return;
    const BYTE byPlayerCountry = g_GlobalDataManager.GetCharacterData(g_pLocalPlayer->GetRefObjId())->byCountry;
    CSOPackageItem::ItemVec* pItems = m_pPackage->GetItems();
    for ( CSOPackageItem::ItemVec::iterator it = pItems->begin(); it != pItems->end(); ++it )
    {
        const BYTE byCountry = (*it)->GetRefObjData()->byCountry;
        if ( byCountry == 3 )
            continue;
        LWString strCountry;
        if ( byCountry == 0 )
            strCountry = Text(L"UIO_NEWCHAR_CTL_CHINESE");
        else if ( byCountry == 1 )
            strCountry = Text(L"UIO_NEWCHAR_CTL_EUROPEAN");
        else if ( byCountry == 2 )
            strCountry = Text(L"UIO_NEWCHAR_CTL_ARABIAN");
        // Each change of the country text adds a line (red when it is not the player's country).
        if ( strCountry != strLast )
        {
            pBubble->AddTextLine(strCountry, 0, byPlayerCountry != byCountry ? COLOR_FOREIGN : COLOR_WHITE, 0, 1);
            strLast.assign(strCountry, 0, LWString::npos);
        }
    }
}

// 0x688CB0
void CIFSlotWithHelpForPackage::AppendPackagePrice(CIFHelperBubbleWindow* pBubble)
{
    wchar_t szHeader[256];
    swprintf_s(szHeader, 256, L"<%s>", Text(L"UIIT_STT_PRICE"));
    pBubble->AddTextLine(LWString(szHeader), 0, COLOR_HEADER, 0, 2);
    if ( !m_pPackage || !m_pPackage->GetPackage()->GetData() )
        return;

    // The payment devices 0..5: the label key, the unit key and the line format.
    struct SPriceLine
    {
        const wchar_t* pszLabelKey;
        const wchar_t* pszUnitKey;
        const wchar_t* pszFormat;
    };
    static const SPriceLine s_aLines[6] =
    {
        { L"UIIT_STT_PRICE",                  L"UIIT_STT_GOLD",           L"%s : %I64d%s"  },
        { L"UIIT_STT_SILKMALL_SILK",          L"UIIT_STT_ROLL_OF_CLOTH",  L"%s : %I64d %s" },
        { L"UIIT_CTL_SILK_INQUIRY_GIFT_SILK", L"UIIT_STT_ROLL_OF_CLOTH",  L"%s : %I64d%s"  },
        { L"UIIT_STT_GUILD_POINT",            L"UIIT_STT_GUILD_POINT_GP", L"%s : %I64d%s"  },
        { L"UIIT_MSG_GUILDWAR_POINTBAR",      L"UIIT_STT_SILKMALL_P_POINT", L"%s : %I64d%s" },
        { L"UIIT_STT_TC_HONOR_POINT",         L"UIIT_STT_SILKMALL_P_POINT", L"%s : %I64d%s" }
    };
    const SPackagePaymentData payment = m_pPackage->GetPackage()->GetPaymentData();
    for ( int nDevice = 0; nDevice < 6; ++nDevice )
    {
        if ( !(payment.dwDeviceMask & (1u << nDevice)) )
            continue;
        wchar_t szLine[128];
        swprintf_s(szLine, 128, s_aLines[nDevice].pszFormat, Text(s_aLines[nDevice].pszLabelKey),
                   payment.allPrice[nDevice], Text(s_aLines[nDevice].pszUnitKey));
        pBubble->AddTextLine(LWString(szLine), 0, COLOR_WHITE, 0, 1);
    }
}
