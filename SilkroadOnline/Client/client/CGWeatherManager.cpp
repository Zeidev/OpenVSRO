#include "CGWeatherManager.h"
#include "CWeather.h"
#include "CWRain.h"
#include "CWRainWave.h"
#include "CWRainWaveSplash.h"
#include "CWSnow.h"
#include "CWSnow2.h"
#include "CIDamageText.h"
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (0x0110F7D0): the camera focus and direction
#include "CGFXVideo3d.h"                        // g_pCamera (0x0110F7EC), g_matIdentity (0x011113F8)
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "CD3DApplication.h"                    // g_nBackBufferWidth / g_nBackBufferHeight
#include "CGlobalObj.h"                         // g_GlobalObj: the resource manager (accessor 0xBBDA50 inlined)
#include "IResourceMgr.h"
#include "CPrimSound.h"                         // IPrimSound
#include "SPrimSoundDesc.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World (0x01101950; the accessor 0x9EDD60 is inlined)
#include "BSLib/PoolStl.h"                      // LString
#include <math.h>                               // atan
#include <new>                                  // placement new
#include <stdlib.h>                             // rand
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime / g_dwElapsedTime

// 0x0110A2BC (registered at 0xD769C0): "CGWeatherManager", sizeof 0xD8, base CIEntity.
SGWndRuntimeClass g_CGWeatherManagerRuntimeClass("CGWeatherManager", CGWeatherManager::CreateObject,
                                                 CGWeatherManager::DestroyObject, &g_CIEntityRuntimeClass,
                                                 sizeof(CGWeatherManager), 0);

D3DXVECTOR3 CGWeatherManager::s_vPlayerPos;         // 0x0110A2B0
D3DXMATRIX  CGWeatherManager::s_matCameraYaw;       // 0x0110A2E0
D3DXVECTOR3 CGWeatherManager::s_vCameraRightHalf;   // 0x0110A320
D3DXVECTOR3 CGWeatherManager::s_vCameraUpHalf;      // 0x0110A32C
D3DXVECTOR3 CGWeatherManager::s_vCameraLook;        // 0x0110A338

namespace
{
    // The world options the weather follows (SWorld::IsOptionEnabled).
    enum
    {
        OPTION_WEATHER_LEVEL = 4,    // the strength of the scene weather (blended into m_weatherLevel)
        OPTION_WEATHER_KIND  = 3,    // 2 rain, 3 snow
        OPTION_STORM         = 25    // 1: the level is forced to 10 and it rains
    };
    enum
    {
        WEATHER_KIND_RAIN = 2,
        WEATHER_KIND_SNOW = 3,
        STORM_LEVEL       = 10
    };

    // The timers of the lightning (ids passed to AddTimer / OnTimer) and the delays (ms) of the second flash.
    enum
    {
        TIMER_FLASH        = 1,
        TIMER_FLASH_SECOND = 2
    };
    const DWORD kFlashDelayLong  = 1000;
    const DWORD kFlashDelayShort = 500;
    // The chance of a lightning strike per frame is 1 in this (while it rains).
    const int kLightningOdds = 3000;
    // The number of lightning sounds.
    const int kLightningSounds = 3;

    // OnTimer: the screen flash of the lightning (r, g, b, a), its length (s) and rate (1 / s).
    const float kFlashColor[4]    = { 156.0f, 156.0f, 156.0f, 128.0f };
    const float kFlashSeconds     = 0.1f;
    const float kFlashRate        = 10.0f;
    // Update: the colour the flash fades back to (r, g, b, a).
    const float kClearColor[4]    = { 255.0f, 255.0f, 255.0f, 0.0f };

    // The constructor's colour fade: (255, 255, 255, 0) over 1 s; the weather blend: rate 0.2, unknown 5.
    const float kInitialFadeSeconds = 1.0f;
    const float kWeatherBlendRate   = 0.2f;
    const float kWeatherBlendUnk18  = 5.0f;

