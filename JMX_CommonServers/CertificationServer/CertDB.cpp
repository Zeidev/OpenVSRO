#include "CertDB.h"

#include <string.h>

#include "BSLib/DB/Database.h"
#include "BSLib/DB/DBQuery.h"
#include "ServerFramework/CertArch.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/Trigger.h"
#include <strsafe.h>

using namespace ServerFramework;

namespace
{

enum CERT_TABLE
{
    CERT_TABLE_MODULE = 0,
    CERT_TABLE_CONTENT,
    CERT_TABLE_DIVISION,
    CERT_TABLE_FARM,
    CERT_TABLE_FARM_CONTENT,
    CERT_TABLE_SHARD,
    CERT_TABLE_MACHINE,
    CERT_TABLE_BODY,
    CERT_TABLE_CORD,
    CERT_TABLE_COUNT,
};

// The nine tables and their sizes: the CDBQuery packed row size (the columns of the
// SELECT in order at their natural sizes) and the wire record it fills (the rest of the
// record stays zeroed: pointer slots, the shard locals, the GlobalManager /
// MachineManager body words that CertArch_BuildServerNotifyTargets links).
// The SRO_CERTIFICATION schema of the community Replace.Certification tool (the same
// queries it runs): every body and cord row is part of the architecture, a cord's
// ChildID is the connecting (outlet) body and ParentID the accepting (inlet) one.
const char* g_apszCertTableQuery[CERT_TABLE_COUNT] = {
    "SELECT ID, Name FROM Module",
    "SELECT ID, Name FROM Content",
    "SELECT ID, Name, DBConfig FROM Division",
    "SELECT ID, DivisionID, Name, DBConfig FROM Farm",
    "SELECT FarmID, ContentID FROM FarmContent",
    "SELECT ID, FarmID, ContentID, Name, DBConfig, LogDBConfig, MaxUser, "
    "ShardManagerID FROM Shard",
    "SELECT ID, DivisionID, Name, PublicIP, PrivateIP FROM ServerMachine",
    "SELECT ID, DivisionID, FarmID, ShardID, MachineID, ModuleID, ModuleType, "
    "CertifierID, BindPort FROM ServerBody",
    "SELECT ID, ChildID, ParentID, BindType FROM ServerCord",
};

const int g_anCertTableRowSize[CERT_TABLE_COUNT] = {
    1 + 64,          // Module: BYTE, char[64]
    1 + 64,          // Content: BYTE, char[64]
    1 + 32 + 256,    // Division: BYTE, char[32], char[256]
    1 + 1 + 32 + 256,// Farm: BYTE, BYTE, char[32], char[256]
    1 + 1,           // FarmContent: BYTE, BYTE
    2 + 1 + 1 + 32 + 256 + 256 + 2 + 2, // Shard
    4 + 1 + 32 + 16 + 16,               // ServerMachine
    2 + 1 + 1 + 2 + 4 + 1 + 1 + 2 + 2,  // ServerBody
    4 + 2 + 2 + 1,                      // ServerCord
};

const int g_anCertTableRecordSize[CERT_TABLE_COUNT] = {
    sizeof(CERT_MODULE),     sizeof(CERT_CONTENT),   sizeof(CERT_DIVISION),
    sizeof(CERT_FARM),       sizeof(CERT_FARM_CONTENT), sizeof(CERT_SHARD),
    sizeof(CERT_MACHINE),    sizeof(SERVER_BODY),    sizeof(SERVER_CORD),
};

// CDBQuery trigger of the architecture load: every row allocates its wire record
// (zeroed) and is pushed to the table's list.
class CCertArchLoader
{
public:
    CertModuleList* m_pModules;
    CertContentList* m_pContents;
    CertDivisionList* m_pDivisions;
    CertFarmList* m_pFarms;
    CertFarmContentList* m_pFarmContents;
    CertShardList* m_pShards;
    CertMachineList* m_pMachines;
    ServerBodyList* m_pBodies;
    ServerCordList* m_pCords;

    CCertArchLoader()
        : m_pModules(new CertModuleList), m_pContents(new CertContentList),
          m_pDivisions(new CertDivisionList), m_pFarms(new CertFarmList),
          m_pFarmContents(new CertFarmContentList), m_pShards(new CertShardList),
          m_pMachines(new CertMachineList), m_pBodies(new ServerBodyList),
          m_pCords(new ServerCordList)
    {
    }

