#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSOuterInterface.h"
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list (SetInputBlockExceptions)
#include <stdio.h>                              // swprintf_s
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CCameraWorking.h"
#include "CIFTextBox.h"                         // the log text box
#include "CTextStringManager.h"                 // g_TextStringManager: the UI texts
#include "CIFMessageBox.h"                      // the "network off" box
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer (HandleDisconnect)
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): window, current process
#include "CGame.h"                      // g_Game (its options / settings / pack files)
#include "CGEffSoundBody.h"                     // g_pSoundBody (snd_error)
#include "client/ClientNet.h"                 // g_pClientNet (the server notice)
#include "SServerNotice.h"
#include "CEntityManager.h"                     // g_pEntityManager
#include "CGWorld.h"                            // g_pGWorld
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "CGlobalObj.h"                        // g_GlobalObj.AdvanceFrameClock (thunk 0xBBDA80)

// 0x00EED954 (registered at 0xD750D0): "CPSOuterInterface", sizeof 0x10C, base CPSilkroad.
SGWndRuntimeClass g_CPSOuterInterfaceRuntimeClass("CPSOuterInterface", CPSOuterInterface::CreateObject, CPSOuterInterface::DestroyObject,
                                                  &g_CPSilkroadRuntimeClass, sizeof(CPSOuterInterface), 0);

// Runtime-class records (built by the unported class-registration code).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;   // 0x00EED894
extern SGWndRuntimeClass g_CPSRestartRuntimeClass;   // 0x00EED994
extern SGWndRuntimeClass g_CPSVersionCheckRuntimeClass;   // 0x00EEDBE4


// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------
// The frame clock of the renderer / sound facade (free, unported; the receiver is ECX).

namespace
{
    const DWORD   kNoticeTextColor  = 0xFFDBC99B;
    const wchar_t kNetErrorCaption[] = L"NetError";                  // 0xDD8330
    const wchar_t kQuitNetOffKey[]   = L"UIIT_MSG_MSGBOX_NETOFF";    // 0xD9D7F8
    const int     kQuitBoxWidth  = 308;
    const int     kQuitBoxHeight = 148;

    const wchar_t* GetUiText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x8629A0
CPSOuterInterface::CPSOuterInterface()   // : CPSilkroad(); m_unusedList and m_inputBlockExceptions empty
{
    m_nInputLockCount = 0;
    m_nInputBlockDepth = 0;
    m_nState = -1;
    m_nEntryMode = -1;
    // Plain operator new (0x118 bytes); the original stores NULL when that allocation returns NULL.
    m_pCamera = new CCameraWorking();
}

// 0x862AC0
CPSOuterInterface* CPSOuterInterface::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSOuterInterface));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSOuterInterface();
}

// 0x860C40
void CPSOuterInterface::DestroyObject(CPSOuterInterface* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSOuterInterface();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x8628B0): the camera through its deleting destructor, then the
// exception set and the list (the inlined member destructors), then ~CPSilkroad.
CPSOuterInterface::~CPSOuterInterface()
{
    if ( m_pCamera )
        delete m_pCamera;
}

// slot 0 (0x862980)
void* CPSOuterInterface::GetClassMetadataAddress()
{
    return &g_CPSOuterInterfaceRuntimeClass;
}

// slot 1 (0x862990): the dword at record+0x0C (0x00EED960).
INT_PTR CPSOuterInterface::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSOuterInterfaceRuntimeClass.pParent;
}

CIFTextBox* CPSOuterInterface::FindLogTextBox()
{
    return static_cast<CIFTextBox*>(m_resource.FindValueByKey(LOG_TEXTBOX_ID, true));
}

// 0x860CA0
DWORD CPSOuterInterface::GetLogTextColor()
{
    CIFTextBox* pLog = FindLogTextBox();
    if ( !pLog )
        return 0;
    return pLog->FontTexture().m_dwDefaultColor;
}

// slot 5 (0x860C60)
void CPSOuterInterface::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_LOG_CLEAR )
    {
        KillTimer(dwTimerId);
        CIFTextBox* pLog = FindLogTextBox();
        if ( pLog )
            pLog->Clear();
    }
    CPSilkroad::OnTimer(dwTimerId);
}

// slot 12 (0x860CC0)
void CPSOuterInterface::UpdateChildrenAndOrder()
{
    if ( g_pEntityManager )
        g_pEntityManager->UpdateEntities();   // slot 9
    if ( g_pGWorld )
        g_pGWorld->UpdateLoadedRegions();   // slot 9
    CPSilkroad::UpdateChildrenAndOrder();
    g_GlobalObj.AdvanceFrameClock(g_dwElapsedTime);   // the thunk 0xBBDA80
}