    // The rain: drops start 50 .. 150 above the player and within +-60 in x and z; each lives 10 s ahead.
    const int   kSpawnHeightRange  = 1000;
    const int   kSpawnHeightBase   = 500;
    const int   kRainSpreadRange  = 1200;
    const int   kRainSpreadBase   = 600;
    const float kRainHeadStart    = 10.0f;
    // The snow: flakes 50 .. 150 above the player and within +-100 in x and z; 1 flake in 4 is a CWSnow2.
    const int   kSnowSpreadRange  = 2000;
    const int   kSnowSpreadBase   = 1000;
    const int   kSnowKindOdds     = 4;
    // Rain / snow are spawned at the weather level * frame time (* 0.5 for snow) per second.
    const double kSnowSpawnFactor = 0.5;
    const double kPositionScale   = 10.0;

    // The projected camera: the matrix columns' halves and the yaw offset of the facing rotation.
    const double kHalf   = 0.5;
    const double kHalfPi = 1.5707963705062866;

    // The overlay quad: FVF XYZRHW, 16 bytes.
    struct SOverlayVertex
    {
        float x;
        float y;
        float z;
        float rhw;
    };
    C_ASSERT(sizeof(SOverlayVertex) == 16);

    // The owner of the list entry pLink (the entry sits nLinkOffset bytes into the T object).
    template <class T>
    T* ListOwner(CClassLink<T>* pLink, size_t nLinkOffset)
    {
        return reinterpret_cast<T*>(reinterpret_cast<BYTE*>(pLink) - nLinkOffset);
    }

    // IEntity::Update stamp: one more frame, the frame time added to the age.
    void AdvanceEntityAge(CIEntity* pEntity)
    {
        ++pEntity->m_dwFrameStamp;
        pEntity->m_dwElapsedTime += g_dwElapsedTime;
    }
}

// 0xA42FB0
CGWeatherManager::CGWeatherManager()
{
    // The CIEntity base ctor (0xB93AF0) runs first, then the CGWeatherManager vptr.
    m_apLightningSound[0] = NULL;
    m_apLightningSound[1] = NULL;
    m_apLightningSound[2] = NULL;
    m_weatherLevel.fUnknown18 = kWeatherBlendUnk18;
    m_weatherLevel.nValue     = 0;
    m_weatherLevel.fRate      = kWeatherBlendRate;
    m_weatherLevel.nEnd       = 0;
    m_weatherLevel.nStart     = 0;
    m_weatherLevel.fT         = 1.0f;
    m_weatherLevel.nRange     = 0;
    m_weatherLevel.bDone      = TRUE;
    m_fFadeHold   = 0.0f;
    m_fSpawnAccum = 0.0f;
    m_colorFade.Reset(D3DXVECTOR4(kClearColor[0], kClearColor[1], kClearColor[2], kClearColor[3]),
                      kInitialFadeSeconds);   // 0xA42F40
}

// 0xA42680
CGWeatherManager::~CGWeatherManager()
{
    // The vptr is set to CGWeatherManager's vftable. Every weather particle is removed.
    for (CClassLink<CWeather>* pLink = CClassLink<CWeather>::IterFirst(); pLink;
         pLink = CClassLink<CWeather>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CWeather, m_weatherLink))->RequestRemoval();

    IResourceMgr* pResourceMgr = g_GlobalObj.m_pResourceMgr;   // 0xBBDA50
    for (int i = 0; i < kLightningSounds; ++i)
        pResourceMgr->DestroySoundInterface(m_apLightningSound[i]);
    // ~CIEntity (0xB94080) follows.
}

// 0xA43060
CGWeatherManager* CGWeatherManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGWeatherManager));
    if (!pBlock)
        return NULL;
    return new (pBlock) CGWeatherManager();
}

// 0xA41EB0
void CGWeatherManager::DestroyObject(CGWeatherManager* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA43040).
    if (pObject)
    {
        pObject->~CGWeatherManager();
        MemCacheFree(pObject);
    }
}

// 0xA427A0 (slot 0)
void* CGWeatherManager::GetClassMetadataAddress()
{
    return &g_CGWeatherManagerRuntimeClass;
}

// 0xA427B0 (slot 1)
INT_PTR CGWeatherManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CGWeatherManagerRuntimeClass.pParent;
}

