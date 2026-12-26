#include "CIFGuildPointUp.h"
#include "CIFEdit.h"
#include "CIFStatic.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer (the skill points)
#include "CCharacterDependentData.h"            // g_charDependentData (the guild name)
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include <stdlib.h>                             // _wtoi
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB388 (registered at 0xD6ED00): "CIFGuildPointUp", sizeof 0x7C8, base CIFFrame.
SGWndRuntimeClass g_CIFGuildPointUpRuntimeClass("CIFGuildPointUp", CIFGuildPointUp::CreateObject, CIFGuildPointUp::DestroyObject,
                                   &g_CIFFrameRuntimeClass, sizeof(CIFGuildPointUp), 0);

// 0xDB0688: the CIFGuildPointUp message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFGuildPointUp, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 604, 604, MSGSIG_V, CIFGuildPointUp::OnOkButton)                  // 0x70BCD0
    MSGMAP_ENTRY(0x1, 0x0, 605, 605, MSGSIG_V, CIFGuildPointUp::OnCancelButton)              // 0x70BD10
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFGuildPointUp::OnChar)   // 0x70BD20
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildpointup.txt";
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   DRAG_AREA_HEIGHT    = 34;
    const int   BUTTON_MASK_SLOT    = 5;
    const DWORD BUTTON_MASK         = 1;
    const DWORD EDIT_STYLE_DIGITS   = 1;
    const DWORD EDIT_STYLE_2        = 2;
    const UINT  AMOUNT_MAX_LENGTH   = 12;
}

// 0x70BC80
CIFGuildPointUp::CIFGuildPointUp()   // : CIFFrame() (0x8151E0)
{
}

// 0x70BCB0: ~CIFFrame (0x815210).
CIFGuildPointUp::~CIFGuildPointUp()
{
}

// 0x70BD60
CIFGuildPointUp* CIFGuildPointUp::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildPointUp));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildPointUp();
}

// 0x70BC50
void CIFGuildPointUp::DestroyObject(CIFGuildPointUp* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildPointUp();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70BCA0)
void* CIFGuildPointUp::GetClassMetadataAddress()
{
    return &g_CIFGuildPointUpRuntimeClass;
}

// slot 1 (0x70BD50): the dword at record+0x0C.
INT_PTR CIFGuildPointUp::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildPointUpRuntimeClass.pParent;
}

// slot 3 (0x70BC70)
void* CIFGuildPointUp::GetSharedDispatchMetadata()
{
    return &g_CIFGuildPointUpMessageMap;
}

// slot 10 (0x70BDF0)
char CIFGuildPointUp::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const RECT rcDrag = { HEADER_LEFT, 0, rcWindow.right - HEADER_RIGHT_MARGIN, DRAG_AREA_HEIGHT };
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcDrag,
                                                        CONTROL_DRAG_AREA, 0));
    m_pOkButton     = m_resource.FindValueByKey(CONTROL_OK, true);
    m_pCancelButton = m_resource.FindValueByKey(CONTROL_CANCEL, true);
    m_pGuildName    = m_resource.FindValueByKey(CONTROL_GUILD_NAME, true);
    m_pPoints       = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_POINTS, true));
    m_pAmount       = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_AMOUNT, true));
    m_pOkButton->FontTexture().AddMaskSlot(BUTTON_MASK_SLOT, BUTTON_MASK);
    m_pCancelButton->FontTexture().AddMaskSlot(BUTTON_MASK_SLOT, BUTTON_MASK);

    m_pGuildName->SetText(g_charDependentData.GetGuild()->strName.c_str());
    m_pPoints->SetTextFormattedAlias(L"%d", g_pLocalPlayer->m_dwSkillPoints);
    m_pAmount->AddEditStyle(EDIT_STYLE_DIGITS);
    m_pAmount->SetMaxLength(AMOUNT_MAX_LENGTH);
    m_pAmount->SetMaxNumber(g_pLocalPlayer->m_dwSkillPoints);
    m_pAmount->SetClampToMax(1);
    g_pCGInterface->CenterWndOnScreen(this, 0);
    m_pAmount->AddEditStyle(EDIT_STYLE_2);
    m_pAmount->SetFocusWindow();
    return 1;
}

// 0x70BCD0 (control 604)
void CIFGuildPointUp::OnOkButton()
{
    g_InterfaceNetSender.SendRequest7258(_wtoi(m_pAmount->GetText()));
    CGWnd::ScheduleWindowDelete(this);
}

// 0x70BD10 (control 605)
void CIFGuildPointUp::OnCancelButton()
{
    CGWnd::ScheduleWindowDelete(this);
}

// 0x70BD20 (WM_CHAR)
int CIFGuildPointUp::OnChar(int nChar, int /*nArg2*/, int /*nArg3*/)
{
    if ( nChar != VK_ESCAPE )
        return 0;
    OnCancelButton();
    return 1;
}
