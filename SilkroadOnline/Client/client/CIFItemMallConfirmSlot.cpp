#include "CIFItemMallConfirmSlot.h"
#include "CIFEdit.h"
#include "CItemMallConfirmBuy.h"             // SetSelectedPoints
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC308 (registered at 0xD72100): "CIFItemMallConfirmSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallConfirmSlotRuntimeClass("CIFItemMallConfirmSlot",
                                                       CIFItemMallConfirmSlot::CreateObject,
                                                       CIFItemMallConfirmSlot::DestroyObject,
                                                       &g_CIFWndRuntimeClass,
                                                       sizeof(CIFItemMallConfirmSlot), 0);

// 0xDC9120: the CIFItemMallConfirmSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFItemMallConfirmSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFItemMallConfirmSlot::OnPointButton)   // 0x7C2100
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifitemmallconfirmslot.txt";
    const DWORD       kValueEditStyle = 128;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The caption keys of the token rows (ROW_TOKEN_1 .. ROW_TOKEN_4).
    const wchar_t* const s_apszTokenCaptions[4] =
    {
        L"SN_ITEM_ETC_SD_TOKEN_01", L"SN_ITEM_ETC_SD_TOKEN_02", L"SN_ITEM_ETC_SD_TOKEN_03",
        L"SN_ITEM_ETC_SD_TOKEN_04",
    };
}

// 0x7C1920
CIFItemMallConfirmSlot::CIFItemMallConfirmSlot()   // : CIFWnd() (0x654520)
    : m_pConfirmPoint(NULL)
{
    // m_pPointButton is set by OnCreate, as in the original.
}

// 0x7C1960 (scalar deleting 0x7C1A60): ~CIFWnd (0x653720).
CIFItemMallConfirmSlot::~CIFItemMallConfirmSlot()
{
}

// 0x7C19F0
CIFItemMallConfirmSlot* CIFItemMallConfirmSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallConfirmSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallConfirmSlot();
}

// 0x7C18F0
void CIFItemMallConfirmSlot::DestroyObject(CIFItemMallConfirmSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallConfirmSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C1950)
void* CIFItemMallConfirmSlot::GetClassMetadataAddress()
{
    return &g_CIFItemMallConfirmSlotRuntimeClass;
}

// slot 1 (0x7C19E0): the dword at record+0x0C (0xEEC314).
INT_PTR CIFItemMallConfirmSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallConfirmSlotRuntimeClass.pParent;
}

// slot 3 (0x7C1910)
void* CIFItemMallConfirmSlot::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallConfirmSlotMessageMap;
}

// slot 10 (0x7C1F30)
char CIFItemMallConfirmSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("PointButton"), this);
    m_resource.FindValueByKey(CONTROL_CAPTION, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_UNIT, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_POINT_BUTTON, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_VALUE, true)->SetVisible(0);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true))->AddEditStyle(kValueEditStyle);
    m_pPointButton = m_resource.FindValueByKey(CONTROL_POINT_BUTTON, true);
    m_pPointButton->SetVisible(0);
    return 1;
}

// 0x7C1980
void CIFItemMallConfirmSlot::SetValue(__int64 llValue)
{
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true))->SetTextFormatted(L"%I64d", llValue);
    m_resource.FindValueByKey(CONTROL_VALUE, true)->SetVisible(1);
}

