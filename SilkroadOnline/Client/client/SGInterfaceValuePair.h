#pragma once

#include <windows.h>

// SGInterfaceValuePair: two dwords. The element of CGInterface's queued and pending action lists
// (+0x4B8 / +0x4C4, list node 16 bytes; AddPendingAction 0x783BC0 stores {nAction, nParam}).
struct SGInterfaceValuePair
{
    int nFirst;             // +0x00
    INT_PTR nSecond;            // +0x04
};
C_ASSERT(sizeof(SGInterfaceValuePair) == 0x08);
