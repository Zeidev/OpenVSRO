#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSQuickStart.h"
#include <new>                                  // placement new
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGame.h"                              // g_Game: the game data, the window, the settings; BeginNetRequest / SendNetMessage
#include "CPSQuit.h"                            // g_CPSQuitRuntimeClass
#include "CPSTitle.h"                           // g_nSelectedShardId
#include "client/ClientNet.h"                   // g_pClientNet: the shard list, the login
#include "StringConvert.h"                      // WideToLString
#include "SCharacterListEntry.h"

// 0x00EED974 (registered at 0xD75100): "CPSQuickStart", sizeof 0x10C, base CPSOuterInterface.
SGWndRuntimeClass g_CPSQuickStartRuntimeClass("CPSQuickStart", CPSQuickStart::CreateObject,
                                              CPSQuickStart::DestroyObject,
                                              &g_CPSOuterInterfaceRuntimeClass, sizeof(CPSQuickStart), 0);

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CPSMissionRuntimeClass;   // 0x00EED874  the game

// 0x00EC2444: "internal test" (Korean), 0x00EC2448: a developer's account, 0x00EC244C: "1".
const wchar_t* CPSQuickStart::s_pszServer   = L"\ub0b4\ubd80\ud14c\uc2a4\ud2b8";
const wchar_t* CPSQuickStart::s_pszAccount  = L"\uc804\ubcd1\uaddc";
const wchar_t* CPSQuickStart::s_pszPassword = L"1";
// 0x00EECC1C: the original holds 0xFFFFFFFF here (nothing writes it), so the character list answer
// faults building a string from it; the rewrite joins with an empty name.
const wchar_t* CPSQuickStart::s_pszCharacter = L"";

namespace
{
    // MSG_CONNECT_RESULT results.
    enum
    {
        CONNECT_OK               = 1,
        CONNECT_BAD_VERSION      = 2,
        CONNECT_NOT_SERVICE_TIME = 3,
        CONNECT_FAILED           = 4,
    };
    // MSG_LOGIN_RESULT results.
    enum
    {
        LOGIN_OK                = 1,
        LOGIN_WRONG_ID          = 2,
        LOGIN_ACCOUNT_ERROR     = 3,    // the sub-result: 1 stopped, 2 cannot connect, 3 no account
        LOGIN_ALREADY_IN        = 4,
        LOGIN_SERVER_BUSY       = 6,
    };
    const wchar_t kErrorCodePrefix = L'C';
}

// 0x862B50
CPSQuickStart::CPSQuickStart()   // : CPSOuterInterface()
{
}

// 0x862E00
CPSQuickStart* CPSQuickStart::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSQuickStart));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSQuickStart();
}

// 0x862B30
void CPSQuickStart::DestroyObject(CPSQuickStart* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSQuickStart();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x862B80): ~CPSOuterInterface only.
CPSQuickStart::~CPSQuickStart()
{
}

// slot 0 (0x862B70)
void* CPSQuickStart::GetClassMetadataAddress()
{
    return &g_CPSQuickStartRuntimeClass;
}

// slot 1 (0x862DF0): the dword at record+0x0C (0x00EED980).
INT_PTR CPSQuickStart::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSQuickStartRuntimeClass.pParent;
}

// slot 10 (0x862B90)
char CPSQuickStart::OnCreate(int nParam)
{
    BSDebugOutput("CPSQuickStart::OnCreate (%d)", nParam);
    if ( !InitializeGatewayConnection() )
    {
        ChangeProcess(&g_CPSQuitRuntimeClass);
        return 0;
    }
    g_Game.LoadGameData();
    g_nOuterScreenFlag = 1;   // setter 0x849C50
    g_Game.ApplyWindowMode();
    ShowWindow(g_Game.GetHWnd(), SW_SHOWNORMAL);
    UpdateWindow(g_Game.GetHWnd());
    return 1;
}

// slot 11 (0x862C10)
char CPSQuickStart::OnDestroy()
{
    return 1;
}

