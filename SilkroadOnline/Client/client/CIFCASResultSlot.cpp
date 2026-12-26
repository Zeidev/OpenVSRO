#include "CIFCASResultSlot.h"
#include "CGFontTexture.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC848 (registered at 0xD73A10): "CIFCASResultSlot", sizeof 0x3CC, base CIFWnd.
SGWndRuntimeClass g_CIFCASResultSlotRuntimeClass("CIFCASResultSlot", CIFCASResultSlot::CreateObject,
                                                 CIFCASResultSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFCASResultSlot), 0);

namespace
{
    const char* const s_szLayout      = "resinfo\\ifcasresultslot.txt";
    const char* const s_szBarSelect   = "interface\\guild\\gil_bar02_select.ddj";
    const char* const s_szBarDeselect = "interface\\guild\\gil_bar02_deselect.ddj";
}

// 0x7F6390
CIFCASResultSlot::CIFCASResultSlot()   // : CIFWnd() (0x654520)
    : m_dwRequestId(0)
{
}

// 0x7F6430 (scalar deleting 0x7F6570): the three strings, then ~CIFWnd (0x653720).
CIFCASResultSlot::~CIFCASResultSlot()
{
}

// 0x7F6500
CIFCASResultSlot* CIFCASResultSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCASResultSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCASResultSlot();
}

// 0x7F6330
void CIFCASResultSlot::DestroyObject(CIFCASResultSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCASResultSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F6400)
void* CIFCASResultSlot::GetClassMetadataAddress()
{
    return &g_CIFCASResultSlotRuntimeClass;
}

// slot 1 (0x7F6420): the dword at record+0x0C (0xEEC854).
INT_PTR CIFCASResultSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCASResultSlotRuntimeClass.pParent;
}

// slot 10 (0x7F66A0)
char CIFCASResultSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pText = m_resource.FindValueByKey(CONTROL_TEXT, true);
    m_pDate = m_resource.FindValueByKey(CONTROL_DATE, true);
    return 1;
}

// slot 17 (0x7F6350)
char CIFCASResultSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP && m_dwRequestId )
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// 0x7F6590
void CIFCASResultSlot::SetRequestData(DWORD dwRequestId, LWString strText, LWString strDate)
{
    m_dwRequestId = dwRequestId;
    m_strText.assign(strText, 0, LWString::npos);
    m_strDate.assign(strDate, 0, LWString::npos);
    m_pText->FontTexture().SetTruncatedText(m_strText.c_str(), TEXT_WIDTH, 1);
    m_pDate->SetText(m_strDate.c_str());
}

// 0x7F6710
void CIFCASResultSlot::SetSelected(bool bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szBarSelect : s_szBarDeselect), 0, 0);
}
