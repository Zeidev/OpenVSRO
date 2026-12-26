#pragma once

#include <windows.h>          // DWORD, WORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LSet
#include "CPSilkroad.h"

class CCameraWorking;
class CIFTextBox;
class CIFWnd;
class CMsgStreamBuffer;

// CPSOuterInterface (RTTI .?AVCPSOuterInterface@@, vftable 0xDD8594, 41 slots, sizeof 0x10C -- the
// factory CreateObject 0x862AC0 allocates 268 bytes). Direct base CPSilkroad at +0 (nonvirtual); chain
// CPSOuterInterface(+0) -> CPSilkroad -> CProcess -> CGWnd -> CGWndBase -> CObjChild -> CObj. The base of
// the "outer" (pre-game) screens: CPSTitle (login / server select), CPSCharacterSelect,
// CPSCharacterCreateEurope / China, CPSVersionCheck, CPSRestart, CPSQuickStart, ...
//
// It owns the screen camera, the screen state the derived state machines run on (m_nState) and the
// entry mode the PREVIOUS screen writes into the next process before the switch (m_nEntryMode), the
// error / notice output (the log text box, control id 500, or a MessageBox), the reference-counted
// input block of the screen's controls (with an exception set), and the quit confirmation.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x862980 GetClassMetadataAddress      1 0x862990 GetClassMetadataValue    2 0x862AA0 ~CPSOuterInterface
//   5 0x860C60 OnTimer (log timer 1000, then CPSilkroad::OnTimer)
//  12 0x860CC0 UpdateChildrenAndOrder (per-frame Update)
//  13 0x860ED0 DispatchEnabledPhases (Render: the entity manager)
//  40 0x862450 ShowQuitDialog
//  [3, 4, 6..11, 14..39 CObjChild / CGWndBase / CGWnd / CProcess / CPSilkroad]
class CPSOuterInterface : public CPSilkroad
{
public:
    // slot 0 (0x862980): return the CPSOuterInterface runtime-class record (0x00EED954).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x862990): return the record's +0x0C dword (0x00EED960, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x8628B0; scalar deleting thunk 0x862AA0 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CPSOuterInterface();

    // slot 5 (0x860C60): timer TIMER_LOG_CLEAR kills itself and clears the log text box; every id then
    // goes to CPSilkroad::OnTimer.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 12 (0x860CC0): per-frame update: the entity manager and the terrain manager (slot 9 each),
    // the base hook, then the frame clock with this frame's elapsed milliseconds.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x860ED0): render: the entity manager's slot 10 (EAX untouched without one).
    virtual int DispatchEnabledPhases();
    // slot 40 (0x862450): quit confirmation. Nothing on CPSRestart. On CPSVersionCheck a MessageBox
    // (UIIT_MSG_MSGBOX_NETOFF) then the switch to CPSQuit; elsewhere a centred 308x148 CIFMessageBox
    // under the current process. Then one input lock is released when the screen is blocked.
    virtual void ShowQuitDialog();

public:
    // 0x8629A0: CPSilkroad ctor, the empty list and exception set, counters 0, state and entry mode -1,
    // and a new CCameraWorking (plain operator new, 0x118 bytes).
    CPSOuterInterface();

    // 0x862AC0: factory create entry: MemCacheAlloc(0x10C) + ctor; NULL when the allocation fails.
    static CPSOuterInterface* CreateObject();
    // 0x860C40: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSOuterInterface* pObject);

