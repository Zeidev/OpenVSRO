#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;

// CIFCOSCommand (RTTI .?AVCIFCOSCommand@@, IFCOSCommand.cpp): the command bar of the active COS above
// the under menu bar (resinfo\ifcoscommand.txt): a row of command icons (CIFSlotWithHelp of kind 37 in
// a framed cell each; the last cell has the end frame) and the open / close button 3, laid out from the
// right of the under menu bar. The commands depend on the COS type: info, mount, attack, follow,
// unsummon / release and the attack-pet AI mode. sizeof 0x384 (the factory CreateObject 0x7A2DB0
// allocates 900 bytes). Runtime-class record 0xEEC068 (registered at 0xD71260, deleter 0x7A00E0), base
// CIFWnd.
//
// Primary vtable 0xDBA948 (CIFWnd's 49 slots); overrides:
//   0 0x7A2CC0 GetClassMetadataAddress   1 0x7A2CE0 GetClassMetadataValue   2 0x7A2D90 ~CIFCOSCommand
//   3 0x7A0110 GetSharedDispatchMetadata 10 0x7A2970 OnCreate
// Secondary (CTextBoard): only slot 0 0x7A2CD0 (dtor thunk).
// Message map 0xDBA274 (entries 0xEBE468.., filled by the dynamic initializer 0xD71290): click on 3
// ToggleCommandsExpanded (0x7A2330).
class CIFCOSCommand : public CIFWnd
{
public:
    // The commands (the help target of the icons; CIFCOSManager forwards the hotkeys).
    enum
    {
        COMMAND_INFO        = 0,    // the COS window
        COMMAND_MOUNT       = 1,    // mount / dismount
        COMMAND_ATTACK      = 2,    // the attack pet attacks the selected object
        COMMAND_FOLLOW      = 3,
        COMMAND_UNSUMMON    = 4,    // a pickup / attack pet
        COMMAND_RELEASE     = 5,    // a horse / transport / type-4 COS
        COMMAND_AI_MODE     = 6,    // the attack pet's aggressive / defensive mode
    };
    // The frame parts of a cell (AddCommandButton).
    enum
    {
        PART_END            = 0,    // the left end cell (36 wide)
        PART_MIDDLE         = 1,    // 32 wide
        PART_MIDDLE_WIDE    = 2,    // 34 wide (the last command)
    };
    enum
    {
        CONTROL_BAR_END     = 2,
        CONTROL_TOGGLE      = 3,
        CONTROL_ID_FIRST    = 100,  // the cells and icons take the ids after it
    };

