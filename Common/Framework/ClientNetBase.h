#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/NetEngine.h"
#include "Common/Framework/ClientNetDataBase.h"

class CMsg;
class CTask;

// Gateway opcodes sent by CClientNetBase (the client task's own opcodes are CLIENT_MSG_* in
// ClientProcessBase.h).
enum
{
    GATEWAY_MSG_SHARD_LIST_REQ      = 0x6101,
    GATEWAY_MSG_LOGIN_REQ           = 0x6102,
    GATEWAY_MSG_SHARD_LIST_PING_REQ = 0x6106,
};

// Results of CClientNetBase::Start.
enum
{
    CLIENTNET_START_OK              = 0,
    CLIENTNET_START_INIT_FAILED     = 5,
    CLIENTNET_START_IO_TASK_FAILED  = 6,
    CLIENTNET_START_REGISTER_FAILED = 7,
    CLIENTNET_START_TASK_FAILED     = 8,
    CLIENTNET_START_NO_GATEWAY      = 9,
    CLIENTNET_START_NO_LOCALHOST    = 10,
    CLIENTNET_START_NO_LOCAL_HOST   = 11,
    CLIENTNET_START_OK_NO_ARG       = 0x11,
};

// SendToPeer for an empty peer slot.
#define CLIENTNET_ERR_NO_PEER 0x8002

// Shared status block next to the network object (0x3C bytes); only the string has a
// constructor. The download part is the lParam of the progress notification
// CLIENT_WM_DOWNLOAD_PROGRESS. A program derives its CLIENTNET_SHARED from it.
template <class TString>
struct SClientNetSharedBase
{
    DWORD               dwDownloading;  // +0   connected to the download server
    TString             strClientPath;  // +4   Start's pszClientPath; files are received below
    DWORD               dwFileCount;    // +20
    BYTE                byTotalPercent; // +24
    DWORD               dwFilesDone;    // +28
    CLIENT_PATCH_FILE*  pCurrentFile;   // +2C
    BYTE                byFilePercent;  // +30
    BYTE                abyPad31[3];    // +31  never written (b34 is at +34)
    BYTE                b34;           // +34  from 0x6902
    BYTE                b35;            // +35  from 0x6902
    DWORD               dw38;           // +38  from 0x6902
};

// The client network object: owns the engine (g_pBSNet points to m_NetEngine once started),
// connects to a gateway and wraps the sending of messages to the server session and of datagrams
// to the peers. Its state is in the program's g_pClientNetData (TData, derived from
// CClientNetDataBase); TShared is the program's CLIENTNET_SHARED.
//
// The base declares the vftable slots 0..28, which every program has in this order; the program's
// CClientNet derives from it and declares its own slots after them (the login of slot 4 is the
// program's, and so is the destructor, which comes last). The bodies are in ClientNetBase.inl,
// which the program's ClientNet.cpp includes and instantiates.
template <class TData, class TShared>
class CClientNetBase
{
public:
    typedef typename TData::String          String;
    typedef typename TData::PatchFileList   PatchFileList;
    typedef typename TData::FarmList        FarmList;
    typedef typename TData::ShardList       ShardList;
    typedef typename TData::NoticeVector    NoticeVector;
    typedef typename TData::GatewayAddrMap  GatewayAddrMap;

    // Initialises the engine on the first call, then connects to the first gateway of
    // pGateways that accepts (its ID goes to *pbyGatewayID). CLIENTNET_START_*.
    virtual BYTE Start(DWORD dwStartMode, DWORD_PTR dwTaskParam, BYTE byLocale,
                       const char* pszClientName, DWORD dwVersion,
                       const GatewayAddrMap* pGateways, BYTE* pbyGatewayID, WORD wPort,
                       const char* pszClientPath, DWORD dwUnused,
                       DWORD bUseMsgQueue);                                         // 0
    virtual void Shutdown();                                                        // 1
    // Only while connected to the gateway.
    virtual void RequestShardList();                                                // 2
    virtual void RequestShardListPing();                                            // 3
    // 0x6102 to the gateway; remembers the ID (lower case) and the password.
    virtual bool Login(const char* pszID, const char* pszPassword, WORD wShardID,
                       BYTE byFlag) = 0;                                            // 4
    // Drops the session and the queued messages and connects to the last server again.
    virtual BOOL Reconnect();                                                       // 5
    virtual bool OpenDatagram();                                                    // 6
    // Posts an empty message to the client task (CClientProcessBase connects to the download
    // server / cancels the download).
    virtual bool PostConnectDownload();                                             // 7
    virtual bool PostCancelDownload();                                              // 8
    virtual CMsg* AllocMsg(WORD wOpcode, BOOL bEncrypted);                          // 9
    virtual LONG ReleaseMsg(CMsg* pMsg);                                            // 10
    // Sends to the server session and releases the message; -1 without a session.
    virtual int SendMsg(CMsg* pMsg);                                                // 11
    virtual CQueMT9x<CMsg*>* GetRecvQueue();                                        // 12
    virtual PatchFileList* GetPatchFileList();                                      // 13
    virtual FarmList* GetFarmList();                                                // 14
    virtual ShardList* GetShardList();                                              // 15
    virtual TShared* GetShared();                                                   // 16
    // Datagram message with the own slot and the pair value of (own slot, bySlot) (0xFFFF when
    // out of the table).
    virtual CMsg* CreatePeerMsg(WORD wOpcode, BYTE bySlot);                         // 17
    // Slot 0 is the server address. Releases the message only when it was sent.
    virtual int SendToPeer(BYTE bySlot, CMsg* pMsg);                                // 18
    virtual int SendPeerHello(BYTE bySlot);                                         // 19
    virtual void GetLocalAddress(DWORD* pdwIP, String* pstrHostName);               // 20
    // Copies the unread part of pMsg to every other peer, then releases pMsg.
    virtual LONG BroadcastToPeers(CMsg* pMsg);                                      // 21
    virtual void HelloAllPeers();                                                   // 22
    // Last write time of a client file.
    virtual int GetFileTime(const char* pszPath, FILETIME* pftLastWrite);           // 23
    virtual BOOL IsFileTime(const char* pszPath, DWORD dwLow, DWORD dwHigh);        // 24
    virtual NoticeVector* GetNotices();                                             // 25
    virtual BOOL IsConnected();                                                     // 26
    virtual void GetBlockInfo(String* pstrReason, String* pstrEndTime);             // 27
    virtual BYTE IsConnecting();                                                    // 28

protected:
    // 0x4C86D0 (usercall: bySlot in bl, g_pClientNetData for the rest): the pair value of (own slot,
    // bySlot) of the pair table, 0xFFFF when either is above the table's m_nMax.
    static WORD GetPeerPairValue(BYTE bySlot);

    CClientNetBase() {}
    // Not virtual: the program's destructor takes the last slot.
    ~CClientNetBase() {}

public:
    DWORD       m_dwShardListFormat;    // +4   not initialised; see ReadShardList
    CNetEngine  m_NetEngine;            // +8
    CTask*      m_pClientTask;          // +3DC task of the CClientProcessBase proactor
};

// Proactor IDs of the engine's I/O task and of the client task (ClientNetBase.cpp).
extern DWORD g_dwNetIoTaskID;
extern DWORD g_dwClientTaskID;

// (defined in Common/Framework/MassiveMsg.cpp)
extern IBSNet* g_pBSNet;
