#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"    // real pooled LString / LWString (VC2005 basic_string, sizeof 0x1C)
#include "CNGFontTexture.h"   // embedded CNGFontTexture m_font at +0x0C (already ported, sizeof 0x6C)

// CNIFTextBoard (RTTI .?AVCNIFTextBoard@@, vftable 0xE174A4 with 17 slots). Root class, no base; it is
// the secondary base of CNIFWnd (CNIFWnd's ctor 0x46C3D0 constructs it at this+0x84). It is the NIF
// twin of the already-ported CTextBoard: identical 17-slot vtable and logic, differing only in the
// embedded font (CNGFontTexture 0x6C instead of CGFontTexture 0x68, so every field past +0x0C is
// shifted +4) and one extra trailing DWORD of flags, making the object 0x104 bytes (CTextBoard is
// 0x100). The object is never heap-allocated on its own: it is only embedded, and CNIFWnd's first own
// field at +0x188 = +0x84 + 0x104 pins the size.
class CNIFTextBoard
{
public:
    // slot 0: 0x470550 scalar deleting destructor, generated from this real destructor (0x470570):
    // releases the primary/auxiliary textures (unless flag bit 0 suppresses it), destroys the three
    // strings and the embedded CNGFontTexture.
    virtual ~CNIFTextBoard();
    // slot 1: 0x470780 UpdateFade. Advance the fade and, on completion, clear the timers and fire slot 7.
    virtual void UpdateFade(float deltaSeconds);
    // slot 2: 0x470800 Render. Program tint/stage states, draw the primary texture and the text.
    virtual void Render();
    // slot 3: 0x46C1B0 OnLayoutChanged. Empty hook (shared nullsub_599); preserves EAX.
    virtual void OnLayoutChanged();
    // slot 4: 0x4703C0 DrawText. Empty hook (nullsub_612).
    virtual void DrawText();
    // slot 5: 0x46C1C0 SetLayoutValue1. Store +0x04, then notify slot 3; EAX is that call's residue.
    virtual int SetLayoutValue1(int value);
    // slot 6: 0x46C1E0 SetLayoutValue2. Store +0x08, then notify slot 3; EAX is that call's residue.
    virtual int SetLayoutValue2(int value);
    // slot 7: 0x4703D0 OnFadeComplete. Empty hook (nullsub_613).
    virtual void OnFadeComplete();
    // slot 8: 0x4703E0 GetAlpha. Returns the current-alpha byte at +0xAD.
    virtual unsigned char GetAlpha();
    // slot 9: 0x471080 SetAlpha. Stores the current-alpha byte at +0xAD, returns it.
    virtual unsigned char SetAlpha(unsigned char alpha);
    // slot 10: 0x46C200 OnTextBoardEvent. Empty hook (shared nullsub_600).
    virtual void OnTextBoardEvent();
    // slot 11: 0x4703F0 DrawPrimaryTexture. Empty hook (nullsub_614).
    virtual void DrawPrimaryTexture();
    // slot 12: 0x470BD0 SetPrimaryTexturePath. Builds a pooled narrow name from a C string and forwards
    // to slot 13 (by value). The two option args are forwarded unread.
    virtual void SetPrimaryTexturePath(const char* path, int option1, int option2);
    // slot 13: 0x470CE0 SetPrimaryTextureName. By-value 0x1C name + two unused args; acquires/releases
    // the primary texture by name, writes both +0xDC and +0xB8.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);
    // slot 14: 0x470EA0 ReplacePrimaryTextureName. As slot 13 but uses the alternate old-name release
    // and does NOT write +0xB8.
    virtual void ReplacePrimaryTextureName(LString nameByValue, int option1, int option2);
    // slot 15: 0x470F90 SetPrimaryTexturePointer. Releases the old primary and stores a raw pointer.
    virtual void SetPrimaryTexturePointer(void* texture);
    // slot 16: 0x470FF0 ForgetPrimaryTexture. Erases the primary name, drops the pointer and draw byte.
    virtual void ForgetPrimaryTexture();

    // 0x470400: construct an empty NIF text board (embeds CNGFontTexture, empties the three strings,
    // seeds the default font provider from g_vecFonts[0], sets both layout values to 1, zeros texture
    // state). The sole caller is CNIFWnd's ctor 0x46C3D0.
    CNIFTextBoard();

