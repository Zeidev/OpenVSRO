#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // real pooled LString / LWString (VC2005 basic_string, sizeof 0x1C)
#include "CGFontTexture.h"     // the embedded text layout

// CTextBoard (RTTI .?AVCTextBoard@@, type descriptor 0xEAE738, vftable 0xD9E88C with 17 slots).
// Root class, no base. It owns an embedded CGFontTexture at +0x0C and three pooled VC2005 0x1C
// strings (wide text, narrow auxiliary-texture name, narrow primary-texture name). The object is
// 0x100 bytes (a strong layout inference from the +0x00..+0xFC accesses plus 4-byte alignment and
// CIFWnd starting its next field at +0x184 = +0x84 + 0x100; not an allocation-size constant).
//
// WAVE 1: this port defines the self-contained leaf members only (the five empty virtual hooks, the
// alpha get/set, and the non-virtual flag helpers). Every other slot is declared in exact order to
// keep the 17-slot vtable layout exact, with its body deferred to a later wave (destructor, the x87
// fade update/Render, the layout-value setters whose EAX is an incidental virtual-call residue, and
// the texture setters that cross the embedded CGFontTexture, the texture-cache manager and by-value
// 0x1C string arguments). The constructor and the x87 fade helpers are likewise deferred.
class CTextBoard
{
public:
    // --- vtable, 17 slots in exact order (0xD9E88C) ---
    // slot 0: 0x655C80 scalar deleting destructor, generated from this real destructor (0x655900):
    // releases primary/auxiliary textures, destroys the three strings and the embedded CGFontTexture.
    virtual ~CTextBoard();
    // slot 1: 0x655470 UpdateFade. Advance the fade and, on completion, clear the timers and fire slot 7.
    virtual void UpdateFade(float deltaSeconds);
    // slot 2: 0x655D50 Render. Program tint/stage states, draw the primary texture and the text.
    virtual void Render();
    // slot 3: 0x4F4CC0 OnLayoutChanged. Empty hook (raw body is a bare `ret`); preserves EAX.
    virtual void OnLayoutChanged();
    // slot 4: 0x4F4CD0 DrawText. Empty hook.
    virtual void DrawText();
    // slot 5: 0x4F4CE0 SetLayoutValue1. Store +0x04, then notify slot 3; EAX is that call's residue.
    virtual int SetLayoutValue1(int value);
    // slot 6: 0x4F4D00 SetLayoutValue2. Store +0x08, then notify slot 3; EAX is that call's residue.
    virtual int SetLayoutValue2(int value);
    // slot 7: 0x655AD0 OnFadeComplete. Empty hook.
    virtual void OnFadeComplete();
    // slot 8: 0x655AE0 GetAlpha. Returns the current-alpha byte at +0xA9.
    virtual unsigned char GetAlpha();
    // slot 9: 0x655460 SetAlpha. Stores the current-alpha byte at +0xA9, returns it.
    virtual unsigned char SetAlpha(unsigned char alpha);
    // slot 10: 0x4F4D20 OnTextBoardEvent. Empty hook (event semantics unresolved).
    virtual void OnTextBoardEvent();
    // slot 11: 0x655AF0 DrawPrimaryTexture. Empty hook.
    virtual void DrawPrimaryTexture();
    // slot 12: 0x655590 SetPrimaryTexturePath. Builds a pooled narrow name from a C string and forwards
    // to slot 13 (by value). The two option args are forwarded unread.
    virtual void SetPrimaryTexturePath(const char* path, int option1, int option2);
    // slot 13: 0x655680 SetPrimaryTextureName. By-value 0x1C name + two unused args; acquires/releases
    // the primary texture by name, writes both +0xD8 and +0xB4.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);
    // slot 14: 0x655820 ReplacePrimaryTextureName. As slot 13 but uses the alternate old-name release
    // and does NOT write +0xB4.
    virtual void ReplacePrimaryTextureName(LString nameByValue, int option1, int option2);
    // slot 15: 0x655510 SetPrimaryTexturePointer. Releases the old primary and stores a raw pointer.
    virtual void SetPrimaryTexturePointer(void* texture);
    // slot 16: 0x655570 ForgetPrimaryTexture. Erases the primary name, drops the pointer and draw byte.
    virtual void ForgetPrimaryTexture();

    // 0x655B50: construct an empty text board (installs the vftable, embeds CGFontTexture, empties the
    // three strings, seeds fade/alpha/context, sets both layout values to 1, zeros the texture state).
    CTextBoard();

    // --- non-virtual helpers ---
    // The embedded CGFontTexture (+0x0C): layout, colours, the laid-out text.
    CGFontTexture&       FontTexture()       { return m_fontTexture; }
    const CGFontTexture& FontTexture() const { return m_fontTexture; }
    // 0x6552F0: store the elapsed time and resolve current alpha from the start/end endpoints.
    void SetFadeElapsed(float elapsed);
    // 0x6553A0: advance elapsed by a single-precision delta, then SetFadeElapsed.
    void AdvanceFadeElapsed(float delta);
    // 0x655770: release/reacquire the auxiliary cached texture by a by-value narrow name.
    void SetAuxiliaryTextureName(LString nameByValue);
    // 0x655B00: assign the wide text and push it (or clear it) into the embedded CGFontTexture.
    int SetText(const wchar_t* text);
    // 0x655CA0: program the alpha texture-stage states, then set the tint/factor color.
    int ApplyTextureFactor(int rgbControl);
    // 0x655270: store the font handle (+0x98) and push it into the embedded CGFontTexture; returns
    // the previous handle.
    INT_PTR SetFontHandle(INT_PTR fontHandle);
    // 0x655290: store the +0x94 value and push it into the embedded CGFontTexture's +0x0C field.
    int SetFontOption(int value);
    // 0x6552B0: start a fade from startAlpha to endAlpha over duration seconds, already elapsed
    // seconds in; the current alpha jumps to startAlpha. Returns startAlpha.
    unsigned char SetFade(unsigned char startAlpha, unsigned char endAlpha, float duration, float elapsed);

