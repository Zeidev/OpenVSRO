#include "CIFFortressWarApplyWndSlot.h"
#include "CIFButton.h"                          // SetEnabled
#include "CIFMessageBox.h"
#include "CIF_NPCWindow.h"                      // GetNpcUniqueId
#include "CGInterface.h"                        // g_pCGInterface (simple message boxes)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (fortress names)
#include "CCharacterDependentData.h"            // g_charDependentData (the guild)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBE20 (registered at 0xD70AB0): "CIFFortressWarApplyWndSlot", sizeof 0x478, base CIFSlot.
SGWndRuntimeClass g_CIFFortressWarApplyWndSlotRuntimeClass("CIFFortressWarApplyWndSlot",
                                                           CIFFortressWarApplyWndSlot::CreateObject,
                                                           CIFFortressWarApplyWndSlot::DestroyObject,
                                                           &g_CIFSlotRuntimeClass,
                                                           sizeof(CIFFortressWarApplyWndSlot), 0);

// 0xDB702C: the CIFFortressWarApplyWndSlot message map (filled by a dynamic initializer).
BEGIN_MSGMAP(CIFFortressWarApplyWndSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 602, 602, MSGSIG_V, CIFFortressWarApplyWndSlot::OnApplyClicked)                      // 0x763940
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFFortressWarApplyWndSlot::OnSimpleMsgBoxResult)   // 0x763B00
END_MSGMAP()

// 0x653A20 (index FormatWString, cdecl): *pOut = the formatted text; returns pOut.
extern LWString* __cdecl FormatWString(LWString* pOut, const wchar_t* pszFormat, ...);

namespace
{
    const char* const s_szLayout     = "resinfo\\iffortresswarapplywndslot.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFFortressWarApplyWndSlot.cpp";
    const char* const s_szBoxTypeParam = "simple_msgbox_type";
    // The application requests (SUIEventInfo::byType).
    const BYTE        REQUEST_APPLY        = 7;
    const BYTE        REQUEST_APPLY_CANCEL = 8;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x763A60
CIFFortressWarApplyWndSlot::CIFFortressWarApplyWndSlot()   // : CIFSlot() (0x64D490), m_request (0x565EC0)
    : m_pApplyButton(NULL)   // (not cleared by the original; set by OnCreate)
    , m_pGuildName(NULL)
    , m_pFortressName(NULL)
    , m_byState(STATE_OCCUPY_APPLY)
    , m_pMsgBox(NULL)
    , m_dwFortressId(0)
    , m_dwMsgBoxId(0)
{
    m_request.Reset();
}

// 0x763990 (scalar deleting 0x7639F0)
CIFFortressWarApplyWndSlot::~CIFFortressWarApplyWndSlot()
{
    // m_request (0x565C70) and ~CIFSlot (0x64D4C0) - implicit.
}

// 0x763CC0
CIFFortressWarApplyWndSlot* CIFFortressWarApplyWndSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressWarApplyWndSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressWarApplyWndSlot();
}

// 0x762F70
void CIFFortressWarApplyWndSlot::DestroyObject(CIFFortressWarApplyWndSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressWarApplyWndSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7639C0)
void* CIFFortressWarApplyWndSlot::GetClassMetadataAddress()
{
    return &g_CIFFortressWarApplyWndSlotRuntimeClass;
}

// slot 1 (0x7639E0): the dword at record+0x0C (0xEEBE2C).
INT_PTR CIFFortressWarApplyWndSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressWarApplyWndSlotRuntimeClass.pParent;
}

// slot 3 (0x762F90)
void* CIFFortressWarApplyWndSlot::GetSharedDispatchMetadata()
{
    return &g_CIFFortressWarApplyWndSlotMessageMap;
}

// slot 10 (0x7638A0)
char CIFFortressWarApplyWndSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pGuildName    = m_resource.FindValueByKey(CONTROL_GUILD_NAME, true);
    m_pFortressName = m_resource.FindValueByKey(CONTROL_FORTRESS_NAME, true);
    m_pApplyButton  = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_APPLY, true));
    m_pApplyButton->SetVisible(0);
    m_byState = STATE_OCCUPY_APPLY;
    return 1;
}