// 0xA42D20
void CGWeatherManager::StartColorFade(const D3DXVECTOR4* pColor, float fSeconds, float fHold)
{
    m_fFadeHold = fHold;
    m_colorFade.SetDuration(fSeconds);   // 0xA41F00
    m_colorFade.SetTarget(*pColor);      // 0xA42280
}

// 0xA42CC0 (slot 5)
void CGWeatherManager::OnTimer(DWORD dwTimerId)
{
    // The flash is set to last 0.1 s directly (not through SetDuration).
    m_colorFade.fDuration = kFlashSeconds;
    m_colorFade.fRate     = kFlashRate;
    m_colorFade.SetTarget(D3DXVECTOR4(kFlashColor[0], kFlashColor[1], kFlashColor[2], kFlashColor[3]));
    KillTimer(dwTimerId);
}

// 0xA430D0 (slot 7)
void CGWeatherManager::OnCreate(void* /*pCreateParam*/)
{
    SPrimSoundDesc desc;
    desc.dwFlags       = 0;
    desc.dwBufferCount = 1;
    LString astrFile[kLightningSounds] =
    {
        LString("prim\\snd\\etc\\lightning1.wav"),
        LString("prim\\snd\\etc\\lightning2.wav"),
        LString("prim\\snd\\etc\\lightning3.wav"),
    };
    IResourceMgr* pResourceMgr = g_GlobalObj.m_pResourceMgr;   // 0xBBDA50
    for (int i = 0; i < kLightningSounds; ++i)
    {
        m_apLightningSound[i] = static_cast<IPrimSound*>(pResourceMgr->CreateSoundInterface());
        m_apLightningSound[i]->OnCreateFromArchive(&astrFile[i], &desc);
    }
}

// 0xA42D70
void CGWeatherManager::TranslateWeatherObjects(const D3DXVECTOR3* pOffset)
{
    for (CClassLink<CWRain>* pLink = CClassLink<CWRain>::IterFirst(); pLink; pLink = CClassLink<CWRain>::IterNext())
    {
        CWRain* pRain = ListOwner(pLink, FIELD_OFFSET(CWRain, m_rainLink));
        pRain->m_vPos.x = pRain->m_vPos.x + pOffset->x;
        pRain->m_vPos.y = pRain->m_vPos.y + pOffset->y;
        pRain->m_vPos.z = pRain->m_vPos.z + pOffset->z;
    }
    for (CClassLink<CWRainWave>* pLink = CClassLink<CWRainWave>::IterFirst(); pLink;
         pLink = CClassLink<CWRainWave>::IterNext())
    {
        CWRainWave* pWave = ListOwner(pLink, FIELD_OFFSET(CWRainWave, m_waveLink));
        pWave->m_vPos.x = pWave->m_vPos.x + pOffset->x;
        pWave->m_vPos.y = pWave->m_vPos.y + pOffset->y;
        pWave->m_vPos.z = pWave->m_vPos.z + pOffset->z;
    }
    for (CClassLink<CWRainWaveSplash>* pLink = CClassLink<CWRainWaveSplash>::IterFirst(); pLink;
         pLink = CClassLink<CWRainWaveSplash>::IterNext())
    {
        CWRainWaveSplash* pSplash = ListOwner(pLink, FIELD_OFFSET(CWRainWaveSplash, m_splashLink));
        pSplash->m_vPos.x = pSplash->m_vPos.x + pOffset->x;
        pSplash->m_vPos.y = pSplash->m_vPos.y + pOffset->y;
        pSplash->m_vPos.z = pSplash->m_vPos.z + pOffset->z;
    }
    for (CClassLink<CWSnow>* pLink = CClassLink<CWSnow>::IterFirst(); pLink; pLink = CClassLink<CWSnow>::IterNext())
    {
        CWSnow* pSnow = ListOwner(pLink, FIELD_OFFSET(CWSnow, m_snowLink));
        pSnow->m_vPos.x = pOffset->x + pSnow->m_vPos.x;
        pSnow->m_vPos.y = pSnow->m_vPos.y + pOffset->y;
        pSnow->m_vPos.z = pOffset->z + pSnow->m_vPos.z;
    }
    for (CClassLink<CWSnow2>* pLink = CClassLink<CWSnow2>::IterFirst(); pLink;
         pLink = CClassLink<CWSnow2>::IterNext())
    {
        CWSnow2* pSnow = ListOwner(pLink, FIELD_OFFSET(CWSnow2, m_snowLink));
        pSnow->m_vPos.x = pOffset->x + pSnow->m_vPos.x;
        pSnow->m_vPos.y = pSnow->m_vPos.y + pOffset->y;
        pSnow->m_vPos.z = pOffset->z + pSnow->m_vPos.z;
    }
}

