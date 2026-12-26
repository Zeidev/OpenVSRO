#include "CNIFAlchemyWnd.h"
#include "CAlchemyMgr.h"
#include "CAlchemyMgrDecompAccessory.h"
#include "CAlchemyMgrDecompEquipment.h"
#include "CAlchemyMgrManufacturing.h"
#include "CAlchemyMgrReinforce.h"
#include "CNIFAlchemySubWnd.h"
#include "CNIFEnchantWnd.h"                     // s_bQuietSuccess
#include "CNIFMiniConfirm.h"
#include "CNIFButton.h"
#include "CNIFTabButton.h"
#include "CIFDecoratedStatic.h"                 // g_CIFDecoratedStaticRuntimeClass
#include "CIFSlotWithHelp.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGInterface.h"                        // g_pCGInterface
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CTextStringManager.h"                 // g_TextStringManager
#include "TypeID.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE82F4: "CNIFAlchemyWnd", sizeof 0x7B8, base CNIFFrame (registered at 0xD66F40).
SGWndRuntimeClass g_CNIFAlchemyWndRuntimeClass("CNIFAlchemyWnd", CNIFAlchemyWnd::CreateObject,
                                               CNIFAlchemyWnd::DestroyObject, &g_CNIFFrameRuntimeClass,
                                               sizeof(CNIFAlchemyWnd), 0);

// 0xD8ECE4: the CNIFAlchemyWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFAlchemyWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAlchemyWnd::OnBindControls)    // 0x59D3A0
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CNIFAlchemyWnd::OnDisjointingTab)                   // 0x59D980
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CNIFAlchemyWnd::OnDismantlingTab)                 // 0x59DA30
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFAlchemyWnd::OnManufacturingTab)                 // 0x59DAF0
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFAlchemyWnd::OnStrengtheningTab)                 // 0x59DBB0
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CNIFAlchemyWnd::OnActionClicked)                  // 0x59F910
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAlchemyWnd::OnConfirmResult)   // 0x59CA70
END_MSGMAP()

BYTE     CNIFAlchemyWnd::s_byActivePage = CNIFAlchemyWnd::PAGE_STRENGTHENING;    // 0x00EB1428
CSOItem  CNIFAlchemyWnd::s_reinforceItem;                                         // 0x00EE8318
LWString CNIFAlchemyWnd::s_strReinforceParam;                                     // 0x00EB14D4

namespace
{
    const char* const s_szEffectPrepare = "interface\\alchemy\\alcm_effect_prepare.ddj";
    const char* const s_szEffectSuccess = "interface\\alchemy\\alcm_effect_success.ddj";
    const char* const s_szEffectFail    = "interface\\alchemy\\alcm_effect_fail_1.ddj";

    const int   kEffectSize       = 96;
    const int   kEffectCellSize   = 64;
    const int   kEffectFrames     = 16;
    const DWORD kFailResetFrame   = 8;     // the strengthening fail effect resets the slots here
    const DWORD kSlotKindInventory = 70;   // an inventory item dropped on the page
    const DWORD kNifEnchant       = 168;
    const DWORD kNifCloseOnExit   = 5;
    const int   kConfirmBoxOffset = 50;
    const BYTE  kResultError      = 0x80;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The manager of page byPage (0x59E390 allocates them with MemCacheAlloc).
    template <class T>
    CAlchemyMgr* NewManager()
    {
        void* pBlock = MemCacheAlloc(sizeof(T));
        return pBlock ? new (pBlock) T() : NULL;
    }
}

// 0x59E390
CNIFAlchemyWnd::CNIFAlchemyWnd()   // : CNIFFrame() (0x473600)
{
    m_mapManagers[PAGE_DISJOINTING]   = NewManager<CAlchemyMgrDecompAccessory>();
    m_mapManagers[PAGE_DISMANTLING]   = NewManager<CAlchemyMgrDecompEquipment>();
    m_mapManagers[PAGE_MANUFACTURING] = NewManager<CAlchemyMgrManufacturing>();
    m_mapManagers[PAGE_STRENGTHENING] = NewManager<CAlchemyMgrReinforce>();
    m_bBusy = 0;
    m_bResultReceived = 0;
    m_bEffectPlaying = 0;
    m_bFailEffect = 0;
}

