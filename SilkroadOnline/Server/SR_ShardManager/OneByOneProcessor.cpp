#include "SR_ShardManager/OneByOneProcessor.h"

#include <algorithm>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/QueMT.h"
#include "ServerFramework/ServerBody.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/ServerFramework.h"
#include "ServerCommon/PoolObject.h"
#include "SR_ShardManager/ShardExtern.h"

using ServerFramework::CServerProcessBase;

enum
{
    ONE_BY_ONE_MSG_REQUEST      = 0x791F,
    ONE_BY_ONE_MSG_RESULT       = 0xB91F,
    SILK_HISTORY_QUERY          = 0x631A,

    CASH_OP_REGISTER            = 0,
    CASH_OP_CANCEL              = 0xFF,

    SILK_QUERY_RELAY_FAILED     = 0xA1,
};

CChunkAllocatorST<_JOB_DATA> _JOB_DATA::s_Pool(NULL, 0, 500, "_JOB_DATA");
CChunkAllocatorST<_HISTORY_FOR_BUYING_SILK_DATA> _HISTORY_FOR_BUYING_SILK_DATA::s_Pool(
    NULL, 0, 500, "_HISTORY_FOR_BUYING_SILK_DATA");

void _HISTORY_FOR_BUYING_SILK_DATA::Release()
{
    PoolObject_Release(this, "_HISTORY_FOR_BUYING_SILK_DATA");
}

// sSilkHistoryData_Write
void _HISTORY_FOR_BUYING_SILK_DATA::Write(CMsg* pMsg) const
{
    pMsg->WriteBytes(&dwJID, 4);
    pMsg->WriteBytes(&qwKey, 8);
    pMsg->WriteBytes(&by10, 1);
    pMsg->WriteBytes(&by11, 1);
}

unsigned __int64 OneByOne_GetPerfMs()
{
    static LARGE_INTEGER s_liFrequency;
    static bool s_bFrequency = false;
    if (!s_bFrequency)
    {
        s_bFrequency = true;
        QueryPerformanceFrequency(&s_liFrequency);
    }
    LARGE_INTEGER liCount;
    QueryPerformanceCounter(&liCount);
    return (unsigned __int64)((double)liCount.QuadPart / (double)s_liFrequency.QuadPart * 1000.0);
}

_JOB_DATA::_JOB_DATA(const unsigned __int64& qwKey, _HISTORY_FOR_BUYING_SILK_DATA* pParam)
{
    m_bInUse = 1;
    m_nType = ONE_BY_ONE_JOB_SILK_HISTORY;
    m_qwKey = qwKey;
    m_bDispatched = FALSE;
    m_pParam = pParam;
    m_qwStartMs = OneByOne_GetPerfMs();
}

void _JOB_DATA::Release()
{
    PoolObject_Release(this, "_JOB_DATA");
}

// -------------------------------------------------------------------------------------------

COneByOneProcessor::~COneByOneProcessor()
{
}

// Only the processor thread starts and retires jobs. The main thread can report
// a failed relay after cancellation, timeout or reuse of the pooled job.
// Keep the ticket local to the relay context. Zero is idle and -1 is failed.
static volatile LONG s_lSilkRelay = 0;
static DWORD s_dwNextSilkTicket = 0;

void COneByOneProcessor::NotifyRelayFailure(DWORD dwTicket)
{
    if (dwTicket && dwTicket <= 0x7FFFFFFF)
        InterlockedCompareExchange(&s_lSilkRelay, -1, (LONG)dwTicket);
}

void COneByOneProcessor::OnMsg_791F(CMsg* pMsg, DWORD, DWORD_PTR, ServerFramework::CMassiveMsg*)
{
    DWORD dwType;
    *pMsg >> dwType;
    if (dwType == 1)
        OnCashRequest(pMsg);
}

void COneByOneProcessor::OnCashRequest(CMsg* pMsg)
{
    BYTE byOperation = 0;
    SilkHistoryRequest req;
    *pMsg >> byOperation >> req;
    const unsigned __int64 qwKey = ((unsigned __int64)req.dw2 << 32) | req.dw1;

    if (byOperation == CASH_OP_REGISTER)
    {
        _HISTORY_FOR_BUYING_SILK_DATA* pData = PoolObject_Alloc<_HISTORY_FOR_BUYING_SILK_DATA>();
        if (!pData)
            return;
        pData->dwJID = req.dwSessionID;
        pData->by10 = req.by1;
        pData->qwKey = qwKey;
        pData->by11 = req.byOperation;
        unsigned __int64 qwJobKey = qwKey;
        RegisterJob(qwJobKey, pData);
    }
    else if (byOperation == CASH_OP_CANCEL)
    {
        unsigned __int64 qwJobKey = qwKey;
        std::map<unsigned __int64, _JOB_DATA*>::iterator it = m_mapJob.find(qwJobKey);
        if (it != m_mapJob.end() && it->second->m_pParam->dwJID == req.dwSessionID)
            CompleteJob(qwJobKey);
    }
    else
    {
        LogPrintf(0x2000000, "UnRegistered Operation was detected!! (%d)", byOperation);
    }
}

void COneByOneProcessor::OnCashResult_B91F(CMsg* pMsg)
{
    BYTE byResult;
    unsigned __int64 qwKey = 0;
    *pMsg >> byResult;
    *pMsg >> qwKey;
    std::map<unsigned __int64, _JOB_DATA*>::iterator it = m_mapJob.find(qwKey);
    if (it != m_mapJob.end() && it->second->m_bDispatched &&
        it->second->m_pParam->dwJID == pMsg->m_dwSessionID)
        CompleteJob(qwKey);
}

