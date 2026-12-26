#pragma once

#include <windows.h>
#include <d3dx9math.h>               // D3DXVECTOR3
#include "NavMesh_new/RegionID.h"    // NavPlace

// SNavCellView: the navigation cell under a character (CIObject +0x74; NavMesh_new CRTNavCell, not
// compiled into the client yet). Typed-vtable view of the slots the character classes call.
struct SNavCellView
{
    struct Vtbl
    {
        void* reserved_00_01[2];                                               // slots 0..1
        // slot 2 (+0x08): CRTNavCell::Slot02 (1 for the outdoor cells).
        bool (__thiscall* Slot02)(SNavCellView* pCell);
        // slot 3 (+0x0C): the ground under the local position pLocalPos (CIObject::m_vLocalPos); the
        // high word is the surface kind (CGEffSoundBody's footstep cues: 0 DIRT .. 13 CLOUD).
        DWORD (__thiscall* GetGroundInfo)(SNavCellView* pCell, const D3DXVECTOR3* pLocalPos);
        // slot 4 (+0x10): CRTNavCell::GetWorldNormal: the ground normal at the place.
        D3DXVECTOR3* (__thiscall* GetWorldNormal)(SNavCellView* pCell, const NavPlace* pPlace);
        // slot 5 (+0x14): the interior (dungeon object) index of the place's mesh object dwMesh
        // (CICPlayer::IsSameInterior).
        int (__thiscall* GetInteriorIndex)(SNavCellView* pCell, DWORD_PTR dwMesh);
    };
    const Vtbl* vfptr;   // +0x00
};
