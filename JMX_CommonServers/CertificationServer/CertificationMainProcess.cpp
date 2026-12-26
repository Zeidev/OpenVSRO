#include "CertificationMainProcess.h"

#include <string.h>

#include "CertificationServer.h"
#include "CertDB.h"
#include "ServerFramework/ServerDataExtern.h"

using namespace ServerFramework;

BS_IMPLEMENT_DYNCREATE(CCertificationMainProcess, &CServerProcessMain::classCServerProcessMain)

CCertificationMainProcess::CCertificationMainProcess()
{
}

CCertificationMainProcess::~CCertificationMainProcess()
{
}

void CCertificationMainProcess::InitMsgHandlers()
{
    CServerProcessMain::InitMsgHandlers();
    RegisterHandler(CERT_MSG_SHARD_UPDATE_REQ, &CCertificationMainProcess::OnMsg_6310);
    RegisterHandler(CERT_MSG_RELAY_NO_REPLY, &CCertificationMainProcess::OnMsg_631C);
    RegisterTimer(1, 3000,
                  static_cast<PFN_PROCESS_TIMER>(&CCertificationMainProcess::OnStatusPollTimer));
}

// The architecture view draws the state of the body again, if there is a window.
static void NotifyBodyChanged(SERVER_BODY* pBody)
{
#ifndef OPENVSRO_NO_UI
    if (g_hServerArchView)
        PostMessageA(g_hServerArchView, WM_SERVER_BODY_CHANGED, 0, (LPARAM)pBody);
#else
    (void)pBody;
#endif
}

void CCertificationMainProcess::OnCordEstablished(SERVER_CORD* pCord, SERVER_BODY* pPeer)
{
    if (pPeer)
        LogPrintf(0, "module established : %d-%s (cord %d)", (int)pPeer->wID,
                  pPeer->pModule ? pPeer->pModule->szName : "?", (int)(pCord ? pCord->dwID : 0));
    // A peer that introduces itself before it reached its final state gets the
    // loading (Cert) icon until its first state broadcast arrives: it is the
    // certification body (state 3) for a peer whose own state is still unknown.
    if (pPeer && pPeer->nState == 0)
    {
        pPeer->nState = 3;
        NotifyBodyChanged(pPeer);
    }
}

void CCertificationMainProcess::OnMsg_2001(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                                           CMassiveMsg* pMassive)
{
    CServerProcessMain::OnMsg_2001(pMsg, dwRelayID, dwContext, pMassive);
    if (!g_pSelfBody)
        return;
    // Announce our state to the peer (a child that certified before we reached
    // state 5 otherwise never learns it: its own broadcast happened before its
    // cord was up, and a parent's state is not part of a 0x6005 answer either).
    CMassiveMsg* pStatus = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pStatus->SetOpcode(SERVER_STATUS_OPCODE);
    BYTE b = 1;
    pStatus->Write(&b, 1);
    b = 0;
    pStatus->Write(&b, 1);
    b = 1;
    pStatus->Write(&b, 1);
    pStatus->Write(&g_pSelfBody->wID, 2);
    pStatus->Write(&g_pSelfBody->nState, 4);
    b = 2;
    pStatus->Write(&b, 1);
    pStatus->SendTo(pMsg->m_dwSessionID, FALSE);
}