// 0x59D200: the managers are deleted (their deleting destructor, MemCacheFree), the effect window is
// scheduled for deletion; then ~CNIFFrame (0x473650).
CNIFAlchemyWnd::~CNIFAlchemyWnd()
{
    for ( LMap<BYTE, CAlchemyMgr*>::Type::iterator it = m_mapManagers.begin(); it != m_mapManagers.end(); ++it )
    {
        if ( CAlchemyMgr* pManager = it->second )
        {
            pManager->~CAlchemyMgr();
            MemCacheFree(pManager);
        }
    }
    CGWnd::ScheduleWindowDelete(m_pEffect);
}

// 0x59E720
CNIFAlchemyWnd* CNIFAlchemyWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFAlchemyWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFAlchemyWnd();
}

// 0x591350
void CNIFAlchemyWnd::DestroyObject(CNIFAlchemyWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFAlchemyWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x59D320)
void* CNIFAlchemyWnd::GetClassMetadataAddress()
{
    return &g_CNIFAlchemyWndRuntimeClass;
}

// slot 1 (0x59D340): the dword at record+0x0C (0xEE8300).
INT_PTR CNIFAlchemyWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFAlchemyWndRuntimeClass.pParent;
}

// slot 3 (0x591510)
void* CNIFAlchemyWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFAlchemyWndMessageMap;
}

CAlchemyMgr* CNIFAlchemyWnd::GetActiveManager()
{
    return m_mapManagers[s_byActivePage];
}

// slot 43 (0x591540)
char CNIFAlchemyWnd::CloseWindow()
{
    g_NInterfaceResource.RemoveInterface(kNifCloseOnExit);
    return 1;
}

// 0x591550
void CNIFAlchemyWnd::CloseConfirmBox()
{
    if ( m_pConfirmBox && m_pConfirmBox->IsVisible() == 1 )
        m_pConfirmBox->CloseWindow();
}

// 0x591580
void CNIFAlchemyWnd::SetTabsEnabled(BYTE bEnabled)
{
    BYTE bState = ( bEnabled == 1 ) ? 1 : 0;
    static_cast<CGWnd*>(FindChildById(CONTROL_TAB_DISJOINT))->SetEnabled(bState);
    static_cast<CGWnd*>(FindChildById(CONTROL_TAB_DISMANTLE))->SetEnabled(bState);
    static_cast<CGWnd*>(FindChildById(CONTROL_TAB_MANUFACTURE))->SetEnabled(bState);
    static_cast<CGWnd*>(FindChildById(CONTROL_TAB_STRENGTHEN))->SetEnabled(bState);
}

// 0x593350
void CNIFAlchemyWnd::PlayFailEffect()
{
    m_bFailEffect = 1;
    m_pEffect->SetBlendMode(1);
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->SetBlendMode(0);
    m_pEffect->SetDecorationTexture(LString(s_szEffectFail));
    g_pSoundBody->PlayUiSound(L"snd_elixir_failure");
}

// 0x59C5B0
BYTE CNIFAlchemyWnd::IsActiveProcessing()
{
    return GetActiveManager()->IsProcessing();
}

// 0x59C5D0
void CNIFAlchemyWnd::CancelAlchemyProgress()
{
    SetResultReceived(1);
    m_pActionButton->SetEnabled(false);
    if ( HasTimer(TIMER_PROGRESS) )
        return;
    GetActiveManager()->InitializeOperation();
    KillTimer(TIMER_EFFECT);
    m_bResultReceived = 0;
    m_bFailEffect = 0;
    m_bEffectPlaying = 0;
    m_pEffect->SetVisible(0);
}

