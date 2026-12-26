#include "CIFCheckConfirmWnd.h"
#include "CIFCheckBox.h"
#include "CIFStatic.h"                          // g_CIFStaticRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBAD4 (registration call 0xD705C0): "CIFCheckConfirmWnd", sizeof 0x7CC, base CIFMainFrame.
SGWndRuntimeClass g_CIFCheckConfirmWndRuntimeClass("CIFCheckConfirmWnd", CIFCheckConfirmWnd::CreateObject,
                                                   CIFCheckConfirmWnd::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                   sizeof(CIFCheckConfirmWnd), 0);

// 0xDB5CC8: the CIFCheckConfirmWnd message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFCheckConfirmWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 720, 720, MSGSIG_V, CIFCheckConfirmWnd::OnOptionClicked)   // 0x754270
    MSGMAP_ENTRY(0x1, 0x0, 704, 704, MSGSIG_V, CIFCheckConfirmWnd::SubmitSelection)   // 0x7543A0
    MSGMAP_ENTRY(0x1, 0x0, 705, 705, MSGSIG_V, CIFCheckConfirmWnd::OnConfirm)         // 0x753540
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifcheckconfirmwnd.txt";

    // A control's rect {x, y, cx, cy} relative to the window, nOffsetY lower.
    RECT RelativeRect(const CGWnd* pWindow, const CGWnd* pControl, int nOffsetY)
    {
        RECT rcWindow;
        pWindow->GetRect(&rcWindow);
        RECT rc;
        pControl->GetRect(&rc);
        rc.left -= rcWindow.left;
        rc.top   = rc.top - rcWindow.top + nOffsetY;
        return rc;
    }

    // pControl grows by nExtra pixels in height.
    void GrowHeight(CIFWnd* pControl, int nExtra)
    {
        RECT rc;
        pControl->GetRect(&rc);
        pControl->SetExtentAlias(rc.right, rc.bottom + nExtra);
    }
}

// 0x7545D0
CIFCheckConfirmWnd::CIFCheckConfirmWnd()   // : CIFMainFrame() (0x816F20)
{
    // m_vecChecks: empty (the three pointers cleared).
}

// 0x753BC0 (scalar deleting 0x753CF0)
CIFCheckConfirmWnd::~CIFCheckConfirmWnd()
{
    // m_vecChecks' buffer freed by the member; ~CIFMainFrame (0x816F60) - implicit.
}

// 0x754700
CIFCheckConfirmWnd* CIFCheckConfirmWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCheckConfirmWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCheckConfirmWnd();
}

// 0x753510
void CIFCheckConfirmWnd::DestroyObject(CIFCheckConfirmWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCheckConfirmWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x753C20)
void* CIFCheckConfirmWnd::GetClassMetadataAddress()
{
    return &g_CIFCheckConfirmWndRuntimeClass;
}

// slot 1 (0x753C40): the dword at record+0x0C (0xEEBAE0).
INT_PTR CIFCheckConfirmWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCheckConfirmWndRuntimeClass.pParent;
}

// slot 3 (0x753530)
void* CIFCheckConfirmWnd::GetSharedDispatchMetadata()
{
    return &g_CIFCheckConfirmWndMessageMap;
}

// slot 4 (0x753720)
int CIFCheckConfirmWnd::ReturnMinusOneForArgument(void* pId)
{
    const unsigned int nId = (unsigned int)(UINT_PTR)pId;
    if ( nId < CONTROL_CHECK_FIRST || nId >= CONTROL_CHECK_FIRST + m_vecChecks.size() )
        return -1;
    for ( unsigned int i = 0; i < m_vecChecks.size(); ++i )
    {
        if ( nId == CONTROL_CHECK_FIRST + i )
            return CONTROL_CHECK_FIRST;
    }
    return -1;
}

// slot 10 (0x753F10)
char CIFCheckConfirmWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// slot 43 (0x754770)
char CIFCheckConfirmWnd::CloseWindow()
{
    CIFWnd::CloseWindow();
    m_vecChecks.clear();
    g_pCGInterface->ShowCheckConfirm(0);
    return 1;
}

