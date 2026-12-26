#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFFrame.h"
#include "SPartyJoinRequest.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFPartyMatchReqJoin (RTTI .?AVCIFPartyMatchReqJoin@@, IFPartyMatchReqJoin.cpp): interface window 131,
// the party leader's "a player wants to join" frame (resinfo\ifpartymatchreqjoin.txt): the applicant's
// name, level, race, region, guild and two mastery icons, with accept / refuse buttons; unanswered it
// times out after 10 s. sizeof 0x834 (the factory CreateObject 0x73FE60 allocates 2100 bytes).
// Runtime-class record 0xEEB92C (deleter 0x73FB40), base CIFFrame.
//
// Primary vtable 0xDB4184 (CIFFrame's slots); overrides:
//   0 0x73FD90 GetClassMetadataAddress   1 0x73FDB0 GetClassMetadataValue   2 0x73FDC0 ~CIFPartyMatchReqJoin
//   3 0x73FB60 GetSharedDispatchMetadata 5 0x73FB70 OnTimer               10 0x7400C0 OnCreate
//  21 0x73FCD0 SetExtentAlias
// Message map 0xDB40E4 (entries 0xEBCA08): control 45 -> OnAcceptButton (0x73FC40), 46 -> OnRefuseButton
// (0x73FC90).
class CIFPartyMatchReqJoin : public CIFFrame
{
public:
    enum
    {
        CONTROL_REQUEST_TEXT = 21,
        CONTROL_LEVEL        = 30,
        CONTROL_RACE         = 31,
        CONTROL_REGION       = 32,
        CONTROL_GUILD        = 33,
        CONTROL_MASTERY1     = 34,
        CONTROL_MASTERY2     = 35,
        CONTROL_ACCEPT       = 45,
        CONTROL_REFUSE       = 46,
        CONTROL_TITLE        = 50,      // created by OnCreate
        CONTROL_DRAG_AREA    = 51,
        TIMER_TIMEOUT        = 1,
        // The answers of CInterfaceNetSender::SendPartyMatchJoinAnswer.
        ANSWER_REFUSE        = 0,
        ANSWER_ACCEPT        = 1,
        ANSWER_TIMEOUT       = 2,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x73FD90): the CIFPartyMatchReqJoin runtime-class record (0xEEB92C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x73FDB0): the record's +0x0C dword (0xEEB938, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x73FD60 (scalar deleting 0x73FDC0 frees through MemCacheFree).
    virtual ~CIFPartyMatchReqJoin();
    // slot 3 (0x73FB60): the message map 0xDB40E4.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x73FB70): timer 1 (the request timed out): the timeout answer, the window closes.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7400C0): CIFFrame's create, the layout, the title and the drag area, an empty
    // request; the mastery icons show tooltips. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x73FCD0): CIFTileWnd's resize, then the title and the drag area follow the width.
    virtual int SetExtentAlias(int cx, int cy);

public:
    // 0x73FDE0
    CIFPartyMatchReqJoin();

    // 0x73FE60: factory create entry of the runtime-class record: MemCacheAlloc(0x834) + ctor; NULL
    // when the allocation fails.
    static CIFPartyMatchReqJoin* CreateObject();
    // 0x73FB40: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartyMatchReqJoin* pObject);

    // --- message-map handlers ---
    // 0x73FC40 (control 45): a pending request is accepted; the window closes.
    void OnAcceptButton();
    // 0x73FC90 (control 46): the request is refused; the window closes.
    void OnRefuseButton();

    // 0x7403F0: the window shows the join request (the two request ids are echoed in the answer); the
    // 10 s timeout starts.
    void SetRequest(DWORD dwRequestA, DWORD dwRequestB, SPartyJoinRequest request);

    // 0x740030: the name of region wRegionId: the text of its number.
    static LWString GetRegionNameText(int nRegionId);

private:
    // 0x731EB0 twin (0x73FBC0): the title and the drag area span the width (less 21 pixels).
    int  LayoutHeader();
    // 0x73FED0: the two mastery icons (picture and tooltip) of the masteries dwMastery1 / dwMastery2.
    void ShowMasteries(DWORD dwMastery1, DWORD dwMastery2);
    // The answer byAnswer is sent and the window closed (the tail of the three answer paths).
    void SendAnswer(BYTE byAnswer);

public:
    CIFStatic*          m_pTitle;       // +0x7B0 control 50
    CIFWnd*             m_pDragArea;    // +0x7B4 control 51 (a CIFDragableArea)
    DWORD               m_dwRequestA;   // +0x7B8 echoed in the answer
    DWORD               m_dwRequestB;   // +0x7BC
    SPartyJoinRequest   m_request;      // +0x7C0 the request shown

private:
    CIFPartyMatchReqJoin(const CIFPartyMatchReqJoin&);            // not defined
    CIFPartyMatchReqJoin& operator=(const CIFPartyMatchReqJoin&); // not defined
};

C_ASSERT(sizeof(CIFPartyMatchReqJoin) == 0x834);
C_ASSERT(offsetof(CIFPartyMatchReqJoin, m_pTitle)     == 0x7B0);
C_ASSERT(offsetof(CIFPartyMatchReqJoin, m_dwRequestA) == 0x7B8);
C_ASSERT(offsetof(CIFPartyMatchReqJoin, m_request)    == 0x7C0);

// 0x00EEB92C: the CIFPartyMatchReqJoin runtime-class record (defined in CIFPartyMatchReqJoin.cpp).
extern SGWndRuntimeClass g_CIFPartyMatchReqJoinRuntimeClass;
