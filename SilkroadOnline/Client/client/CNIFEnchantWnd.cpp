#include "CNIFEnchantWnd.h"
#include "CIFMainPopup.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFInventory.h"
#include "CSOItem.h"
#include "CNIFSocketWnd.h"
#include "CNIFAlchemyWnd.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/MagicOptionData.h"
#include "Data/CItemData.h"                     // SItemRecord
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _countof
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE82D4: "CNIFEnchantWnd", sizeof 0x7A4, base CNIFMainFrame (registered at 0xD66E90).
SGWndRuntimeClass g_CNIFEnchantWndRuntimeClass("CNIFEnchantWnd", CNIFEnchantWnd::CreateObject,
                                               CNIFEnchantWnd::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                               sizeof(CNIFEnchantWnd), 0);

// 0xD8ECDC: the CNIFEnchantWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFEnchantWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFEnchantWnd::OnBindControls)   // 0x592540
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFEnchantWnd::OnAlchemyTab)                      // 0x5942F0
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CNIFEnchantWnd::OnSocketTab)                       // 0x59E2D0
END_MSGMAP()

// 0x00EE82D0
BYTE CNIFEnchantWnd::s_bQuietSuccess;


namespace
{
    const int kWindowX = 50;
    const int kWindowBottomOffset = 609;
}

// 0x591490
CNIFEnchantWnd::CNIFEnchantWnd()   // : CNIFMainFrame() (0x4799C0)
{
}

// 0x5914C0: ~CNIFMainFrame (0x479A30).
CNIFEnchantWnd::~CNIFEnchantWnd()
{
}

// 0x5920D0
CNIFEnchantWnd* CNIFEnchantWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFEnchantWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFEnchantWnd();
}

// 0x5913D0
void CNIFEnchantWnd::DestroyObject(CNIFEnchantWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFEnchantWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5914B0)
void* CNIFEnchantWnd::GetClassMetadataAddress()
{
    return &g_CNIFEnchantWndRuntimeClass;
}

// slot 1 (0x5920C0): the dword at record+0x0C (0xEE82E0).
INT_PTR CNIFEnchantWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFEnchantWndRuntimeClass.pParent;
}

// slot 3 (0x591480)
void* CNIFEnchantWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFEnchantWndMessageMap;
}

// slot 43 (0x5942A0)
char CNIFEnchantWnd::CloseWindow()
{
    CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(m_pSocketWnd);
    if ( pSocket->m_bBusy && pSocket->m_nState == CNIFSocketWnd::STATE_INSERT )
        pSocket->ResetOperation();
    pSocket->CancelOperation();
    pSocket->ResetUi();
    g_pCGInterface->ToggleEnchantWnd(0);
    return 1;
}

// 0x592540
int CNIFEnchantWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_by7A0 = 0;
    MoveTo(kWindowX, GetCurrentDisplayConfig()->nScreenHeight - kWindowBottomOffset);
    m_pTabWnd = static_cast<CNIFAlchemyWnd*>(FindChildById(CONTROL_TAB_PAGE));
    m_pTabWnd->SetVisible(1);
    SetText(g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX")->c_str());
    m_pSocketWnd = static_cast<CNIFWnd*>(FindChildById(CONTROL_SOCKET_PAGE));
    m_pSocketWnd->SetVisible(0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_SOCKET_TAB))->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_ALCHEMY_TAB))->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_SOCKET_TAB))
        ->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_SOCKET_TAP"));
    static_cast<CNIFWnd*>(FindChildById(CONTROL_ALCHEMY_TAB))
        ->SetTooltipText(g_TextStringManager.GetText(L"SN_TAB_ALCHEMY"));
    g_pCGInterface->ShowInventoryPanel();
    return 1;
}

