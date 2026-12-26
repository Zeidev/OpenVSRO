#pragma once

#include <windows.h>
#include <stddef.h>
#include "CScriptCommandBase.h"

// SC_AniToNameDel (RTTI .?AVSC_AniToNameDel@@): the S_ObjectAniToNameDel command of a CGScript:
// `S_ObjectAniToNameDel <object> "<animation>"`: end a loaded animation of the character. The command
// object of S_ObjectAniToIndexDel (0x527730 / 0x51B280) and S_ObjectAniStopAll (0x527900 / 0x51B2E0) too.
// Parsed by CGScript::Parse_S_ObjectAniToNameDel (0x5272A0),
// run by CGScript::Process_S_ObjectAniToNameDel (0x51B140). sizeof 0x14.
class SC_AniToNameDel : public CScriptCommandBase
{
public:
    // 0x5043D0 (inline); scalar deleting destructor 0x506F20
    SC_AniToNameDel() {}

    DWORD m_dwObjectId;                     // +0x0C
    DWORD_PTR m_dwAnimation;                    // +0x10 the animation handle (S_ObjectAniToNameDel) or index (S_ObjectAniToIndexDel)
};

C_ASSERT(offsetof(SC_AniToNameDel, m_dwObjectId) == 0x0C);
C_ASSERT(offsetof(SC_AniToNameDel, m_dwAnimation) == 0x10);
C_ASSERT(sizeof(SC_AniToNameDel) == 0x14);
