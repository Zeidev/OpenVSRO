#include "CIFOption_Audio.h"
#include "CIFOption.h"                          // g_CIFOptionRuntimeClass (the parent window)
#include "CIFCheckBox.h"
#include "CIFScrollBar.h"
#include "CGame.h"                              // g_Game (the audio options), ConvertVolumeToAttenuation
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "SAudioOptions.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB058 (registered at 0xD6DE30): "CIFOption_Audio", sizeof 0x7D4, base CIFFrame.
SGWndRuntimeClass g_CIFOption_AudioRuntimeClass("CIFOption_Audio", CIFOption_Audio::CreateObject,
                                                CIFOption_Audio::DestroyObject, &g_CIFFrameRuntimeClass,
                                                sizeof(CIFOption_Audio), 0);

// 0xDAB88C: the CIFOption_Audio message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFOption_Audio, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Audio::OnKeyUp)   // 0x6EF4D0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFOption_Audio::OnMusicVolume)                  // 0x6EF520
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFOption_Audio::OnEffectVolume)                 // 0x6EF570
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFOption_Audio::OnEnvironmentVolume)            // 0x6EF5C0
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CIFOption_Audio::ToggleMusicMute)                // 0x6EF610
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFOption_Audio::ToggleEffectMute)               // 0x6EF680
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFOption_Audio::ToggleEnvironmentMute)          // 0x6EF6F0
END_MSGMAP()

namespace
{
    const char* const s_szLayout   = "resinfo\\ifoption_audio.txt";
    const int   KEY_ESCAPE         = 27;
    const int   kDefaultVolume     = 50;          // ResetDefaults: every channel at the middle
    const LONG  kMutedVolume       = -10000;

    // The sound body's volume of channel nChannel.
    void SetChannelVolume(int nChannel, LONG lVolume)
    {
        switch ( nChannel )
        {
        case SAudioOptions::CHANNEL_MUSIC:       g_pSoundBody->SetMusicVolume(lVolume); break;         // slot 18
        case SAudioOptions::CHANNEL_EFFECT:      g_pSoundBody->SetMasterVolume(lVolume); break;        // slot 16
        case SAudioOptions::CHANNEL_ENVIRONMENT: g_pSoundBody->SetEnvironmentVolume(lVolume); break;   // slot 17
        default: break;
        }
    }
}

// 0x6EF1F0
CIFOption_Audio::CIFOption_Audio()   // : CIFFrame() (0x8151E0)
{
    // The controls are set by OnCreate, as in the original.
}

// 0x6EF220 (scalar deleting 0x6EF7F0): ~CIFFrame (0x815210).
CIFOption_Audio::~CIFOption_Audio()
{
}

// 0x6EF780
CIFOption_Audio* CIFOption_Audio::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption_Audio));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption_Audio();
}

// 0x6EF1C0
void CIFOption_Audio::DestroyObject(CIFOption_Audio* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption_Audio();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6EF210)
void* CIFOption_Audio::GetClassMetadataAddress()
{
    return &g_CIFOption_AudioRuntimeClass;
}

// slot 1 (0x6EF770): the dword at record+0x0C (0xEEB064).
INT_PTR CIFOption_Audio::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOption_AudioRuntimeClass.pParent;
}

// slot 3 (0x6EF1E0)
void* CIFOption_Audio::GetSharedDispatchMetadata()
{
    return &g_CIFOption_AudioMessageMap;
}

// slot 10 (0x6EF810)
char CIFOption_Audio::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apMute[i] = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_MUTE_FIRST + i, true));
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apMute[i]->SetChecked(0);
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apCaption[i] = m_resource.FindValueByKey(CONTROL_CAPTION_FIRST + i, true);
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apVolume[i] = static_cast<CIFScrollBar*>(m_resource.FindValueByKey(CONTROL_VOLUME_FIRST + i, true));
    return 1;
}

