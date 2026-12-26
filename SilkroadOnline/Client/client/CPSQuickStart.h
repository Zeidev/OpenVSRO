#pragma once

#include <windows.h>          // BYTE, DWORD
#include <stddef.h>           // offsetof
#include "CPSOuterInterface.h"

// CPSQuickStart (RTTI .?AVCPSQuickStart@@, vftable 0xDD8664, 41 slots; sizeof 0x10C -- the factory
// CreateObject 0x862E00 allocates 268 bytes). Direct base CPSOuterInterface at +0, no own members. A
// developer screen without a layout: it connects to the gateway, logs in with the built-in test
// server / account / password, asks for the character list and joins the game with the built-in
// character name, then runs CPSMission. Every failure goes to CPSQuit.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x862B70 GetClassMetadataAddress      1 0x862DF0 GetClassMetadataValue    2 0x862E70 ~CPSQuickStart
//  [3, 4 CObjChild]  [5 CPSOuterInterface::OnTimer]   6 0x863AD0 ReturnZeroForArgument (ProcessPacket)
//  [7..9 CGWndBase]   10 0x862B90 OnCreate        11 0x862C10 OnDestroy (1)
//  [12, 13 CPSOuterInterface]  [14..37 CGWndBase / CGWnd / CProcess]  [38, 39 CProcess]
//  [40 CPSOuterInterface::ShowQuitDialog]
class CPSQuickStart : public CPSOuterInterface
{
public:
    // Network-layer notifications and agent answers ProcessPacket handles.
    enum
    {
        MSG_CONNECT_RESULT      = 0x0FF1,   // gateway connection result: dword result, dword detail
        MSG_SHARD_LIST          = 0x0FF2,   // the shard list arrived: two dwords
        MSG_LOGIN_RESULT        = 0x0FF3,   // login result: dword sub-result, dword result
        MSG_SERVER_NOTICE       = 0x0FFC,
        OPCODE_JOIN             = 0x7001,
        OPCODE_CHARACTER        = 0x7007,
        OPCODE_JOIN_ACK         = 0xB001,
        OPCODE_CHARACTER_ACK    = 0xB007,
        CHARACTER_LIST          = 2,
        STATE_JOINING           = 14,       // m_nState when the join was accepted
    };

public:
    // slot 0 (0x862B70): return the CPSQuickStart runtime-class record (0x00EED974).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x862DF0): return the record's +0x0C dword (0x00EED980, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x862B80 (~CPSOuterInterface only); scalar deleting thunk 0x862E70
    // frees through MemCacheFree.
    virtual ~CPSQuickStart();
    // slot 6 (0x863AD0): ProcessPacket: the gateway connection, the shard list (login), the login
    // result (the character list request), the character list (the join), the join answer, the
    // notice. 0 (1 when the test server is missing).
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x862B90): the gateway connection (else CPSQuit), the game data, the window. 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x862C10): 1.
    virtual char OnDestroy();

public:
    // 0x862B50: CPSOuterInterface().
    CPSQuickStart();

    // 0x862E00: factory create entry: MemCacheAlloc(0x10C) + ctor; NULL when the allocation fails.
    static CPSQuickStart* CreateObject();
    // 0x862B30: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSQuickStart* pObject);

    // 0x00EC2444 / 0x00EC2448 / 0x00EC244C: the built-in test server, account and password;
    // 0x00EECC1C: the character name.
    static const wchar_t* s_pszServer;
    static const wchar_t* s_pszAccount;
    static const wchar_t* s_pszPassword;
    static const wchar_t* s_pszCharacter;

private:
    CPSQuickStart(const CPSQuickStart&);              // not defined
    CPSQuickStart& operator=(const CPSQuickStart&);   // not defined
};

// 0x00EED974: the CPSQuickStart runtime-class record (defined in CPSQuickStart.cpp).
extern SGWndRuntimeClass g_CPSQuickStartRuntimeClass;

C_ASSERT(sizeof(CPSQuickStart) == 0x10C);
