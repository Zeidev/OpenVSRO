#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "SPartyJoinRequest.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFGuildSummonReq (RTTI .?AVCIFGuildSummonReq@@): interface window 132, the "your guild master
// recalls you" agreement box (resinfo\ifmessagebox.txt sections "Create" + "MsgBoxSimple", 330 x 110):
// the text UIIT_MSG_GUILD_RECALL_ANSWER with accept (252) / refuse (253) buttons. Opened by the 0x7030
// handler (CNetProcessSecond::OnGuildSummonRequest), which fills the request through SetSummonRequest;
// the answer goes out as request 0x7031. Unanswered, the box closes itself after 180 s without an
// answer. sizeof 0x83C (the factory CreateObject 0x6601B0 allocates 2108 bytes). Runtime-class record
// 0xEE9A88 (registered at 0xD6BB50, deleter 0x65FD70), base CIFFrame.
//
// Primary vtable 0xDA0924 (CIFFrame's slots); overrides:
//   0 0x65FF30 GetClassMetadataAddress   1 0x65FF50 GetClassMetadataValue   2 0x65FFF0 ~CIFGuildSummonReq
//   3 0x65FD90 GetSharedDispatchMetadata 5 0x65FE60 OnTimer               10 0x660220 OnCreate
// Message map 0xDA08C4 (entries 0xEB7690): control 252 -> OnAcceptButton (0x65FDD0), 253 ->
// OnRefuseButton (0x65FE20).
class CIFGuildSummonReq : public CIFFrame
{
public:
    enum
    {
        CONTROL_BODY         = 0,       // the layout's frame (sized by OnCreate)
        CONTROL_TITLE        = 10,      // created by OnCreate
        CONTROL_DRAG_AREA    = 11,
        CONTROL_TEXT         = 251,
        CONTROL_ACCEPT       = 252,
        CONTROL_REFUSE       = 253,
        TIMER_TIMEOUT        = 1,
        // The answers of CInterfaceNetSender::SendRequest7031.
        ANSWER_REFUSE        = 0,
        ANSWER_ACCEPT        = 1,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x65FF30): the CIFGuildSummonReq runtime-class record (0xEE9A88).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65FF50): the record's +0x0C dword (0xEE9A94, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65FF00 (scalar deleting 0x65FFF0 frees through MemCacheFree).
    virtual ~CIFGuildSummonReq();
    // slot 3 (0x65FD90): the message map 0xDA08C4.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x65FE60): timer 1 (180 s without an answer): the box closes; nothing is sent.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x660220): CIFFrame's create, the message-box layout, the title and the drag area, the
    // buttons and the text placed; the 180 s timeout starts. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x660130
    CIFGuildSummonReq();

    // 0x6601B0: factory create entry of the runtime-class record: MemCacheAlloc(0x83C) + ctor; NULL
    // when the allocation fails.
    static CIFGuildSummonReq* CreateObject();
    // 0x65FD70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildSummonReq* pObject);

    // --- message-map handlers ---
    // 0x65FDD0 (control 252): a filled request is accepted; the box hides.
    void OnAcceptButton();
    // 0x65FE20 (control 253): the request is refused; the box closes.
    void OnRefuseButton();

    // 0x65FDA0 (the 0x7030 handler 0x88D840): the request shown (the two ids are echoed in the answer;
    // the wait time feeds the delay gauge on success, 0xB031).
    void SetSummonRequest(DWORD dwRequesterId, DWORD dwGuildId, DWORD dwWaitTime);

public:
    CIFStatic*          m_pTitle;           // +0x7B0 control 10
    CIFWnd*             m_pDragArea;        // +0x7B4 control 11 (a CIFDragableArea)
    CIFWnd*             m_pBody;            // +0x7B8 control 0 of the layout
    DWORD               m_dwWaitTime;       // +0x7BC SetSummonRequest's third value (read by 0xB031)
    DWORD               m_dwRequesterId;    // +0x7C0 echoed in the answer
    DWORD               m_dwGuildId;        // +0x7C4
    SPartyJoinRequest   m_request;          // +0x7C8 constructed / destroyed only (shared window template)

private:
    CIFGuildSummonReq(const CIFGuildSummonReq&);            // not defined
    CIFGuildSummonReq& operator=(const CIFGuildSummonReq&); // not defined
};

C_ASSERT(sizeof(CIFGuildSummonReq) == 0x83C);
C_ASSERT(offsetof(CIFGuildSummonReq, m_pTitle)        == 0x7B0);
C_ASSERT(offsetof(CIFGuildSummonReq, m_dwWaitTime)    == 0x7BC);
C_ASSERT(offsetof(CIFGuildSummonReq, m_dwRequesterId) == 0x7C0);
C_ASSERT(offsetof(CIFGuildSummonReq, m_request)       == 0x7C8);

// 0x00EE9A88: the CIFGuildSummonReq runtime-class record (defined in CIFGuildSummonReq.cpp).
extern SGWndRuntimeClass g_CIFGuildSummonReqRuntimeClass;
