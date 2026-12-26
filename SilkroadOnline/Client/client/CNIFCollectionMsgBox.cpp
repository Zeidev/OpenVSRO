#include "CNIFCollectionMsgBox.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SCollectionBookItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE81B0: "CNIFCollectionMsgBox", sizeof 0x7A4, base CNIFMainFrame (registered at 0xD66930).
SGWndRuntimeClass g_CNIFCollectionMsgBoxRuntimeClass("CNIFCollectionMsgBox",
                                                     CNIFCollectionMsgBox::CreateObject,
                                                     CNIFCollectionMsgBox::DestroyObject,
                                                     &g_CNIFMainFrameRuntimeClass,
                                                     sizeof(CNIFCollectionMsgBox), 0);

// 0xD8DD34: the CNIFCollectionMsgBox message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCollectionMsgBox, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFCollectionMsgBox::OnKeyDown)   // 0x589060
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionMsgBox::OnBindControls)    // 0x588FE0
    MSGMAP_ENTRY(0x1, 0x0, 268, 268, MSGSIG_V, CNIFCollectionMsgBox::OnConfirmClicked)               // 0x589020
    MSGMAP_ENTRY(0x1, 0x0, 269, 269, MSGSIG_V, CNIFCollectionMsgBox::OnCancelClicked)                // 0x589050
END_MSGMAP()

// 0x588F80
CNIFCollectionMsgBox::CNIFCollectionMsgBox()   // : CNIFMainFrame() (0x4799C0)
    : m_pIcon(NULL)
{
}

// 0x588FC0: ~CNIFMainFrame (0x479A30).
CNIFCollectionMsgBox::~CNIFCollectionMsgBox()
{
}

// 0x5890A0
CNIFCollectionMsgBox* CNIFCollectionMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionMsgBox();
}

// 0x588F50
void CNIFCollectionMsgBox::DestroyObject(CNIFCollectionMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x588FB0)
void* CNIFCollectionMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFCollectionMsgBoxRuntimeClass;
}

// slot 1 (0x589090): the dword at record+0x0C (0xEE81BC).
INT_PTR CNIFCollectionMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x588F70)
void* CNIFCollectionMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionMsgBoxMessageMap;
}

// 0x588FE0
int CNIFCollectionMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pIcon = static_cast<CNIFWnd*>(FindChildById(CONTROL_ICON));
    m_pName = static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME));
    m_nSlot = -1;
    return 0;
}

// 0x589020
void CNIFCollectionMsgBox::OnConfirmClicked()
{
    SetVisible(0);
    g_pCGInterface->SendUseItemPacket(m_nSlot, -1, -1);
}

// 0x589050
void CNIFCollectionMsgBox::OnCancelClicked()
{
    SetVisible(0);
}

// 0x589060
int CNIFCollectionMsgBox::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    SetVisible(0);
    return 1;
}

// 0x589130
void CNIFCollectionMsgBox::ShowCollectionItem(DWORD dwObjectId, int nSlot)
{
    const SCollectionBookItem* pItem = g_GlobalDataManager.FindCollectionBookItem(dwObjectId);
    if ( !pItem )
        return;
    const SItemRecord* pItemData = g_GlobalDataManager.GetItemData(pItem->dwObjectID);
    m_pName->SetText(g_TextStringManager.GetText(pItemData->strNameStrID)->c_str());
    m_pIcon->SetPrimaryTextureName(pItem->str44, 0, 0);
    m_nSlot = nSlot;
    CGInterface::CenterNifWndOnScreen(this);
    SetVisible(1);
    AddToTopLevelList();
}