// slot 13 (0x860ED0)
int CPSOuterInterface::DispatchEnabledPhases()
{
    if ( g_pEntityManager )
        return g_pEntityManager->RenderEntities();   // slot 10
    return 0;   // the original leaves EAX untouched here
}

// slot 40 (0x862450)
void CPSOuterInterface::ShowQuitDialog()
{
    SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    RECT rcBox;   // {x, y, cx, cy} as CGWnd::CreateWnd takes it
    rcBox.left = pDisplay->nScreenWidth / 2 - 150;
    rcBox.top = GetCurrentDisplayConfig()->nScreenHeight / 2 - 72;
    rcBox.right = kQuitBoxWidth;
    rcBox.bottom = kQuitBoxHeight;

    if ( IsExactKindOf(&g_CPSRestartRuntimeClass) )
        return;

    if ( IsExactKindOf(&g_CPSVersionCheckRuntimeClass) )
    {
        MessageBoxW(g_pMainFrame->m_hWnd, GetUiText(kQuitNetOffKey), kNetErrorCaption, MB_OK);
        ChangeProcess(&g_CPSQuitRuntimeClass);
    }
    else
    {
        CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
            CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
        pBox->SwitchBoxType(CIFMessageBox::LAYOUT_INFORMATION);
        pBox->SetupMessageBox(CIFMessageBox::MSGBOX_NETOFF, 0);
    }
    if ( m_nInputBlockDepth > 0 )
        AdjustInputLockCount(0);
}

// 0x8611D0
void CPSOuterInterface::HandleDisconnect(CMsgStreamBuffer* pMsg)
{
    pMsg->m_nRead = pMsg->m_nWritten;   // the packet body is not read

    SServerNotice notice;
    notice.byType = 0;
    notice.byKind = 0;
    notice.dwValue = 0;
    g_pClientNet->GetServerNotice(&notice);
    LWString strNotice = FormatTimeNoticeMessage(&notice);

    CIFTextBox* pLog = FindLogTextBox();
    if ( pLog )
    {
        pLog->SetTextColored(strNotice, 0, kNoticeTextColor, 1);
        KillTimer(TIMER_LOG_CLEAR);
        AddTimer(TIMER_LOG_CLEAR, LOG_CLEAR_DELAY_MS);
    }
}

// 0x8613B0
void CPSOuterInterface::ShowErrorMessage(const wchar_t* pszText, DWORD dwColor)
{
    CIFTextBox* pLog = FindLogTextBox();
    if ( pLog && !IsExactKindOf(&g_CPSVersionCheckRuntimeClass) )
    {
        LWString strText(pszText);
        pLog->SetTextColored(strText, 0, dwColor, 1);
        g_pSoundBody->PlayUiSound(L"snd_error");   // slot 10
        KillTimer(TIMER_LOG_CLEAR);
        AddTimer(TIMER_LOG_CLEAR, LOG_CLEAR_DELAY_MS);
        return;
    }

    // MessageBox path: the escape "\n" / "\N" becomes a line break.
    LWString strSource(pszText);
    LWString strText;
    LWString::size_type nStart = 0;
    LWString::size_type nSlash = strSource.find(L'\\', 0);
    while ( nSlash != LWString::npos )
    {
        strText.append(strSource.substr(nStart, nSlash - nStart));
        wchar_t chNext = strSource.c_str()[nSlash + 1];   // the terminator when the slash is last
        if ( chNext == L'n' || chNext == L'N' )
        {
            strText.append(1, L'\n');
            nStart = nSlash + 2;
        }
        else
        {
            // The backslash stays and the search goes on after it (the original restarts at the
            // same backslash and never ends).
            strText.append(1, L'\\');
            nStart = nSlash + 1;
        }
        nSlash = strSource.find(L'\\', nStart);
    }
    strText.append(strSource.substr(nStart));
    MessageBoxW(g_pMainFrame->m_hWnd, strText.c_str(), kNetErrorCaption, MB_OK);
}

// 0x861850
void CPSOuterInterface::ShowLocalizedMessageBox(const wchar_t* pszKey)
{
    const wchar_t* pszText = GetUiText(pszKey);
    ShowErrorMessage(pszText, GetLogTextColor());
}