// slot 6 (0x863AD0)
int CPSQuickStart::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    switch ( pMsg->m_wMsgID )
    {
    case MSG_CONNECT_RESULT:
    {
        DWORD dwResult = 0;
        DWORD dwDetail = 0;
        *pMsg >> dwResult;
        *pMsg >> dwDetail;
        switch ( dwResult )
        {
        case CONNECT_OK:
            g_pClientNet->RequestShardList();
            break;
        case CONNECT_BAD_VERSION:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_VERSION");
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        case CONNECT_NOT_SERVICE_TIME:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_NOT_SERVICE_TIME");
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        case CONNECT_FAILED:
            ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", kErrorCodePrefix, (int)dwResult);
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        default:
            break;
        }
        return 0;
    }

    case MSG_SHARD_LIST:
    {
        DWORD dwUnused = 0;
        *pMsg >> dwUnused;
        *pMsg >> dwUnused;
        // The shard of the test server.
        const SShardInfo* pShard = NULL;
        const LString strServer = WideToLString(s_pszServer);
        const ClientShardList* pShards = g_pClientNet->GetShardList();
        for ( ClientShardList::const_iterator it = pShards->begin(); it != pShards->end(); ++it )
        {
            if ( LString((*it)->strName.c_str()) == strServer )
            {
                pShard = *it;
                break;
            }
        }
        if ( !pShard )
        {
            // (The original also traces "------Wrong Server Name-----" through the empty debug
            // function 0x49D620.)
            ChangeProcess(&g_CPSQuitRuntimeClass);
            return 1;
        }
        WORD wShardId = pShard->wShardId;
        g_nSelectedShardId = wShardId;
        g_Game.m_settings.dwSelectedShardId = wShardId;
        g_Game.m_settings.strAccountId = s_pszAccount;
        g_Game.m_settings.strRecentServer = s_pszServer;
        if ( !g_pClientNet->Login(WideToLString(s_pszAccount).c_str(), WideToLString(s_pszPassword).c_str(),
                                  wShardId, 1) )
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_SEVER_CONNECT");
        return 0;
    }

    case MSG_LOGIN_RESULT:
    {
        DWORD dwSubResult = 0;
        DWORD dwResult = 0;
        *pMsg >> dwSubResult;
        *pMsg >> dwResult;
        switch ( dwResult )
        {
        case LOGIN_OK:
            // (The original traces "------Client_Start_Content_sucess------" through 0x49D620.)
            if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_CHARACTER);
                BYTE byAction = CHARACTER_LIST;
                msg << byAction;
                SendNetMessage(&msg);
            }
            break;
        case LOGIN_WRONG_ID:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CITATION_ID");
            break;
        case LOGIN_ACCOUNT_ERROR:
            if ( dwSubResult == 1 )
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ACCOUNT_STOP");
            else if ( dwSubResult == 2 )
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ACCOUNT_CONNECT_IMPOSSIBILE");
            else if ( dwSubResult == 3 )
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_THERE_IS_NO_ACCOUNT_INFO");
            break;
        case LOGIN_ALREADY_IN:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_OVERLAP");
            break;
        case 5: case 7: case 8: case 9: case 10:
            ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", kErrorCodePrefix, (int)dwResult);
            break;
        case LOGIN_SERVER_BUSY:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_SERVER_BUSY_CONNECT_IMPOSSIBILE");
            break;
        default:
            break;
        }
        return 0;
    }

    case MSG_SERVER_NOTICE:
        HandleDisconnect(pMsg);
        return 0;

    case OPCODE_JOIN_ACK:
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult == 1 )
        {
            m_nState = STATE_JOINING;
            ChangeProcess(&g_CPSMissionRuntimeClass);
        }
        else
        {
            WORD wError = 0;
            *pMsg >> wError;
            HandleCharacterCreationError(wError);
        }
        return 0;
    }

    case OPCODE_CHARACTER_ACK:
    {
        BYTE byAction = 0;
        BYTE byResult = 0;
        *pMsg >> byAction;
        *pMsg >> byResult;
        if ( byResult != 1 )
        {
            WORD wError = 0;
            *pMsg >> wError;
            HandleCharacterCreationError(wError);
        }
        else if ( byAction == CHARACTER_LIST )
        {
            LVector<SCharacterListEntry*>::Type vecCharacters;
            vecCharacters.clear();
            BYTE byCount = 0;
            *pMsg >> byCount;
            int nCount = byCount;
            vecCharacters.resize(nCount, NULL);
            for ( int i = 0; i < nCount; ++i )
            {
                vecCharacters.at(i) = new SCharacterListEntry();
                vecCharacters.at(i)->Deserialize(pMsg);
            }

            // Join with the built-in character.
            LWString strName(s_pszCharacter);
            int nFound = -1;
            for ( int i = 0; i < nCount; ++i )
            {
                if ( vecCharacters.at(i)->strName == strName )
                {
                    nFound = i;
                    break;
                }
            }
            if ( nFound < 0 )
            {
                // (The original traces "------Wrong Character Name------" through 0x49D620.)
                ChangeProcess(&g_CPSQuitRuntimeClass);
            }
            else if ( BeginNetRequest(OPCODE_JOIN, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_JOIN);
                msg.WriteWideString(strName.c_str());
                SendNetMessage(&msg);
            }
            for ( int i = 0; i < nCount; ++i )
                delete vecCharacters.at(i);
            AdjustInputLockCount(1);
        }
        AdjustInputLockCount(0);
        return 0;
    }

    default:
        return 0;
    }
}
