#include "CCountBox.h"
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // CalculateAtlasCoordinates
#include "CGFXMainFrame.h"                      // g_pMainFrame (0x0110F7D0)
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0), g_Game.m_pMediaFM
#include "SDisplayConfig.h"
#include "GFXFileManager/FileManager.h"         // IFileManager::Access
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <string.h>                             // strlen
#include <new>                                  // placement new
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- runtime-class record and unported data ---
// 0x00EE7480 (registered at 0xD651D0): "CCountBox", sizeof 0x4B8, base CIFStatic.
SGWndRuntimeClass g_CCountBoxRuntimeClass("CCountBox", CCountBox::CreateObject, CCountBox::DestroyObject,
                                          &g_CIFStaticRuntimeClass, sizeof(CCountBox), 0);

// 0x00D821C0 (off_D821C0): the CCountBox message map.
BEGIN_MSGMAP(CCountBox, CIFWnd)
    MSGMAP_ENTRY(0x80A, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CCountBox::SetAnchorPosition)   // 0x4F4730
END_MSGMAP()

namespace
{
    const char* const kBatteryTextureFormat = "icon\\item\\etc\\battery_%01d.ddj";
    const char* const kSigPowerTexture      = "icon\\item\\etc\\sigpower.ddj";
    const char* const kBatteryFormTexture   = "icon\\item\\etc\\battery_form::ddj";   // sic: "::"
    const char* const kLayoutFile           = "resinfo\\ifbattery.txt";

    // The poll interval of TIMER_POWER / TIMER_BATTERY and the blink interval of TIMER_BLINK (ms).
    const DWORD kPollIntervalMs  = 5000;
    const DWORD kBlinkIntervalMs = 1000;

    // The levels (percent): at most kLowLevel the level digits show, at most kBlinkLevel the frame blinks.
    const WORD kLowLevel   = 30;
    const WORD kBlinkLevel = 5;

    // The gap between the power indicator and the anchor, in pixels.
    const int kIndicatorGap = 10;

    // The power indicator's atlas (sigpower.ddj): 32 x 128 pixels of 16 x 16 cells, one row per 20 power points.
    const float kAtlasWidth   = 32.0f;
    const float kAtlasHeight  = 128.0f;
    const float kAtlasCell    = 16.0f;
    const int   kPowerPerCell = 20;
}

// 0x4F4B50
CCountBox::CCountBox()
{
    // The CIFStatic base ctor (0x64D5F0) runs first, then both vptrs and the ten empty names.
    m_wBatteryLevel   = 100;
    m_dwHasBatteryUi  = 0;
    m_dwBatteryActive = 0;
    for (int i = 0; i < BATTERY_TEXTURE_COUNT; ++i)
    {
        char szName[128];
        StringCchPrintfA(szName, sizeof(szName), kBatteryTextureFormat, i);
        m_astrBatteryTexture[i].assign(szName, strlen(szName));
        AcquireCachedTextureByName(m_astrBatteryTexture[i]);
    }
    // The power picture's texture is acquired through a temporary name (released again in ~CCountBox).
    LString strSigPower(kSigPowerTexture);
    AcquireCachedTextureByName(strSigPower);
}

// 0x4F4D90
CCountBox::~CCountBox()
{
    for (int i = 0; i < BATTERY_TEXTURE_COUNT; ++i)
        ReleaseCachedTextureByName(m_astrBatteryTexture[i]);
    LString strSigPower(kSigPowerTexture);
    ReleaseCachedTextureByName(strSigPower);
    // The ten names are destroyed (the array destructor), then ~CIFStatic (0x64D690) runs.
}

// 0x4F5040
CCountBox* CCountBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CCountBox));
    if (!pBlock)
        return NULL;
    return new (pBlock) CCountBox();
}

// 0x4F4670
void CCountBox::DestroyObject(CCountBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0x4F50B0).
    if (pObject)
    {
        pObject->~CCountBox();
        MemCacheFree(pObject);
    }
}

// 0x4F4D60 (slot 0)
void* CCountBox::GetClassMetadataAddress()
{
    return &g_CCountBoxRuntimeClass;
}

// 0x4F4D80 (slot 1)
INT_PTR CCountBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CCountBoxRuntimeClass.pParent;
}

// 0x4F4690 (slot 3)
void* CCountBox::GetSharedDispatchMetadata()
{
    return &g_CCountBoxMessageMap;
}

// 0x4F46A0
void CCountBox::PositionPowerIndicator(int bAboveFrame)
{
    SIZE sizeFrame;
    m_resource.FindValueByKey(CONTROL_FRAME, true)->GetSize(&sizeFrame);
    int nFrameHeight = sizeFrame.cy;

    SIZE sizePower;
    m_resource.FindValueByKey(CONTROL_POWER, true)->GetSize(&sizePower);
    int nPowerWidth  = sizePower.cx;
    int nPowerHeight = sizePower.cy;

    CIFWnd* pPower = m_resource.FindValueByKey(CONTROL_POWER, true);
    int nY = m_nAnchorY - nPowerHeight;
    if (bAboveFrame)
        nY -= nFrameHeight;
    pPower->MoveTo(m_nAnchorX - nPowerWidth - kIndicatorGap, nY);
}

