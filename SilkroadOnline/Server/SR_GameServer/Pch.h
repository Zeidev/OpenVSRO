#pragma once

// The precompiled header of SR_GameServer (targets.py): BSLib\Pch.h and the few headers of the
// game that two thirds of its sources include and that take most of their compile time. A source
// still includes what it uses (PCH=0 and CI check that).
#include "BSLib/Pch.h"

#include "ServerCommon/ReferenceData.h"
#include "ServerCommon/InstanceRecords.h"
#include "ServerCommon/ShardDB.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/Transaction.h"
#include "SR_GameServer/Quest/NormalEvent.h"
#include "SR_GameServer/Quest/QuestTemplates.h"
