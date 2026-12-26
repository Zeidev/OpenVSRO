#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

class CIFStatic;

// CIFGuildLevelUp (RTTI .?AVCIFGuildLevelUp@@): the guild level-up confirmation (layout
// resinfo\ifguildlevelup.txt): the guild mark (control 4) and name (5) with the level (6) centred, the
// condition of the next level (7), the GP (8) and gold (9) it costs and the question (10); a drag bar
// (id 100). sizeof 0x7D8 (registration call 0xD6E8D0, factory 0x707D10, deleter 0x707BB0). Runtime-class
// record 0xEEB2A8, base CIFFrame.
//
// Primary vtable 0xDAFAD4 (CIFFrame's 50 slots); overrides:
//   0 0x707C10 GetClassMetadataAddress   1 0x707D00 GetClassMetadataValue   2 0x707D80 ~CIFGuildLevelUp
//   3 0x707BD0 GetSharedDispatchMetadata 10 0x707DA0 OnCreate   21 0x707C90 SetExtentAlias
// Secondary (CTextBoard) 0xDAFA8C: only the dtor thunk.
class CIFGuildLevelUp : public CIFFrame
{
public:
    enum
    {
        CONTROL_2           = 2,
        CONTROL_3           = 3,
        CONTROL_MARK        = 4,
        CONTROL_NAME        = 5,
        CONTROL_LEVEL       = 6,
        CONTROL_CONDITION   = 7,
        CONTROL_GP          = 8,
        CONTROL_GOLD        = 9,
        CONTROL_QUESTION    = 10,
        CONTROL_DRAG_BAR    = 100,
        MAX_GUILD_LEVEL     = 5,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x707C10): the CIFGuildLevelUp runtime-class record (0xEEB2A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x707D00): the record's +0x0C dword (0xEEB2B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x707C20 (scalar deleting 0x707D80 frees through MemCacheFree).
    virtual ~CIFGuildLevelUp();
    // slot 3 (0x707BD0): the CIFGuildLevelUp message map (0xDAFA40).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x707DA0): CIFFrame's, the layout, the drag bar, the guild's texts and costs. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x707C90): CIFTileWnd's resize, then the drag bar follows.
    virtual int SetExtentAlias(int cx, int cy);

public:
    // 0x707BE0
    CIFGuildLevelUp();

    // 0x707D10: factory create entry of the runtime-class record: MemCacheAlloc(0x7D8) + ctor; NULL
    // when the allocation fails.
    static CIFGuildLevelUp* CreateObject();
    // 0x707BB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildLevelUp* pObject);

    // 0x707C40: the drag bar spans the window width less 21, 10 in from the left, 34 high.
    void LayoutControls();

    // --- message-map handlers (0xDAFA40) ---
    // 0x707CC0: the level-up asked for (request 0x70FA), the window closed.
    void OnConfirm();
    // 0x707CE0: the window closed.
    void OnCancel();

public:
    CIFWnd*     m_pControl2;    // +0x7B0 control 2 (ctor NULL)
    CIFWnd*     m_pControl3;    // +0x7B4 control 3 (ctor NULL)
    CIFWnd*     m_pMark;        // +0x7B8 control 4
    CIFWnd*     m_pName;        // +0x7BC control 5
    CIFStatic*  m_pLevel;       // +0x7C0 control 6
    CIFStatic*  m_pCondition;   // +0x7C4 control 7
    CIFStatic*  m_pGP;          // +0x7C8 control 8
    CIFStatic*  m_pGold;        // +0x7CC control 9
    CIFStatic*  m_pQuestion;    // +0x7D0 control 10
    CIFWnd*     m_pDragBar;     // +0x7D4 id 100

private:
    CIFGuildLevelUp(const CIFGuildLevelUp&);            // not defined
    CIFGuildLevelUp& operator=(const CIFGuildLevelUp&); // not defined
};

C_ASSERT(sizeof(CIFGuildLevelUp) == 0x7D8);
C_ASSERT(offsetof(CIFGuildLevelUp, m_pControl2) == 0x7B0);
C_ASSERT(offsetof(CIFGuildLevelUp, m_pName) == 0x7BC);
C_ASSERT(offsetof(CIFGuildLevelUp, m_pQuestion) == 0x7D0);
C_ASSERT(offsetof(CIFGuildLevelUp, m_pDragBar) == 0x7D4);

// 0x00EEB2A8: the CIFGuildLevelUp runtime-class record (defined in CIFGuildLevelUp.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGuildLevelUpRuntimeClass;
