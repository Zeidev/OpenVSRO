// CServiceManagerProcess: patches. The SMC prepares a patch (0x7104: every DownloadServer and
// every GatewayServer in service confirms 0x6308, then a PreparePatch job runs), uploads it
// (0x7100: the module version and its file list; GlobalManager then requests the files from the
// SMC through the framework file transfer) and GlobalManager passes it to the DownloadServers
// (0x6305 with the file list; they request the files). When every DownloadServer has all files
// the patch is recorded (RecordPatchData) and the DownloadServers reload the versions.
// Progress goes to the SMC as 0x3101 / 0x3102.

#include "ServiceManagerProcess.h"

#include <strsafe.h>

#include "GlobalManagerSvcFwd.h"
#include "ServiceManagerJobs.h"
#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "ServerFramework/CertArch.h"
#include "ServerFramework/FileTransMgr.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/ServerProcess.h"

using namespace ServerFramework;

static void WriteByte(CMsg* pMsg, BYTE b)
{
    pMsg->WriteBytes(&b, 1);
}

static void WriteByte(CMassiveMsg* pMsg, BYTE b)
{
    pMsg->Write(&b, 1);
}

static void SendAndRelease(DWORD_PTR dwSessionID, CMsg* pMsg)
{
    g_pBSNet->SendMsg(dwSessionID, pMsg);
    g_pBSNet->ReleaseMsg(pMsg);
}

// The progress messages to the uploading SMC. The original passes the session as the encryption
// flag of the message.
static void SendPatchProgress(sServiceManagerUser* pUser, WORD wOpcode, BYTE byStep,
                              BYTE byResult, SM_PATCH_TARGET* pTarget = NULL)
{
    CMsg* pMsg = g_pBSNet->AllocMsg((BOOL)pUser->dwSessionID);
    if (!pMsg)
        return;
    pMsg->SetOpcode(wOpcode);
    WriteByte(pMsg, byStep);
    WriteByte(pMsg, byResult);
    if (pTarget)
    {
        pMsg->WriteBytes(&pTarget->pBody->wID, 2);
        pMsg->WriteBytes(&pTarget->wFilesLeft, 2);
    }
    SendAndRelease(pUser->dwSessionID, pMsg);
}

void CServiceManagerProcess::SendPatchBusy(DWORD dwSessionID)
{
    CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
    pMsg->SetOpcode(0x3103);
    WriteByte(pMsg, 1);
    SendAndRelease(dwSessionID, pMsg);
}

// ---------------------------------------------------------------------------------------------
// 0x7100 (massive) {MODULE_VERSION, WORD count, count MODULE_VERSION_FILE}: the upload.

void CServiceManagerProcess::OnMsg_7100(CMsg*, DWORD, DWORD_PTR, CMassiveMsg* pMassive)
{
    DWORD dwSessionID = pMassive->m_dw36;
    if (m_bPatchUploading)
    {
        SendPatchBusy(dwSessionID);
        return;
    }
    if (!FindUser(dwSessionID))
        return;
    ModuleVersion_FreeAllData();
    *pMassive >> m_PatchModule;
    WORD wCount;
    *pMassive >> wCount;
    m_wPatchFileCount = wCount;
    ModuleVersionList* pModules = new ModuleVersionList;
    ModuleVersionFileList* pFiles = new ModuleVersionFileList;
    for (int i = wCount; i > 0; --i)
    {
        MODULE_VERSION_FILE* pFile = (MODULE_VERSION_FILE*)operator new(sizeof(*pFile));
        *pMassive >> *pFile;
        pFiles->push_back(pFile);
    }
    ModuleVersion_StoreAndIndexLists(pFiles, pModules);
    m_bPatchUploading = 1;
    m_pPatchUser = FindUser(pMassive->m_dw36);
    m_wPatchFilesLeft = wCount;
    m_nPatchStep = 0;
    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    if (!pReply)
    {
        CancelPatchUpload();
        return;
    }
    pReply->SetOpcode(0xB100);
    WriteByte(pReply, 1);
    SendAndRelease(pMassive->m_dw36, pReply);
    char szSubDir[MAX_PATH];
    if (FAILED(StringCchPrintfA(szSubDir, MAX_PATH, "%d_%d", m_PatchModule.byModuleID,
                                m_PatchModule.ab0[5])) ||
        !g_FileTransMgr.BuildRecvQueueAndStart(dwSessionID, szSubDir, pFiles))
        OnFileFailed();
}

// {BYTE result}: 2 cancels the upload.
void CServiceManagerProcess::OnMsg_A305(CMsg* pMsg, DWORD, DWORD_PTR, CMassiveMsg*)
{
    if (!m_bPatchUploading || !m_pPatchUser)
        return;
    BYTE byResult;
    *pMsg >> byResult;
    if (byResult == 2)
        CancelPatchUpload();
}