// 0x762FA0
void CIFFortressWarApplyWndSlot::CloseMessageBox()
{
    if ( m_dwMsgBoxId )
    {
        if ( g_pCGInterface->GetSimpleMsgBox(m_dwMsgBoxId) != m_pMsgBox
             && !BSAssertDialog(302, s_szSourceFile, "pSimpleMsgBox == m_pMsgBox") )
            __debugbreak();
        g_pCGInterface->CloseSimpleMsgBox(m_dwMsgBoxId);
        m_dwMsgBoxId = 0;
        m_pMsgBox = NULL;
    }
    else if ( m_pMsgBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMsgBox);
        m_pMsgBox = NULL;
    }
}

// 0x763030
void CIFFortressWarApplyWndSlot::SetFortressId(DWORD dwFortressId)
{
    m_dwFortressId = dwFortressId;
    const LWString strOwnerGuild = g_GlobalDataManager.GetFortressGuildName((BYTE)dwFortressId);
    if ( m_pGuildName )
        m_pGuildName->SetText(strOwnerGuild.c_str());
    if ( m_pFortressName )
        m_pFortressName->SetText(g_GlobalDataManager.GetSiegeFortressName(m_dwFortressId).c_str());
    m_pApplyButton->SetVisible(1);
    m_byState = STATE_OCCUPY_APPLY;

    // Only a guild that owns no fortress may apply; the caption follows the guild's application.
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    const wchar_t* pszCaptionKey;
    if ( m_request.byField21 )
    {
        if ( m_request.dwField24 == dwFortressId )
        {
            // Applied for this fortress: the cancellation.
            m_pApplyButton->SetEnabled(g_GlobalDataManager.FindFortressIdByGuildName(pGuild->strName) == 0);
            if ( m_request.byField28 )
            {
                m_byState = STATE_UNION_APPLY_CANCEL;
                pszCaptionKey = L"UIIT_CTL_FORT_OFFICAL_UNIONAPPLY_CANCEL";
            }
            else
            {
                m_byState = STATE_OCCUPY_APPLY_CANCEL;
                pszCaptionKey = L"UIIT_CTL_FORT_OFFICAL_OCCUPYAPPLY_CANCEL";
            }
        }
        else
        {
            // Applied for another fortress.
            m_pApplyButton->SetEnabled(false);
            if ( g_charDependentData.IsAllianceGuildName(strOwnerGuild) )
            {
                m_byState = STATE_UNION_APPLY;
                pszCaptionKey = L"UIIT_CTL_FORT_OFFICAL_UNIONAPPLY";
            }
            else
            {
                m_byState = STATE_OCCUPY_APPLY;
                pszCaptionKey = L"UIIT_CTL_FORT_OFFICAL_OCCUPYAPPLY";
            }
        }
    }
    else
    {
        m_pApplyButton->SetEnabled(g_GlobalDataManager.FindFortressIdByGuildName(pGuild->strName) == 0);
        // An allied (or the own) owner guild: a union application.
        if ( g_charDependentData.IsAllianceGuildName(strOwnerGuild) || pGuild->strName == strOwnerGuild )
        {
            m_byState = STATE_UNION_APPLY;
            pszCaptionKey = L"UIIT_CTL_FORT_OFFICAL_UNIONAPPLY";
        }
        else
        {
            m_byState = STATE_OCCUPY_APPLY;
            pszCaptionKey = L"UIIT_CTL_FORT_OFFICAL_OCCUPYAPPLY";
        }
    }
    m_pApplyButton->SetText(Text(pszCaptionKey));
}

// 0x7632F0
CIFMessageBox* CIFFortressWarApplyWndSlot::ShowApplicationConfirmation(BYTE byBoxType)
{
    LWString strText;
    if ( m_pMsgBox )
        CloseMessageBox();

    const wchar_t* pszTextKey;
    switch ( byBoxType )
    {
    case BOX_OCCUPY_APPLY:        pszTextKey = L"UIIT_MSG_FORT_OFFICIAL_WARAPPLY_WINDOW";          break;
    case BOX_UNION_APPLY:         pszTextKey = L"UIIT_MSG_FORT_OFFICIAL_UNIONAPPLY_WINDOW";        break;
    case BOX_OCCUPY_APPLY_CANCEL: pszTextKey = L"UIIT_MSG_FORT_OFFICIAL_WARAPPLY_CANCEL_WINDOW";   break;
    case BOX_UNION_APPLY_CANCEL:  pszTextKey = L"UIIT_MSG_FORT_OFFICIAL_UNIONAPPLY_CANCEL_WINDOW"; break;
    default:                      pszTextKey = NULL;                                              break;
    }

    if ( pszTextKey )
    {
        const LWString strFortress = g_GlobalDataManager.GetSiegeFortressName(m_dwFortressId);
        LWString strFormatted;
        if ( byBoxType == BOX_OCCUPY_APPLY )
            FormatWString(&strFormatted, Text(pszTextKey), strFortress.c_str(),
                          g_GlobalDataManager.GetSiegeFortressValue98(m_dwFortressId));
        else
            FormatWString(&strFormatted, Text(pszTextKey), strFortress.c_str());
        strText = strFormatted;

        m_pMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL);
        m_pMsgBox->SetTextBoxLayout(0, 1);
    }

    if ( m_pMsgBox )
    {
        m_pMsgBox->SetParam(s_szBoxTypeParam, byBoxType);
        m_dwMsgBoxId = m_pMsgBox->m_dwPayloadWndId;
    }
    return m_pMsgBox;
}