// 0xA427C0 (slot 9)
void CGWeatherManager::Update()
{
    s_vPlayerPos = g_pMainFrame->m_Camera.vLookAt;

    // The colour fade: once it has reached its target and the screen is still tinted, fade back out (after the
    // hold time when one was given).
    if (!m_colorFade.bDone)
    {
        m_colorFade.Step(g_fElapsedTime);
        if (m_colorFade.bDone)
        {
            if (0.0 != m_colorFade.vCurrent.w)
            {
                if (m_fFadeHold > 0.0)
                {
                    m_colorFade.SetDuration(m_fFadeHold);
                    m_fFadeHold = 0.0f;
                }
                m_colorFade.SetTarget(D3DXVECTOR4(kClearColor[0], kClearColor[1], kClearColor[2], kClearColor[3]));
            }
        }
    }

    // The weather level follows the world option (a storm forces 10); a new level restarts the blend.
    int nTargetLevel = g_World.IsOptionEnabled(OPTION_WEATHER_LEVEL);
    if (g_World.IsOptionEnabled(OPTION_STORM) == 1)
        nTargetLevel = STORM_LEVEL;
    if (nTargetLevel != m_weatherLevel.nEnd)
    {
        int nFrom = m_weatherLevel.nValue;
        m_weatherLevel.nEnd   = nTargetLevel;
        m_weatherLevel.fT     = 0.0f;
        m_weatherLevel.bDone  = 0;
        m_weatherLevel.nStart = nFrom;
        m_weatherLevel.nRange = nTargetLevel - nFrom;
    }
    m_weatherLevel.Update(g_fElapsedTime);
    int nLevel = m_weatherLevel.nValue;

    // A thunderstorm: a lightning strike now and then (a flash, a second flash after a delay, and the thunder).
    if (g_World.IsOptionEnabled(OPTION_WEATHER_KIND) == WEATHER_KIND_RAIN && m_colorFade.bDone &&
        !(rand() % kLightningOdds))
    {
        int nSound = rand() % kLightningSounds;
        if (nSound == 0)
        {
            AddTimer(TIMER_FLASH, 0);
            AddTimer(TIMER_FLASH_SECOND, kFlashDelayLong);
        }
        else if (nSound == 1)
        {
            AddTimer(TIMER_FLASH, kFlashDelayLong);
        }
        else
        {
            AddTimer(TIMER_FLASH, 0);
            AddTimer(TIMER_FLASH_SECOND, kFlashDelayShort);
        }
        m_apLightningSound[nSound]->Play(0, 0, 0, NULL);
    }

    // Rain (or a storm): drops start above the player, as many as level * frame time * 2 per second.
    if (g_World.IsOptionEnabled(OPTION_WEATHER_KIND) == WEATHER_KIND_RAIN ||
        g_World.IsOptionEnabled(OPTION_STORM) == 1)
    {
        float fSpawn = (float)((double)nLevel * g_fElapsedTime + (double)nLevel * g_fElapsedTime + m_fSpawnAccum);
        int nDrops = (int)fSpawn;
        m_fSpawnAccum = (float)(fSpawn - (double)nDrops);
        for (int i = 0; i < nDrops; ++i)
        {
            D3DXVECTOR3 vStart = s_vPlayerPos;
            vStart.y = (float)((double)(rand() % kSpawnHeightRange + kSpawnHeightBase) / kPositionScale + vStart.y);
            vStart.x = (float)((double)(rand() % kRainSpreadRange - kRainSpreadBase) / kPositionScale + vStart.x);
            vStart.z = (float)((double)(rand() % kRainSpreadRange - kRainSpreadBase) / kPositionScale + vStart.z);
            CIEntity::s_dwPendingCreatorId = m_dwEntityId;
            CWRain* pRain = CWRain::CreateObject();
            pRain->OnCreate(&vStart);
            pRain->SetFallTime(kRainHeadStart);
        }
    }

    // Snow: flakes (one in four a CWSnow2) start above the player, level * frame time / 2 per second.
    if (g_World.IsOptionEnabled(OPTION_WEATHER_KIND) == WEATHER_KIND_SNOW)
    {
        float fSpawn = (float)((double)nLevel * g_fElapsedTime * kSnowSpawnFactor + m_fSpawnAccum);
        int nFlakes = (int)fSpawn;
        m_fSpawnAccum = (float)(fSpawn - (double)nFlakes);
        for (int i = 0; i < nFlakes; ++i)
        {
            bool bSnow2 = (rand() % kSnowKindOdds == 0);
            CIEntity::s_dwPendingCreatorId = m_dwEntityId;
            CWeather* pFlake;
            if (bSnow2)
                pFlake = CWSnow2::CreateObject();
            else
                pFlake = CWSnow::CreateObject();
            pFlake->OnCreate(NULL);

            D3DXVECTOR3 vStart = s_vPlayerPos;
            vStart.y = (float)((double)(rand() % kSpawnHeightRange + kSpawnHeightBase) / kPositionScale + vStart.y);
            vStart.x = (float)((double)(rand() % kSnowSpreadRange - kSnowSpreadBase) / kPositionScale + vStart.x);
            vStart.z = (float)((double)(rand() % kSnowSpreadRange - kSnowSpreadBase) / kPositionScale + vStart.z);
            pFlake->m_vPos.x = vStart.x;
            pFlake->m_vPos.y = vStart.y;
            pFlake->m_vPos.z = vStart.z;
            pFlake->m_fStartY = vStart.y;
        }
    }

    // Every weather particle and damage text ages by a frame and updates itself.
    for (CClassLink<CWeather>* pLink = CClassLink<CWeather>::IterFirst(); pLink;
         pLink = CClassLink<CWeather>::IterNext())
    {
        CWeather* pWeather = ListOwner(pLink, FIELD_OFFSET(CWeather, m_weatherLink));
        AdvanceEntityAge(pWeather);
        pWeather->Update();
    }
    for (CClassLink<CIDamageText>* pLink = CClassLink<CIDamageText>::IterFirst(); pLink;
         pLink = CClassLink<CIDamageText>::IterNext())
    {
        CIDamageText* pText = ListOwner(pLink, FIELD_OFFSET(CIDamageText, m_link));
        AdvanceEntityAge(pText);
        pText->Update();
    }
}

