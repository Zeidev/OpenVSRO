#include "CIFGuildLevelUp.h"
#include "CIFStatic.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CCharacterDependentData.h"            // g_charDependentData: the guild
#include "SGuildInfo.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGInterface.h"                        // g_pCGInterface: ToggleGuildLevelUpWnd
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB2A8 (registration call 0xD6E8D0): "CIFGuildLevelUp", sizeof 0x7D8, base CIFFrame.
SGWndRuntimeClass g_CIFGuildLevelUpRuntimeClass("CIFGuildLevelUp", CIFGuildLevelUp::CreateObject,
                                                CIFGuildLevelUp::DestroyObject, &g_CIFFrameRuntimeClass,
                                                sizeof(CIFGuildLevelUp), 0);

// 0xDAFA40: the CIFGuildLevelUp message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFGuildLevelUp, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFGuildLevelUp::OnConfirm)   // 0x707CC0
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFGuildLevelUp::OnCancel)    // 0x707CE0
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifguildlevelup.txt";
    const char* const s_szGuildMark   = "interface\\guild\\gil_mark01.ddj";

    const wchar_t* const s_szLevelFormat = L"UIIT_STT_LV_LEVEL";     // 0xD8C838
    const wchar_t* const s_szGPFormat    = L"%s :  %d GP";           // 0xDAFC3C
    const wchar_t* const s_szGoldFormat  = L"%s :  %I64u %s";        // 0xDAFBE4 holds "%s :  %d %s"
    const wchar_t* const s_szGoldKey     = L"UIIT_STT_GOLD";         // 0xD9209C
    const DWORD FONT_MASK_SLOT           = 5;

    // 0xDAFA44: the GP a level-up from guild level i costs. Entry 0 is the message map's entry
    // pointer that precedes the table (0xEBAF68); level 5 reads the gold table's first dword.
    const DWORD s_adwLevelUpGP[CIFGuildLevelUp::MAX_GUILD_LEVEL + 1] =
    {
        0x00EBAF68, 5400, 50400, 135000, 378000, 0,
    };
    // 0xDAFA58: the gold of a level-up from guild level i as two dwords; level 5 reads the data that
    // follows the table.
    struct SGoldCost
    {
        DWORD dwLow;
        DWORD dwHigh;
    };
    const SGoldCost s_aLevelUpGold[CIFGuildLevelUp::MAX_GUILD_LEVEL + 1] =
    {
        { 0, 0 }, { 3000000, 0 }, { 9000000, 0 }, { 15000000, 0 }, { 21000000, 0 }, { 0, 0x00E24D4C },
    };
}

// 0x707BE0
CIFGuildLevelUp::CIFGuildLevelUp()   // : CIFFrame() (0x8151E0)
{
    m_pControl2 = NULL;
    m_pControl3 = NULL;
}

// 0x707C20 (scalar deleting 0x707D80)
CIFGuildLevelUp::~CIFGuildLevelUp()
{
    // ~CIFFrame (0x815210) - implicit.
}

// 0x707D10
CIFGuildLevelUp* CIFGuildLevelUp::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildLevelUp));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildLevelUp();
}

// 0x707BB0
void CIFGuildLevelUp::DestroyObject(CIFGuildLevelUp* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildLevelUp();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x707C10)
void* CIFGuildLevelUp::GetClassMetadataAddress()
{
    return &g_CIFGuildLevelUpRuntimeClass;
}

// slot 1 (0x707D00): the dword at record+0x0C (0xEEB2B4).
INT_PTR CIFGuildLevelUp::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildLevelUpRuntimeClass.pParent;
}

// slot 3 (0x707BD0)
void* CIFGuildLevelUp::GetSharedDispatchMetadata()
{
    return &g_CIFGuildLevelUpMessageMap;
}

// slot 21 (0x707C90)
int CIFGuildLevelUp::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutControls();
    return 0;   // the original returns LayoutControls' residue
}

// 0x707C40
void CIFGuildLevelUp::LayoutControls()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    m_pDragBar->MoveTo(rc.left + 10, rc.top);
    m_pDragBar->SetExtentAlias(rc.right - 21, 34);
}

// slot 10 (0x707DA0)
char CIFGuildLevelUp::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    RECT rcMargins = { 0, 0, 0, 0 };
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rcBar = { 10, 0, rcWindow.right - 21, 34 };   // {x, y, cx, cy}
    m_pDragBar = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcBar, CONTROL_DRAG_BAR, 0));
    m_pDragBar->SetClientMargins(&rcMargins);
    m_pDragBar->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragBar->SetLayoutValue1(1);
    m_pDragBar->SetLayoutValue2(0);

    m_pControl2  = m_resource.FindValueByKey(CONTROL_2, true);
    m_pControl3  = m_resource.FindValueByKey(CONTROL_3, true);
    m_pMark      = m_resource.FindValueByKey(CONTROL_MARK, true);
    m_pName      = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pLevel     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pCondition = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_CONDITION, true));
    m_pGP        = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GP, true));
    m_pGold      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GOLD, true));
    m_pQuestion  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_QUESTION, true));
    m_pControl2->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);
    m_pControl3->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);
    m_pLevel->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);
    m_pName->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);

    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    const BYTE byLevel = pGuild->byLevel;
    m_pMark->SetPrimaryTextureName(LString(s_szGuildMark), 0, 0);
    m_pName->SetText(pGuild->strName.c_str());
    m_pLevel->SetTextFormatted(g_TextStringManager.GetText(s_szLevelFormat)->c_str(), byLevel);

    // The mark left of the centred name, the level right of it (the original takes the centre as
    // x + (cx - x) / 2).
    RECT rcName;   // {x, y, cx, cy}
    m_pName->GetRect(&rcName);
    const int nCentre = rcName.left + rcName.right / 2;
    const int nHalfName = m_pName->m_fontTexture.GetTextWidth() / 2;
    m_pMark->MoveTo(nCentre - nHalfName - 18, rcName.top - 2);
    m_pLevel->MoveTo(nHalfName + nCentre + 20, rcName.top);

    const int nNextLevel = byLevel + 1 >= MAX_GUILD_LEVEL ? MAX_GUILD_LEVEL : byLevel + 1;
    m_pCondition->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_LEVEL_UP_CONDITION")->c_str(), nNextLevel);
    m_pGP->SetTextFormatted(s_szGPFormat, g_TextStringManager.GetText(L"UIIT_STT_NEED_GP")->c_str(),
                            s_adwLevelUpGP[byLevel]);
    // The 64-bit gold through %I64u (the original's "%d %s" reads the high dword as the string).
    const unsigned __int64 qwGold = ((unsigned __int64)s_aLevelUpGold[byLevel].dwHigh << 32)
                                    | s_aLevelUpGold[byLevel].dwLow;
    m_pGold->SetTextFormatted(s_szGoldFormat, g_TextStringManager.GetText(L"UIIT_STT_CIRCULATION_NEEDMONEY")->c_str(),
                              qwGold, g_TextStringManager.GetText(s_szGoldKey)->c_str());
    m_pQuestion->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_MSG_QUESTION_GUILD_LEVEL_UP")->c_str(),
                                  pGuild->strName.c_str(), nNextLevel);
    return 1;
}

// 0x707CC0 (the request is the inlined 0x707CB0)
void CIFGuildLevelUp::OnConfirm()
{
    g_InterfaceNetSender.SendRequest70FA();
    g_pCGInterface->ToggleGuildLevelUpWnd(0);
}

// 0x707CE0
void CIFGuildLevelUp::OnCancel()
{
    g_pCGInterface->ToggleGuildLevelUpWnd(0);
}