// 0x753C50
void CIFCheckConfirmWnd::SetCaption(LWString strCaption)
{
    SetText(strCaption.c_str());
}

// 0x754840
void CIFCheckConfirmWnd::SetOptions(const LVector<LWString>::Type* pOptions)
{
    int nOffsetY = 0;
    if ( pOptions->size() >= 2 )
    {
        // The first two options take the layout's lines.
        LWString strOption(pOptions->at(0), 0, LWString::npos);
        m_resource.FindValueByKey(CONTROL_LABEL_FIRST, true)->SetText(strOption.c_str());
        strOption.assign(pOptions->at(1), 0, LWString::npos);
        m_resource.FindValueByKey(CONTROL_LABEL_2, true)->SetText(strOption.c_str());
        m_vecChecks.push_back(static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK_FIRST, true)));
        m_vecChecks.push_back(static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK_2, true)));
    }

    if ( pOptions->size() <= 2 )
    {
        SelectFirstOption();
        return;
    }

    // Each further option gets a label and a check box one line below the previous.
    int nExtraLines = 0;
    for ( unsigned int nOption = 2; nOption < pOptions->size(); ++nOption )
    {
        RECT rcLabel = RelativeRect(this, m_resource.FindValueByKey(CONTROL_LABEL_2, true), nOffsetY + OPTION_SPACING);
        CIFWnd* pLabel = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcLabel, 0, 0));
        pLabel->SetText(pOptions->at(nOption).c_str());
        pLabel->SetLayoutValue1(0);
        pLabel->RebuildGeometry();

        RECT rcCheck = RelativeRect(this, m_resource.FindValueByKey(CONTROL_CHECK_2, true), nOffsetY + OPTION_SPACING);
        m_vecChecks.push_back(static_cast<CIFCheckBox*>(
            CGWnd::CreateWnd(this, &g_CIFCheckBoxRuntimeClass, &rcCheck, CONTROL_CHECK_FIRST + nOption, 0)));
        ++nExtraLines;
        nOffsetY += OPTION_SPACING;
    }

    // The window and its frame grow by the extra lines; the buttons move down.
    const int nExtra = OPTION_SPACING * nExtraLines;
    GrowHeight(this, nExtra);
    GrowHeight(m_resource.FindValueByKey(CONTROL_FRAME_703, true), nExtra);
    GrowHeight(m_resource.FindValueByKey(CONTROL_FRAME_702, true), nExtra);
    GrowHeight(m_resource.FindValueByKey(CONTROL_FRAME_701, true), nExtra);
    m_resource.FindValueByKey(CONTROL_BUTTON_704, true)->TranslateSubtree(0, nExtra);
    m_resource.FindValueByKey(CONTROL_BUTTON_705, true)->TranslateSubtree(0, nExtra);
    SelectFirstOption();
}

// 0x754320
void CIFCheckConfirmWnd::SelectFirstOption()
{
    if ( m_vecChecks.empty() )
        return;
    for ( unsigned int i = 0; i < m_vecChecks.size(); ++i )
        m_vecChecks[i]->SetChecked(0);
    m_vecChecks.at(0)->SetChecked(1);
}

// 0x754270
void CIFCheckConfirmWnd::OnOptionClicked()
{
    DWORD dwSenderId = GetMessageSenderId();
    for ( unsigned int i = 0; i < m_vecChecks.size(); ++i )
        m_vecChecks.at(i)->SetChecked(dwSenderId == m_vecChecks[i]->GetWindowId() ? 1 : 0);
}

// 0x7543A0
void CIFCheckConfirmWnd::SubmitSelection()
{
    unsigned int nChoice = 0;
    for ( unsigned int i = 0; i < m_vecChecks.size(); ++i )
    {
        if ( m_vecChecks[i]->IsChecked() )
        {
            nChoice = i;
            break;
        }
    }
    g_pCGInterface->GetWnd301()->SendCommandMessage(COMMAND_CHOICE, nChoice, 0);
}

// 0x753540
void CIFCheckConfirmWnd::OnConfirm()
{
    CloseWindow();
}
