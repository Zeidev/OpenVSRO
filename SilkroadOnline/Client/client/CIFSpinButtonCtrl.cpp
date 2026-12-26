#include "CIFSpinButtonCtrl.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE98C8 (registered at 0xD6B4C0): "CIFSpinButtonCtrl", sizeof 0x384, base CIFWnd.
SGWndRuntimeClass g_CIFSpinButtonCtrlRuntimeClass("CIFSpinButtonCtrl", CIFSpinButtonCtrl::CreateObject,
                                                  CIFSpinButtonCtrl::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFSpinButtonCtrl), 0);

// 0xD9F094: the CIFSpinButtonCtrl message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSpinButtonCtrl, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFSpinButtonCtrl::OnDecrement)   // 0x658120
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFSpinButtonCtrl::OnIncrement)   // 0x658160
END_MSGMAP()

namespace
{
    const char* const s_szLayout     = "resinfo\\ifspincontrol.txt";
    const char* const s_szBackground = "interface\\store\\str_slot_02.ddj";
}

// 0x657F30: the value label is left as it is.
CIFSpinButtonCtrl::CIFSpinButtonCtrl()   // : CIFWnd() (0x654520)
    : m_pDecrementButton(NULL),
      m_pIncrementButton(NULL),
      m_pValueText(NULL),       // the original leaves +0x374 unset; OnCreate sets it
      m_nMaximum(1),
      m_nMinimum(0),
      m_nValue(0)
{
}

// 0x657F80 (scalar deleting 0x658100, CTextBoard thunk 0x658070)
CIFSpinButtonCtrl::~CIFSpinButtonCtrl()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x658090
CIFSpinButtonCtrl* CIFSpinButtonCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSpinButtonCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSpinButtonCtrl();
}

// 0x657F00
void CIFSpinButtonCtrl::DestroyObject(CIFSpinButtonCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSpinButtonCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x657F70)
void* CIFSpinButtonCtrl::GetClassMetadataAddress()
{
    return &g_CIFSpinButtonCtrlRuntimeClass;
}

// slot 1 (0x658080): the dword at record+0x0C (0xEE98D4).
INT_PTR CIFSpinButtonCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSpinButtonCtrlRuntimeClass.pParent;
}

// slot 3 (0x657F20)
void* CIFSpinButtonCtrl::GetSharedDispatchMetadata()
{
    return &g_CIFSpinButtonCtrlMessageMap;
}

// slot 17 (0x657FA0)
char CIFSpinButtonCtrl::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// slot 10 (0x6581A0)
char CIFSpinButtonCtrl::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pValueText       = m_resource.FindValueByKey(CONTROL_VALUE, true);
    m_pDecrementButton = m_resource.FindValueByKey(CONTROL_DECREMENT, true);
    m_pIncrementButton = m_resource.FindValueByKey(CONTROL_INCREMENT, true);
    SetPrimaryTextureName(LString(s_szBackground), 0, 0);

    // The original formats the label here and then once more through UpdateValueText.
    UpdateValueText();
    UpdateValueText();
    return 1;
}

// 0x657FB0
void CIFSpinButtonCtrl::UpdateValueText()
{
    wchar_t szValue[8];
    swprintf_s(szValue, 8, L"%d", m_nValue + 1);
    m_pValueText->SetText(szValue);
}

void CIFSpinButtonCtrl::NotifyParent()
{
    CGWnd::s_pMessageSender = NULL;
    BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
}

// 0x658120
void CIFSpinButtonCtrl::OnDecrement()
{
    if ( m_nValue > m_nMinimum )
    {
        --m_nValue;
        UpdateValueText();
        NotifyParent();
    }
}

// 0x658160
void CIFSpinButtonCtrl::OnIncrement()
{
    if ( m_nValue < m_nMaximum )
    {
        ++m_nValue;
        UpdateValueText();
        NotifyParent();
    }
}