// 0x59C640
void CNIFAlchemyWnd::SendActiveCancelRequest()
{
    GetActiveManager()->SendCancelRequest();
}

void CNIFAlchemyWnd::StartEffect()
{
    CAlchemyMgr* pManager = GetActiveManager();
    pManager->UpdateEffectPosition();
    int x = pManager->m_nEffectX;
    int y = pManager->m_nEffectY;
    m_pEffect->SetBlendMode(1);
    m_pEffect->SetVisible(1);
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->MoveToAlias(x, y);
    AddTimer(TIMER_EFFECT, TIMER_TICK_MS);
    AddTimer(TIMER_PROGRESS, TIMER_TICK_MS);
    // Not in the original (fix): the original (inlined in 0x59C680, call at 0x59C7F7) resets the
    // progress of manager 1 whatever the page; the progress of the active page is reset.
    pManager->ResetProgress();
}

// 0x59C680
void CNIFAlchemyWnd::OnAlchemyStart(BYTE byKind, int nValue)
{
    m_byResultKind = byKind;
    m_nResultValue = nValue;
    if ( byKind == RESULT_STARTED )
    {
        g_pSoundBody->PlayUiSound(L"snd_elixir_use");
        m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
        GetActiveManager()->OnOperationAnswer(nValue);
    }
    else if ( byKind == RESULT_FAILED )
    {
        m_pEffect->SetDecorationTexture(LString(s_szEffectFail));
        GetActiveManager()->ResetOperation();
    }
    StartEffect();
    m_bEffectPlaying = 1;
}

// 0x59C810 (a free function of the original; the pane passes itself)
void CNIFAlchemyWnd::RefreshStatusText()
{
    LWString strText = *GetActiveManager()->GetStatusText();
    GetActiveManager()->SetStatusText(strText);
}

// 0x59C8E0
void CNIFAlchemyWnd::ResetReinforcementResult()
{
    CAlchemyMgr* pManager = GetActiveManager();
    CIFSlotWithHelp* pIngredientSlot = pManager->GetSlot(1);
    CIFSlotWithHelp* pPowderSlot = pManager->GetSlot(2);
    pIngredientSlot->ClearSlot();
    pPowderSlot->ClearSlot();
    pPowderSlot->SetPrimaryTextureName(LString(CAlchemyMgr::s_szEmptySlotPicture), 0, 0);
    pPowderSlot->SetFlag64(0);
    LWString strNoTooltip;
    pPowderSlot->SetTooltipText(&strNoTooltip);
    m_bBusy = 0;
    m_bResultReceived = 0;
    m_pActionButton->SetEnabled(false);
    m_pActionButton->SetText(Text(L"UIIT_CTL_ALCHEMYBOX_BUTTON_STRENGTHENING"));
}

// 0x59CA70
int CNIFAlchemyWnd::OnConfirmResult(DWORD /*wParam*/, int nResult)
{
    if ( g_NInterfaceResource.GetInterface(kNifEnchant) )
    {
        BYTE byMode = m_pConfirmBox->m_byMode;
        if ( nResult )
        {
            if ( byMode == CNIFMiniConfirm::MODE_DISMANTLING )
            {
                m_mapManagers[PAGE_DISMANTLING]->StartOperation();
                m_mapManagers[PAGE_DISMANTLING]->ResetProgress();
            }
            else if ( byMode == CNIFMiniConfirm::MODE_REINFORCE )
            {
                m_mapManagers[PAGE_STRENGTHENING]->StartOperation();
                m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
                StartEffect();
                g_pSoundBody->PlayUiSound(L"snd_elixir_use");
            }
        }
        else
        {
            if ( byMode == CNIFMiniConfirm::MODE_DISMANTLING )
                m_mapManagers[PAGE_DISMANTLING]->InitializeOperation();
            else if ( byMode == CNIFMiniConfirm::MODE_REINFORCE )
                m_mapManagers[PAGE_STRENGTHENING]->InitializeOperation();
            RefreshStatusText();
            m_bBusy = 0;
            m_bResultReceived = 0;
        }
    }
    m_pConfirmBox->SetVisible(0);
    SetTabsEnabled(1);
    return 1;
}

