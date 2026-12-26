#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include <d3dx9math.h>    // D3DXVECTOR3, D3DXVECTOR4, D3DXMATRIX
#include "CIEntity.h"
#include "SIntLerp.h"
#include "SInterp.h"

class IPrimSound;

// CGWeatherManager (RTTI .?AVCGWeatherManager@@, vftable 0xDE5204, 12 slots; runtime-class record 0x0110A2BC,
// registered at 0xD769C0 under CIEntity's record; sizeof 0xD8 -- the factory CreateObject 0xA43060 allocates
// 216 bytes): the one entity that drives the weather of the game scene. Every frame (Update) it follows the
// world's weather option, spawns rain drops (CWRain) or snow flakes (CWSnow / CWSnow2) around the player,
// lets the lightning flash (OnTimer) and ages every weather particle and every floating damage text
// (CIDamageText); Render draws all of them with the weather render states and the screen colour fade
// (DrawWeatherOverlay). g_pGameProcess->m_pWeather points at the instance.
//
// vftable (declaration order is slot order; slots 3-4, 6, 8, 11-13 are inherited):
//   0 GetClassMetadataAddress 0xA427A0 (override)    7 OnCreate 0xA430D0 (override; creates the lightning sounds)
//   1 GetClassMetadataValue   0xA427B0 (override)    9 Update   0xA427C0 (override)
//   2 ~CGWeatherManager       0xA43040 (override)   10 Render   0xA43530 (override)
//   5 OnTimer                 0xA42CC0 (override)
class CGWeatherManager : public CIEntity
{
public:
    // 0xA427A0 (slot 0): the CGWeatherManager runtime-class record 0x0110A2BC.
    virtual void* GetClassMetadataAddress();
    // 0xA427B0 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA42680; scalar deleting thunk 0xA43040 (slot 2, frees via MemCacheFree 0xB96130). Removes every
    // weather particle, releases the three lightning sounds, then ~CIEntity.
    virtual ~CGWeatherManager();

    // 0xA42CC0 (slot 5): a lightning timer fired: flash the screen colour (156, 156, 156, 128) within 0.1 s
    // and kill the timer.
    virtual void OnTimer(DWORD dwTimerId);
    // 0xA430D0 (slot 7, `retn 4`, the argument is unused): create the three lightning sounds
    // (prim\snd\etc\lightning1..3.wav).
    virtual void OnCreate(void* pCreateParam);
    // 0xA427C0 (slot 9): see the class comment.
    virtual void Update();
    // 0xA43530 (slot 10): see the class comment.
    virtual void Render();

public:
    // 0xA42FB0: CIEntity base, the vptr, the weather blend finished at 0 (fT 1, rate 0.2), the colour fade
    // finished at (255, 255, 255, 0) (duration 1), no sounds.
    CGWeatherManager();

    // 0xA43060: factory create entry of the runtime-class record: MemCacheAlloc(0xD8) + ctor; NULL when the
    // allocation fails.
    static CGWeatherManager* CreateObject();
    // 0xA41EB0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGWeatherManager* pObject);

    // 0xA42D20 (free in the index; receiver g_pGameProcess->m_pWeather): blend the screen colour to
    // *pColor (r, g, b, a, 0 .. 255) over fSeconds; fHold is how long the colour is kept before Update fades
    // it back out.
    void StartColorFade(const D3DXVECTOR4* pColor, float fSeconds, float fHold);

    // 0xA42D70 (free in the index, `retn 4`; no receiver): move every weather particle (all five lists) by
    // *pOffset, the region change shift of the player.
    static void TranslateWeatherObjects(const D3DXVECTOR3* pOffset);

private:
    // 0xA43270 (free in the index, `retn 10h`): draw the screen-filling quad of the fade colour.
    static void DrawWeatherOverlay(BYTE byAlpha, BYTE byRed, BYTE byGreen, BYTE byBlue);

public:
    // The weather statics shared with the particle classes (Update / Render set them).
    static D3DXVECTOR3 s_vPlayerPos;           // 0x0110A2B0 the camera focus (the player), Update
    static D3DXMATRIX  s_matCameraYaw;         // 0x0110A2E0 rotation about Y towards the camera, Render
    static D3DXVECTOR3 s_vCameraRightHalf;     // 0x0110A320 the camera's right axis / 2, Render
    static D3DXVECTOR3 s_vCameraUpHalf;        // 0x0110A32C the camera's up axis / 2, Render
    static D3DXVECTOR3 s_vCameraLook;          // 0x0110A338 the camera's view axis, Render

public:
    SIntLerp      m_weatherLevel;      // +0x54 the weather strength (world option 4, 10 in a storm), blended
    SInterpVec4   m_colorFade;         // +0x74 the screen colour (r, g, b, a) fade
    float         m_fFadeHold;         // +0xC4 seconds the fade colour is kept (StartColorFade's fHold)
    float         m_fSpawnAccum;       // +0xC8 the fraction of a rain drop / snow flake not yet spawned
    IPrimSound*   m_apLightningSound[3]; // +0xCC lightning1..3.wav (OnCreate)

private:
    CGWeatherManager(const CGWeatherManager&);              // not defined; no copy reached in the original
    CGWeatherManager& operator=(const CGWeatherManager&);   // not defined
};

C_ASSERT(sizeof(CGWeatherManager) == 0xD8);
C_ASSERT(offsetof(CGWeatherManager, m_weatherLevel)       == 0x54);
C_ASSERT(offsetof(CGWeatherManager, m_colorFade)          == 0x74);
C_ASSERT(offsetof(CGWeatherManager, m_fFadeHold)          == 0xC4);
C_ASSERT(offsetof(CGWeatherManager, m_fSpawnAccum)        == 0xC8);
C_ASSERT(offsetof(CGWeatherManager, m_apLightningSound)   == 0xCC);

// 0x0110A2BC: the CGWeatherManager runtime-class record (defined in CGWeatherManager.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CGWeatherManagerRuntimeClass;
