#include "CIFGrantMagicAttributeSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC9C8 (registered at 0xD73E20): "CIFGrantMagicAttributeSlot", sizeof 0x38C, base CIFSlot.
SGWndRuntimeClass g_CIFGrantMagicAttributeSlotRuntimeClass("CIFGrantMagicAttributeSlot",
                                                           CIFGrantMagicAttributeSlot::CreateObject,
                                                           CIFGrantMagicAttributeSlot::DestroyObject,
                                                           &g_CIFSlotRuntimeClass,
                                                           sizeof(CIFGrantMagicAttributeSlot), 0);

namespace
{
    const char* const s_szLayout      = "resinfo\\ifgrantmagicattributeslot.txt";
    const char* const s_szRowSelected = "interface\\guild\\gil_bar02_select.ddj";
    const char* const s_szRowNormal   = "interface\\guild\\gil_bar02_deselect.ddj";
    const int         CMD_CLICK       = 0;
}

// 0x808910
CIFGrantMagicAttributeSlot::CIFGrantMagicAttributeSlot()   // : CIFSlot() (0x64D490), the code empty
{
}

// 0x808980 (scalar deleting 0x808A50, CTextBoard thunk 0x808960)
CIFGrantMagicAttributeSlot::~CIFGrantMagicAttributeSlot()
{
    // m_strAttribute, then ~CIFSlot (0x64D4C0) - implicit.
}

// 0x8089E0
CIFGrantMagicAttributeSlot* CIFGrantMagicAttributeSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGrantMagicAttributeSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGrantMagicAttributeSlot();
}

// 0x8088B0
void CIFGrantMagicAttributeSlot::DestroyObject(CIFGrantMagicAttributeSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGrantMagicAttributeSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x808950)
void* CIFGrantMagicAttributeSlot::GetClassMetadataAddress()
{
    return &g_CIFGrantMagicAttributeSlotRuntimeClass;
}

// slot 1 (0x808970): the dword at record+0x0C (0xEEC9D4).
INT_PTR CIFGrantMagicAttributeSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGrantMagicAttributeSlotRuntimeClass.pParent;
}

// slot 10 (0x808B70)
char CIFGrantMagicAttributeSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pLabel = m_resource.FindValueByKey(CONTROL_LABEL, true);
    m_strAttribute.clear();
    return 1;
}

// slot 17 (0x8088D0)
char CIFGrantMagicAttributeSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP && m_pLabel->GetText() )
        BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// 0x808A70
LWString* CIFGrantMagicAttributeSlot::GetAttributeCode(LWString* pOut) const
{
    pOut->assign(m_strAttribute, 0, LWString::npos);
    return pOut;
}

// 0x808AB0
void CIFGrantMagicAttributeSlot::SetAttributeText(LWString strText, LWString strCode)
{
    m_pLabel->SetText(strText.c_str());
    m_strAttribute.assign(strCode, 0, LWString::npos);
}

// 0x808BE0
void CIFGrantMagicAttributeSlot::SetSelected(bool bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szRowSelected : s_szRowNormal), 0, 0);
}