    // 0x6553D0: OR mask into the +0xF8 flags and return the updated DWORD.
    int AddFlags(int mask);
    // 0x655410: zero the +0xF8 flags and return 0. Dead under the supplied caller/vtable evidence,
    // but a real CTextBoard member (not library/foreign), so it is ported.
    int ClearFlags();
    // 0x655420: return whether any requested flag bit is set in +0xF8 (AL-only in the original).
    bool HasAnyFlags(int mask);
    // 0x655430: the shadow style (CGFontTexture::STYLE_SHADOW) on every state slot, or off.
    void SetShadow(unsigned char bShadow);

public:
    // Layout. Opaque spans are kept as exact-width raw storage so no field is invented; see the G34
    // field table. Offsets are asserted below.
    // +0x00 vptr (implicit)
    int           m_layoutValue1;              // +0x04 first layout/control value (ctor writes 1)
    int           m_layoutValue2;              // +0x08 second layout/control value (ctor writes 1)
    CGFontTexture m_fontTexture;               // +0x0C the embedded text layout
    LWString      m_textString;                // +0x74 pooled wide text string (VC2005 0x1C layout)
    DWORD         m_dw90;                       // +0x90 control/color (ctor 0xFFFFFFFF)
    DWORD         m_dw94;                       // +0x94 font option, mirrored into CGFontTexture+0x0C (ctor 0)
    DWORD_PTR         m_fontContextHandle;          // +0x98 font/context handle
    DWORD         m_textureFactorColor;         // +0x9C texture-factor RGB/control value (ctor 0)
    unsigned char m_unknownA0[8];              // +0xA0 unknown storage (no seed access)
    unsigned char m_fadeStartAlpha;            // +0xA8 fade starting alpha (uninitialized by ctor)
    unsigned char m_currentAlpha;              // +0xA9 current alpha (ctor 255)
    unsigned char m_fadeEndAlpha;              // +0xAA fade ending alpha (uninitialized by ctor)
    unsigned char m_padAB;                     // +0xAB alignment byte (no access)
    float         m_fadeDuration;              // +0xAC fade duration (ctor 0)
    float         m_fadeElapsed;               // +0xB0 fade elapsed (ctor 0)
    void*         m_savedPrimaryTexture;       // +0xB4 saved/associated primary texture pointer
    void*         m_auxCachedTexture;          // +0xB8 auxiliary cached texture pointer
    LString       m_auxTextureName;            // +0xBC pooled narrow auxiliary texture name
    void*         m_currentPrimaryTexture;     // +0xD8 current primary texture pointer
    LString       m_primaryTextureName;        // +0xDC pooled narrow primary texture name
    DWORD         m_flags;                      // +0xF8 flags (mask 0x1 suppresses primary cleanup)
    unsigned char m_primaryDrawEnabled;        // +0xFC primary-texture draw-enabled byte
    unsigned char m_padFD[3];                  // +0xFD inferred trailing alignment (part of 0x100)
};

C_ASSERT(offsetof(CTextBoard, m_layoutValue1)        == 0x04);
C_ASSERT(offsetof(CTextBoard, m_layoutValue2)        == 0x08);
C_ASSERT(offsetof(CTextBoard, m_fontTexture)         == 0x0C);
C_ASSERT(offsetof(CTextBoard, m_textString)          == 0x74);
C_ASSERT(offsetof(CTextBoard, m_dw90)                == 0x90);
C_ASSERT(offsetof(CTextBoard, m_fontContextHandle)   == 0x98);
C_ASSERT(offsetof(CTextBoard, m_textureFactorColor)  == 0x9C);
C_ASSERT(offsetof(CTextBoard, m_fadeStartAlpha)      == 0xA8);
C_ASSERT(offsetof(CTextBoard, m_currentAlpha)        == 0xA9);
C_ASSERT(offsetof(CTextBoard, m_fadeEndAlpha)        == 0xAA);
C_ASSERT(offsetof(CTextBoard, m_fadeDuration)        == 0xAC);
C_ASSERT(offsetof(CTextBoard, m_fadeElapsed)         == 0xB0);
C_ASSERT(offsetof(CTextBoard, m_savedPrimaryTexture) == 0xB4);
C_ASSERT(offsetof(CTextBoard, m_auxCachedTexture)    == 0xB8);
C_ASSERT(offsetof(CTextBoard, m_auxTextureName)      == 0xBC);
C_ASSERT(offsetof(CTextBoard, m_currentPrimaryTexture) == 0xD8);
C_ASSERT(offsetof(CTextBoard, m_primaryTextureName)  == 0xDC);
C_ASSERT(offsetof(CTextBoard, m_flags)               == 0xF8);
C_ASSERT(offsetof(CTextBoard, m_primaryDrawEnabled)  == 0xFC);
C_ASSERT(sizeof(CTextBoard) == 0x100);
