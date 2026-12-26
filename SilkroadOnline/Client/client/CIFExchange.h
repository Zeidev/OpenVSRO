#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFMainFrame.h"
#include "CSOItem.h"
#include "CCObjCharacter.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFStatic;
class CIFButton;
class CIFTextBox;
class CIFSubFrame;
class CICharactor;

// CIFExchange (RTTI .?AVCIFExchange@@): the player exchange window (resinfo\ifexchange.txt): the own
// twelve item slots (controls 100..111) and gold (18), the partner's twelve (200..211) and gold (19),
// both names with guild (13 / 14), a model preview of each side (frames 250 / 150), the confirm button
// (11), the exchange log (304) and the deception warning (155 animated, 156 with the tooltip) shown when
// the partner is no friend, guild or alliance member. sizeof 0x3738 (the factory CreateObject 0x7B2570
// allocates 14136 bytes). Runtime-class record 0xEEC1E8 (registered at 0xD71C20, deleter 0x7B1FC0),
// base CIFMainFrame.
//
// Primary vtable 0xDBCE4C (CIFMainFrame's 50 slots); overrides:
//   0 0x7B20E0 GetClassMetadataAddress   1 0x7B2560 GetClassMetadataValue   2 0x7B25E0 ~CIFExchange
//   3 0x7B1FE0 GetSharedDispatchMetadata 10 0x7B27D0 OnCreate             12 0x7B2210 UpdateChildrenAndOrder
//  15 0x7B21B0 OnPhaseLast              23 0x7B3790 SetVisible           28 0x7B2600 DefaultReject
//  43 0x7B2660 CloseWindow
// Secondary (CTextBoard, 0xDBCE04): only slot 0 (dtor thunk).
// Message map 0xDBCDE8 (entries filled by the dynamic initializer 0xD71C30): OnConfirmClicked
// (0x7B3480), OnCancelClicked (0x7B24D0), OnGoldClicked (0x7B2500).
class CIFExchange : public CIFMainFrame
{
public:
    enum { SLOT_COUNT = 12 };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7B20E0): the CIFExchange runtime-class record (0xEEC1E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B2560): the record's +0x0C dword (0xEEC1F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B20F0 (scalar deleting 0x7B25E0 frees through MemCacheFree).
    virtual ~CIFExchange();
    // slot 3 (0x7B1FE0): the message map 0xDBCDE8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7B27D0): CIFMainFrame's, the layout and its controls; both slot rows get this window's
    // control id as their kind; no gold. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7B2210): CIFWnd's, the two models advance, the partner name tip follows the hover over
    // the partner's name.
    virtual void UpdateChildrenAndOrder();
    // slot 15 (0x7B21B0): draw the two models into their frames (inset 2 / 2 / 4 / 4).
    virtual int OnPhaseLast();
    // slot 23 (0x7B3790): shown: the start line, the names, the deception warning, the enchant window
    // closed, everything reset; hidden: the inventory slots released, the log cleared. Then CIFWnd's
    // (directly while the hide-all-windows mode keeps windows, unless m_bKeepWhileHidden).
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x7B2600): an inventory item dropped here (while the partner has not locked) opens the
    // inventory's exchange dialog. Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x7B2660): cancel the exchange; 1.
    virtual char CloseWindow();

