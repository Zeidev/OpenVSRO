#include "CIFNewItemMallConfirmSlot.h"
#include "CNewItemMallConfirmBuy.h"
#include "CIFEdit.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC608 (registered at 0xD72C30): "CIFNewItemMallConfirmSlot", sizeof 0x380, base CIFWnd.
SGWndRuntimeClass g_CIFNewItemMallConfirmSlotRuntimeClass("CIFNewItemMallConfirmSlot",
                                                          CIFNewItemMallConfirmSlot::CreateObject,
                                                          CIFNewItemMallConfirmSlot::DestroyObject,
                                                          &g_CIFWndRuntimeClass,
                                                          sizeof(CIFNewItemMallConfirmSlot), 0);

// 0xDCC208: the CIFNewItemMallConfirmSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemMallConfirmSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFNewItemMallConfirmSlot::OnPointButton)   // 0x7D9A50
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\ifnewitemmallconfirmslot.txt";
    const DWORD kValueEditStyle  = 128;
    const int   kPointCaptionShift = 15;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x7D92D0
CIFNewItemMallConfirmSlot::CIFNewItemMallConfirmSlot()   // : CIFWnd() (0x654520)
    : m_pConfirmPoint(NULL)
{
    // m_pPointButton is set by OnCreate, as in the original.
}

// 0x7D9310 (scalar deleting 0x7D9400): ~CIFWnd (0x653720).
CIFNewItemMallConfirmSlot::~CIFNewItemMallConfirmSlot()
{
}

// 0x7D9390
CIFNewItemMallConfirmSlot* CIFNewItemMallConfirmSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallConfirmSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallConfirmSlot();
}

// 0x7D92A0
void CIFNewItemMallConfirmSlot::DestroyObject(CIFNewItemMallConfirmSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallConfirmSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D9300)
void* CIFNewItemMallConfirmSlot::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallConfirmSlotRuntimeClass;
}

// slot 1 (0x7D9380): the dword at record+0x0C (0xEEC614).
INT_PTR CIFNewItemMallConfirmSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallConfirmSlotRuntimeClass.pParent;
}

// slot 3 (0x7D92C0)
void* CIFNewItemMallConfirmSlot::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemMallConfirmSlotMessageMap;
}

// slot 10 (0x7D9880)
char CIFNewItemMallConfirmSlot::OnCreate(int /*nParam*/)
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

// 0x7D9420
void CIFNewItemMallConfirmSlot::SetRow(UINT nKind, __int64 llValue)
{
    CIFWnd* pCaption = m_resource.FindValueByKey(CONTROL_CAPTION, true);
    CIFWnd* pUnit = m_resource.FindValueByKey(CONTROL_UNIT, true);
    CIFEdit* pValue = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true));
    const wchar_t* pszUnit;
    switch ( nKind )
    {
    case ROW_PRICE:
        pCaption->SetText(Text(L"UIIT_CTL_WARENETWORK_RESULT_PRICE"));
        pUnit->SetText(Text(L"UIIT_STT_GOLD"));
        pCaption->SetVisible(1);
        pUnit->SetVisible(1);
        pValue->SetNumberText(llValue, false);
        pValue->SetVisible(1);
        return;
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
    {
        pCaption->SetText(Text(L"UIIT_CTL_SILK_INQUIRY_POINT"));
        RECT rcCaption;   // {x, y, cx, cy}
        pCaption->GetRect(&rcCaption);
        pCaption->MoveTo(rcCaption.left - kPointCaptionShift, rcCaption.top);
        pUnit->SetText(Text(L"UIIT_STT_SILKMALL_P_POINT"));
        pCaption->SetVisible(1);
        pUnit->SetVisible(1);
        pValue->SetTextFormatted(L"%d", (int)llValue);   // %d of the 64-bit value: its low dword
        pValue->SetVisible(1);
        m_pPointButton->SetVisible(1);
        return;
    }
    case ROW_HONOR_POINT:
        pCaption->SetText(Text(L"UIIT_STT_TC_HONOR_POINT"));
        pszUnit = L"UIIT_STT_SILKMALL_P_POINT";
        break;
    case ROW_INVENTORY_SPACE:
        pCaption->SetText(Text(L"UIIT_STT_SILKMALL_INVENTORY_MOD"));
        pszUnit = L"UIIT_STT_SILKMALL_INVENTORY_SPACE";
        break;
    default:
        return;
    }
    pUnit->SetText(Text(pszUnit));
    pCaption->SetVisible(1);
    pUnit->SetVisible(1);
    pValue->SetTextFormatted(L"%d", (int)llValue);   // %d of the 64-bit value: its low dword
    pValue->SetVisible(1);
}

// 0x7D9330
void CIFNewItemMallConfirmSlot::SetValue(__int64 llValue)
{
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_VALUE, true))->SetNumberText(llValue, false);
    m_resource.FindValueByKey(CONTROL_VALUE, true)->SetVisible(1);
}

// 0x7D9980
void CIFNewItemMallConfirmSlot::ShowConfirmPoint(BYTE bShow)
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

// 0x7D9A20
void CIFNewItemMallConfirmSlot::ConfirmPoints(int nPoints)
{
    static_cast<CNewItemMallConfirmBuy*>(GetParent())->SetSelectedPoints((__int64)nPoints);
    ShowConfirmPoint(0);
}

// 0x7D9A50
void CIFNewItemMallConfirmSlot::OnPointButton()
{
    ShowConfirmPoint(1);
}