// 0x59D350
void CNIFAlchemyWnd::OnOperationResult()
{
    SetResultReceived(1);
    if ( HasTimer(TIMER_EFFECT) )
        return;
    GetActiveManager()->InitializeOperation();
    m_bBusy = 0;
    m_bResultReceived = 0;
    RefreshStatusText();
}

// 0x59D3A0
int CNIFAlchemyWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pType2Page = static_cast<CNIFAlchemySubWnd*>(FindChildById(CONTROL_TYPE2_PAGE));
    m_pType1Page = static_cast<CNIFAlchemySubWnd*>(FindChildById(CONTROL_TYPE1_PAGE));
    m_pActionButton = static_cast<CNIFButton*>(FindChildById(CONTROL_ACTION_BUTTON));
    m_pActionButton->SetText(Text(L"UIIT_CTL_ALCHEMYBOX_BUTTON_DISJOINTING_ALLSLOT"));
    m_pActionButton->SetEnabled(false);

    // The disjointing / dismantling managers work on the Type1 page, the others on the Type2 page.
    CNIFAlchemySubWnd* apPages[PAGE_COUNT] = { m_pType1Page, m_pType1Page, m_pType2Page, m_pType2Page };
    for ( BYTE i = 0; i < PAGE_COUNT; ++i )
        m_mapManagers[i]->SetSlotHosts(&apPages[i]->m_mapSlotHosts);
    for ( BYTE i = 0; i < PAGE_COUNT; ++i )
        m_mapManagers[i]->SetActionButton(m_pActionButton);
    for ( BYTE i = 0; i < PAGE_COUNT; ++i )
        m_mapManagers[i]->SetGauge(apPages[i]->m_pGauge);
    for ( BYTE i = 0; i < PAGE_COUNT; ++i )
        m_mapManagers[i]->SetHelpLabel(apPages[i]->m_pHelpLabel);

    CNIFWnd* pTabDisjoint = static_cast<CNIFWnd*>(FindChildById(CONTROL_TAB_DISJOINT));
    pTabDisjoint->SetStyle(0x80);
    pTabDisjoint->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX_TAP_DISJOINTING"));
    CNIFWnd* pTabDismantle = static_cast<CNIFWnd*>(FindChildById(CONTROL_TAB_DISMANTLE));
    pTabDismantle->SetStyle(0x80);
    pTabDismantle->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX_TAP_DISMANTLING"));
    CNIFWnd* pTabManufacture = static_cast<CNIFWnd*>(FindChildById(CONTROL_TAB_MANUFACTURE));
    pTabManufacture->SetStyle(0x80);
    pTabManufacture->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX_TAP_MANUFACTURING"));
    CNIFWnd* pTabStrengthen = static_cast<CNIFWnd*>(FindChildById(CONTROL_TAB_STRENGTHEN));
    pTabStrengthen->SetStyle(0x80);
    pTabStrengthen->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_ALCHEMYBOX_TAP_STRENGTHENING"));

    m_pType2Page->m_pHelpLabel->SetLayoutValue1(0);
    m_pType2Page->m_pHelpLabel->SetLayoutValue2(0);
    RefreshStatusText();

    RECT rcEffect = { 0, 0, kEffectSize, kEffectSize };
    m_pEffect = static_cast<CIFDecoratedStatic*>(CGWnd::CreateWnd(this, &g_CIFDecoratedStaticRuntimeClass,
                                                                  &rcEffect, CONTROL_EFFECT, 0));
    m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
    m_pEffect->SetBlendMode(1);
    m_pEffect->SetCellGrid(100);
    m_pEffect->SetFlag39D(1);
    m_pEffect->SetDecorationCellSize(kEffectCellSize, kEffectCellSize);
    m_pEffect->SetFrameCount(kEffectFrames);
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->SetFollowGeometry(1);
    m_pEffect->SetVisible(0);

    g_NInterfaceResource.LoadInterfaceFile("res_ui\\nifenchantalchemymsgbox.2dt", this, false);
    m_pConfirmBox = static_cast<CNIFMiniConfirm*>(g_NInterfaceResource.GetInterface(NIF_CONFIRM_BOX));
    if ( m_pConfirmBox )
        m_pConfirmBox->SetVisible(0);

    CNIFWnd* apTabs[PAGE_COUNT] = { pTabDisjoint, pTabDismantle, pTabManufacture, pTabStrengthen };
    if ( s_byActivePage < PAGE_COUNT )
    {
        bool bType1 = s_byActivePage <= PAGE_DISMANTLING;
        m_pType2Page->SetVisible(bType1 ? 0 : 1);
        m_pType1Page->SetVisible(bType1 ? 1 : 0);
        static_cast<CNIFTabButton*>(apTabs[s_byActivePage])->SetSelected(1);
    }
    GetActiveManager()->InitializeOperation();
    RefreshStatusText();
    return 1;
}

