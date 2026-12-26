#include "CIFMultiLetterSlot.h"
#include "CIFCheckBox.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"
#include "CCharacterDependentData.h"            // GetKindredIconPath
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB488 (registered at 0xD6F100): "CIFMultiLetterSlot", sizeof 0x390, base CIFWnd.
SGWndRuntimeClass g_CIFMultiLetterSlotRuntimeClass("CIFMultiLetterSlot", CIFMultiLetterSlot::CreateObject, CIFMultiLetterSlot::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFMultiLetterSlot), 0);

// 0xDB130C: the CIFMultiLetterSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFMultiLetterSlot, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifmultiletterslot.txt";
    const BOOL KINDRED_ICON_OPTION = 1;
}

// 0x7120E0
CIFMultiLetterSlot::CIFMultiLetterSlot()   // : CIFWnd() (0x654520)
{
    m_pCheckBox = NULL;
}

// 0x712150: ~CIFWnd (0x653720).
CIFMultiLetterSlot::~CIFMultiLetterSlot()
{
}

// 0x7121B0
CIFMultiLetterSlot* CIFMultiLetterSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMultiLetterSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMultiLetterSlot();
}

// 0x712010
void CIFMultiLetterSlot::DestroyObject(CIFMultiLetterSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMultiLetterSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x712120)
void* CIFMultiLetterSlot::GetClassMetadataAddress()
{
    return &g_CIFMultiLetterSlotRuntimeClass;
}

// slot 1 (0x712140): the dword at record+0x0C.
INT_PTR CIFMultiLetterSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMultiLetterSlotRuntimeClass.pParent;
}

// slot 3 (0x712030)
void* CIFMultiLetterSlot::GetSharedDispatchMetadata()
{
    return &g_CIFMultiLetterSlotMessageMap;
}

// slot 10 (0x712280)
char CIFMultiLetterSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pCheckBox = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK_BOX, true));
    m_pName     = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pCheckBox->SetChecked(0);
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetVisible(0);
    return 1;
}

// 0x712240
LWString CIFMultiLetterSlot::GetRecipientName() const
{
    return m_strRecipient;
}

// 0x712320
void CIFMultiLetterSlot::SetRecipient(LWString strName, DWORD dwRefObjId)
{
    CIFWnd* pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    pIcon->SetVisible(1);
    LString strIcon("");
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
    if ( pCharacter )
        strIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, KINDRED_ICON_OPTION);
    pIcon->SetPrimaryTextureName(strIcon, 0, 0);
    m_pName->SetText(strName.c_str());
}