    // --- non-virtual helpers ---
    // 0x470920: assign the wide text and push it (or clear it) into the embedded CNGFontTexture.
    int SetText(const wchar_t* text);
    // 0x470A00: resolve current alpha from the start/end endpoints at the stored elapsed time.
    void UpdateAlpha();
    // 0x470AD0: program the alpha texture-stage states, then set the tint/factor color.
    int ApplyTextRenderState(int rgbControl);
    // 0x470B80: reset the alpha texture-stage states (the render tail restore).
    void RestoreTextRenderState();
    // 0x470DE0: release/reacquire the auxiliary cached texture by a by-value narrow name.
    void SetAuxTextureByName(LString nameByValue);

public:
    // +0x00 vptr (implicit)
    int           m_layoutValue1;          // +0x04 first layout/alignment value (ctor writes 1)
    int           m_layoutValue2;          // +0x08 second layout/alignment value (ctor writes 1)
    CNGFontTexture m_font;                 // +0x0C embedded NIF font texture (ported, 0x6C bytes)
    LWString      m_text;                  // +0x78 pooled wide text string (VC2005 0x1C layout)
    DWORD         m_dw94;                   // +0x94 control value (ctor 0xFFFFFFFF)
    DWORD         m_dwBackColor;            // +0x98 the text background colour (ctor 0; CNIFEdit's placeholder sets
                                            //       it with m_font.m_dwBackColor; mirrored into m_font by a dead setter)
    DWORD_PTR         m_fontContextHandle;      // +0x9C the font (SNGFont*), also m_font.m_pFont
    DWORD         m_textureFactorColor;     // +0xA0 texture-factor RGB tint (0 = none; ctor 0)
    unsigned char m_unknownA4[8];          // +0xA4 unknown storage (never accessed, 0 from the ctor)
    unsigned char m_fadeStartAlpha;        // +0xAC fade starting alpha (0 from the ctor)
    unsigned char m_currentAlpha;          // +0xAD current alpha (ctor 255)
    unsigned char m_fadeEndAlpha;          // +0xAE fade ending alpha (0 from the ctor)
    unsigned char m_padAF;                 // +0xAF alignment byte
    float         m_fadeDuration;          // +0xB0 fade duration (ctor 0)
    float         m_fadeElapsed;           // +0xB4 fade elapsed (ctor 0)
    void*         m_savedPrimaryTexture;   // +0xB8 saved/associated primary texture pointer
    void*         m_auxCachedTexture;      // +0xBC auxiliary cached texture pointer
    LString       m_auxTextureName;        // +0xC0 pooled narrow auxiliary texture name
    void*         m_currentPrimaryTexture; // +0xDC current primary texture pointer
    LString       m_primaryTextureName;    // +0xE0 pooled narrow primary texture name
    DWORD         m_flags;                  // +0xFC flags (mask 0x1 suppresses primary cleanup)
    unsigned char m_bTextureReady;         // +0x100 primary-texture draw-enabled byte
    unsigned char m_pad101[3];             // +0x101 inferred trailing alignment (part of 0x104)
};

C_ASSERT(offsetof(CNIFTextBoard, m_layoutValue1)        == 0x04);
C_ASSERT(offsetof(CNIFTextBoard, m_layoutValue2)        == 0x08);
C_ASSERT(offsetof(CNIFTextBoard, m_font)                == 0x0C);
C_ASSERT(sizeof(CNGFontTexture)                         == 0x6C);
C_ASSERT(offsetof(CNIFTextBoard, m_text)                == 0x78);
C_ASSERT(offsetof(CNIFTextBoard, m_dw94)                == 0x94);
C_ASSERT(offsetof(CNIFTextBoard, m_dwBackColor)         == 0x98);
C_ASSERT(offsetof(CNIFTextBoard, m_fontContextHandle)   == 0x9C);
C_ASSERT(offsetof(CNIFTextBoard, m_textureFactorColor)  == 0xA0);
C_ASSERT(offsetof(CNIFTextBoard, m_fadeStartAlpha)      == 0xAC);
C_ASSERT(offsetof(CNIFTextBoard, m_currentAlpha)        == 0xAD);
C_ASSERT(offsetof(CNIFTextBoard, m_fadeEndAlpha)        == 0xAE);
C_ASSERT(offsetof(CNIFTextBoard, m_fadeDuration)        == 0xB0);
C_ASSERT(offsetof(CNIFTextBoard, m_fadeElapsed)         == 0xB4);
C_ASSERT(offsetof(CNIFTextBoard, m_savedPrimaryTexture) == 0xB8);
C_ASSERT(offsetof(CNIFTextBoard, m_auxCachedTexture)    == 0xBC);
C_ASSERT(offsetof(CNIFTextBoard, m_auxTextureName)      == 0xC0);
C_ASSERT(offsetof(CNIFTextBoard, m_currentPrimaryTexture) == 0xDC);
C_ASSERT(offsetof(CNIFTextBoard, m_primaryTextureName)  == 0xE0);
C_ASSERT(offsetof(CNIFTextBoard, m_flags)               == 0xFC);
C_ASSERT(offsetof(CNIFTextBoard, m_bTextureReady)       == 0x100);
C_ASSERT(sizeof(CNIFTextBoard) == 0x104);