// 0x59D940
void CNIFAlchemyWnd::CancelOperation()
{
    m_bBusy = 0;
    if ( !GetActiveManager()->IsProcessing() )
        SendActiveCancelRequest();
}

void CNIFAlchemyWnd::SelectPage(BYTE byPage)
{
    if ( s_byActivePage == byPage )
        return;
    if ( m_bBusy )
        CancelOperation();
    s_byActivePage = byPage;
    m_mapManagers[byPage]->InitializeOperation();
    RefreshStatusText();
    KillTimer(TIMER_EFFECT);
    m_bEffectPlaying = 0;
    m_bResultReceived = 0;
    m_bFailEffect = 0;
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->SetVisible(0);
    KillTimer(TIMER_PROGRESS);
    GetActiveManager()->ResetProgress();
}

// 0x59D980
void CNIFAlchemyWnd::OnDisjointingTab()
{
    SelectPage(PAGE_DISJOINTING);
}

// 0x59DA30
void CNIFAlchemyWnd::OnDismantlingTab()
{
    SelectPage(PAGE_DISMANTLING);
}

// 0x59DAF0
void CNIFAlchemyWnd::OnManufacturingTab()
{
    SelectPage(PAGE_MANUFACTURING);
}

// 0x59DBB0
void CNIFAlchemyWnd::OnStrengtheningTab()
{
    SelectPage(PAGE_STRENGTHENING);
}

// 0x59DC70
void CNIFAlchemyWnd::ResetActiveSubwindow()
{
    GetActiveManager()->InitializeOperation();
    RefreshStatusText();
}

// slot 28 (0x59DCA0)
char CNIFAlchemyWnd::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int /*nDepth*/)
{
    if ( m_bBusy == 1 )
        return 0;
    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(pSource);
    if ( pSlot->GetSlotKind() == kSlotKindInventory )
    {
        if ( GetActiveManager()->TryLoadItem(pSlot) )
            return 0;
        m_pActionButton->SetEnabled(GetActiveManager()->CanStart());
        GetActiveManager()->ResetProgress();
        RefreshStatusText();
    }
    return 1;
}