// ---------------------------------------------------------------------------------------------
// The file transfer events.

bool CServiceManagerProcess::IsPatchDelivered()
{
    for (SMPatchTargetMap::iterator it = m_mapPatchTarget.begin(); it != m_mapPatchTarget.end();
         ++it)
    {
        if (it->second.wFilesLeft > 0)
            return false;
    }
    return true;
}

bool CServiceManagerProcess::SendPatchToDownloadServers()
{
    m_nPatchStep = 1;
    ServerBodyList* pList = g_pServerBodyList;
    for (ServerBodyList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        if (pBody->pModule != CertModule_FindByName("DownloadServer"))
            continue;
        if (pBody->nState != 5)
            return false;
        SERVER_CORD* pCord = ServerBody_Find(pBody->wID);
        if (!pCord || !pCord->dwSessionID)
            return false;
        SM_PATCH_TARGET target;
        target.pBody = pBody;
        target.dwSessionID = pCord->dwSessionID;
        target.wFilesLeft = m_wPatchFileCount;
        target.bSent = 0;
        target.bB = 0;
        m_mapPatchTarget.insert(SMPatchTargetMap::value_type(pCord->dwSessionID, target));
    }
    if (m_mapPatchTarget.empty())
        return false;
    ModuleVersionFileList* pFiles = g_pModuleVersionFileList;
    for (SMPatchTargetMap::iterator it = m_mapPatchTarget.begin(); it != m_mapPatchTarget.end();
         ++it)
    {
        CMassiveMsg* pMsg = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
        pMsg->SetOpcode(0x6305);
        DWORD dwCount = (WORD)pFiles->size();
        pMsg->Write(&dwCount, 2);
        for (ModuleVersionFileList::iterator itFile = pFiles->begin(); itFile != pFiles->end();
             ++itFile)
        {
            pMsg->Write(*itFile, sizeof(MODULE_VERSION_FILE));
        }
        pMsg->SendTo(it->second.dwSessionID, FALSE);
        it->second.bSent = 1;
    }
    return true;
}

void CServiceManagerProcess::OnFileDone(DWORD dwSessionID)
{
    if (!m_pPatchUser)
        return;
    if (m_nPatchStep == 0)
    {
        // a file of the SMC was received
        if (dwSessionID != m_pPatchUser->dwSessionID || !m_wPatchFilesLeft)
            return;
        if (--m_wPatchFilesLeft)
            return;
        FileXfer_ClearPendingFiles();
        SendPatchProgress(m_pPatchUser, 0x3101, 1, 1);
        if (SendPatchToDownloadServers())
            return;
        SendPatchProgress(m_pPatchUser, 0x3102, 2, 1);
        CancelPatchUpload();
        return;
    }
    if (m_nPatchStep != 1)
        return;
    // a DownloadServer received a file
    SMPatchTargetMap::iterator it = m_mapPatchTarget.find(dwSessionID);
    if (it == m_mapPatchTarget.end() || !it->second.wFilesLeft)
        return;
    SM_PATCH_TARGET& target = it->second;
    --target.wFilesLeft;
    if (!IsPatchDelivered())
    {
        SendPatchProgress(m_pPatchUser, 0x3101, 1, 2, &target);
        return;
    }
    SendPatchProgress(m_pPatchUser, 0x3101, 2, 1);
    SM_JOB* pJob = COverlapJob_RecordPatchData::Alloc();
    static_cast<COverlapJob_RecordPatchData*>(pJob)->Setup(m_pTask, &m_PatchModule,
                                                           g_pModuleVersionFileList,
                                                           m_pPatchUser->dwSessionID);
    CServerProcessBase* pProcess = (CServerProcessBase*)m_pTask->GetJob();
    pProcess->SendOverlapJob(pJob, NULL);
    for (it = m_mapPatchTarget.begin(); it != m_mapPatchTarget.end(); ++it)
    {
        pJob = COverlapJob_ModuleVersionData::Alloc();
        static_cast<COverlapJob_ModuleVersionData*>(pJob)->Setup(m_pTask, it->second.dwSessionID);
        pProcess->SendOverlapJob(pJob, NULL);
    }
    m_bPatchUploading = 0;
    m_nPatchStep = -1;
    m_pPatchUser = NULL;
    m_mapPatchTarget.clear();
}

void CServiceManagerProcess::OnFileFailed()
{
    if (!m_pPatchUser)
        return;
    SendPatchProgress(m_pPatchUser, 0x3102, 2, 2);
    CancelPatchUpload();
}

