#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFCheckBox;
class CIFScrollBar;

// CIFOption_Audio (RTTI .?AVCIFOption_Audio@@, IFOption_Audio.cpp): the sound page of the option window
// (CIFOption, resinfo\ifoption_audio.txt): per channel (music, effects, environment) a mute check box
// (13..15), a caption (16..18) and a volume bar (19..21). Moving a bar or a box previews the volume on
// the sound body; ApplySettings writes the page into the game's audio options. sizeof 0x7D4 (the factory
// CreateObject 0x6EF780 allocates 2004 bytes). Runtime-class record 0xEEB058 (registered at 0xD6DE30,
// deleter 0x6EF1C0), base CIFFrame.
//
// Primary vtable 0xDAB8E4 (CIFFrame's 50 slots); overrides:
//   0 0x6EF210 GetClassMetadataAddress   1 0x6EF770 GetClassMetadataValue   2 0x6EF7F0 ~CIFOption_Audio
//   3 0x6EF1E0 GetSharedDispatchMetadata 10 0x6EF810 OnCreate   12 0x6EF240 UpdateChildrenAndOrder
//  23 0x6EF390 SetVisible (CIFWnd's, a jump)
// Message map 0xDAB88C: OnKeyUp 0x6EF4D0, the bars OnMusicVolume 0x6EF520 / OnEffectVolume 0x6EF570 /
// OnEnvironmentVolume 0x6EF5C0, the boxes ToggleMusicMute 0x6EF610 / ToggleEffectMute 0x6EF680 /
// ToggleEnvironmentMute 0x6EF6F0.
class CIFOption_Audio : public CIFFrame
{
public:
    enum
    {
        CONTROL_MUTE_FIRST    = 13,     // 13..15
        CONTROL_CAPTION_FIRST = 16,     // 16..18
        CONTROL_VOLUME_FIRST  = 19,     // 19..21
        CHANNEL_COUNT         = 3,      // SAudioOptions::CHANNEL_*
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x6EF210): the CIFOption_Audio runtime-class record (0xEEB058).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6EF770): the record's +0x0C dword (0xEEB064, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6EF220 (scalar deleting 0x6EF7F0 frees through MemCacheFree).
    virtual ~CIFOption_Audio();
    // slot 3 (0x6EF1E0): the message map 0xDAB88C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6EF810): CIFFrame's, the layout, the controls; the boxes unchecked. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6EF240): a bar that differs from the saved volume (and is not muted) is previewed.
    // (CIFWnd's per-window update is not called.)
    virtual void UpdateChildrenAndOrder();
    // slot 23 (0x6EF390): CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6EF1F0
    CIFOption_Audio();

    // 0x6EF780: factory create entry of the runtime-class record: MemCacheAlloc(0x7D4) + ctor; NULL
    // when the allocation fails.
    static CIFOption_Audio* CreateObject();
    // 0x6EF1C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption_Audio* pObject);

    // 0x6EF330 (CIFOption button 50 on this page): the defaults shown: no channel muted, every volume 50.
    void ResetDefaults();
    // 0x6EF3A0: the bars and boxes from the game's audio options.
    void LoadSettings();
    // 0x6EF420: the bars and boxes into the game's audio options (applied).
    void ApplySettings();
    // 0x6EF4C0: LoadSettings, then ApplySettings.
    void RestoreSettings();

    // --- message-map handlers ---
    // 0x6EF4D0: Esc closes the option window (the parent, when it is a CIFOption). 1 for Esc, else 0.
    int  OnKeyUp(int nKey, int nParam2, int nParam3);
    // 0x6EF520 / 0x6EF570 / 0x6EF5C0: the channel's volume previewed (muted: -10000).
    void OnMusicVolume();
    void OnEffectVolume();
    void OnEnvironmentVolume();
    // 0x6EF610 / 0x6EF680 / 0x6EF6F0: the channel's box toggled, then previewed.
    void ToggleMusicMute();
    void ToggleEffectMute();
    void ToggleEnvironmentMute();

private:
    // The preview of channel nChannel: muted -10000, else its bar's volume.
    void PreviewChannel(int nChannel);

public:
    CIFCheckBox*    m_apMute[CHANNEL_COUNT];        // +0x7B0 controls 13..15
    CIFWnd*         m_apCaption[CHANNEL_COUNT];     // +0x7BC controls 16..18
    CIFScrollBar*   m_apVolume[CHANNEL_COUNT];      // +0x7C8 controls 19..21

private:
    CIFOption_Audio(const CIFOption_Audio&);            // not defined
    CIFOption_Audio& operator=(const CIFOption_Audio&); // not defined
};

C_ASSERT(sizeof(CIFOption_Audio) == 0x7D4);
C_ASSERT(offsetof(CIFOption_Audio, m_apMute)    == 0x7B0);
C_ASSERT(offsetof(CIFOption_Audio, m_apCaption) == 0x7BC);
C_ASSERT(offsetof(CIFOption_Audio, m_apVolume)  == 0x7C8);

// 0x00EEB058: the CIFOption_Audio runtime-class record (defined in CIFOption_Audio.cpp).
extern SGWndRuntimeClass g_CIFOption_AudioRuntimeClass;