// slot 12 (0x6EF240)
void CIFOption_Audio::UpdateChildrenAndOrder()
{
    const SAudioOptions& options = g_Game.m_audioOptions;     // 0x4F9CF0 (inline)
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
    {
        const int nVolume = m_apVolume[i]->m_nPos;
        if ( options.anVolume[i] != nVolume && !m_apMute[i]->IsChecked() )
            SetChannelVolume(i, ConvertVolumeToAttenuation(nVolume));
    }
}

// slot 23 (0x6EF390)
int CIFOption_Audio::SetVisible(unsigned char bVisible)
{
    return CIFWnd::SetVisible(bVisible);
}

// 0x6EF330
void CIFOption_Audio::ResetDefaults()
{
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apMute[i]->SetChecked(0);
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apVolume[i]->SetPos(kDefaultVolume);
}

// 0x6EF3A0
void CIFOption_Audio::LoadSettings()
{
    const SAudioOptions& options = g_Game.m_audioOptions;
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apVolume[i]->SetPos(options.anVolume[i]);
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
        m_apMute[i]->SetChecked(options.abMute[i]);
}

// 0x6EF420
void CIFOption_Audio::ApplySettings()
{
    SAudioOptions options;
    options.byReserved0F = 0;                       // not set by the original (stack residue)
    for ( int i = 0; i < CHANNEL_COUNT; ++i )
    {
        options.abMute[i] = m_apMute[i]->IsChecked();
        options.anVolume[i] = m_apVolume[i]->m_nPos;
    }
    g_Game.ApplyAudioOptions(&options);             // 0x4F9D10 (inline)
}

// 0x6EF4C0
void CIFOption_Audio::RestoreSettings()
{
    LoadSettings();
    ApplySettings();
}

// 0x6EF4D0
int CIFOption_Audio::OnKeyUp(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    if ( GetParent()->IsKindOf(&g_CIFOptionRuntimeClass) )
        static_cast<CIFWnd*>(GetParent())->CloseWindow();
    return 1;
}

void CIFOption_Audio::PreviewChannel(int nChannel)
{
    if ( m_apMute[nChannel]->IsChecked() )
        SetChannelVolume(nChannel, kMutedVolume);
    else
        SetChannelVolume(nChannel, ConvertVolumeToAttenuation(m_apVolume[nChannel]->m_nPos));
}

// 0x6EF520
void CIFOption_Audio::OnMusicVolume()
{
    PreviewChannel(SAudioOptions::CHANNEL_MUSIC);
}

// 0x6EF570
void CIFOption_Audio::OnEffectVolume()
{
    PreviewChannel(SAudioOptions::CHANNEL_EFFECT);
}

// 0x6EF5C0
void CIFOption_Audio::OnEnvironmentVolume()
{
    PreviewChannel(SAudioOptions::CHANNEL_ENVIRONMENT);
}

// 0x6EF610
void CIFOption_Audio::ToggleMusicMute()
{
    m_apMute[SAudioOptions::CHANNEL_MUSIC]->SetChecked(!m_apMute[SAudioOptions::CHANNEL_MUSIC]->IsChecked());
    PreviewChannel(SAudioOptions::CHANNEL_MUSIC);
}

// 0x6EF680
void CIFOption_Audio::ToggleEffectMute()
{
    m_apMute[SAudioOptions::CHANNEL_EFFECT]->SetChecked(!m_apMute[SAudioOptions::CHANNEL_EFFECT]->IsChecked());
    PreviewChannel(SAudioOptions::CHANNEL_EFFECT);
}

// 0x6EF6F0
void CIFOption_Audio::ToggleEnvironmentMute()
{
    m_apMute[SAudioOptions::CHANNEL_ENVIRONMENT]->SetChecked(
        !m_apMute[SAudioOptions::CHANNEL_ENVIRONMENT]->IsChecked());
    PreviewChannel(SAudioOptions::CHANNEL_ENVIRONMENT);
}
