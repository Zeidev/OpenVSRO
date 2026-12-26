#include "CIFApprenticeShipJudge.h"
#include "CIFRadioButton.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC9A8 (registered at 0xD73D70): "CIFApprenticeShipJudge", sizeof 0x7D4, base CIFMainFrame.
SGWndRuntimeClass g_CIFApprenticeShipJudgeRuntimeClass("CIFApprenticeShipJudge",
                                                       CIFApprenticeShipJudge::CreateObject,
                                                       CIFApprenticeShipJudge::DestroyObject,
                                                       &g_CIFMainFrameRuntimeClass,
                                                       sizeof(CIFApprenticeShipJudge), 0);

// 0xDD0B30: the CIFApprenticeShipJudge message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFApprenticeShipJudge, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFApprenticeShipJudge::OnClickOk)            // 0x8085C0
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CIFApprenticeShipJudge::OnClickCancel)        // 0x8085F0
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFApprenticeShipJudge::OnAppraisalChanged)   // 0x808620
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifapprenticeshipjudge.txt";
    const BYTE  DEFAULT_APPRAISAL      = 3;     // "satisfied"
    const int   DEFAULT_BUTTON         = 1;     // the "satisfied" radio button
    const int   BUTTON_SPACING         = 70;
    const int   LABEL_OFFSET           = 20;
    const int   LABEL_LAYOUT           = 0;
    const int   LABEL_WIDTH            = 80;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x808550
CIFApprenticeShipJudge::CIFApprenticeShipJudge()   // : CIFMainFrame() (0x816F20)
{
    m_byAppraisal = DEFAULT_APPRAISAL;
}

// 0x808590 (scalar deleting 0x808720)
CIFApprenticeShipJudge::~CIFApprenticeShipJudge()
{
}

// 0x8086B0
CIFApprenticeShipJudge* CIFApprenticeShipJudge::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFApprenticeShipJudge));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFApprenticeShipJudge();
}

// 0x808520
void CIFApprenticeShipJudge::DestroyObject(CIFApprenticeShipJudge* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFApprenticeShipJudge();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x808580)
void* CIFApprenticeShipJudge::GetClassMetadataAddress()
{
    return &g_CIFApprenticeShipJudgeRuntimeClass;
}

// slot 1 (0x8086A0): the dword at record+0x0C (0xEEC9B4).
INT_PTR CIFApprenticeShipJudge::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFApprenticeShipJudgeRuntimeClass.pParent;
}

// slot 3 (0x808540)
void* CIFApprenticeShipJudge::GetSharedDispatchMetadata()
{
    return &g_CIFApprenticeShipJudgeMessageMap;
}

// slot 10 (0x808740)
char CIFApprenticeShipJudge::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // Five appraisals in a row, no title; the labels from "very satisfied" down to "very despaired".
    CIFRadioButton* pAppraisal = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_APPRAISAL, true));
    pAppraisal->ShowTitle(0);
    pAppraisal->SetOrigin(0, 0);
    pAppraisal->SetUnitSpacing(BUTTON_SPACING);
    pAppraisal->SetLabelOffset(LABEL_OFFSET);
    pAppraisal->SetLabelLayout(LABEL_LAYOUT);
    pAppraisal->SetLabelWidth(LABEL_WIDTH);
    pAppraisal->CreateButtons(APPRAISAL_COUNT, 1);
    pAppraisal->SetButtonTexts(Text(L"UIIT_STT_TC_APPRAISAL_VERY_SATISFACTION"),
                               Text(L"UIIT_STT_TC_APPRAISAL_SATISFACTION"),
                               Text(L"UIIT_STT_TC_APPRAISAL_NORMAL"),
                               Text(L"UIIT_STT_TC_APPRAISAL_DESPAIR"),
                               Text(L"UIIT_STT_TC_APPRAISAL_VERY_DESPAIR"));
    pAppraisal->SelectButton(DEFAULT_BUTTON);
    return 1;
}

// slot 43 (0x808600)
char CIFApprenticeShipJudge::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ShowApprenticeshipJudge(0);
    return 0;
}

// 0x8085C0 (control 30)
char CIFApprenticeShipJudge::OnClickOk()
{
    g_InterfaceNetSender.SendTrainingCampGraduate(m_byAppraisal);
    return CloseWindow();
}

// 0x8085F0 (control 31)
char CIFApprenticeShipJudge::OnClickCancel()
{
    return CloseWindow();
}

// 0x808620 (control 20)
void CIFApprenticeShipJudge::OnAppraisalChanged()
{
    if ( CGWnd::GetMessageSenderControlId() != CONTROL_APPRAISAL )
        return;
    CIFRadioButton* pAppraisal = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_APPRAISAL, true));
    const int nIndex = pAppraisal->GetSelectedIndex();
    if ( nIndex >= 0 && nIndex < APPRAISAL_COUNT )
        m_byAppraisal = (BYTE)(APPRAISAL_COUNT - 1 - nIndex);
}