public:
    // 0x7B1FF0
    CIFExchange();

    // 0x7B2570: factory create entry of the runtime-class record: MemCacheAlloc(0x3738) + ctor; NULL
    // when the allocation fails.
    static CIFExchange* CreateObject();
    // 0x7B1FC0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFExchange* pObject);

    // 0x7B2300 / 0x7B2310 / 0x7B2420 / 0x7B2410 (inlined): the own side locked, the partner locked, the
    // confirm sent.
    BYTE IsSelfLocked() const                { return m_bSelfLocked; }
    BYTE IsPartnerLocked() const             { return m_bPartnerLocked; }
    BYTE IsConfirmed() const                 { return m_bConfirmed; }
    BYTE SetConfirmed(BYTE bConfirmed)       { m_bConfirmed = bConfirmed; return bConfirmed; }
    // 0x7B2530 / 0x7B2540 (inlined)
    BYTE SetKeepWhileHidden(BYTE bKeep)      { m_bKeepWhileHidden = bKeep; return bKeep; }
    BYTE IsKeepWhileHidden() const           { return m_bKeepWhileHidden; }

    // 0x7B2320 (packet 0x88BB50): the item of slot nIndex of the partner (bPartner) or the own side.
    CSOItem* GetItem(bool bPartner, int nIndex);
    // 0x7B2350 / 0x7B23A0 (packets): the own / partner gold, shown grouped in the gold colour.
    void SetSelfGold(__int64 n64Gold);
    void SetPartnerGold(__int64 n64Gold);
    // 0x7B2430 (CGInterface::OnTimer): the reinforce charges of the shown items run down.
    void ConsumeItemCharges();
    // 0x7B2670 (packet 0x87FCB0): the own side locks / unlocks its offer.
    void SetSelfLocked(BYTE bLocked);
    // 0x7B2700 (packet 0x880430): the partner locks / unlocks his offer; the confirm is open again.
    void SetPartnerLocked(BYTE bLocked);
    // 0x7B3180 (packets 0x88038F / 0x88AA60): the partner pPartner; both models are rebuilt.
    void SetPartner(CICharactor* pPartner);
    // 0x7B31A0 (also packet 0x88BB50): the partner's name in *pOut ("*" in front of a non-player).
    LWString* GetPartnerName(LWString* pOut);
    // 0x7B3380 / 0x7B3400 (packet 0x8806B0): the partner's / own slots empty.
    void ClearPartnerSlots();
    void ClearSelfSlots();
    // 0x7B36B0 (also CGInterface 0x79DF10): no items, gold, locks or confirm; the inventory released.
    void Reset();
    // 0x7B3AD0 (packets 0x880590 / 0x8806B0): slot nIndex (-1: the first free one) of the partner or
    // the own side takes a copy of pSource.
    void SetSlotItem(bool bPartner, int nIndex, const CSOItem* pSource);

    // --- message-map handlers ---
    // 0x7B3480: the confirm button: an empty exchange posts the client error 6179; else the first press
    // locks the own offer (request 0x7082), the second, with both sides locked, agrees (0x7083).
    void OnConfirmClicked();
    // 0x7B24D0: cancel: the inventory released, the exchange cancelled (request 0x7084).
    void OnCancelClicked();
    // 0x7B2500: the gold button: the inventory's gold input box (while the partner has not locked).
    void OnGoldClicked();

    enum
    {
        CONTROL_CONFIRM       = 11,
        CONTROL_12            = 12,
        CONTROL_SELF_NAME     = 13,
        CONTROL_PARTNER_NAME  = 14,
        CONTROL_15            = 15,
        CONTROL_SELF_GOLD     = 18,
        CONTROL_PARTNER_GOLD  = 19,
        CONTROL_SELF_SLOT     = 100,     // 100 .. 111
        CONTROL_PARTNER_PREVIEW = 150,
        CONTROL_PARTNER_TIP   = 153,
        CONTROL_WARNING_ICON  = 155,
        CONTROL_WARNING_TEXT  = 156,
        CONTROL_PARTNER_SLOT  = 200,     // 200 .. 211
        CONTROL_SELF_PREVIEW  = 250,
        CONTROL_LOG           = 304
    };

private:
    // 0x7B2270: the partner is a player who is a friend, a guild member or in an allied guild.
    bool IsTrustedPartner();
    // 0x7B2480: any item or gold is offered (gold: the two amounts differ).
    bool HasOffer();
    // 0x7B2A20: both models dressed as their characters, framed on the head.
    void RefreshPreviews();
    // 0x7B2D00: the two name lines ("<name>" or "<name> <guild>").
    void RefreshNames();
    // 0x7B32A0: both slot rows empty and enabled.
    void ClearAllSlots();
    // One side of RefreshNames: the line for pCharacter (the partner's name also returned in strName).
    void BuildNameLine(CICharactor* pCharacter, LWString& strName, wchar_t* szLine);
    // One side of RefreshPreviews.
    void DressPreview(CCObjCharacter& preview, CICharactor* pCharacter);