void CCertificationMainProcess::OnMsg_2005(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                                           CMassiveMsg* pMassive)
{
    // Snapshot the states before the base handler applies the answer: a poll
    // answer reports 0 for bodies the peer has never heard state from, which must
    // not erase the loading (Cert) icon of a body whose cord is up.
    std::map<WORD, int> mapBefore;
    std::map<WORD, DWORD> mapCordBefore;
    for (ServerBodyList::iterator it = g_pServerBodyList->begin();
         it != g_pServerBodyList->end(); ++it)
        mapBefore[(*it)->wID] = (*it)->nState;
    for (ServerCordList::iterator it = g_pServerCordList->begin();
         it != g_pServerCordList->end(); ++it)
        mapCordBefore[(*it)->dwID] = (*it)->dwStatus;

    CServerProcessMain::OnMsg_2005(pMsg, dwRelayID, dwContext, pMassive);

    // The division's modules never connect to this server directly: their cords
    // and states arrive only in these answers. Log every module whose cord goes
    // up (one line per cord), and show the loading (Cert) icon for a body whose
    // cord is up but whose state is still unknown.
    for (ServerCordList::iterator it = g_pServerCordList->begin();
         it != g_pServerCordList->end(); ++it)
    {
        SERVER_CORD* pCord = *it;
        if (pCord->dwStatus == 2 && mapCordBefore[pCord->dwID] != 2)
        {
            SERVER_BODY* pChild = ServerBodyInfo_Find(pCord->wFromID);
            LogPrintf(0, "module established : %d-%s (cord %d)", (int)pCord->wFromID,
                      pChild && pChild->pModule ? pChild->pModule->szName : "?",
                      (int)pCord->dwID);
        }
    }
    for (ServerBodyList::iterator it = g_pServerBodyList->begin();
         it != g_pServerBodyList->end(); ++it)
    {
        SERVER_BODY* pBody = *it;
        if (pBody->wID == g_pSelfBody->wID)
            continue;
        const int nBefore = mapBefore[pBody->wID];
        if (pBody->nState == 0 && nBefore == 3)
        {
            pBody->nState = 3;
            NotifyBodyChanged(pBody);
            continue;
        }
        if (pBody->nState != 0)
            continue;
        // Cord up but state still unknown: loading (Cert) icon.
        bool bCordUp = false;
        for (ServerCordList::iterator itCord = g_pServerCordList->begin();
             itCord != g_pServerCordList->end(); ++itCord)
        {
            SERVER_CORD* pCord = *itCord;
            if (pCord->dwStatus == 2
                && (pCord->wFromID == pBody->wID || pCord->wToID == pBody->wID))
            {
                bCordUp = true;
                break;
            }
        }
        if (bCordUp)
        {
            pBody->nState = 3;
            NotifyBodyChanged(pBody);
        }
    }
}

void CCertificationMainProcess::OnUnhandledMsg(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR dwContext,
                                               CMassiveMsg* pMassive)
{
    const WORD wOpcode = pMsg ? pMsg->GetOpcode() : pMassive->m_wOpcode;
    const DWORD dwSessionID = pMsg ? pMsg->m_dwSessionID : pMassive->m_dw36;
    CServerProcessBase::OnUnhandledMsg(pMsg, dwRelayID, dwContext, pMassive);
    if (dwRelayID == 0)
        return;
    // A relayed message this server does not handle still gets its failure answer,
    // like the certification server did before the framework module.
    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    pReply->SetOpcode(SERVER_MSG_RELAY_ACK);
    BYTE byResult = SERVER_RELAY_RESULT_FAILED;
    pReply->WriteBytes(&byResult, 1);
    pReply->WriteBytes(&dwRelayID, 4);
    pReply->WriteBytes(&wOpcode, 2);
    g_pBSNet->SendMsg(dwSessionID, pReply);
    g_pBSNet->ReleaseMsg(pReply);
}

// BODY_AND_CORDS (0x6005): asks the peer at dwSessionID for the state of every body
// and cord of the architecture; the 0x2005 answer updates the global lists (and with
// them this window) through the base handler.
bool CCertificationMainProcess::OnStatusPollTimer(BYTE)
{
    if (!g_pSelfBody || !g_pServerBodyList || !g_pServerCordList)
        return true;

    // One query per directly connected session (the GlobalManager's session carries
    // the states of its whole division).
    std::set<DWORD> setSessions;
    for (ServerCordList::iterator it = g_pServerCordList->begin();
         it != g_pServerCordList->end(); ++it)
    {
        SERVER_CORD* pCord = *it;
        if (pCord->dwSessionID != 0
            && (pCord->wFromID == g_pSelfBody->wID || pCord->wToID == g_pSelfBody->wID))
            setSessions.insert(pCord->dwSessionID);
    }
    if (setSessions.empty())
        return true;

    CMassiveMsg* pQuery = CMassiveMsg::Alloc(MASSIVE_MODE_WRITE);
    pQuery->SetOpcode(0x6005);
    BYTE b = 3;
    pQuery->Write(&b, 1);
    b = 0;
    pQuery->Write(&b, 1);
    for (ServerBodyList::iterator it = g_pServerBodyList->begin();
         it != g_pServerBodyList->end(); ++it)
    {
        b = 1;
        pQuery->Write(&b, 1);
        pQuery->Write(&(*it)->wID, 2);
    }
    b = 2;
    pQuery->Write(&b, 1);
    b = 0;
    pQuery->Write(&b, 1);
    for (ServerCordList::iterator it = g_pServerCordList->begin();
         it != g_pServerCordList->end(); ++it)
    {
        b = 1;
        pQuery->Write(&b, 1);
        pQuery->Write(&(*it)->dwID, 4);
    }
    b = 2;
    pQuery->Write(&b, 1);

    for (std::set<DWORD>::iterator it = setSessions.begin(); it != setSessions.end(); ++it)
        pQuery->SendTo(*it, FALSE);
    pQuery->Free();
    return true;
}

