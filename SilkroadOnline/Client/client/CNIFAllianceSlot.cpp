#include "CNIFAllianceSlot.h"
#include "CNIFStatic.h"
#include "CNIFAllianceGuild.h"                    // the row's parent
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SAllianceGuild.h"
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8090 (registered at 0xD66250): "CNIFAllianceSlot", sizeof 0x4F4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFAllianceSlotRuntimeClass("CNIFAllianceSlot", CNIFAllianceSlot::CreateObject,
                                                 CNIFAllianceSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                                 sizeof(CNIFAllianceSlot), 0);

// 0xD8C430: the CNIFAllianceSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB0480): one handler,
// OnBindControls (0x57FDC0), stored by the dynamic initializer 0xD66260; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFAllianceSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAllianceSlot::OnBindControls)   // 0x57FDC0
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_NAME         = 127,
        CONTROL_MEMBER_COUNT = 128,
        CONTROL_DECORATION   = 131,   // shown and hidden with the texts
    };

    const DWORD kOwnGuildColor   = 0xFFFFB451;   // the guild CCharacterDependentData +0x240 names
    const DWORD kOtherGuildColor = 0xFFFFFFFF;

    const char* const    kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const    kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";
    const wchar_t* const kMemberCountText    = L"UIIT_STT_LV_LEVEL";   // 0xD8C838: the count's format
}

// 0x57ACD0
CNIFAllianceSlot::CNIFAllianceSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwGuildId(0)
    , m_bSelected(0)
{
    // m_pName / m_pMemberCount are set by OnBindControls.
}

// 0x57AD10 (scalar deleting 0x57B620, CNIFTextBoard thunk 0x57B590)
CNIFAllianceSlot::~CNIFAllianceSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x57B5B0
CNIFAllianceSlot* CNIFAllianceSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFAllianceSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFAllianceSlot();
}

// 0x57AB80
void CNIFAllianceSlot::DestroyObject(CNIFAllianceSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFAllianceSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x57AD00)
void* CNIFAllianceSlot::GetClassMetadataAddress()
{
    return &g_CNIFAllianceSlotRuntimeClass;
}

// slot 1 (0x57B5A0): the dword at record+0x0C.
INT_PTR CNIFAllianceSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFAllianceSlotRuntimeClass.pParent;
}

// slot 3 (0x57ACC0)
void* CNIFAllianceSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFAllianceSlotMessageMap;
}

// slot 17 (0x57E820)
char CNIFAllianceSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_dwGuildId )
        static_cast<CNIFAllianceGuild*>(GetParent())->SelectGuild(m_dwGuildId);
    return 1;
}

// 0x57FDC0
int CNIFAllianceSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pName        = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pMemberCount = static_cast<CNIFStatic*>(FindChildById(CONTROL_MEMBER_COUNT));
    m_pName->SetVisible(0);
    m_pMemberCount->SetVisible(0);
    FindChildById(CONTROL_DECORATION)->SetVisible(0);
    static_cast<CNIFAllianceGuild*>(GetParent())->RegisterSlot(this);
    return 0;
}

// 0x57D0A0
void CNIFAllianceSlot::SetGuild(DWORD dwGuildId)
{
    m_dwGuildId = dwGuildId;
    if ( !dwGuildId )
    {
        m_pName->SetVisible(0);
        m_pMemberCount->SetVisible(0);
        FindChildById(CONTROL_DECORATION)->SetVisible(0);
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
        return;
    }

    const SAllianceGuild* pGuild =
        g_charDependentData.FindAllianceGuild(dwGuildId);
    const DWORD dwColor = (g_charDependentData.m_dwAllianceMasterGuildId == dwGuildId) ? kOwnGuildColor
                                                                              : kOtherGuildColor;
    m_pName->m_font.SetColorSlot(CNGFontTexture::SLOT_ALL, dwColor);
    m_pMemberCount->m_font.SetColorSlot(CNGFontTexture::SLOT_ALL, dwColor);
    m_pName->m_font.SelectState(CNGFontTexture::SLOT_NORMAL);
    m_pMemberCount->m_font.SelectState(CNGFontTexture::SLOT_NORMAL);

    m_pName->SetText(pGuild->strName.c_str());
    m_pMemberCount->SetTextFormatted(g_TextStringManager.GetText(kMemberCountText)->c_str(),
                                     (int)pGuild->byLevel);
    m_pName->SetVisible(1);
    m_pMemberCount->SetVisible(1);
    FindChildById(CONTROL_DECORATION)->SetVisible(1);
}

// 0x57D240
void CNIFAllianceSlot::UpdateSelection(DWORD dwSelectedGuildId)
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