public:
    BYTE                m_bConfirmed;            // +0x7BC the confirm was pressed (SetConfirmed)
    BYTE                m_bPartnerLocked;        // +0x7BD
    BYTE                m_bSelfLocked;           // +0x7BE
    BYTE                byReserved7BF;
    CIFWnd*             m_pSelfName;             // +0x7C0 control 13
    CIFSubFrame*        m_pPartnerName;          // +0x7C4 control 14
    CIFButton*          m_pConfirmButton;        // +0x7C8 control 11
    CIFWnd*             m_pCtl12;                // +0x7CC control 12
    CIFWnd*             m_pCtl15;                // +0x7D0 control 15
    CIFSlotWithHelp*    m_apSelfSlots[SLOT_COUNT];      // +0x7D4
    CIFSlotWithHelp*    m_apPartnerSlots[SLOT_COUNT];   // +0x804
    DWORD               m_dwReserved834;         // +0x834
    CSOItem             m_aSelfItems[SLOT_COUNT];       // +0x838
    CSOItem             m_aPartnerItems[SLOT_COUNT];    // +0x1DF8
    CIFStatic*          m_pSelfGoldText;         // +0x33B8 control 18
    CIFStatic*          m_pPartnerGoldText;      // +0x33BC control 19
    __int64             m_n64SelfGold;           // +0x33C0
    __int64             m_n64PartnerGold;        // +0x33C8
    CIFWnd*             m_pWarningIcon;          // +0x33D0 control 155 (animated)
    CIFWnd*             m_pWarningText;          // +0x33D4 control 156 (the warning tooltip)
    CIFWnd*             m_pSelfPreviewFrame;     // +0x33D8 control 250
    CIFWnd*             m_pPartnerPreviewFrame;  // +0x33DC control 150
    CIFWnd*             m_pPartnerTip;           // +0x33E0 control 153
    CCObjCharacter      m_selfPreview;           // +0x33E4 (no owner)
    CCObjCharacter      m_partnerPreview;        // +0x3588 (no owner)
    CICharactor*        m_pPartner;              // +0x372C (SetPartner)
    CIFTextBox*         m_pLog;                  // +0x3730 control 304
    BYTE                m_bKeepWhileHidden;      // +0x3734
    BYTE                abyReserved3735[3];

private:
    CIFExchange(const CIFExchange&);            // not defined
    CIFExchange& operator=(const CIFExchange&); // not defined
};

C_ASSERT(sizeof(CIFExchange) == 0x3738);
C_ASSERT(offsetof(CIFExchange, m_bConfirmed)         == 0x7BC);
C_ASSERT(offsetof(CIFExchange, m_bSelfLocked)        == 0x7BE);
C_ASSERT(offsetof(CIFExchange, m_pSelfName)          == 0x7C0);
C_ASSERT(offsetof(CIFExchange, m_pConfirmButton)     == 0x7C8);
C_ASSERT(offsetof(CIFExchange, m_apSelfSlots)        == 0x7D4);
C_ASSERT(offsetof(CIFExchange, m_apPartnerSlots)     == 0x804);
C_ASSERT(offsetof(CIFExchange, m_aSelfItems)         == 0x838);
C_ASSERT(offsetof(CIFExchange, m_aPartnerItems)      == 0x1DF8);
C_ASSERT(offsetof(CIFExchange, m_pSelfGoldText)      == 0x33B8);
C_ASSERT(offsetof(CIFExchange, m_n64SelfGold)        == 0x33C0);
C_ASSERT(offsetof(CIFExchange, m_n64PartnerGold)     == 0x33C8);
C_ASSERT(offsetof(CIFExchange, m_pWarningIcon)       == 0x33D0);
C_ASSERT(offsetof(CIFExchange, m_pPartnerTip)        == 0x33E0);
C_ASSERT(offsetof(CIFExchange, m_selfPreview)        == 0x33E4);
C_ASSERT(offsetof(CIFExchange, m_partnerPreview)     == 0x3588);
C_ASSERT(offsetof(CIFExchange, m_pPartner)           == 0x372C);
C_ASSERT(offsetof(CIFExchange, m_pLog)               == 0x3730);
C_ASSERT(offsetof(CIFExchange, m_bKeepWhileHidden)   == 0x3734);

// 0x00EEC1E8: the CIFExchange runtime-class record (defined in CIFExchange.cpp).
extern SGWndRuntimeClass g_CIFExchangeRuntimeClass;