namespace
{

// The 0x6310 payload in either form: {WORD shard, BYTE type, string name | WORD max user}.
bool ReadShardUpdate(CMsg* pMsg, CMassiveMsg* pMassive, WORD& wShard, BYTE& byKind,
                     std::string& strName, WORD& wMaxUser)
{
    if (pMsg)
    {
        if (pMsg->GetUnreadSize() < 3)
            return false;
        *pMsg >> wShard >> byKind;
        if (byKind == 0)
        {
            *pMsg >> strName;
        }
        else if (byKind == 1)
        {
            if (pMsg->GetUnreadSize() < 2)
                return false;
            *pMsg >> wMaxUser;
        }
        return true;
    }

    pMassive->Read(&wShard, 2);
    pMassive->Read(&byKind, 1);
    if (byKind == 0)
    {
        WORD wLength = 0;
        pMassive->Read(&wLength, 2);
        strName.resize(wLength);
        if (wLength > 0)
            pMassive->Read(&strName[0], wLength);
    }
    else if (byKind == 1)
    {
        pMassive->Read(&wMaxUser, 2);
    }
    return true;
}

// The record text field: the name bytes, then zeros (the ByValTStr rule of the wire
// records, at most size - 1 characters kept when the field is written by a sender).
void CopyShardName(CERT_SHARD* pShard, const char* pszName)
{
    memset(pShard->szName, 0, sizeof(pShard->szName));
    const size_t nLength = strlen(pszName);
    memcpy(pShard->szName, pszName, nLength < sizeof(pShard->szName) ? nLength : sizeof(pShard->szName));
}

bool IsBlank(const std::string& strText)
{
    for (size_t i = 0; i < strText.size(); ++i)
    {
        if (strText[i] != ' ' && strText[i] != '\t' && strText[i] != '\r' && strText[i] != '\n')
            return false;
    }
    return true;
}

} // namespace

// 0x6310 relayed to this body (from the SMC through the GlobalManager): the shard name
// (type 0) or user limit (type 1) is written to SRO_CERTIFICATION and to the loaded
// architecture, then 0xA310 answers through the relay ack.
void CCertificationMainProcess::OnMsg_6310(CMsg* pMsg, DWORD dwRelayID, DWORD_PTR,
                                           CMassiveMsg* pMassive)
{
    WORD wShard = 0;
    WORD wMaxUser = 0;
    BYTE byKind = 0;
    std::string strName;
    const bool bParsed = ReadShardUpdate(pMsg, pMassive, wShard, byKind, strName, wMaxUser);
    const DWORD dwSessionID = pMsg ? pMsg->m_dwSessionID : pMassive->m_dw36;

    bool bOk = false;
    CERT_SHARD* pShard = NULL;
    std::map<WORD, CERT_SHARD*>::iterator itShard = g_mapCertShard.find(wShard);
    if (bParsed && itShard != g_mapCertShard.end())
    {
        pShard = itShard->second;
        if (byKind == 0)
        {
            if (!IsBlank(strName) && strName.size() <= 32
                && CertDB_UpdateShardName(g_pCertificationDBSession, wShard, strName.c_str()))
            {
                LogPrintf(0, "shard [%d] name changed : %s -> %s", (int)wShard,
                          pShard->szName, strName.c_str());
                CopyShardName(pShard, strName.c_str());
                bOk = true;
            }
        }
        else if (byKind == 1)
        {
            const short nMaxUser = (short)wMaxUser;
            if (nMaxUser > 0
                && CertDB_UpdateShardMaxUser(g_pCertificationDBSession, wShard, nMaxUser))
            {
                LogPrintf(0, "shard [%d] max user changed : %s -> %d", (int)wShard,
                          pShard->szName, (int)nMaxUser);
                pShard->w548 = wMaxUser;
                bOk = true;
            }
        }
    }

    CMsg* pReply = g_pBSNet->AllocMsg(FALSE);
    pReply->SetOpcode(CERT_MSG_SHARD_UPDATE_ACK);
    BYTE byResult = bOk ? 1 : 2;
    pReply->WriteBytes(&byResult, 1);
    pReply->WriteBytes(&wShard, 2);
    pReply->WriteBytes(&byKind, 1);
    if (byKind == 0)
        *pReply << strName;
    else if (byKind == 1)
        pReply->WriteBytes(&wMaxUser, 2);
    SendRelayReply(dwSessionID, dwRelayID, pReply);
}

// 0x631C: relayed without an answer.
void CCertificationMainProcess::OnMsg_631C(CMsg* pMsg, DWORD, DWORD_PTR, CMassiveMsg*)
{
    if (pMsg)
        pMsg->SkipRemaining();
}
