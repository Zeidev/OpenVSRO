#pragma once

#include "ServerFramework/ServerProcessMain.h"

// Relayed opcodes handled by the certification server itself (target body is this one).
enum
{
    CERT_MSG_SHARD_UPDATE_REQ = 0x6310, // {WORD shard, BYTE type, string name | short max user}
    CERT_MSG_SHARD_UPDATE_ACK = 0xA310, // {BYTE result, WORD shard, BYTE type, the value}
    CERT_MSG_RELAY_NO_REPLY   = 0x631C, // relayed without an answer
};

// Main process of the certification server (task SERVER_TASK_MAIN): the framework
// packets (identification, certification request via CertArch_OnCertificationRequest,
// status) plus the relayed shard updates of the SMC.
class CCertificationMainProcess : public ServerFramework::CServerProcessMain
{
    BS_DECLARE_DYNCREATE(CCertificationMainProcess)                             // 0

public:
    CCertificationMainProcess();
    virtual ~CCertificationMainProcess();                                       // 1

    // InitMsgHandlers: the base handlers plus 0x6310 and 0x631C.
    virtual void InitMsgHandlers();                                             // 6
    // Logs every established module session (cord up) in the log list.
    virtual void OnCordEstablished(SERVER_CORD* pCord, SERVER_BODY* pPeer);     // 41
    // A relayed message without a handler still gets the failure answer
    // {2, relay ID, opcode} (the base only logs and drops it).
    virtual void OnUnhandledMsg(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                                ServerFramework::CMassiveMsg* pMassive);        // 9
    // After the base identification handling, announces this server's state to the
    // peer. A peer that certified before this server reached its final state would
    // otherwise never learn that state until the next change (the peer's own
    // broadcast happened before its cord was up).
    virtual void OnMsg_2001(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                            ServerFramework::CMassiveMsg* pMassive);            // 20
    // 0x2005 (massive): body / cord states. A reported body state 0 ("unknown")
    // does not erase the loading (Cert) icon set on cord establishment.
    virtual void OnMsg_2005(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                            ServerFramework::CMassiveMsg* pMassive);            // 26

    // 0x6310 (relayed to this body): the shard name or user limit changed in the
    // certification database and in the loaded architecture; answers 0xA310 through
    // the relay ack. 0x631C is relayed without an answer.
    virtual void OnMsg_6310(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                            ServerFramework::CMassiveMsg* pMassive);            // 49
    virtual void OnMsg_631C(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                            ServerFramework::CMassiveMsg* pMassive);            // 50

    // Status poll timer: asks every directly connected peer for the states of the
    // whole architecture (0x6005). Needed because the GlobalManager removes its
    // parent (this server) from its notify set after its own initialisation, so
    // state broadcasts from the division never reach the certification window
    // afterwards; the 0x2005 answers still do.
    bool OnStatusPollTimer(BYTE byTimerID);
};

C_ASSERT(sizeof(CCertificationMainProcess) == 0x400C8);