    // 0x8611D0: a server notice packet: the message is skipped (read offset = written length), the
    // pending notice is fetched from the network interface, formatted, and appended to the log text box
    // in the notice colour; the log clear timer restarts (15 s).
    void HandleDisconnect(CMsgStreamBuffer* pMsg);
    // 0x8613B0: show an error / notice text. Without the log text box, or on CPSVersionCheck: a
    // MessageBox (caption "NetError") with every backslash-n / backslash-N turned into a line break.
    // Otherwise: append it to the log text box in dwColor, play snd_error, restart the log clear timer.
    void ShowErrorMessage(const wchar_t* pszText, DWORD dwColor);
    // 0x861850: ShowErrorMessage of the text-table entry pszKey in the log text box colour.
    void ShowLocalizedMessageBox(const wchar_t* pszKey);
    // 0x861890: as ShowLocalizedMessageBox with the suffix "(<chPrefix><nCode>)" appended.
    void ShowCodedError(const wchar_t* pszKey, wchar_t chPrefix, int nCode);
    // 0x8619E0: ShowErrorMessage of the text-table entry pszKey in dwColor.
    void ShowLocalizedError(const wchar_t* pszKey, DWORD dwColor);
    // 0x861A20: ShowErrorMessage of pszText in the log text box colour.
    void ShowMessage(const wchar_t* pszText);
    // 0x861A40: map a lobby / character-creation error code (0x402..0x418) to its message; 0x401 is
    // silent, unknown codes show an empty message with the code suffix.
    void HandleCharacterCreationError(WORD wErrorCode);

    // 0x8622A0: reference-counted input block. The first block disables, the last unblock enables:
    // without exceptions this window itself (CGWnd::SetEnabled), else every child not in the
    // exception set.
    void SetInputBlocked(BYTE bBlock);
    // 0x862410: count one input lock request (clamped at 0) and forward to SetInputBlocked.
    void AdjustInputLockCount(BYTE bLock);
    // 0x8626E0 (__cdecl, variadic): replace the exception set with the nCount CGWnd* arguments.
    void SetInputBlockExceptions(int nCount, ...);

    // 0x860CA0 (inline in the callers): the default text colour of the log text box, 0 without it.
    DWORD GetLogTextColor();

    enum
    {
        LOG_TEXTBOX_ID          = 500,     // control id of the log / notice text box of the layout
        TIMER_LOG_CLEAR         = 1000,    // clears the log text box
        LOG_CLEAR_DELAY_MS      = 15000,
        ERROR_CODE_PREFIX       = L'S',    // ShowCodedError prefix used by HandleCharacterCreationError
    };

public:
    CCameraWorking*         m_pCamera;              // +0xE0  screen camera (owned)
    int                     m_nState;               // +0xE4  state of the derived screen's state machine (-1 at start)
    int                     m_nEntryMode;           // +0xE8  how the screen was entered: written by the previous
                                                    //        screen into the main frame's next process (-1 at start)
    LList<DWORD>::Type      m_unusedList;           // +0xEC  12-byte nodes; only constructed / destroyed here
    int                     m_nInputBlockDepth;     // +0xF8  SetInputBlocked depth
    int                     m_nInputLockCount;      // +0xFC  AdjustInputLockCount requests
    // +0x100  windows SetInputBlocked leaves alone (20-byte nodes, pointer key)
    LSet<CGWnd*>::Type      m_inputBlockExceptions;

private:
    CIFTextBox* FindLogTextBox();   // m_resource.FindValueByKey(LOG_TEXTBOX_ID, 1) (inline in the original)

    CPSOuterInterface(const CPSOuterInterface&);              // not defined
    CPSOuterInterface& operator=(const CPSOuterInterface&);   // not defined
};

// 0x00EED954: the CPSOuterInterface runtime-class record (defined in CPSOuterInterface.cpp).
extern SGWndRuntimeClass g_CPSOuterInterfaceRuntimeClass;

C_ASSERT(sizeof(CPSOuterInterface) == 0x10C);
C_ASSERT(offsetof(CPSOuterInterface, m_pCamera)              == 0xE0);
C_ASSERT(offsetof(CPSOuterInterface, m_nState)               == 0xE4);
C_ASSERT(offsetof(CPSOuterInterface, m_nEntryMode)           == 0xE8);
C_ASSERT(offsetof(CPSOuterInterface, m_unusedList)           == 0xEC);
C_ASSERT(offsetof(CPSOuterInterface, m_nInputBlockDepth)     == 0xF8);
C_ASSERT(offsetof(CPSOuterInterface, m_nInputLockCount)      == 0xFC);
C_ASSERT(offsetof(CPSOuterInterface, m_inputBlockExceptions) == 0x100);