void CServiceManagerProcess::OnCordClosed()
{
    if (!m_bPatchUploading || !m_pPatchUser || m_nPatchStep != 1)
        return;
    SendPatchProgress(m_pPatchUser, 0x3102, 2, 2);
    CancelPatchUpload();
}

// ---------------------------------------------------------------------------------------------
// 0x7104 {BYTE module, BYTE}: prepare a patch; 0xA309 {BYTE result}: the answers of 0x6308.

static void SendPrepareResult(DWORD dwSessionID, BYTE byReason)
{
    CMassiveMsg* pMsg = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pMsg->SetOpcode(0xB104);
    WriteByte(pMsg, 2);
    WriteByte(pMsg, byReason);
    pMsg->SendTo(dwSessionID, FALSE);
}

void CServiceManagerProcess::OnMsg_7104(CMsg* pMsg, DWORD, DWORD_PTR, CMassiveMsg*)
{
    BYTE byModule, byPrepare181;
    *pMsg >> byModule;
    *pMsg >> byPrepare181;
    if (m_bPreparingPatch || m_bPatchUploading)
    {
        LogPrintf(0x2000000, "another patch process is in progress...try later...");
        SendPrepareResult(pMsg->m_dwSessionID, 1);
        return;
    }
    m_byPrepareModule = byModule;
    m_byPrepare181 = byPrepare181;
    m_bPreparingPatch = 1;
    m_setPrepareBody.clear();
    m_dwPrepareSession = pMsg->m_dwSessionID;
    ServerBodyList* pList = g_pServerBodyList;
    for (ServerBodyList::iterator it = pList->begin(); it != pList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        if (pBody->pModule != CertModule_FindByName("DownloadServer")
            && pBody->pModule != CertModule_FindByName("GatewayServer"))
        {
            continue;
        }
        if (pBody->pModule == CertModule_FindByName("GatewayServer") && pBody->nState != 5
            && pBody->nState != 4)
        {
            continue;
        }
        m_setPrepareBody.insert(pBody->wID);
        CMsg* pRelay = g_pBSNet->AllocMsg(FALSE);
        pRelay->SetOpcode(0x6308);
        if (!RelayMsgToBody_6008((CServerProcessBase*)m_pTask->GetJob(), pRelay, pBody->wID, 0,
                                 0, pBody->wID))
        {
            m_bPreparingPatch = 0;
            m_setPrepareBody.clear();
            LogPrintf(0x2000000, "can't relay 'prepare_patch_req' to associated front "
                                 "servers!!! check if online or not");
            SendPrepareResult(pMsg->m_dwSessionID, 2);
            return;
        }
    }
    if (m_setPrepareBody.empty())
    {
        m_bPreparingPatch = 0;
        SendPrepareResult(m_dwPrepareSession, 2);
    }
}

// sub_469890: the other end of a cord of this server.
static WORD PeerBodyID(SERVER_CORD* pCord)
{
    if (pCord->wFromID != g_pSelfBody->wID && pCord->wToID != g_pSelfBody->wID)
        BSAssertFail();
    if (pCord->wFromID == g_pSelfBody->wID)
        return pCord->wToID;
    return pCord->wFromID;
}

void CServiceManagerProcess::OnMsg_A308(CMsg* pMsg, DWORD, DWORD_PTR, CMassiveMsg*)
{
    BYTE byResult;
    *pMsg >> byResult;
    SERVER_CORD* pCord = ServerCordMap_FindBySession(pMsg->m_dwSessionID);
    if (!pCord)
    {
        LogPrintf(0x2000000,
                  "'prepare_patch_ack' received but can't find server cord !!! what the hell -_-;");
        return;
    }
    if (!m_bPreparingPatch)
    {
        LogPrintf(0x2000000,
                  "invalid 'prepare_patch_ack', currently patch process is not working...");
        return;
    }
    std::set<WORD>::iterator it = m_setPrepareBody.find(PeerBodyID(pCord));
    if (it == m_setPrepareBody.end())
    {
        LogPrintf(0x2000000, "'prepare_patch_req' faild! check configuration setting of Server "
                             "Cord from _Certification DB ... (contact to Joymax server team)");
        return;
    }
    if (byResult == 2)
    {
        m_bPreparingPatch = 0;
        m_setPrepareBody.clear();
        LogPrintf(0x2000000, "an associated front server has returned 'prepare_patch_ack' with "
                             "fail... check it out!");
        SendPrepareResult(m_dwPrepareSession, 2);
        return;
    }
    m_setPrepareBody.erase(it);
    if (!m_setPrepareBody.empty())
        return;
    m_bPreparingPatch = 0;
    COverlapJob_PreparePatch* pJob = COverlapJob_PreparePatch::Alloc();
    pJob->Setup(m_pTask, m_dwPrepareSession, m_byPrepareModule, m_byPrepare181);
    PostJob(pJob);
}