// 0xA43530 (slot 10)
void CGWeatherManager::Render()
{
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);

    // The camera's axes for the particles: the view matrix columns (right and up halved, the view axis).
    D3DXMATRIX matView = g_pCamera->GetCamera()->matView;   // video slot 24
    s_vCameraRightHalf.x = (float)(matView._11 * kHalf);
    s_vCameraRightHalf.y = (float)(matView._21 * kHalf);
    s_vCameraRightHalf.z = (float)(matView._31 * kHalf);
    s_vCameraUpHalf.x    = (float)(matView._12 * kHalf);
    s_vCameraUpHalf.y    = (float)(matView._22 * kHalf);
    s_vCameraUpHalf.z    = (float)(kHalf * matView._32);
    s_vCameraLook.x      = matView._13;
    s_vCameraLook.y      = matView._23;
    s_vCameraLook.z      = matView._33;

    // The rotation about Y that turns a rain streak towards the camera (from the camera's view direction).
    const D3DXVECTOR3& vDirection = g_pMainFrame->m_Camera.vDirection;
    float fSlope = (float)((double)vDirection.z / (double)vDirection.x);
    float fAtan  = (float)atan((double)fSlope);
    float fYaw;
    if ((double)vDirection.x <= 0.0)
        fYaw = (float)(-fAtan - kHalfPi);
    else
        fYaw = (float)(kHalfPi - fAtan);
    D3DXMatrixRotationY(&s_matCameraYaw, fYaw);

    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_TEX1);
    g_RStateMgr.SetTexture(0, g_World.GetRainTexture(0));
    g_RStateMgr.m_pTransformCache->matWorld = g_matIdentity;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, &g_matIdentity);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);

    // The rain drops.
    for (CClassLink<CWRain>* pLink = CClassLink<CWRain>::IterFirst(); pLink; pLink = CClassLink<CWRain>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CWRain, m_rainLink))->Render();

    // The waves on the water, then their splashes, faded by the texture factor.
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTexture(0, g_World.GetRainTexture(1));
    for (CClassLink<CWRainWave>* pLink = CClassLink<CWRainWave>::IterFirst(); pLink;
         pLink = CClassLink<CWRainWave>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CWRainWave, m_waveLink))->Render();
    g_RStateMgr.SetTexture(0, g_World.GetRainTexture(1));
    for (CClassLink<CWRainWaveSplash>* pLink = CClassLink<CWRainWaveSplash>::IterFirst(); pLink;
         pLink = CClassLink<CWRainWaveSplash>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CWRainWaveSplash, m_splashLink))->Render();

    // The snow flakes (both kinds, each with its own texture).
    g_RStateMgr.m_pTransformCache->matWorld = g_matIdentity;
    g_RStateMgr.m_pDevice->SetTransform(D3DTS_WORLD, &g_matIdentity);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTexture(0, g_World.GetSnowTexture(0));
    for (CClassLink<CWSnow>* pLink = CClassLink<CWSnow>::IterFirst(); pLink; pLink = CClassLink<CWSnow>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CWSnow, m_snowLink))->Render();
    g_RStateMgr.SetTexture(0, g_World.GetSnowTexture(1));
    for (CClassLink<CWSnow2>* pLink = CClassLink<CWSnow2>::IterFirst(); pLink;
         pLink = CClassLink<CWSnow2>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CWSnow2, m_snowLink))->Render();

    // The floating damage texts, drawn with the plain modulate states.
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    for (CClassLink<CIDamageText>* pLink = CClassLink<CIDamageText>::IterFirst(); pLink;
         pLink = CClassLink<CIDamageText>::IterNext())
        ListOwner(pLink, FIELD_OFFSET(CIDamageText, m_link))->Render();

    // The screen colour fade, while one is running.
    // Not in the original (fix): green and blue are passed in the callee's order (alpha, red, green, blue); the original
    // swapped them. No visible change for the game's own fades, whose green and blue are equal.
    if (!m_colorFade.bDone)
        DrawWeatherOverlay((BYTE)(int)m_colorFade.vCurrent.w, (BYTE)(int)m_colorFade.vCurrent.x,
                           (BYTE)(int)m_colorFade.vCurrent.y, (BYTE)(int)m_colorFade.vCurrent.z);

    // Back to the 3D scene states.
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
}

// 0xA43270
void CGWeatherManager::DrawWeatherOverlay(BYTE byAlpha, BYTE byRed, BYTE byGreen, BYTE byBlue)
{
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);

    float fWidth  = (float)g_nBackBufferWidth;
    float fHeight = (float)g_nBackBufferHeight;
    // rhw 1 (the original leaves the rhw of the four corners uninitialised).
    SOverlayVertex aCorners[4] =
    {
        { 0.0f,   0.0f,    0.0f, 1.0f },
        { fWidth, 0.0f,    0.0f, 1.0f },
        { fWidth, fHeight, 0.0f, 1.0f },
        { 0.0f,   fHeight, 0.0f, 1.0f },
    };
    DWORD dwColor = ((DWORD)byAlpha << 24) | ((DWORD)byRed << 16) | ((DWORD)byGreen << 8) | byBlue;
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aCorners, sizeof(SOverlayVertex));

    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
}
