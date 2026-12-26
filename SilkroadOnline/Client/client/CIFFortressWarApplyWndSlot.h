#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFSlot.h"
#include "SUIEventInfo.h"

class CIFButton;
class CIFMessageBox;
struct SGWndRuntimeClass;

// CIFFortressWarApplyWndSlot (RTTI .?AVCIFFortressWarApplyWndSlot@@): one fortress row of the siege-war
// application window (CIFFortressWarApplyWnd): the fortress's name (control 600), its owner guild (601)
// and the apply / cancel button (602), whose caption and confirmation depend on the guild's application
// (m_request, a copy of the window's application information): occupy / union application or their
// cancellation. Layout resinfo\iffortresswarapplywndslot.txt (section "Create").
// sizeof 0x478 (the factory CreateObject 0x763CC0 allocates 1144 bytes). Runtime-class record 0xEEBE20
// (registered at 0xD70AB0, deleter 0x762F70), base CIFSlot.
//
// Primary vtable 0xDB738C (CIFSlot's 49 slots); overrides:
//   0 0x7639C0 GetClassMetadataAddress   1 0x7639E0 GetClassMetadataValue
//   2 0x7639F0 ~CIFFortressWarApplyWndSlot   3 0x762F90 GetSharedDispatchMetadata   10 0x7638A0 OnCreate
// Message map 0xDB702C: click on 602 OnApplyClicked, the simple box answer OnSimpleMsgBoxResult.
class CIFFortressWarApplyWndSlot : public CIFSlot
{
public:
    enum { CONTROL_FORTRESS_NAME = 600, CONTROL_GUILD_NAME = 601, CONTROL_APPLY = 602 };
    // The button's state (m_byState) and the confirmation box of each (ShowApplicationConfirmation).
    enum
    {
        STATE_OCCUPY_APPLY        = 0,
        STATE_OCCUPY_APPLY_CANCEL = 1,
        STATE_UNION_APPLY         = 2,
        STATE_UNION_APPLY_CANCEL  = 3,
    };
    enum
    {
        BOX_OCCUPY_APPLY          = 100,
        BOX_UNION_APPLY           = 101,
        BOX_OCCUPY_APPLY_CANCEL   = 102,
        BOX_UNION_APPLY_CANCEL    = 103,
    };

    // --- CIFSlot slot overrides ---
    // slot 0 (0x7639C0): the CIFFortressWarApplyWndSlot runtime-class record (0xEEBE20).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7639E0): the record's +0x0C dword (0xEEBE2C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x763990 (scalar deleting 0x7639F0 frees through MemCacheFree).
    virtual ~CIFFortressWarApplyWndSlot();
    // slot 3 (0x762F90): the message map 0xDB702C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7638A0): the layout's children; the button hidden. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x763A60
    CIFFortressWarApplyWndSlot();

    // 0x763CC0: factory create entry of the runtime-class record: MemCacheAlloc(0x478) + ctor; NULL
    // when the allocation fails.
    static CIFFortressWarApplyWndSlot* CreateObject();
    // 0x762F70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressWarApplyWndSlot* pObject);

    // 0x763A10: the guild's application (byType 6..8, byField21 applied, dwField24 the fortress applied
    // for, byField28 a union application) kept for the row.
    void SetApplicationInfo(const SUIEventInfo* pInfo);
    // 0x763030: show fortress dwFortressId: its name, owner guild and the button for the application.
    void SetFortressId(DWORD dwFortressId);
    // 0x763760 / 0x763800: the owner guild / fortress name shown (empty without the control).
    LWString GetGuildName();
    LWString GetFortressName();

    // --- message-map handlers ---
    // 0x763940 (click on 602): the confirmation of the button's state.
    void OnApplyClicked();
    // 0x763B00: the confirmation box dwBoxId answered; accepted (1) sends the application for the
    // selected NPC. The box is closed. 1.
    int  OnSimpleMsgBoxResult(DWORD dwBoxId, int nResult);

private:
    // 0x762FA0: the confirmation box closed.
    void CloseMessageBox();
    // 0x7632F0: the confirmation box byBoxType (BOX_*) for this fortress.
    CIFMessageBox* ShowApplicationConfirmation(BYTE byBoxType);

public:
    CIFButton*      m_pApplyButton;     // +0x36C control 602
    CIFWnd*         m_pGuildName;       // +0x370 control 601
    CIFWnd*         m_pFortressName;    // +0x374 control 600
    BYTE            m_byState;          // +0x378 STATE_*
    BYTE            m_abyPad379[3];
    CIFMessageBox*  m_pMsgBox;          // +0x37C the confirmation box
    DWORD           m_dwFortressId;     // +0x380
    DWORD           m_dwMsgBoxId;       // +0x384 the simple box id of m_pMsgBox
    DWORD           m_dw388;            // +0x388 (not initialized)
    DWORD           m_dw38C;            // +0x38C (not initialized)
    SUIEventInfo    m_request;          // +0x390 the guild's application (SetApplicationInfo)

private:
    CIFFortressWarApplyWndSlot(const CIFFortressWarApplyWndSlot&);            // not defined
    CIFFortressWarApplyWndSlot& operator=(const CIFFortressWarApplyWndSlot&); // not defined
};

C_ASSERT(sizeof(CIFFortressWarApplyWndSlot) == 0x478);
C_ASSERT(offsetof(CIFFortressWarApplyWndSlot, m_pApplyButton)  == 0x36C);
C_ASSERT(offsetof(CIFFortressWarApplyWndSlot, m_byState)       == 0x378);
C_ASSERT(offsetof(CIFFortressWarApplyWndSlot, m_pMsgBox)       == 0x37C);
C_ASSERT(offsetof(CIFFortressWarApplyWndSlot, m_dwFortressId)  == 0x380);
C_ASSERT(offsetof(CIFFortressWarApplyWndSlot, m_dwMsgBoxId)    == 0x384);
C_ASSERT(offsetof(CIFFortressWarApplyWndSlot, m_request)       == 0x390);

// 0x00EEBE20: the CIFFortressWarApplyWndSlot runtime-class record (defined in CIFFortressWarApplyWndSlot.cpp).
extern SGWndRuntimeClass g_CIFFortressWarApplyWndSlotRuntimeClass;