void COneByOneProcessor::CheckJobTimeouts()
{
    std::map<unsigned __int64, _JOB_DATA*>::iterator it = m_mapJob.begin();
    while (it != m_mapJob.end())
    {
        _JOB_DATA* pJob = it->second;
        unsigned __int64 qwAge = OneByOne_GetPerfMs() - pJob->m_qwStartMs;
        // CompleteJob erases the job's node: the loop steps on first (the original steps from
        // the erased node).
        ++it;
        if (qwAge > ONE_BY_ONE_JOB_TIMEOUT ||
            (pJob->m_bDispatched && InterlockedCompareExchange(&s_lSilkRelay, 0, -1) == -1))
            CompleteJob(pJob->m_qwKey);
    }
}

void COneByOneProcessor::RegisterJob(const unsigned __int64& qwKey, _HISTORY_FOR_BUYING_SILK_DATA* pParam)
{
    if (m_mapJob.find(qwKey) != m_mapJob.end())
    {
        // The parameter of a repeated key goes back to its pool (the original keeps it).
        PoolObject_FreePtr(pParam);
        return;
    }
    _JOB_DATA* pJob = PoolObject_Alloc<_JOB_DATA>();
    if (!pJob)
    {
        PoolObject_FreePtr(pParam);
        return;
    }
    *pJob = _JOB_DATA(qwKey, pParam);
    m_mapJob.insert(std::map<unsigned __int64, _JOB_DATA*>::value_type(qwKey, pJob));
    m_deqPending.push_back(qwKey);
}

void COneByOneProcessor::DispatchJob(const unsigned __int64& qwKey)
{
    std::map<unsigned __int64, _JOB_DATA*>::iterator it = m_mapJob.find(qwKey);
    if (it == m_mapJob.end())
        return;
    _JOB_DATA* pJob = it->second;
    pJob->m_bDispatched = TRUE;
    m_bBusy = TRUE;
    (this->*m_aStart[pJob->m_nType])(pJob);
}

void COneByOneProcessor::CompleteJob(const unsigned __int64& qwKey)
{
    std::map<unsigned __int64, _JOB_DATA*>::iterator it = m_mapJob.find(qwKey);
    if (it == m_mapJob.end())
        return;
    _JOB_DATA* pJob = it->second;
    // Cancellation and timeout can occur before dispatch or during the relay.
    if (pJob->m_bDispatched)
    {
        InterlockedExchange(&s_lSilkRelay, 0);
        m_bBusy = FALSE;
    }
    else
    {
        std::deque<unsigned __int64>::iterator pending =
            std::find(m_deqPending.begin(), m_deqPending.end(), qwKey);
        if (pending != m_deqPending.end())
            m_deqPending.erase(pending);
    }
    if (pJob->m_nType)
    {
        (this->*m_aComplete[pJob->m_nType])(pJob);
    }
    PoolObject_FreePtr(pJob);
    m_mapJob.erase(it);
}

unsigned __int64 COneByOneProcessor::PopPendingKey()
{
    unsigned __int64 qwKey = m_deqPending.front();
    m_deqPending.pop_front();
    return qwKey;
}

void COneByOneProcessor::StartSilkQuery_631A(_JOB_DATA* pJob)
{
    // Group 3 skips the relay but still needs a local result to clear m_bBusy.
    if (SelfDivision_IsInGroup3() != 1 && g_pMainProcess)
    {
        CMsg* pMsg = g_pBSNet->AllocMsg(FALSE);
        if (!pMsg)
        {
            CompleteJob(pJob->m_qwKey);
            return;
        }
        pMsg->SetOpcode(SILK_HISTORY_QUERY);
        DWORD dwOne = 1;
        pMsg->WriteBytes(&dwOne, 4);
        // The body ID of this server (the first WORD of g_pSelfBody 0x8588B4; the GlobalManager
        // answers to that body).
        pMsg->WriteBytes(&g_pSelfBody->wID, 2);
        pJob->m_pParam->Write(pMsg);

        if (++s_dwNextSilkTicket > 0x7FFFFFFF)
            s_dwNextSilkTicket = 1;
        InterlockedExchange(&s_lSilkRelay, (LONG)s_dwNextSilkTicket);
        if (ServerFramework::RelayMsgToBody_6008(g_pMainProcess, pMsg,
                                                 g_pSelfBody->pDivision->wGlobalManagerID, 0, 0,
                                                 s_dwNextSilkTicket))
        {
            return;
        }
    }

    CMsg* pResult = g_pBSNet->AllocMsg(FALSE);
    if (!pResult)
    {
        CompleteJob(pJob->m_qwKey);
        return;
    }
    pResult->SetOpcode(ONE_BY_ONE_MSG_RESULT);
    pResult->m_dwSessionID = pJob->m_pParam->dwJID;
    DWORD dwType = 1;
    BYTE byResult = SILK_QUERY_RELAY_FAILED;
    pResult->WriteBytes(&dwType, 4);
    pResult->WriteBytes(&byResult, 1);
    pResult->WriteBytes(&pJob->m_qwKey, 8);
    CTask* pTask = (CTask*)GetOwner();
    if (!pTask || !pTask->m_pQueue || !pTask->m_pQueue->Push(pResult))
    {
        g_pBSNet->ReleaseMsg(pResult);
        CompleteJob(pJob->m_qwKey);
    }
}

void COneByOneProcessor::FreeJobParam(_JOB_DATA* pJob)
{
    if (!pJob || !pJob->m_pParam)
        return;
    PoolObject_FreePtr(pJob->m_pParam);
}