// 0x4F4730
int CCountBox::SetAnchorPosition(int nX, int nY)
{
    m_nAnchorX = nX;
    m_nAnchorY = nY;
    if (m_dwHasBatteryUi)
    {
        SIZE sizeFrame;
        m_resource.FindValueByKey(CONTROL_FRAME, true)->GetSize(&sizeFrame);
        m_resource.FindValueByKey(CONTROL_FRAME, true)->MoveTo(nX - sizeFrame.cx, nY - sizeFrame.cy);
    }
    if (m_dwHasPowerIndicator)
    {
        SIZE sizePower;
        m_resource.FindValueByKey(CONTROL_POWER, true)->GetSize(&sizePower);
        if (m_dwBatteryActive && m_wBatteryLevel <= kLowLevel)
        {
            PositionPowerIndicator(1);
            return 0;
        }
        PositionPowerIndicator(0);
    }
    return 0;
}

// 0x4F4810 (slot 5)
void CCountBox::OnTimer(DWORD dwTimerId)
{
    if (dwTimerId == TIMER_POWER)
    {
        // The power picture: the atlas row of the power value.
        m_nPowerValue = g_pMainFrame->GetPowerValue();
        float afTopLeft[2];
        float afTopRight[2];
        float afBottomRight[2];
        float afBottomLeft[2];
        CalculateAtlasCoordinates(kAtlasWidth, kAtlasHeight, kAtlasCell, kAtlasCell, 0,
                                  m_nPowerValue / kPowerPerCell - 1,
                                  afTopLeft, afTopRight, afBottomRight, afBottomLeft);
        m_resource.FindValueByKey(CONTROL_POWER, true)->SetUVRect(afTopLeft[0], afTopLeft[1],
                                                                  afTopRight[0], afTopRight[1],
                                                                  afBottomRight[0], afBottomRight[1],
                                                                  afBottomLeft[0], afBottomLeft[1]);
    }
    else if (dwTimerId != TIMER_BATTERY)
    {
        if (dwTimerId == TIMER_BLINK)
        {
            if (!m_dwBlinking)
            {
                m_dwBlinking = 1;
                m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(1);
            }
            else
            {
                m_dwBlinking = 0;
                m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
            }
            if (m_wBatteryLevel > kBlinkLevel && m_dwBatteryActive)
            {
                if (m_dwBlinking)
                {
                    m_dwBlinking = 0;
                    m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
                }
                KillTimer(TIMER_BLINK);
                PositionPowerIndicator(0);
            }
        }
        return;
    }

    // TIMER_POWER and TIMER_BATTERY: refresh the battery state.
    if (!m_dwHasBatteryUi)
        return;

    m_dwBatteryActive = g_pMainFrame->IsBatteryInUse();
    m_wBatteryLevel   = (WORD)g_pMainFrame->GetBatteryLevelPercent();
    if (!m_dwBatteryActive)
    {
        m_wBatteryLevel = 100;
        if (m_dwBlinking)
        {
            m_dwBlinking = 0;
            m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
        }
    }
    else if (m_wBatteryLevel > kLowLevel)
    {
        if (m_dwBlinking)
        {
            m_dwBlinking = 0;
            m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
            PositionPowerIndicator(0);
        }
    }
    else
    {
        // The two digits of the level.
        int nTens = m_wBatteryLevel / 10;
        m_resource.FindValueByKey(CONTROL_TENS, true)->SetPrimaryTextureName(m_astrBatteryTexture[nTens], 0, 0);
        int nUnits = m_wBatteryLevel % 10;
        m_resource.FindValueByKey(CONTROL_UNITS, true)->SetPrimaryTextureName(m_astrBatteryTexture[nUnits], 0, 0);

        if (m_wBatteryLevel <= kBlinkLevel)
        {
            // Not in the original (fix): the test asks for the blink timer's id (the original passed the interval, so the
            // running timer was never found and TIMER_BLINK was added again on every poll).
            if (!HasTimer(TIMER_BLINK))
                AddTimer(TIMER_BLINK, kBlinkIntervalMs);
        }
        else if (!m_dwBlinking)
        {
            m_dwBlinking = 1;
            m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(1);
            PositionPowerIndicator(1);
        }
    }
}

// 0x4F4E90 (slot 10)
char CCountBox::OnCreate(int /*nParam*/)
{
    bool bPowerTimer = false;

    m_resource.SetResourceNameAndHash(kLayoutFile);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_dwHasPowerIndicator = g_pMainFrame->IsPowerIndicatorAvailable();
    m_dwHasBatteryUi      = g_pMainFrame->IsBatteryPartAvailable();
    if (m_dwHasPowerIndicator)
    {
        AddTimer(TIMER_POWER, kPollIntervalMs);
        if (!m_dwBatteryActive)
            m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
        bPowerTimer = true;
    }

    if (m_dwHasBatteryUi)
    {
        m_resource.CreateControlsFromLayout(LString("BatteryNum"), m_resource.FindValueByKey(CONTROL_FRAME, true));
        m_wBatteryLevel   = (WORD)g_pMainFrame->GetBatteryLevelPercent();
        m_dwBatteryActive = g_pMainFrame->IsBatteryInUse();
        if (!m_dwBatteryActive)
            m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
        if (!g_Game.m_pMediaFM->Access(kBatteryFormTexture, 0))
        {
            m_resource.FindValueByKey(CONTROL_FRAME, true)->SetVisible(0);
            m_dwHasBatteryUi = 0;
        }
        if (!bPowerTimer)
            AddTimer(TIMER_BATTERY, kPollIntervalMs);
        if (!m_dwHasPowerIndicator)
            m_resource.FindValueByKey(CONTROL_POWER, true)->SetVisible(0);
    }

    const SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    SetAnchorPosition(pDisplay->nScreenWidth, pDisplay->nScreenHeight);
    return 1;
}
