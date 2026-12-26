# AI tactics pool full: refused summon instead of a disconnect

## Symptom and cause

With many nest monsters on a shard, summoning a pet disconnected the player. On the next login
the pet was marked as summoned (`_CharCOS.State` 3) but was neither visible nor shown in the
client's pet windows.

Every monster, NPC and COS takes one `AI::CTactics` from the game server's pool
(`AI::CInstancePool<CTactics>`, `INSTANCE_COUNT` 50000, `CGameAI::Initialize` 0x54B1D0 /
`CInstancePool::Initialize` 0x54D5E0). The nests can use the whole pool. A pet summoned then gets
no tactics (`CGameAI::AllocTactics` 0x5EB310 returns NULL), `CGameWorld::SpawnObject` fails, the
COS job (`CGObjPC_COSManager::OnCOSJob` 0x4FAF60) fails with 0x4413 and the player is
disconnected (`CGObjPC::OnQuerySucceeded`, mode 4). Lowering the nests to about 40000 monsters
made the same summon work, which confirmed the cause.

## Changes

- `AI::CInstancePool::Initialize` takes the count (default `INSTANCE_COUNT`) and the pool tells
  how many entries are free (`GetFreeCount`).
- `CGameAI::Initialize` reads two optional keys of the `SR_GameServer` block of `server.cfg`:
  `AITacticsCount` (50000 to 500000, default 50000, the original size) and `AITacticsReserve`
  (0 to half the pool, default 0 as the original; e.g. 1000 keeps room for pets). The values are logged at start-up.
- `CGameAI::CanAllocTactics`: an object without an owner (a nest's monster or NPC) is refused
  when only the reserve is left; an object of a player (pet, horse, mercenary) is refused only
  when the pool is empty. A refusal is logged once a minute at most.
- `CGameWorld::SpawnObject` asks it before the object is made, so a refused spawn makes nothing.
- `CGItemCOSSummoner::UseSummonOrScroll` asks it before the summon: a full pool answers 0x18A4
  (the pet cannot be summoned now, the same code the function uses for the other summon refusals)
  and the player stays connected. 0x1811 was the first answer here, but `SendUseItemError`
  (GObjPC_MsgHandler.cpp) treats it as USE_ITEM_ERR_DELETE and disconnects the player.

## Preserved behavior and limits

Without the new keys the pool keeps its original size and the nests fill it as in the original;
the only difference is that a summon into a full pool is refused (0x18A4) instead of
disconnecting the player. With `AITacticsReserve` set, the nests stop that many entries short of
the pool, so a nest may hold slightly fewer monsters on a shard that is at the limit. A larger pool costs memory (500000 took the game server to about 1.6 GB on the test farm).

## Changed source files

- `SilkroadOnline/Server/SR_GameServer/InstancePool.h`
- `SilkroadOnline/Server/SR_GameServer/GameAI.h`
- `SilkroadOnline/Server/SR_GameServer/GameAI.cpp`
- `SilkroadOnline/Server/SR_GameServer/GameWorld.cpp`
- `SilkroadOnline/Server/SR_GameServer/GItemCOSSummoner.cpp`

## Validation

On a farm with the nests above 50000 monsters, the summon disconnected before the change. With
the change and the default pool the summon works (the reserve keeps room for it), and with
`AITacticsCount 500000` all nests spawn and the summon works too.