    int OnRow(DWORD_PTR dwQuery, DWORD_PTR)
    {
        CDBQuery* pQuery = (CDBQuery*)dwQuery;
        const int nTable = (int)pQuery->m_dwParam;
        if (!pQuery->m_bRowFetched)
        {
            BYTE* pRecord = (BYTE*)operator new(g_anCertTableRecordSize[nTable]);
            memset(pRecord, 0, g_anCertTableRecordSize[nTable]);
            pQuery->m_pBuffer = pRecord;
            pQuery->m_nRowSize = g_anCertTableRowSize[nTable];
            return 1;
        }
        switch (nTable)
        {
        case CERT_TABLE_MODULE:
            m_pModules->push_back((CERT_MODULE*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_CONTENT:
            m_pContents->push_back((CERT_CONTENT*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_DIVISION:
            m_pDivisions->push_back((CERT_DIVISION*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_FARM:
            m_pFarms->push_back((CERT_FARM*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_FARM_CONTENT:
            m_pFarmContents->push_back((CERT_FARM_CONTENT*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_SHARD:
            m_pShards->push_back((CERT_SHARD*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_MACHINE:
            m_pMachines->push_back((CERT_MACHINE*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_BODY:
            m_pBodies->push_back((SERVER_BODY*)pQuery->m_pBuffer);
            break;
        case CERT_TABLE_CORD:
            m_pCords->push_back((SERVER_CORD*)pQuery->m_pBuffer);
            break;
        }
        return 1;
    }
};

bool LoadTable(CDBSessionMgr* pSession, CCertArchLoader* pLoader, CClassTrigger<CCertArchLoader>* pTrigger,
               int nTable)
{
    CDBQuery query;
    query.m_pSession = pSession;
    query.m_pTrigger = pTrigger;
    query.m_dwParam = (DWORD)nTable;
    query.m_nSession = 0;
    if (FAILED(StringCchCopyA(query.m_szQuery, sizeof(query.m_szQuery),
                              g_apszCertTableQuery[nTable])))
    {
        LogPrintf(0x2000000, "certification load: query text too long: %s",
                  g_apszCertTableQuery[nTable]);
        return false;
    }
    if (query.Execute() < 0)
    {
        LogPrintf(0x2000000, "certification load failed: %s", g_apszCertTableQuery[nTable]);
        return false;
    }
    (void)pLoader;
    return true;
}

std::string EscapeSqlString(const char* pszText)
{
    std::string strEscaped;
    for (const char* p = pszText; *p; ++p)
    {
        if (*p == '\'')
            strEscaped += "''";
        else
            strEscaped += *p;
    }
    return strEscaped;
}

bool ExecUpdate(CDBSessionMgr* pSession, const char* pszSql)
{
    const int nResult = CDatabase::ExecDirect(pszSql, pSession, 0);
    return nResult == SQL_SUCCESS || nResult == SQL_SUCCESS_WITH_INFO;
}

} // namespace

bool CertDB_LoadArchitecture(CDBSessionMgr* pSession)
{
    CCertArchLoader loader;
    CClassTrigger<CCertArchLoader> trigger(&loader);
    trigger.m_pfnTrigger2 = &CCertArchLoader::OnRow;

    for (int nTable = 0; nTable < CERT_TABLE_COUNT; ++nTable)
    {
        if (!LoadTable(pSession, &loader, &trigger, nTable))
            return false;
    }

    // The framework takes the front of the body list as its own body: the
    // certification body goes first.
    BYTE byCertModule = 0;
    for (CertModuleList::iterator it = loader.m_pModules->begin();
         it != loader.m_pModules->end(); ++it)
    {
        if (_stricmp((*it)->szName, "Certification") == 0)
            byCertModule = (*it)->byID;
    }
    if (!byCertModule)
    {
        LogPrintf(0x2000000, "module 'Certification' not found in table Module");
        return false;
    }
    bool bFound = false;
    for (ServerBodyList::iterator it = loader.m_pBodies->begin();
         it != loader.m_pBodies->end(); ++it)
    {
        if ((*it)->byModuleID == byCertModule)
        {
            loader.m_pBodies->splice(loader.m_pBodies->begin(), *loader.m_pBodies, it);
            bFound = true;
            break;
        }
    }
    if (!bFound)
    {
        LogPrintf(0x2000000, "no ServerBody of module 'Certification'");
        return false;
    }

    CertData_BuildServerNameMap(loader.m_pModules);
    if (!CertArch_BuildServerNotifyTargets(loader.m_pContents, loader.m_pDivisions,
                                           loader.m_pFarms, loader.m_pFarmContents,
                                           loader.m_pShards, loader.m_pMachines,
                                           loader.m_pBodies, loader.m_pCords))
    {
        LogPrintf(0x2000000, "certification architecture is unusable");
        return false;
    }
    return true;
}

bool CertDB_UpdateShardName(CDBSessionMgr* pSession, WORD wShard, const char* pszName)
{
    char szSql[512];
    if (FAILED(StringCchPrintfA(szSql, sizeof(szSql), "UPDATE Shard SET Name = '%s' WHERE ID = %d",
                                EscapeSqlString(pszName).c_str(), (int)wShard)))
        return false;
    return ExecUpdate(pSession, szSql);
}

bool CertDB_UpdateShardMaxUser(CDBSessionMgr* pSession, WORD wShard, int nMaxUser)
{
    char szSql[256];
    if (FAILED(StringCchPrintfA(szSql, sizeof(szSql), "UPDATE Shard SET MaxUser = %d WHERE ID = %d",
                                nMaxUser, (int)wShard)))
        return false;
    return ExecUpdate(pSession, szSql);
}

int CertDB_GetSilkData(CDBSessionMgr* pSession, int nJID, int anValues[4])
{
    CDBQuery query;
    query.m_pSession = pSession;
    query.m_pBuffer = (BYTE*)anValues;
    query.m_nBufferSize = sizeof(int) * 4;
    query.m_nRowSize = sizeof(int) * 4;
    query.m_pTrigger = NULL;
    query.m_nSession = 0;
    return query.ExecuteFormat(
        "DECLARE @ReturnValue int DECLARE @SilkOwn int DECLARE @SilkGift int DECLARE @Mileage int "
        "EXEC @ReturnValue = _GetSilkDataForGameServer %d, @SilkOwn OUTPUT, @SilkGift OUTPUT, "
        "@Mileage OUTPUT SELECT @ReturnValue, @SilkOwn, @SilkGift, @Mileage",
        nJID);
}
