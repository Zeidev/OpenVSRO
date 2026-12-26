#include "CNIFHostileSlot.h"
#include "CNIFHostileGuild.h"                   // the parent list
#include "CNIFStatic.h"
#include "SHostileGuildInfo.h"
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8090 (registered at 0xD68280): "CNIFHostileSlot", sizeof 0x4F4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFHostileSlotRuntimeClass("CNIFHostileSlot", CNIFHostileSlot::CreateObject,
                                                 CNIFHostileSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                                 sizeof(CNIFHostileSlot), 0);

// 0xD93624: the CNIFHostileSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB2CE8): one handler,
// OnBindControls (0x5BE5F0), stored by the dynamic initializer 0xD68290; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFHostileSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFHostileSlot::OnBindControls)   // 0x5BE5F0
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_NAME         = 127,
        CONTROL_SECOND_COLUMN = 128,
        CONTROL_DECORATION   = 131,   // shown and hidden with the texts
    };

    const char* const    kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const    kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";
    const wchar_t* const kSecondColumnText   = L"-";
}

// 0x5BC010
CNIFHostileSlot::CNIFHostileSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwGuildId(0)
    , m_bSelected(0)
{
    // m_pName / m_pSecondColumn are set by OnBindControls.
}

// 0x5BC050 (scalar deleting 0x5BC430, CNIFTextBoard thunk 0x5BC3A0)
CNIFHostileSlot::~CNIFHostileSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5BC3C0
CNIFHostileSlot* CNIFHostileSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFHostileSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFHostileSlot();
}

// 0x5BBDA0
void CNIFHostileSlot::DestroyObject(CNIFHostileSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFHostileSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5BC040)
void* CNIFHostileSlot::GetClassMetadataAddress()
{
    return &g_CNIFHostileSlotRuntimeClass;
}

// slot 1 (0x5BC3B0): the dword at record+0x0C.
INT_PTR CNIFHostileSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFHostileSlotRuntimeClass.pParent;
}

// slot 3 (0x5BC000)
void* CNIFHostileSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFHostileSlotMessageMap;
}

// slot 17 (0x5BDEE0)
char CNIFHostileSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_dwGuildId )
        static_cast<CNIFHostileGuild*>(GetParent())->SelectGuild(m_dwGuildId);   // the row's parent list
    return 1;
}

// 0x5BE5F0
int CNIFHostileSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pName        = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pSecondColumn = static_cast<CNIFStatic*>(FindChildById(CONTROL_SECOND_COLUMN));
    m_pName->SetVisible(0);
    m_pSecondColumn->SetVisible(0);
    FindChildById(CONTROL_DECORATION)->SetVisible(0);
    static_cast<CNIFHostileGuild*>(GetParent())->RegisterGuildSlot(this);
    return 0;
}

// 0x5BD740
void CNIFHostileSlot::SetGuild(DWORD dwGuildId)
{
    m_dwGuildId = dwGuildId;
    if ( !dwGuildId )
    {
        m_pName->SetVisible(0);
        m_pSecondColumn->SetVisible(0);
        FindChildById(CONTROL_DECORATION)->SetVisible(0);
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
        return;
    }

    const SHostileGuildInfo* pGuild =
        g_charDependentData.FindHostileGuild(dwGuildId);
    m_pName->SetText(pGuild->strHostileGuildName.c_str());
    m_pSecondColumn->SetText(kSecondColumnText);
    m_pName->SetVisible(1);
    m_pSecondColumn->SetVisible(1);
    FindChildById(CONTROL_DECORATION)->SetVisible(1);
}

// 0x5BD850
void CNIFHostileSlot::UpdateSelection(DWORD dwSelectedGuildId)
{
    if ( dwSelectedGuildId && m_dwGuildId == dwSelectedGuildId )
    {
        m_bSelected = 1;
        SetPrimaryTextureName(LString(kSelectedBarTexture), 0, 0);
    }
    else
    {
        m_bSelected = 0;
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
}