    // One command cell (m_mapButtons value).
    struct SCommandButton
    {
        CIFWnd*          pFrame;       // +00 the frame cell (a CIFWnd)
        CIFSlotWithHelp* pSlot;        // +04 the icon
        BYTE             byCommand;    // +08 COMMAND_*
        BYTE             byPart;       // +09 PART_*
        BYTE             abyPad0A[2];
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A2CC0): the CIFCOSCommand runtime-class record (0xEEC068).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A2CE0): the record's +0x0C dword (0xEEC074, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A2C20 (scalar deleting 0x7A2D90 frees through MemCacheFree).
    virtual ~CIFCOSCommand();
    // slot 3 (0x7A0110): the message map 0xDBA274.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7A2970): the layout, the bar hidden and collapsed. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7A2CF0
    CIFCOSCommand();

    // 0x7A2DB0: factory create entry of the runtime-class record: MemCacheAlloc(0x384) + ctor; NULL
    // when the allocation fails.
    static CIFCOSCommand* CreateObject();
    // 0x7A00E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOSCommand* pObject);

    // 0x7A0210 (also CIFSlotWithHelp 0x66C3C0 / 0x670BE0): the icon of dwCommand for the COS dwCosId
    // (the disabled icon while the command cannot run); NULL for an unknown command.
    static const char* GetCommandIconPath(DWORD dwCosId, DWORD dwCommand);
    // 0x7A0F90 (also CIFSlotWithHelp 0x670BE0): the tooltip of dwCommand with its hotkey.
    static LWString GetCommandTooltip(DWORD dwCosId, DWORD dwCommand);

    // 0x7A29D0 (CIFCOSManager 0x810DF0): the commands of the COS dwCosId's type. 0 when there is no
    // local player or the COS is unknown.
    bool SetPet(DWORD dwCosId);
    // 0x7A0140 (CDropItemManager 0x8AF960): a pickup pet's auto pickup on / off (setup request 2 with
    // bit 0x80 of its settings cleared / set).
    void SetPickupEnabled(BYTE bEnable);
    // 0x7A0980 (also CIFCOSManager 0x811310 / 0x811350): run dwCommand; byAiMode is the AI mode to
    // set (0xFF: toggle).
    void ExecuteCommand(BYTE byCommand, BYTE byAiMode);
    // 0x7A2560 (CIFCOSManager, called at 0x811301): run the command of the cell byIndex.
    void OnCommandButtonClicked(BYTE byIndex);
    // 0x7A1DA0 (CIFCOSManager 0x8113D0): the icons and tooltips of the command byCommand (0: all).
    void RefreshCommandButtons(BYTE byCommand);
    // 0x7A1F70 (also CNIFOption 0x5FE5A0 / 0x5FE670, CIFCOSManager 0x810FD0): the tooltips anew (the
    // hotkeys changed).
    void RefreshCommandTooltips();
    // 0x7A20A0 (also CIFCOSManager 0x811410): lay the cells out leftwards from the under menu bar.
    void ArrangeCommandButtons();
    // 0x7A2240: the cells shown or hidden; the toggle button's picture.
    void SetCommandsExpanded(BYTE bExpanded);
    // 0x7A28E0 (also CIFCOSManager 0x810FD0): the bar shown / hidden (with the cells).
    void SetCommandBarVisible(BYTE bVisible);

    // --- message-map handlers ---
    // 0x7A2330 (click on 3): flip the cells.
    void ToggleCommandsExpanded();

private:
    // 0x7A25C0: a new cell byIndex for byCommand with the frame part byPart; the bar is laid out again.
    void AddCommandButton(BYTE byIndex, BYTE byCommand, BYTE byPart);

public:
    BYTE                    m_bBarVisible;      // +0x36C
    BYTE                    m_bExpanded;        // +0x36D the cells are shown
    BYTE                    m_abyPad36E[2];
    DWORD                   m_dwCosId;          // +0x370 the COS of the commands
    LMap<BYTE, SCommandButton>::Type m_mapButtons;   // +0x374 cell index -> cell
    int                     m_nNextControlId;   // +0x380 the last control id given (100 at first)

private:
    CIFCOSCommand(const CIFCOSCommand&);            // not defined
    CIFCOSCommand& operator=(const CIFCOSCommand&); // not defined
};

C_ASSERT(sizeof(CIFCOSCommand::SCommandButton) == 0x0C);
C_ASSERT(offsetof(CIFCOSCommand::SCommandButton, byCommand) == 0x08);
C_ASSERT(sizeof(CIFCOSCommand) == 0x384);
C_ASSERT(offsetof(CIFCOSCommand, m_bBarVisible)     == 0x36C);
C_ASSERT(offsetof(CIFCOSCommand, m_bExpanded)       == 0x36D);
C_ASSERT(offsetof(CIFCOSCommand, m_dwCosId)         == 0x370);
C_ASSERT(offsetof(CIFCOSCommand, m_mapButtons)      == 0x374);
C_ASSERT(offsetof(CIFCOSCommand, m_nNextControlId)  == 0x380);

// 0x00EEC068: the CIFCOSCommand runtime-class record (defined in CIFCOSCommand.cpp).
extern SGWndRuntimeClass g_CIFCOSCommandRuntimeClass;
