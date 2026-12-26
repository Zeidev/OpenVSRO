#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFSlotWithHelp;
class CIFDecoratedStatic;

// CIFAlchemyEnchantMagic (RTTI .?AVCIFAlchemyEnchantMagic@@): the older magic-stone enchant pane of
// the alchemy window: an equipment piece (slot 0), a magic stone (slot 1) and three closed slots,
// with the effect picture playing "prepare" then "success" / "fail". A stone of a protecting kind
// (immortal / luck / steady) is only applied while the piece's matching option is at its limit.
// Nothing in the client builds its slots (OnCreate is empty; m_ppSlots / m_pEffect are never set by
// the class), so it is a leftover of the CIFAlchemyReinforce pane. sizeof 0x380 (registration call
// 0xD6F770, factory 0x722D20, deleter 0x722BF0). Runtime-class record 0xEEB610, base CIFWnd.
//
// Primary vtable 0xDB289C (CIFWnd's 49 slots); overrides:
//   0 0x722C50 GetClassMetadataAddress   1 0x722D10 GetClassMetadataValue   2 0x722D90 ~CIFAlchemyEnchantMagic
//   3 0x722C10 GetSharedDispatchMetadata 5 0x722E40 OnTimer   10 0x722CA0 OnCreate
//   23 0x7230E0 SetVisible   28 0x723470 DefaultReject (an item dropped on the pane)
// Secondary (CTextBoard) 0xDB2854: only the dtor thunk. Message map 0xDB2844 (handler stored by
// 0xD6F780): OnEnchantClicked 0x723460.
class CIFAlchemyEnchantMagic : public CIFWnd
{
public:
    enum
    {
        SLOT_COUNT   = 5,
        SLOT_TARGET  = 0,     // the equipment piece
        SLOT_STONE   = 1,     // the magic stone
    };

    enum
    {
        TIMER_EFFECT = 10,    // the effect picture's frames (50 ms)
    };

    // m_byResult: the server's answer.
    enum
    {
        RESULT_SUCCESS = 0x10,
        RESULT_FAILURE = 0x20,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x722C50): the CIFAlchemyEnchantMagic runtime-class record (0xEEB610).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x722D10): the record's +0x0C dword (0xEEB61C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x722C60 (scalar deleting 0x722D90 frees through MemCacheFree); the
    // slot table is freed.
    virtual ~CIFAlchemyEnchantMagic();
    // slot 3 (0x722C10): the CIFAlchemyEnchantMagic message map (0xDB2844).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x722E40): the effect's next frame (any timer); after "prepare" the result picture,
    // sound and message, after it the effect hides.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x722CA0): nothing to build. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x7230E0): CIFWnd's; shown, the slots are emptied.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x723470): an inventory item dropped on the pane: an equipment piece goes to slot 0
    // (the stone slot emptied), a magic stone (TypeID 3/3/11/1) of the piece's degree to slot 1.
    virtual char DefaultReject(CGWnd* pSourceWnd, INT_PTR nArg2, int nDepth);

public:
    // 0x722C20
    CIFAlchemyEnchantMagic();

    // 0x722D20: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFAlchemyEnchantMagic* CreateObject();
    // 0x722BF0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAlchemyEnchantMagic* pObject);

    // 0x723060: every slot emptied; slots 1..4 show the closed picture and take no drops.
    void ResetSlots();
    // 0x723120: start the enchant: both slots must be loaded; a protecting stone whose option the
    // piece carries at value 6 plays the effect at once; otherwise the request is marked sent.
    void BeginEnchant();
    // 0x723460 (message-map handler): the enchant button, once per request.
    void OnEnchantClicked();

public:
    BYTE                    m_byResult;         // +0x36C RESULT_* (ctor 0)
    BYTE                    m_bRequested;       // +0x36D the enchant was started (ctor 0)
    BYTE                    m_pad36E[2];        // +0x36E
    CIFDecoratedStatic*     m_pEffect;          // +0x370 the effect picture
    CIFSlotWithHelp**       m_ppSlots;          // +0x374 SLOT_COUNT slots (freed by the dtor; ctor NULL)
    DWORD                   m_dw378;            // +0x378 not used
    BYTE                    m_bStoneApplied;    // +0x37C a protecting stone matched (BeginEnchant)
    BYTE                    m_pad37D[3];        // +0x37D

private:
    CIFAlchemyEnchantMagic(const CIFAlchemyEnchantMagic&);            // not defined
    CIFAlchemyEnchantMagic& operator=(const CIFAlchemyEnchantMagic&); // not defined
};

C_ASSERT(sizeof(CIFAlchemyEnchantMagic) == 0x380);
C_ASSERT(offsetof(CIFAlchemyEnchantMagic, m_bRequested) == 0x36D);
C_ASSERT(offsetof(CIFAlchemyEnchantMagic, m_pEffect) == 0x370);
C_ASSERT(offsetof(CIFAlchemyEnchantMagic, m_ppSlots) == 0x374);
C_ASSERT(offsetof(CIFAlchemyEnchantMagic, m_bStoneApplied) == 0x37C);

// 0x00EEB610: the CIFAlchemyEnchantMagic runtime-class record (defined in CIFAlchemyEnchantMagic.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFAlchemyEnchantMagicRuntimeClass;