// slot 5 (0x59DD40)
void CNIFAlchemyWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_EFFECT )
    {
        m_pEffect->AdvanceFrame();
        if ( s_byActivePage <= PAGE_MANUFACTURING )
        {
            if ( m_pEffect->GetCurrentFrame() != 0 )
                return;
            // One pass of the effect is over.
            if ( m_bResultReceived == 1 && *m_pEffect->GetDecorationTextureName() == s_szEffectSuccess )
            {
                GetActiveManager()->InitializeOperation();
                m_bBusy = 0;
                m_bResultReceived = 0;
                RefreshStatusText();
            }
            if ( *m_pEffect->GetDecorationTextureName() == s_szEffectPrepare )
            {
                m_pEffect->SetDecorationTexture(LString(s_szEffectSuccess));
                g_pSoundBody->PlayUiSound(L"snd_elixir_success");
            }
            else
            {
                KillTimer(TIMER_EFFECT);
                m_bEffectPlaying = 0;
                m_pEffect->SetVisible(0);
            }
        }
        else if ( s_byActivePage == PAGE_STRENGTHENING )
        {
            if ( m_bFailEffect )
            {
                if ( m_pEffect->GetCurrentFrame() == 0 )
                {
                    KillTimer(TIMER_EFFECT);
                    m_bEffectPlaying = 0;
                    m_bFailEffect = 0;
                    m_pEffect->SetVisible(0);
                }
                if ( m_pEffect->GetCurrentFrame() == kFailResetFrame )
                    ResetReinforcementResult();
            }
            else if ( m_pEffect->GetCurrentFrame() == 0 )
            {
                // The prepare effect loops until the result arrives.
                g_pSoundBody->PlayUiSound(L"snd_elixir_use");
                m_pEffect->SetDecorationProgress(0);
            }
        }
        return;
    }

    if ( dwTimerId != TIMER_PROGRESS )
        return;
    GetActiveManager()->UpdateProgress();
    if ( !GetActiveManager()->IsProgressComplete() )
        return;

    switch ( s_byActivePage )
    {
    case PAGE_DISJOINTING:
    case PAGE_DISMANTLING:
    case PAGE_MANUFACTURING:
        if ( m_byResultKind == RESULT_STARTED )
        {
            m_bBusy = GetActiveManager()->IsPending();
            GetActiveManager()->CompleteOperation();
        }
        else if ( m_byResultKind == RESULT_FAILED )
        {
            m_bBusy = 0;
            m_bResultReceived = 0;
            GetActiveManager()->Activate();
        }
        m_pActionButton->SetEnabled(GetActiveManager()->CanStart());
        RefreshStatusText();
        KillTimer(TIMER_PROGRESS);
        break;

    case PAGE_STRENGTHENING:
        if ( m_bResultReceived == 1 && !m_pActionButton->IsEnabled() )
        {
            GetActiveManager()->InitializeOperation();
            if ( HasTimer(TIMER_EFFECT) )
                KillTimer(TIMER_EFFECT);
            m_bResultReceived = 0;
            m_bFailEffect = 0;
            m_bEffectPlaying = 0;
            m_pEffect->SetVisible(0);
        }
        m_bBusy = 0;
        m_pActionButton->SetEnabled(false);
        GetActiveManager()->SetProcessing(0);
        KillTimer(TIMER_PROGRESS);
        break;

    default:
        KillTimer(TIMER_PROGRESS);
        break;
    }
}

// 0x59E130
void CNIFAlchemyWnd::OnItemUpdated(CIFSlotWithHelp* pSlot)
{
    GetActiveManager()->ResetSlot(pSlot);
    m_pActionButton->SetEnabled(GetActiveManager()->CanStart());
    RefreshStatusText();
}

void CNIFAlchemyWnd::ShowConfirmBox(CIFSlotWithHelp* pSlot, BYTE byMode)
{
    m_pConfirmBox->SetVisible(1);
    m_pConfirmBox->SetOwner(this);
    m_pConfirmBox->ShowAlchemyItem(pSlot);
    m_pConfirmBox->SetMode(byMode);
    POINT pt;
    GetPosition(&pt);
    int x = pt.x;
    GetPosition(&pt);
    m_pConfirmBox->MoveTo(x + kConfirmBoxOffset, pt.y + kConfirmBoxOffset);
    SetTabsEnabled(0);
}

