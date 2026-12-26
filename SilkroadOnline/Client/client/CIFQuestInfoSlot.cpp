#include "CIFQuestInfoSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB888 (registration call 0xD6FA10): "CIFQuestInfoSlot", sizeof 0x36C, base CIFWnd.
SGWndRuntimeClass g_CIFQuestInfoSlotRuntimeClass("CIFQuestInfoSlot", CIFQuestInfoSlot::CreateObject,
                                                 CIFQuestInfoSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFQuestInfoSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifquestinfoslot.txt";
}

// 0x731C00
CIFQuestInfoSlot::CIFQuestInfoSlot()   // : CIFWnd() (0x654520)
{
}

// 0x731C30 (scalar deleting 0x731CE0)
CIFQuestInfoSlot::~CIFQuestInfoSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x731C70
CIFQuestInfoSlot* CIFQuestInfoSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestInfoSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestInfoSlot();
}

// 0x731BE0
void CIFQuestInfoSlot::DestroyObject(CIFQuestInfoSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestInfoSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x731C20)
void* CIFQuestInfoSlot::GetClassMetadataAddress()
{
    return &g_CIFQuestInfoSlotRuntimeClass;
}

// slot 1 (0x731C60): the dword at record+0x0C (0xEEB894).
INT_PTR CIFQuestInfoSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestInfoSlotRuntimeClass.pParent;
}

// slot 10 (0x731DD0)
char CIFQuestInfoSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x731D00
void CIFQuestInfoSlot::SetQuestText(const LWString& strName, const LWString& strText1, const LWString& strText2)
{
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(g_TextStringManager.GetText(strName)->c_str());
    m_resource.FindValueByKey(CONTROL_TEXT_1, true)->SetText(g_TextStringManager.GetText(strText1)->c_str());
    m_resource.FindValueByKey(CONTROL_TEXT_2, true)->SetText(g_TextStringManager.GetText(strText2)->c_str());
}