// 0x592650
void CNIFEnchantWnd::ShowReinforceResult(BYTE bySlot, BYTE byFlags, int nPrevDurability, int nPrevOptLevel)
{
    CSOItem* pItem = g_pCGInterface->GetMainPopup()->GetInventory()->GetItemAt(bySlot);
    if ( !pItem )
        return;

    if ( byFlags & RESULT_SUCCESS )
    {
        if ( !s_bQuietSuccess )
            g_pCGInterface->ShowSystemMessageFormat(0, g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_SUCCESS")->c_str(),
                                                    (int)pItem->GetOptLevel());
        return;
    }
    if ( !(byFlags & RESULT_FAIL) )
    {
        if ( byFlags & RESULT_BREAKDOWN )
            g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_BREAKDOWN")->c_str());
        return;
    }
    if ( !(byFlags & RESULT_LOSS_MASK) )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL")->c_str());
        return;
    }
    if ( byFlags & RESULT_OPTLEVEL_DOWN )
    {
        const int nOptLevel = pItem->GetOptLevel();
        if ( nOptLevel )
            g_pCGInterface->ShowSystemMessageFormat(0,
                g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL_RESULT_OPTLV_DOWN")->c_str(),
                nOptLevel, nPrevOptLevel - nOptLevel);
        else
            g_pCGInterface->ShowSystemMessageByType(0,
                g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAIL_RESULT_OPTLV_ZERO")->c_str());
    }
    if ( byFlags & RESULT_DURABILITY_DOWN )
    {
        const int nDurability = pItem->GetStats()->nDurability;
        g_pCGInterface->ShowSystemMessageFormat(0,
            g_TextStringManager.GetText(L"UIIT_MSG_REINFORCERR_FAILDOWN_DURABILITY")->c_str(),
            nDurability, nPrevDurability - nDurability);
    }
}

// 0x5942F0
void CNIFEnchantWnd::OnAlchemyTab()
{
    CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(m_pSocketWnd);
    if ( pSocket->m_bBusy && pSocket->m_nState == CNIFSocketWnd::STATE_INSERT )
        pSocket->ResetOperation();
    pSocket->CancelOperation();
    pSocket->ResetUi();
    SetText(g_TextStringManager.GetText(L"UIIT_CTL_WK_ALCHEMY")->c_str());
    m_pTabWnd->SetVisible(1);
    m_pSocketWnd->SetVisible(0);
    m_by7A0 = 0;
}

// --- ShowItemStatChangeMessages helpers (the original repeats these sequences inline) ---
namespace
{
    typedef wchar_t MessageText[128];       // the 0x80-character swprintf_s buffers