// 0x59F910
void CNIFAlchemyWnd::OnActionClicked()
{
    if ( m_bBusy == 1 )
    {
        m_pActionButton->SetEnabled(false);
        GetActiveManager()->SetProcessing(1);
        if ( s_byActivePage == PAGE_DISJOINTING || s_byActivePage == PAGE_STRENGTHENING )
            SendActiveCancelRequest();
        if ( !m_bEffectPlaying )
        {
            GetActiveManager()->InitializeOperation();
            m_bBusy = 0;
            m_bResultReceived = 0;
            RefreshStatusText();
        }
        return;
    }
    if ( m_bBusy != 0 || g_pCGInterface->m_bCountdownActive || !( g_pLocalPlayer->m_wActiveStates & 1 ) )
        return;

    m_bBusy = 1;
    m_bEffectPlaying = 1;
    switch ( s_byActivePage )
    {
    case PAGE_DISJOINTING:
    case PAGE_MANUFACTURING:
        GetActiveManager()->StartOperation();
        break;

    case PAGE_DISMANTLING:
    {
        // (The original takes the slot from manager 0's map, the same Type1 page.)
        CIFSlotWithHelp* pEquipmentSlot = m_mapManagers[PAGE_DISJOINTING]->GetSlot(1);
        m_pActionButton->SetEnabled(false);
        ShowConfirmBox(pEquipmentSlot, CNIFMiniConfirm::MODE_DISMANTLING);
        break;
    }

    case PAGE_STRENGTHENING:
    {
        CAlchemyMgr* pManager = m_mapManagers[PAGE_STRENGTHENING];
        CIFSlotWithHelp* pIngredientSlot = pManager->GetSlot(1);
        CSOItem ingredient;
        ingredient = *pIngredientSlot->GetSlotObject();
        if ( STypeID(ingredient.GetRefObjData()->wTypeBits).IsTypeId_3_3_10_4() )
        {
            ShowConfirmBox(pManager->GetSlot(0), CNIFMiniConfirm::MODE_REINFORCE);
        }
        else
        {
            CAlchemyMgrReinforce* pReinforce = static_cast<CAlchemyMgrReinforce*>(pManager);
            pReinforce->StartOperation();
            m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
            pReinforce->UpdateEffectPosition();
            int x = pReinforce->m_nEffectX;
            int y = pReinforce->m_nEffectY;
            m_pEffect->SetBlendMode(1);
            m_pEffect->SetVisible(1);
            m_pEffect->SetDecorationProgress(0);
            m_pEffect->MoveToAlias(x, y);
            CNIFEnchantWnd::s_bQuietSuccess = pReinforce->m_byReinforceKind;
            s_reinforceItem = pReinforce->m_snapshotItem;
            s_strReinforceParam = pReinforce->m_strIngredientParam;
            AddTimer(TIMER_EFFECT, TIMER_TICK_MS);
            AddTimer(TIMER_PROGRESS, TIMER_TICK_MS);
            pReinforce->ResetProgress();
            g_pSoundBody->PlayUiSound(L"snd_elixir_use");
        }
        break;
    }

    default:
        break;
    }
}

