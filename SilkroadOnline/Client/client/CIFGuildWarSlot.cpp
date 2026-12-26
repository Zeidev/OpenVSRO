#include "CIFGuildWarSlot.h"
#include "CIFStatic.h"                          // the label
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB510 (registered at 0xD6F240): "CIFGuildWarSlot", sizeof 0x50C, base CIFBarWnd.
SGWndRuntimeClass g_CIFGuildWarSlotRuntimeClass("CIFGuildWarSlot",
                                                CIFGuildWarSlot::CreateObject,
                                                CIFGuildWarSlot::DestroyObject,
                                                &g_CIFBarWndRuntimeClass,
                                                sizeof(CIFGuildWarSlot), 0);

namespace
{
    const char* const s_szRowSelected = "interface\\ifcommon\\com_bar01select_";
    const int         CMD_CLICK       = 0;
    const int         LABEL_WIDTH     = 103;   // the name label's size ...
    const int         LABEL_HEIGHT    = 15;
    const int         LABEL_SHIFT_X   = 7;     // ... and its move from the bar's layout position
    const int         LABEL_SHIFT_Y   = 6;
    const int         ALIGN_LEFT      = 0;     // text-board layout value: left
}

// 0x71A240
CIFGuildWarSlot::CIFGuildWarSlot()   // : CIFBarWnd() (0x8146E0)
{
    m_dwGuildId = 0;
}

// 0x71A280 (scalar deleting 0x71A3D0, CTextBoard thunk 0x71A340)
CIFGuildWarSlot::~CIFGuildWarSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x71A360
CIFGuildWarSlot* CIFGuildWarSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildWarSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildWarSlot();
}

// 0x71A220
void CIFGuildWarSlot::DestroyObject(CIFGuildWarSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildWarSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x71A270)
void* CIFGuildWarSlot::GetClassMetadataAddress()
{
    return &g_CIFGuildWarSlotRuntimeClass;
}

// slot 1 (0x71A350): the dword at record+0x0C (0xEEB51C).
INT_PTR CIFGuildWarSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildWarSlotRuntimeClass.pParent;
}

// slot 10 (0x71A2A0)
char CIFGuildWarSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);
    m_pLabel->SetExtentAlias(LABEL_WIDTH, LABEL_HEIGHT);
    POINT ptLabel;
    m_pLabel->GetPosition(&ptLabel);
    m_pLabel->MoveTo(ptLabel.x + LABEL_SHIFT_X, ptLabel.y + LABEL_SHIFT_Y);
    m_pLabel->SetLayoutValue1(ALIGN_LEFT);
    return 1;
}

// slot 29 (0x71A320)
int CIFGuildWarSlot::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// 0x71A3F0
void CIFGuildWarSlot::SetGuild(DWORD dwGuildId, LWString strName)
{
    m_dwGuildId = dwGuildId;
    SetText(strName.c_str());
}

// 0x71A470
void CIFGuildWarSlot::SetSelected(bool bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szRowSelected : ""), 0, 0);
}