    // The text of the UIIT_ / PARAM_ key pszKey.
    const wchar_t* TextOf(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // One item stat: the attribute the ingredient named (pszNamedAttr) goes to strChange ("changed",
    // shown after all stats); any other stat that changed is shown now as assimilated.
    void ReportStatChange(const LWString& strNewAttr, const wchar_t* pszNamedAttr, bool bChanged,
                          const wchar_t* pszParam, const wchar_t* pszValues, const wchar_t* pszItemName,
                          LWString& strChange, LWString& strMessage)
    {
        MessageText szText;
        if ( strNewAttr == pszNamedAttr )
        {
            swprintf_s(szText, _countof(szText), TextOf(L"UIIT_MSG_ALCHEMY_CHANGE_CATTR"), pszItemName,
                       TextOf(pszParam), pszValues);
            strChange = szText;
        }
        else if ( bChanged )
        {
            swprintf_s(szText, _countof(szText), TextOf(L"UIIT_MSG_ALCHEMY_ATTR_ASSIMILATION"), pszItemName,
                       TextOf(pszParam), pszValues);
            strMessage = szText;
            g_pCGInterface->ShowSystemMessageByType(0, strMessage.c_str());
        }
    }

    // An old option of kind pszKey (or its set variant pszSetKey) the ingredient did not name.
    bool IsUnnamedOption(const LWString& strName, const wchar_t* pszKey, const wchar_t* pszSetKey,
                         const LWString& strNewAttr)
    {
        return ( strName == pszKey || (pszSetKey && strName == pszSetKey) ) && strNewAttr != pszKey;
    }

    // "<state><hour> <decrease>" with "a % -> b %" (shock / burn / poison / zombie time).
    const wchar_t* FormatResistTimeChange(MessageText& szLabel, MessageText& szValues, const wchar_t* pszParam,
                                          int nOld, int nNew)
    {
        swprintf_s(szLabel, _countof(szLabel), L"%s%s %s", TextOf(pszParam), TextOf(L"PARAM_HOUR"),
                   TextOf(L"PARAM_DECREASE"));
        swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
        return szLabel;
    }

    // "<state> <probability> <decrease>".
    void FormatResistProbabilityLabel(MessageText& szLabel, const wchar_t* pszParam)
    {
        swprintf_s(szLabel, _countof(szLabel), L"%s %s %s", TextOf(pszParam), TextOf(L"UIIT_STT_PROBABILITY"),
                   TextOf(L"PARAM_DECREASE"));
    }

    // The probability label with "a % -> b %" (stun / curse / disease / sleep / fear).
    const wchar_t* FormatResistProbabilityChange(MessageText& szLabel, MessageText& szValues,
                                                 const wchar_t* pszParam, int nOld, int nNew)
    {
        FormatResistProbabilityLabel(szLabel, pszParam);
        swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
        return szLabel;
    }

    // The bare label with "a % -> b %" (the NASRUN options).
    const wchar_t* FormatPercentChange(MessageText& szLabel, MessageText& szValues, const wchar_t* pszParam,
                                       int nOld, int nNew)
    {
        swprintf_s(szLabel, _countof(szLabel), L"%s", TextOf(pszParam));
        swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
        return szLabel;
    }

    // The state key of a time-reducing resist attribute; NULL for any other.
    const wchar_t* GetResistTimeParam(const LWString& strAttr)
    {
        if ( strAttr == L"MATTR_RESIST_ESHOCK" )
            return L"PARAM_ES";
        if ( strAttr == L"MATTR_RESIST_BURN" )
            return L"PARAM_BU";
        if ( strAttr == L"MATTR_RESIST_POISON" )
            return L"PARAM_PS";
        if ( strAttr == L"MATTR_RESIST_ZOMBIE" )
            return L"PARAM_ZB";
        return NULL;
    }

    // The state key of a probability-reducing resist attribute; NULL for any other.
    const wchar_t* GetResistProbabilityParam(const LWString& strAttr)
    {
        if ( strAttr == L"MATTR_RESIST_STUN" )
            return L"PARAM_STUN";
        if ( strAttr == L"MATTR_RESIST_CSMP" )
            return L"PARAM_CURSIE_MP";
        if ( strAttr == L"MATTR_RESIST_DISEASE" )
            return L"PARAM_DISEASE";
        if ( strAttr == L"MATTR_RESIST_SLEEP" )
            return L"PARAM_SLEEP";
        if ( strAttr == L"MATTR_RESIST_FEAR" )
            return L"PARAM_FEAR";
        return NULL;
    }
}

// 0x594F40
void CNIFEnchantWnd::ShowItemStatChangeMessages(CSOItem* pNewItem)
{
    if ( !s_bQuietSuccess )
        return;

    // The item before the strengthening, the ingredient's attribute and the item's display name.
    CSOItem& oldItem = CNIFAlchemyWnd::s_reinforceItem;
    const LWString& strNewAttr = CNIFAlchemyWnd::s_strReinforceParam;
    const wchar_t* pszItemName = g_TextStringManager.GetText(oldItem.GetRefObjData()->strNameStrID)->c_str();
    const CSOItem::SStats& oldStats = *oldItem.GetStats();
    const CSOItem::SStats& newStats = *pNewItem->GetStats();

    LWString strChange;     // the attribute the ingredient named (shown once, after the stats)
    LWString strMessage;
    MessageText szValues;

    // --- the stats: the one the ingredient names (NATTR_*) is kept for later, any other changed stat
    //     is reported now ---
    swprintf_s(szValues, _countof(szValues), L"%d -> %d", oldStats.nDurability, newStats.nDurability);
    ReportStatChange(strNewAttr, L"NATTR_DUR",
                     strNewAttr != L"MATTR_DUR" && oldStats.nDurability != newStats.nDurability,
                     L"PARAM_DUR", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"(%d ~ %d) -> (%d ~ %d)",
               oldStats.nPhyAtkMin, oldStats.nPhyAtkMax, newStats.nPhyAtkMin, newStats.nPhyAtkMax);
    ReportStatChange(strNewAttr, L"NATTR_PA",
                     oldStats.nPhyAtkMax != newStats.nPhyAtkMax || oldStats.nPhyAtkMin != newStats.nPhyAtkMin,
                     L"PARAM_PA", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"(%.1f %% ~ %.1f %%) -> (%.1f %% ~ %.1f %%)",
               oldStats.fPhyReinforceMin * 100.0, oldStats.fPhyReinforceMax * 100.0,
               newStats.fPhyReinforceMin * 100.0, newStats.fPhyReinforceMax * 100.0);
    ReportStatChange(strNewAttr, L"NATTR_PASTR",
                     newStats.fPhyReinforceMin != oldStats.fPhyReinforceMin
                         || newStats.fPhyReinforceMax != oldStats.fPhyReinforceMax,
                     L"PARAM_PHYSICAL_SPECIALIZE", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"(%d ~ %d) -> (%d ~ %d)",
               oldStats.nMagAtkMin, oldStats.nMagAtkMax, newStats.nMagAtkMin, newStats.nMagAtkMax);
    ReportStatChange(strNewAttr, L"NATTR_MA",
                     oldStats.nMagAtkMax != newStats.nMagAtkMax || oldStats.nMagAtkMin != newStats.nMagAtkMin,
                     L"PARAM_MA", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"(%.1f %% ~ %.1f %%) -> (%.1f %% ~ %.1f %%)",
               oldStats.fMagReinforceMin * 100.0, oldStats.fMagReinforceMax * 100.0,
               newStats.fMagReinforceMin * 100.0, newStats.fMagReinforceMax * 100.0);
    ReportStatChange(strNewAttr, L"NATTR_MAINT",
                     newStats.fMagReinforceMin != oldStats.fMagReinforceMin
                         || newStats.fMagReinforceMax != oldStats.fMagReinforceMax,
                     L"PARAM_MAGICAL_SPECIALIZE", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%d -> %d", oldStats.nCritical, newStats.nCritical);
    ReportStatChange(strNewAttr, L"NATTR_CRITICAL", oldStats.nCritical != newStats.nCritical,
                     L"PARAM_CRITICAL", szValues, pszItemName, strChange, strMessage);

    // The hit rate shown is the total (with the MATTR_HR options); the change test reads the base.
    swprintf_s(szValues, _countof(szValues), L"%d -> %d", oldStats.nHitRateTotal, newStats.nHitRateTotal);
    ReportStatChange(strNewAttr, L"NATTR_HR", oldStats.nHitRate != newStats.nHitRate,
                     L"PARAM_HR", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%.1f -> %.1f", (double)oldStats.fPhyDef, (double)newStats.fPhyDef);
    ReportStatChange(strNewAttr, L"NATTR_PD", newStats.fPhyDef != oldStats.fPhyDef,
                     L"PARAM_PD", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%.1f -> %.1f",
               oldStats.fPhyReinforce * 100.0, newStats.fPhyReinforce * 100.0);
    ReportStatChange(strNewAttr, L"NATTR_PDSTR", newStats.fPhyReinforce != oldStats.fPhyReinforce,
                     L"PARAM_PHYSICAL_SPECIALIZE", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%.1f -> %.1f", (double)oldStats.fMagDef, (double)newStats.fMagDef);
    ReportStatChange(strNewAttr, L"NATTR_MD", newStats.fMagDef != oldStats.fMagDef,
                     L"PARAM_MD", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%.1f -> %.1f",
               oldStats.fMagReinforce * 100.0, newStats.fMagReinforce * 100.0);
    ReportStatChange(strNewAttr, L"NATTR_MDINT", newStats.fMagReinforce != oldStats.fMagReinforce,
                     L"PARAM_MAGICAL_SPECIALIZE", szValues, pszItemName, strChange, strMessage);

    // The parry shown is the total (with the MATTR_ER options); the change test reads the base.
    swprintf_s(szValues, _countof(szValues), L"%d -> %d", oldStats.nParryTotal, newStats.nParryTotal);
    ReportStatChange(strNewAttr, L"NATTR_ER", oldStats.nParry != newStats.nParry,
                     L"PARAM_ER", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%d -> %d", oldStats.nBlockRate, newStats.nBlockRate);
    ReportStatChange(strNewAttr, L"NATTR_BR", oldStats.nBlockRate != newStats.nBlockRate,
                     L"PARAM_BLOCKING", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%.1f -> %.1f",
               (double)oldStats.fPhyAbsorb, (double)newStats.fPhyAbsorb);
    ReportStatChange(strNewAttr, L"NATTR_PAR", newStats.fPhyAbsorb != oldStats.fPhyAbsorb,
                     L"PARAM_PR", szValues, pszItemName, strChange, strMessage);

    swprintf_s(szValues, _countof(szValues), L"%.1f -> %.1f",
               (double)oldStats.fMagAbsorb, (double)newStats.fMagAbsorb);
    ReportStatChange(strNewAttr, L"NATTR_MAR", newStats.fMagAbsorb != oldStats.fMagAbsorb,
                     L"PARAM_MR", szValues, pszItemName, strChange, strMessage);

    if ( !strChange.empty() )
        g_pCGInterface->ShowSystemMessageByType(0, strChange.c_str());

    // --- the magic options ---
    CSOItem::MagicParamMap& mapOld = *oldItem.GetMagicParams();
    CSOItem::MagicParamMap& mapNew = *pNewItem->GetMagicParams();
    MessageText szLabel;
    MessageText szText;

    // The options the item had: one the ingredient did not name and whose value went down (or went
    // away) is reported as assimilated.
    for ( CSOItem::MagicParamMap::iterator itOld = mapOld.begin(); itOld != mapOld.end(); ++itOld )
    {
        const int nOld = (int)itOld->second;
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(itOld->first);
        if ( !pOption )
            continue;
        const SMagicOptionRecord* pRecord = pOption->GetData();
        if ( pRecord->strAttrType.find(L'+') == LWString::npos )
            continue;

        CSOItem::MagicParamMap::iterator itNew = mapNew.find(itOld->first);
        const int nNew = itNew != mapNew.end() ? (int)itNew->second : 0;
        const bool bChanged = nOld != nNew && nOld != 0;
        const LWString& strName = pRecord->strMOptName128;

        const wchar_t* pszLabel = NULL;
        const wchar_t* pszMessage = L"UIIT_MSG_ALCHEMY_ATTR_ASSIMILATION";
        if ( IsUnnamedOption(strName, L"MATTR_STR", L"MATTR_STR_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_STR");
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_INT", L"MATTR_INT_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_INT");
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_DUR", L"MATTR_DUR_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(L"PARAM_DUR"), TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_HR", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(L"PARAM_HR"), TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_EVADE_BLOCK", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s", TextOf(L"PARAM_IGNORE_BLOCKING"));
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_EVADE_CRITICAL", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s", TextOf(L"PARAM_EVADE_CRITICAL"));
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_ER", L"MATTR_ER_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(L"PARAM_ER"), TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_HP", L"MATTR_HP_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_HP");
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_MP", L"MATTR_MP_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_MP");
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_FROSTBITE", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s,%s%s %s", TextOf(L"PARAM_FZ"), TextOf(L"PARAM_FB"),
                           TextOf(L"PARAM_HOUR"), TextOf(L"PARAM_DECREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_ESHOCK", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistTimeChange(szLabel, szValues, L"PARAM_ES", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_BURN", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistTimeChange(szLabel, szValues, L"PARAM_BU", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_POISON", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistTimeChange(szLabel, szValues, L"PARAM_PS", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_ZOMBIE", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistTimeChange(szLabel, szValues, L"PARAM_ZB", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_ATHANASIA", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_ATHANASIA");
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_SOLID", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_SOLID");
            }
        }
        // The luck / astral / repair options are reported as changed attributes, not as assimilated.
        else if ( IsUnnamedOption(strName, L"MATTR_LUCK", L"MATTR_LUCK_SET", strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_LUCK");
                pszMessage = L"UIIT_MSG_ALCHEMY_CHANGE_CATTR";
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_ASTRAL", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(L"PARAM_ASTRAL");
                pszMessage = L"UIIT_MSG_ALCHEMY_CHANGE_CATTR";
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_REPAIR", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld - 1, nNew - 1);
                pszLabel = TextOf(L"PARAM_REPAIR");   // the original labels it PARAM_ASTRAL
                pszMessage = L"UIIT_MSG_ALCHEMY_CHANGE_CATTR";
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_CRITICAL", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(L"PARAM_CRITICAL"), TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_BLOCKRATE", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(L"PARAM_BLOCKING"), TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_STUN", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                FormatResistProbabilityLabel(szLabel, L"PARAM_STUN");
                swprintf_s(szValues, _countof(szValues), L"%d %%-> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_REGENHPMP", NULL, strNewAttr) )
        {
            if ( bChanged )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s/%s %s", TextOf(L"PARAM_HEAL_HP"), TextOf(L"PARAM_HEAL_MP"),
                           TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_CSMP", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistProbabilityChange(szLabel, szValues, L"PARAM_CURSIE_MP", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_DISEASE", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistProbabilityChange(szLabel, szValues, L"PARAM_DISEASE", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_SLEEP", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistProbabilityChange(szLabel, szValues, L"PARAM_SLEEP", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_RESIST_FEAR", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatResistProbabilityChange(szLabel, szValues, L"PARAM_FEAR", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_NASRUN_HPNA", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatPercentChange(szLabel, szValues, L"PARAM_NASRUN_HPNA", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_NASRUN_MPNA", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatPercentChange(szLabel, szValues, L"PARAM_NASRUN_MPNA", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_NASRUN_UMDU", NULL, strNewAttr) )
        {
            if ( bChanged )
                pszLabel = FormatPercentChange(szLabel, szValues, L"PARAM_NASRUN_UMDU", nOld, nNew);
        }
        else if ( IsUnnamedOption(strName, L"MATTR_APE", NULL, strNewAttr) )
        {
            // The assimilation guard was used up: "<item>: <assimilation> ... <assimilation>" (the new
            // item's name).
            if ( bChanged )
            {
                const wchar_t* pszGuard = TextOf(L"PARAM_ATTR_ASSIMILATION");
                swprintf_s(szText, _countof(szText), TextOf(L"UIIT_MSG_ALCHEMY_ASSIMILATION_PREVENTION_SUCCESS"),
                           g_TextStringManager.GetText(pNewItem->GetRefObjData()->strNameStrID)->c_str(),
                           pszGuard, pszGuard);
                strMessage = szText;
                g_pCGInterface->ShowSystemMessageByType(0, strMessage.c_str());
            }
        }

        if ( pszLabel )
        {
            swprintf_s(szText, _countof(szText), TextOf(pszMessage), pszItemName, pszLabel, szValues);
            strMessage = szText;
            g_pCGInterface->ShowSystemMessageByType(0, strMessage.c_str());
        }
    }

    // The options the item has now that belong to the ingredient's attribute: appended (no option of
    // that attribute before) or changed.
    for ( CSOItem::MagicParamMap::iterator itNew = mapNew.begin(); itNew != mapNew.end(); ++itNew )
    {
        const int nNew = (int)itNew->second;
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(itNew->first);
        if ( !pOption )
            continue;
        const SMagicOptionRecord* pRecord = pOption->GetData();
        if ( pRecord->strAttrType.find(L'+') == LWString::npos )
            continue;
        if ( pRecord->strMOptName128.find(strNewAttr) == LWString::npos )
            continue;

        CSOItem::MagicParamMap::iterator itOld = mapOld.find(itNew->first);
        const int nOld = itOld != mapOld.end() ? (int)itOld->second : 0;

        // Appended: none of the old options belongs to the attribute (their options are not checked
        // for NULL, as in the original).
        bool bAppended = true;
        for ( itOld = mapOld.begin(); itOld != mapOld.end(); ++itOld )
        {
            if ( g_GlobalDataManager.FindMagicOption(itOld->first)->GetData()->strMOptName128.find(strNewAttr)
                 != LWString::npos )
            {
                bAppended = false;
                break;
            }
        }
        const bool bAppend = bAppended && nNew != 0;

        const wchar_t* pszAppend = NULL;        // the appended text (szValues)
        const wchar_t* pszLabel = NULL;         // the changed attribute's label (with szValues)
        if ( strNewAttr == L"MATTR_STR" || strNewAttr == L"MATTR_INT" )
        {
            const wchar_t* pszParam = strNewAttr == L"MATTR_STR" ? L"PARAM_STR" : L"PARAM_INT";
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s %d %s", TextOf(pszParam), nNew, TextOf(L"PARAM_INCREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(pszParam);
            }
        }
        else if ( strNewAttr == L"MATTR_DUR" || strNewAttr == L"MATTR_HR" || strNewAttr == L"MATTR_ER" )
        {
            const wchar_t* pszParam = strNewAttr == L"MATTR_DUR" ? L"PARAM_DUR"
                                    : strNewAttr == L"MATTR_HR"  ? L"PARAM_HR" : L"PARAM_ER";
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s %d%% %s", TextOf(pszParam), nNew, TextOf(L"PARAM_INCREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(pszParam), TextOf(L"PARAM_INCREASE"));
                // The evasion change has its own value format.
                swprintf_s(szValues, _countof(szValues), strNewAttr == L"MATTR_ER" ? L"%d%% -> %d%%" : L"%d %% -> %d %%",
                           nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( strNewAttr == L"MATTR_EVADE_BLOCK" || strNewAttr == L"MATTR_EVADE_CRITICAL" )
        {
            const wchar_t* pszParam = strNewAttr == L"MATTR_EVADE_BLOCK" ? L"PARAM_IGNORE_BLOCKING"
                                                                         : L"PARAM_EVADE_CRITICAL";
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s %d", TextOf(pszParam), nNew);
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s", TextOf(pszParam));
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( strNewAttr == L"MATTR_HP" || strNewAttr == L"MATTR_MP"
                  || strNewAttr == L"MATTR_CRITICAL" || strNewAttr == L"MATTR_BLOCKRATE" )
        {
            const wchar_t* pszParam = strNewAttr == L"MATTR_HP"       ? L"PARAM_HP"
                                    : strNewAttr == L"MATTR_MP"       ? L"PARAM_MP"
                                    : strNewAttr == L"MATTR_CRITICAL" ? L"PARAM_CRITICAL" : L"PARAM_BLOCKING";
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s %d %s", TextOf(pszParam), nNew, TextOf(L"PARAM_INCREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                // HP / MP: the bare stat name; critical / block rate: "<stat> <increase>".
                if ( strNewAttr == L"MATTR_HP" || strNewAttr == L"MATTR_MP" )
                {
                    pszLabel = TextOf(pszParam);
                }
                else
                {
                    swprintf_s(szLabel, _countof(szLabel), L"%s %s", TextOf(pszParam), TextOf(L"PARAM_INCREASE"));
                    pszLabel = szLabel;
                }
            }
        }
        else if ( strNewAttr == L"MATTR_RESIST_FROSTBITE" )
        {
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s,%s%s %d%% %s", TextOf(L"PARAM_FZ"), TextOf(L"PARAM_FB"),
                           TextOf(L"PARAM_HOUR"), nNew, TextOf(L"PARAM_DECREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s,%s%s %s", TextOf(L"PARAM_FZ"), TextOf(L"PARAM_FB"),
                           TextOf(L"PARAM_HOUR"), TextOf(L"PARAM_DECREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %%-> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( const wchar_t* pszTimeParam = GetResistTimeParam(strNewAttr) )
        {
            // Shock / burn / poison / zombie: "<state><hour> <n>% <decrease>".
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s%s %d%% %s", TextOf(pszTimeParam), TextOf(L"PARAM_HOUR"),
                           nNew, TextOf(L"PARAM_DECREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                pszLabel = FormatResistTimeChange(szLabel, szValues, pszTimeParam, nOld, nNew);
            }
        }
        else if ( const wchar_t* pszProbabilityParam = GetResistProbabilityParam(strNewAttr) )
        {
            // Stun / curse / disease / sleep / fear: "<state> <probability> <n> % <decrease>".
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s %s %d %% %s", TextOf(pszProbabilityParam),
                           TextOf(L"UIIT_STT_PROBABILITY"), nNew, TextOf(L"PARAM_DECREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                pszLabel = FormatResistProbabilityChange(szLabel, szValues, pszProbabilityParam, nOld, nNew);
            }
        }
        else if ( strNewAttr == L"MATTR_REGENHPMP" )
        {
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s/%s %d %% %s", TextOf(L"PARAM_HEAL_HP"),
                           TextOf(L"PARAM_HEAL_MP"), nNew, TextOf(L"PARAM_INCREASE"));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szLabel, _countof(szLabel), L"%s/%s %s", TextOf(L"PARAM_HEAL_HP"), TextOf(L"PARAM_HEAL_MP"),
                           TextOf(L"PARAM_INCREASE"));
                swprintf_s(szValues, _countof(szValues), L"%d %% -> %d %%", nOld, nNew);
                pszLabel = szLabel;
            }
        }
        else if ( strNewAttr == L"MATTR_NASRUN_HPNA" || strNewAttr == L"MATTR_NASRUN_MPNA"
                  || strNewAttr == L"MATTR_NASRUN_UMDU" )
        {
            const wchar_t* pszParam = strNewAttr == L"MATTR_NASRUN_HPNA" ? L"PARAM_NASRUN_HPNA"
                                    : strNewAttr == L"MATTR_NASRUN_MPNA" ? L"PARAM_NASRUN_MPNA" : L"PARAM_NASRUN_UMDU";
            if ( bAppend )
            {
                // The damage-absorb option names its value; the HP / MP ones show the bare name.
                if ( strNewAttr == L"MATTR_NASRUN_UMDU" )
                    swprintf_s(szValues, _countof(szValues), L"%d%% %s", nNew, TextOf(pszParam));
                else
                    swprintf_s(szValues, _countof(szValues), L"%s", TextOf(pszParam));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                pszLabel = FormatPercentChange(szLabel, szValues, pszParam, nOld, nNew);
            }
        }
        else if ( strNewAttr == L"MATTR_ATHANASIA" || strNewAttr == L"MATTR_SOLID" || strNewAttr == L"MATTR_LUCK"
                  || strNewAttr == L"MATTR_LUCK_SET" || strNewAttr == L"MATTR_ASTRAL" || strNewAttr == L"MATTR_APE" )
        {
            const wchar_t* pszParam = strNewAttr == L"MATTR_ATHANASIA" ? L"PARAM_ATHANASIA"
                                    : strNewAttr == L"MATTR_SOLID"     ? L"PARAM_SOLID"
                                    : strNewAttr == L"MATTR_ASTRAL"    ? L"PARAM_ASTRAL"
                                    : strNewAttr == L"MATTR_APE"       ? L"PARAM_ATTR_ASSIMILATION" : L"PARAM_LUCK";
            if ( bAppend )
            {
                swprintf_s(szValues, _countof(szValues), L"%s", TextOf(pszParam));
                pszAppend = szValues;
            }
            else if ( nOld )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld, nNew);
                pszLabel = TextOf(pszParam);
            }
        }
        else if ( strNewAttr == L"MATTR_REPAIR" )
        {
            // The repair count is shown one lower; a single repair is no option to report.
            if ( bAppended && nNew > 1 )
            {
                swprintf_s(szValues, _countof(szValues), L"%s", TextOf(L"PARAM_REPAIR"));
                pszAppend = szValues;
            }
            else if ( nOld > 1 && nNew != 0 )
            {
                swprintf_s(szValues, _countof(szValues), L"%d -> %d", nOld - 1, nNew - 1);
                pszLabel = TextOf(L"PARAM_REPAIR");
            }
        }

        if ( pszAppend )
        {
            swprintf_s(szText, _countof(szText), TextOf(L"UIIT_MSG_ALCHEMY_APPEND_ATTR"), pszItemName, pszAppend);
            strChange = szText;
            g_pCGInterface->ShowSystemMessageByType(0, strChange.c_str());
        }
        else if ( pszLabel )
        {
            swprintf_s(szText, _countof(szText), TextOf(L"UIIT_MSG_ALCHEMY_CHANGE_CATTR"), pszItemName, pszLabel, szValues);
            strChange = szText;
            g_pCGInterface->ShowSystemMessageByType(0, strChange.c_str());
        }
    }
}

// 0x59E2D0
void CNIFEnchantWnd::OnSocketTab()
{
    if ( m_pSocketWnd->IsVisible() && m_by7A0 == 1 )
        return;
    if ( m_pTabWnd->m_bBusy == 1 )
        m_pTabWnd->CancelOperation();
    m_pTabWnd->SetVisible(0);
    m_pTabWnd->ResetActiveSubwindow();
    m_pTabWnd->CloseConfirmBox();
    CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(m_pSocketWnd);
    pSocket->SetVisible(1);
    pSocket->ResetUi();
    pSocket->SetStatusMessage(CNIFSocketWnd::STATUS_DEFAULT);
    SetText(g_TextStringManager.GetText(L"UIIT_CTL_SOCKET_TAP_TITLE")->c_str());
    m_by7A0 = 1;
}
