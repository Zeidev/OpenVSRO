#include "CIFApprenticeShipHonorSlot.h"
#include "SGWndRuntimeClass.h"
#include "CTextStringManager.h"                 // g_TextStringManager (UIIT_* texts)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- runtime-class record ---
// 0x00EEC988 (registered at 0xD73D40): "CIFApprenticeShipHonorSlot", sizeof 0x50C, base CIFBarWnd.
SGWndRuntimeClass g_CIFApprenticeShipHonorSlotRuntimeClass("CIFApprenticeShipHonorSlot",
                                                           CIFApprenticeShipHonorSlot::CreateObject,
                                                           CIFApprenticeShipHonorSlot::DestroyObject,
                                                           &g_CIFBarWndRuntimeClass,
                                                           sizeof(CIFApprenticeShipHonorSlot), 0);

namespace
{
    const char* const    s_szLayout      = "resinfo\\ifapprenticeshiphonorslot.txt";
    const char* const    s_szHonorIcon   = "interface\\ifcommon\\com_honor_level_%d.ddj";
    const wchar_t* const s_szLevelText   = L"UIIT_STT_LEVEL_LV";    // off_D986C0
    const wchar_t* const s_szNoGuildText = L"UIIT_STT_NO_GUILD";    // off_D92B3C
}

// 0x807F80
CIFApprenticeShipHonorSlot::CIFApprenticeShipHonorSlot()   // : CIFBarWnd() (0x8146E0)
{
    m_pHonorIcon = NULL;
}

// 0x807FC0 (scalar deleting 0x808070, CTextBoard thunk 0x807FE0)
CIFApprenticeShipHonorSlot::~CIFApprenticeShipHonorSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x808000
CIFApprenticeShipHonorSlot* CIFApprenticeShipHonorSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFApprenticeShipHonorSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFApprenticeShipHonorSlot();
}

// 0x807F60
void CIFApprenticeShipHonorSlot::DestroyObject(CIFApprenticeShipHonorSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFApprenticeShipHonorSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x807FB0)
void* CIFApprenticeShipHonorSlot::GetClassMetadataAddress()
{
    return &g_CIFApprenticeShipHonorSlotRuntimeClass;
}

// slot 1 (0x807FF0): the dword at record+0x0C (0xEEC994).
INT_PTR CIFApprenticeShipHonorSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFApprenticeShipHonorSlotRuntimeClass.pParent;
}

// slot 10 (0x808090)
char CIFApprenticeShipHonorSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pHonorIcon = m_resource.FindValueByKey(CONTROL_HONOR_ICON, true);
    return 1;
}

// 0x808100
void CIFApprenticeShipHonorSlot::SetRow(BYTE byRank, BYTE byHonorLevel, LWString strName, BYTE byLevel,
                                        BYTE bySubLevel, DWORD dwNumber, LWString strGuild)
{
    m_resource.FindValueByKey(CONTROL_RANK, true)->SetText(FormatToStaticWString(L"%d", byRank));

    char szIcon[256];
    StringCchPrintfA(szIcon, sizeof(szIcon), s_szHonorIcon, byHonorLevel);
    LString strIcon(szIcon);
    m_pHonorIcon->SetPrimaryTextureName(strIcon, 0, 0);
    m_pHonorIcon->SetVisible(1);

    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(FormatToStaticWString(L"%s", strName.c_str()));
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(
        FormatToStaticWString(L"%d(%d)%s", byLevel, bySubLevel, g_TextStringManager.GetText(s_szLevelText)->c_str()));
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(FormatToStaticWString(L"%d", dwNumber));

    CIFWnd* pGuild = m_resource.FindValueByKey(CONTROL_GUILD, true);
    if ( !strGuild.empty() )
        pGuild->SetText(FormatToStaticWString(L"%s", strGuild.c_str()));
    else
        pGuild->SetText(FormatToStaticWString(L"%s", g_TextStringManager.GetText(s_szNoGuildText)->c_str()));
}

// 0x808440
void CIFApprenticeShipHonorSlot::ClearRow()
{
    m_resource.FindValueByKey(CONTROL_RANK, true)->SetText(L"");
    m_pHonorIcon->SetPrimaryTextureName(LString(""), 0, 0);
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_GUILD, true)->SetText(L"");
}