// 0x861890
void CPSOuterInterface::ShowCodedError(const wchar_t* pszKey, wchar_t chPrefix, int nCode)
{
    LWString strText(GetUiText(pszKey));
    wchar_t szSuffix[256];
    swprintf_s(szSuffix, 256, L"(%c%d)", chPrefix, nCode);
    strText.append(szSuffix);
    ShowErrorMessage(strText.c_str(), GetLogTextColor());
}

// 0x8619E0
void CPSOuterInterface::ShowLocalizedError(const wchar_t* pszKey, DWORD dwColor)
{
    ShowErrorMessage(GetUiText(pszKey), dwColor);
}

// 0x861A20
void CPSOuterInterface::ShowMessage(const wchar_t* pszText)
{
    ShowErrorMessage(pszText, GetLogTextColor());
}

// 0x861A40
void CPSOuterInterface::HandleCharacterCreationError(WORD wErrorCode)
{
    switch ( wErrorCode )
    {
    case 0x401:
        break;
    case 0x402: case 0x407: case 0x408: case 0x40A: case 0x40B:
    case 0x40E: case 0x413: case 0x416: case 0x417: case 0x418:
        ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x403:
        ShowCodedError(L"UIO_SMERR_INVALID_CHARGEN_INFO", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x404:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_SELECTWEAPON");
        break;
    case 0x405:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_OVER_3");
        break;
    case 0x406:
        ShowCodedError(L"UIO_SMERR_FAILED_TO_CREATE_CHARACTER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x409:
        ShowCodedError(L"UIO_SMERR_CANT_FIND_GAMESERVER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x40C:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_NAME_STRING");
        break;
    case 0x40D:
        ShowLocalizedMessageBox(L"UIO_SMERR_NOT_ALLOWED_CHARNAME");
        break;
    case 0x40F:
        ShowCodedError(L"UIO_SMERR_CANT_ACCESS_PARENT_SERVER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x410:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ID");
        break;
    case 0x411:
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_OVERLAP");
        break;
    case 0x412:
        ShowCodedError(L"UIO_SMERR_FAILED_TO_CREATE_NEW_USER", ERROR_CODE_PREFIX, wErrorCode);
        break;
    case 0x414:
        ShowLocalizedMessageBox(L"UIO_SMERR_MAX_USER_EXCEEDED");
        break;
    case 0x415:
        ShowCodedError(L"UIO_SMERR_FAILED_TO_ENTERLOBBY", ERROR_CODE_PREFIX, wErrorCode);
        break;
    default:
        ShowCodedError(L"", ERROR_CODE_PREFIX, wErrorCode);   // word_E17460: empty key
        break;
    }
}

// 0x8622A0
void CPSOuterInterface::SetInputBlocked(BYTE bBlock)
{
    // Only the transitions act: the first block (depth 0 -> 1) and the last unblock (-> 0).
    bool bEnable;
    if ( bBlock )
    {
        bool bFirst = m_nInputBlockDepth == 0;
        ++m_nInputBlockDepth;
        if ( !bFirst )
            return;
        bEnable = false;
    }
    else
    {
        if ( m_nInputBlockDepth > 0 )
            --m_nInputBlockDepth;
        if ( m_nInputBlockDepth != 0 )
            return;
        bEnable = true;
    }

    if ( m_inputBlockExceptions.size() == 0 )
    {
        SetEnabled(bEnable);
        return;
    }

    LVector<int>::Type controlIds;
    CollectChildControlIds(&controlIds);
    for ( LVector<int>::Type::iterator it = controlIds.begin(); it != controlIds.end(); ++it )
    {
        CGWnd* pChild = GetChildById(*it);
        if ( m_inputBlockExceptions.find(pChild) == m_inputBlockExceptions.end() )
            pChild->SetEnabled(bEnable);
    }
}

// 0x862410
void CPSOuterInterface::AdjustInputLockCount(BYTE bLock)
{
    if ( bLock )
        ++m_nInputLockCount;
    else
        --m_nInputLockCount;
    if ( m_nInputLockCount < 0 )
        m_nInputLockCount = 0;
    SetInputBlocked(bLock);
}

// 0x8626E0
void CPSOuterInterface::SetInputBlockExceptions(int nCount, ...)
{
    m_inputBlockExceptions.clear();
    va_list args;
    va_start(args, nCount);
    for ( ; nCount != 0; --nCount )
        m_inputBlockExceptions.insert(va_arg(args, CGWnd*));
    va_end(args);
}
