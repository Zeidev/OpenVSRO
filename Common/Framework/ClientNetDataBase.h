#pragma once

#include <winsock2.h>
#include <windows.h>

#include <functional>
#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "BSNet/Msg.h"
#include "BSNet/QueMT.h"
#include "Common/Framework/FileTransMgrFM.h"

// The connection state of the client network object (CClientNetBase): the part every program
// that talks to the gateway / agent / download servers carries in the same layout (+0..+0x208).
// A program derives its CClientNetData from CClientNetDataBase and appends its own fields (its
// peer state, and whatever sits in front of it). The program also picks the allocator of the
// strings and containers (TAlloc) and the records of the shard list (TShard), the farm list
// (TFarm, derived from SClientFarmBase) and the notices (TNotice, derived from
// SClientNoticeBase).

// A file of the patch list of 0xA100 (0x324 bytes). szLocalPath and ftLastWrite are filled
// while the files are downloaded.
struct CLIENT_PATCH_FILE
{
    DWORD       dwID;                   // +0
    char        szName[MAX_PATH];       // +4
    char        szPath[MAX_PATH];       // +108 directory below the client directory, or the
                                        //      pack file directory when bPacked
    DWORD       dwSize;                 // +20C
    BYTE        bPacked;                // +210 goes into a pack file
    FILETIME    ftLastWrite;            // +214 of the received file
    DWORD       dwReceivedSize;         // +21C 0 until the file is received
    char        szLocalPath[MAX_PATH];  // +220 where the file is received
};

C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, dwSize) == 0x20C);
C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, ftLastWrite) == 0x214);
C_ASSERT(FIELD_OFFSET(CLIENT_PATCH_FILE, szLocalPath) == 0x220);
C_ASSERT(sizeof(CLIENT_PATCH_FILE) == 0x324);

// Date and time as the gateway sends it (16 bytes); the last four bytes are not used.
struct PACKET_DATETIME
{
    WORD        wYear;                  // +0
    WORD        wMonth;                 // +2
    WORD        wDay;                   // +4
    WORD        wHour;                  // +6
    WORD        wMinute;                // +8
    WORD        wSecond;                // +A
    DWORD       dwC;                    // +C
};

C_ASSERT(sizeof(PACKET_DATETIME) == 16);

// A farm of the shard list of 0xA101 (0x20 bytes).
template <class TString>
struct SClientFarmBase
{
    BYTE        byID;                   // +0
    TString     strName;                // +4
};

// A notice of 0xA104 (0x48 bytes).
template <class TString>
struct SClientNoticeBase
{
    TString         strSubject;         // +0
    TString         strArticle;         // +1C
    PACKET_DATETIME Date;               // +38
};

// Server types of m_dwServerType (the name in 0x2001).
enum
{
    CLIENT_SERVER_GATEWAY   = 1,
    CLIENT_SERVER_AGENT     = 2,
};

template <template <class> class TAlloc, class TFarm, class TShard, class TNotice>
class CClientNetDataBase
{
public:
    typedef std::basic_string<char, std::char_traits<char>, TAlloc<char> > String;
    typedef TFarm   Farm;
    typedef TShard  Shard;
    typedef TNotice Notice;
    typedef std::list<CLIENT_PATCH_FILE*, TAlloc<CLIENT_PATCH_FILE*> > PatchFileList;
    typedef std::list<TFarm*, TAlloc<TFarm*> > FarmList;
    typedef std::list<TShard*, TAlloc<TShard*> > ShardList;
    typedef std::vector<TNotice*, TAlloc<TNotice*> > NoticeVector;
    // Gateway addresses tried by CClientNetBase::Start in map order: (gateway ID, host name or
    // IP).
    typedef std::pair<BYTE, String> GatewayAddr;
    typedef std::map<DWORD, GatewayAddr, std::less<DWORD>,
                     TAlloc<std::pair<const DWORD, GatewayAddr> > > GatewayAddrMap;

protected:
    // The fields the constructor leaves alone are marked.
    CClientNetDataBase()
    {
        m_byLocale = 0;
        m_dwVersion = 0;
        m_dwSessionID = 0;
        m_bConnecting = 0;
    }

    // Deletes the entries of the containers.
    ~CClientNetDataBase()
    {
        for (typename NoticeVector::iterator it = m_vecNotices.begin();
             it != m_vecNotices.end(); ++it)
        {
            if (*it)
                delete *it;
        }
        m_vecNotices.clear();

        if (m_listFarms.size())
        {
            for (typename FarmList::iterator it = m_listFarms.begin(); it != m_listFarms.end();
                 ++it)
            {
                if (*it)
                    delete *it;
            }
            m_listFarms.clear();
        }

        if (m_listShards.size())
        {
            for (typename ShardList::iterator it = m_listShards.begin();
                 it != m_listShards.end(); ++it)
            {
                if (*it)
                    delete *it;
            }
            m_listShards.clear();
        }

        if (m_listPatchFiles.size())
        {
            for (typename PatchFileList::iterator it = m_listPatchFiles.begin();
                 it != m_listPatchFiles.end(); ++it)
            {
                delete *it;
            }
            m_listPatchFiles.clear();
        }
    }

public:
    BYTE                    m_byLocale;         // +0
    String                  m_strClientName;    // +4
    DWORD                   m_dwVersion;        // +20
    DWORD_PTR                   m_dwTaskParam;      // +24  not initialised; the dialog window
    DWORD                   m_dwStartMode;      // +28  not initialised; login needs 2 or 3
    DWORD                   m_dwServerType;     // +2C  not initialised; CLIENT_SERVER_*
    DWORD                   m_dwSessionID;      // +30
    BYTE                    m_bConnecting;      // +34
    DWORD                   m_dwLoginToken;     // +38  not initialised
    String                  m_strAgentHost;     // +3C  from 0xA102
    WORD                    m_wAgentPort;       // +58  not initialised
    String                  m_strDownloadHost;  // +5C  from 0xA100
    WORD                    m_wDownloadPort;    // +78  not initialised
    String                  m_strServerHost;    // +7C
    WORD                    m_wServerPort;      // +98  not initialised
    String                  m_strUserID;        // +9C  lower case
    String                  m_strPassword;      // +B8
    DWORD                   m_dwConnectTick;    // +D4  not initialised
    DWORD                   m_dwNewVersion;     // +D8  not initialised; from 0xA100
    PatchFileList           m_listPatchFiles;   // +DC
    FarmList                m_listFarms;        // +E8
    ShardList               m_listShards;       // +F4  login needs entries
    DWORD                   m_dwLastSendTick;   // +100 not initialised
    CFileTransMgrFM         m_FileTransMgr;     // +104
    String                  m_strClientPath;    // +13C
    BYTE                    m_bReconnecting;    // +158 not initialised; the session is
                                                //      closed on purpose
    BYTE                    m_bPatchNeeded;     // +159 not initialised
    CQueMT9x<CMsg*>         m_RecvQueue;        // +15C
    NoticeVector            m_vecNotices;       // +1BC
    DWORD                   m_bUseMsgQueue;     // +1CC not initialised; CClientProcessBase
                                                //      queues its notifications instead of
                                                //      posting them to the window
    String                  m_strBlockReason;   // +1D0 from 0xA102
    String                  m_strBlockEndTime;  // +1EC from 0xA102, formatted
};