// 0x7C1A80
void CIFItemMallConfirmSlot::SetRow(UINT nKind, __int64 llValue)
{
    CIFWnd* pCaption = m_resource.FindValueByKey(CONTROL_CAPTION, true);
    const wchar_t* pszUnit;
    switch ( nKind )
    {
    case ROW_PRICE:
        pCaption->SetText(Text(L"UIIT_CTL_WARENETWORK_RESULT_PRICE"));
        pszUnit = L"UIIT_STT_GOLD";
        break;
    case ROW_SILK:
        pCaption->SetText(Text(L"UIIT_STT_SILKMALL_SILK"));
        pszUnit = L"UIIT_STT_ROLL_OF_CLOTH";
        break;
    case ROW_GIFT_SILK:
        pCaption->SetText(Text(L"UIIT_CTL_SILK_INQUIRY_GIFT_SILK"));
        pszUnit = L"UIIT_STT_ROLL_OF_CLOTH";
        break;
    case ROW_GUILD_POINT:
        pCaption->SetText(Text(L"UIIT_STT_GUILD_POINT"));
        pszUnit = L"UIIT_STT_GUILD_POINT_GP";
        break;
    case ROW_SILK_POINT:
        pCaption->SetText(Text(L"UIIT_CTL_SILK_INQUIRY_POINT"));
        m_resource.FindValueByKey(CONTROL_UNIT, true)->SetText(Text(L"UIIT_STT_SILKMALL_P_POINT"));
        m_resource.FindValueByKey(CONTROL_CAPTION, true)->SetVisible(1);
        m_resource.FindValueByKey(CONTROL_UNIT, true)->SetVisible(1);
        static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true))->SetTextFormatted(L"%I64d", llValue);
        m_resource.FindValueByKey(CONTROL_VALUE, true)->SetVisible(1);
        m_pPointButton->SetVisible(1);
        return;
    case ROW_HONOR_POINT:
        pCaption->SetText(Text(L"UIIT_STT_TC_HONOR_POINT"));
        pszUnit = L"UIIT_STT_SILKMALL_P_POINT";
        break;
    case ROW_TOKEN_1:
    case ROW_TOKEN_1 + 1:
    case ROW_TOKEN_1 + 2:
    case ROW_TOKEN_4:
        pCaption->SetText(Text(s_apszTokenCaptions[nKind - ROW_TOKEN_1]));
        pszUnit = L"UIIT_STT_UNIT";
        break;
    case ROW_ARENA_HONOR_MEDAL:
        pCaption->SetText(Text(L"UIIT_MSG_ARENA_HONORMEDAL"));
        m_resource.FindValueByKey(CONTROL_UNIT, true)->SetText(Text(L"UIIT_STT_UNIT"));
        m_resource.FindValueByKey(CONTROL_CAPTION, true)->SetVisible(1);
        m_resource.FindValueByKey(CONTROL_UNIT, true)->SetVisible(1);
        // %d of the 64-bit value: its low dword.
        static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true))->SetTextFormatted(L"%d", (int)llValue);
        m_resource.FindValueByKey(CONTROL_VALUE, true)->SetVisible(1);
        return;
    default:
        return;
    }
    m_resource.FindValueByKey(CONTROL_UNIT, true)->SetText(Text(pszUnit));
    m_resource.FindValueByKey(CONTROL_CAPTION, true)->SetVisible(1);
    m_resource.FindValueByKey(CONTROL_UNIT, true)->SetVisible(1);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true))->SetTextFormatted(L"%I64d", llValue);
    m_resource.FindValueByKey(CONTROL_VALUE, true)->SetVisible(1);
}

// 0x7C2030
void CIFItemMallConfirmSlot::ShowConfirmPoint(BYTE bShow)
{
    if ( bShow )
    {
        m_resource.CreateControlsFromLayout(LString("ConfirmPoint"), this);
        m_pConfirmPoint = m_resource.FindValueByKey(CONTROL_CONFIRM_POINT, true);
        m_pConfirmPoint->AddToTopLevelList();
    }
    else
    {
        m_resource.DestroyControlsFromLayout(LString("ConfirmPoint"));
        m_pConfirmPoint = NULL;
    }
}

// 0x7C20D0
void CIFItemMallConfirmSlot::OnPointAmountSelected(int nPoints)
{
    static_cast<CItemMallConfirmBuy*>(GetParent())->SetSelectedPoints((__int64)nPoints);   // 0x7C4D20
    ShowConfirmPoint(0);
}

// 0x7C2100
void CIFItemMallConfirmSlot::OnPointButton()
{
    ShowConfirmPoint(1);
}
