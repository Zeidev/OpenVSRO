#include "CNIFWorldMapGuideSubSlot.h"
#include "CNIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE939C (registered at 0xD6A3A0): "CNIFWorldMapGuideSubSlot", sizeof 0x358, base CNIFWnd.
SGWndRuntimeClass g_CNIFWorldMapGuideSubSlotRuntimeClass("CNIFWorldMapGuideSubSlot",
                                                         CNIFWorldMapGuideSubSlot::CreateObject,
                                                         CNIFWorldMapGuideSubSlot::DestroyObject,
                                                         &g_CNIFWndRuntimeClass,
                                                         sizeof(CNIFWorldMapGuideSubSlot), 0);

// 0xD99F44: the CNIFWorldMapGuideSubSlot message map (no handler of its own).
BEGIN_MSGMAP(CNIFWorldMapGuideSubSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWorldMapGuideSubSlot::OnBindControls)   // 0x6296A0
END_MSGMAP()

namespace
{
    const char* const kBackground = "interface\\guide\\gd_long_contents_event.ddj";
    const char* const kLamp       = "interface\\guide\\gd_contents_lamp.ddj";
}

// 0x629630
CNIFWorldMapGuideSubSlot::CNIFWorldMapGuideSubSlot()   // : CNIFWnd() (0x46C3D0)
    : m_pBackground(NULL),
      m_pText(NULL)
{
    // m_pLamp / m_bSelected are set by InitializeContents (the original leaves them as allocated).
}

// 0x629670: ~CNIFWnd (0x46C690).
CNIFWorldMapGuideSubSlot::~CNIFWorldMapGuideSubSlot()
{
}

// 0x629750
CNIFWorldMapGuideSubSlot* CNIFWorldMapGuideSubSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFWorldMapGuideSubSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFWorldMapGuideSubSlot();
}

// 0x6295C0
void CNIFWorldMapGuideSubSlot::DestroyObject(CNIFWorldMapGuideSubSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFWorldMapGuideSubSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x629660)
void* CNIFWorldMapGuideSubSlot::GetClassMetadataAddress()
{
    return &g_CNIFWorldMapGuideSubSlotRuntimeClass;
}

// slot 1 (0x629740): the dword at record+0x0C (0xEE93A8).
INT_PTR CNIFWorldMapGuideSubSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFWorldMapGuideSubSlotRuntimeClass.pParent;
}

// slot 3 (0x629620)
void* CNIFWorldMapGuideSubSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFWorldMapGuideSubSlotMessageMap;
}

// slot 10 (0x629690)
char CNIFWorldMapGuideSubSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 30 (0x629870)
int CNIFWorldMapGuideSubSlot::StubReturnZero30(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    SetSelected(true);
    return 1;
}

// 0x6296C0
void CNIFWorldMapGuideSubSlot::SetSelected(bool bSelected)
{
    m_bSelected = bSelected;
    if ( !bSelected )
    {
        m_pLamp->SetVisible(0);
        return;
    }
    // The original passes a two-pointer argument block ({&bSelected, a stack slot}) in place of the MSG.
    BYTE byArgument = bSelected;
    const void* aArguments[2] = { &byArgument, &byArgument };
    BubbleMessage(GetControlId(), MSG_SUBSLOT_SELECTED, reinterpret_cast<const MSG*>(aArguments), NULL);
    m_pLamp->SetVisible(1);
}

// 0x629C70
void CNIFWorldMapGuideSubSlot::InitializeContents(LWString strText, DWORD dwColor)
{
    RECT rcBackground = { 0, 0, 248, 28 };   // {x, y, cx, cy}
    m_pBackground = static_cast<CNIFStatic*>(
        CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcBackground, CONTROL_BACKGROUND, 0));
    m_pBackground->SetPrimaryTextureName(LString(kBackground), 0, 0);

    RECT rcText = { 34, 6, 210, 16 };
    m_pText = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcText, CONTROL_TEXT, 0));
    m_pText->m_font.SetAllColorSlots(dwColor);
    m_pText->m_font.SetMaskSlot(5, m_pText->m_font.m_nStyle & ~2u);
    m_pText->SetText(strText.c_str());

    RECT rcLamp = { 34, 7, 8, 16 };
    m_pLamp = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcLamp, CONTROL_LAMP, 0));
    m_pLamp->SetVisible(0);
    m_pLamp->SetPrimaryTextureName(LString(kLamp), 0, 0);
    m_bSelected = 0;
}

// 0x6296A0
int CNIFWorldMapGuideSubSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