// 0x59EB20
void CNIFAlchemyWnd::OnAlchemyResult(BYTE bySlot, BYTE byFlags, int nPrevDurability, int nPrevOptLevel)
{
    m_pActionButton->SetEnabled(false);
    m_bFailEffect = 1;
    m_pEffect->SetBlendMode(1);
    m_pEffect->SetDecorationProgress(0);

    CAlchemyMgrReinforce* pReinforce = static_cast<CAlchemyMgrReinforce*>(m_mapManagers[PAGE_STRENGTHENING]);
    CIFSlotWithHelp* pEquipmentSlot = pReinforce->GetSlot(0);
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    if ( CSOItem* pItem = pInventory->GetItemAt(bySlot) )
    {
        pEquipmentSlot->m_slotItem = *pItem;
        pEquipmentSlot->m_slotItem.SetRefItemId(pItem->GetRefItemId());
    }

    if ( byFlags & CNIFEnchantWnd::RESULT_SUCCESS )
    {
        m_pEffect->SetDecorationTexture(LString(s_szEffectSuccess));
        g_pSoundBody->PlayUiSound(L"snd_elixir_success");
        if ( !pReinforce->m_byReinforceKind )
            g_pCGInterface->ShowSystemMessageFormat(0, Text(L"UIIT_MSG_REINFORCERR_SUCCESS"),
                                                    (int)pEquipmentSlot->m_slotItem.GetOptLevel());
    }
    else if ( byFlags & CNIFEnchantWnd::RESULT_FAIL )
    {
        m_pEffect->SetBlendMode(0);
        m_pEffect->SetDecorationTexture(LString(s_szEffectFail));
        g_pSoundBody->PlayUiSound(L"snd_elixir_failure");
        if ( !( byFlags & CNIFEnchantWnd::RESULT_LOSS_MASK ) )
        {
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_REINFORCERR_FAIL"));
        }
        else
        {
            if ( byFlags & CNIFEnchantWnd::RESULT_OPTLEVEL_DOWN )
            {
                int nOptLevel = pEquipmentSlot->m_slotItem.GetOptLevel();
                if ( nOptLevel )
                {
                    if ( !pReinforce->m_byReinforceKind )
                        g_pCGInterface->ShowSystemMessageFormat(0, Text(L"UIIT_MSG_REINFORCERR_FAIL_RESULT_OPTLV_DOWN"),
                                                                nOptLevel,
                                                                (int)pReinforce->m_dwSnapshotOptLevel - nOptLevel);
                }
                else
                {
                    g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_REINFORCERR_FAIL_RESULT_OPTLV_ZERO"));
                }
            }
            if ( byFlags & CNIFEnchantWnd::RESULT_DURABILITY_DOWN )
            {
                int nDurability = pEquipmentSlot->m_slotItem.GetStats()->nDurability;
                g_pCGInterface->ShowSystemMessageFormat(0, Text(L"UIIT_MSG_REINFORCERR_FAILDOWN_DURABILITY"),
                                                        nDurability,
                                                        (int)pReinforce->m_dwSnapshotDurability - nDurability);
            }
        }
    }
    else if ( byFlags & CNIFEnchantWnd::RESULT_BREAKDOWN )
    {
        pEquipmentSlot->ClearSlot();
        m_pEffect->SetBlendMode(0);
        m_pEffect->SetDecorationTexture(LString(s_szEffectFail));
        g_pSoundBody->PlayUiSound(L"snd_elixir_failure");
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_REINFORCERR_BREAKDOWN"));
    }

    if ( byFlags == kResultError )
    {
        m_pEffect->SetBlendMode(0);
        m_pEffect->SetDecorationTexture(LString(s_szEffectFail));
        g_pSoundBody->PlayUiSound(L"snd_elixir_failure");
        pEquipmentSlot->ClearSlot();
        pEquipmentSlot->SetSlotObject(NULL);
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_REINFORCERR_FAIL"));
    }
    else if ( byFlags == CNIFEnchantWnd::RESULT_BREAKDOWN )
    {
        // The broken item is dropped on the page again from its inventory slot.
        pReinforce->m_dwSnapshotOptLevel = nPrevOptLevel;
        pReinforce->m_dwSnapshotDurability = nPrevDurability;
        CIFSlotWithHelp* pInventorySlot = pInventory->GetSlotWnd(bySlot);
        pEquipmentSlot->ClearSlot();
        CGWnd::SetDragWindow(pInventorySlot);
        pEquipmentSlot->DefaultReject(pInventorySlot, 0, 0);
        CGWnd::SetDragWindow(NULL);
    }
}