// 0x763760
LWString CIFFortressWarApplyWndSlot::GetGuildName()
{
    // (Without the control the original builds the text from NULL.)
    return LWString(m_pGuildName ? m_pGuildName->GetText() : L"");
}

// 0x763800
LWString CIFFortressWarApplyWndSlot::GetFortressName()
{
    return LWString(m_pFortressName ? m_pFortressName->GetText() : L"");
}

// 0x763940
void CIFFortressWarApplyWndSlot::OnApplyClicked()
{
    switch ( m_byState )
    {
    case STATE_OCCUPY_APPLY:        ShowApplicationConfirmation(BOX_OCCUPY_APPLY);        break;
    case STATE_OCCUPY_APPLY_CANCEL: ShowApplicationConfirmation(BOX_OCCUPY_APPLY_CANCEL); break;
    case STATE_UNION_APPLY:         ShowApplicationConfirmation(BOX_UNION_APPLY);         break;
    case STATE_UNION_APPLY_CANCEL:  ShowApplicationConfirmation(BOX_UNION_APPLY_CANCEL);  break;
    }
}

// 0x763A10
void CIFFortressWarApplyWndSlot::SetApplicationInfo(const SUIEventInfo* pInfo)
{
    if ( (BYTE)(pInfo->byType - 6) > 2 )
        return;
    m_request.Reset();
    m_request.byType    = pInfo->byType;
    m_request.byField21 = pInfo->byField21;
    if ( m_request.byField21 )
    {
        m_request.dwField24 = pInfo->dwField24;
        m_request.byField28 = pInfo->byField28;
    }
}

// 0x763B00
int CIFFortressWarApplyWndSlot::OnSimpleMsgBoxResult(DWORD dwBoxId, int nResult)
{
    if ( dwBoxId != m_dwMsgBoxId && !BSAssertDialog(321, s_szSourceFile, "wParam == m_dwSimpleMsgBoxID") )
        __debugbreak();
    if ( g_pCGInterface->GetSimpleMsgBox(dwBoxId) != m_pMsgBox
         && !BSAssertDialog(323, s_szSourceFile, "pMsgBox == m_pMsgBox") )
        __debugbreak();

    if ( nResult == 1 )
    {
        const DWORD dwBoxType = (DWORD)m_pMsgBox->GetParam(s_szBoxTypeParam);
        CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
        const DWORD dwNpcId = pNpcWindow->GetNpcUniqueId();   // inline 0x704080
        SUIEventInfo request;
        if ( dwNpcId )
        {
            request.dwField00 = dwNpcId;
            switch ( dwBoxType )
            {
            case BOX_OCCUPY_APPLY:
                request.byType = REQUEST_APPLY;          request.dwSenderId = m_dwFortressId;
                request.byField28 = 0;
                g_InterfaceNetSender.SendUIEvent(&request);
                break;
            case BOX_UNION_APPLY:
                request.byType = REQUEST_APPLY;          request.dwSenderId = m_dwFortressId;
                request.byField28 = 1;
                g_InterfaceNetSender.SendUIEvent(&request);
                break;
            case BOX_OCCUPY_APPLY_CANCEL:
                request.byType = REQUEST_APPLY_CANCEL;   request.dwSenderId = m_dwFortressId;
                request.byField28 = 0;
                g_InterfaceNetSender.SendUIEvent(&request);
                break;
            case BOX_UNION_APPLY_CANCEL:
                request.byType = REQUEST_APPLY_CANCEL;   request.dwSenderId = m_dwFortressId;
                request.byField28 = 1;
                g_InterfaceNetSender.SendUIEvent(&request);
                break;
            }
        }
    }
    CloseMessageBox();
    return 1;
}
