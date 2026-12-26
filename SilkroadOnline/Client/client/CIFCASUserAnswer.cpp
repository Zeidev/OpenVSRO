#include "CIFCASUserAnswer.h"
#include "CIFStatic.h"
#include "CIFEdit.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGFontTexture.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC868 (registered at 0xD73A40): "CIFCASUserAnswer", sizeof 0x7F0, base CIFFrame.
SGWndRuntimeClass g_CIFCASUserAnswerRuntimeClass("CIFCASUserAnswer", CIFCASUserAnswer::CreateObject,
                                                 CIFCASUserAnswer::DestroyObject, &g_CIFFrameRuntimeClass,
                                                 sizeof(CIFCASUserAnswer), 0);

// 0xDCEA98: the CIFCASUserAnswer message map (data; its entry is built by the dynamic initializer).
BEGIN_MSGMAP(CIFCASUserAnswer, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFCASUserAnswer::OnClose)   // 0x7F6790
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifcasuseranswer.txt";

    const DWORD SUBJECT_EDIT_STYLE  = 0x82;
    const DWORD CONTENTS_EDIT_STYLE = 0xC2;

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    const int   HEADER_LEFT         = 10;
    const int   TITLE_TOP           = 12;
    const int   TITLE_HEIGHT        = 12;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   DRAG_AREA_HEIGHT    = 34;
    const int   TITLE_COLOR_SLOT    = 5;
    const DWORD TITLE_COLOR         = 0xFFEFDAA4;
}

// 0x7F6820
CIFCASUserAnswer::CIFCASUserAnswer()   // : CIFFrame() (0x8151E0)
{
}

// 0x7F68A0 (scalar deleting 0x7F69A0): the two strings, then ~CIFFrame (0x815210).
CIFCASUserAnswer::~CIFCASUserAnswer()
{
}

// 0x7F6930
CIFCASUserAnswer* CIFCASUserAnswer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCASUserAnswer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCASUserAnswer();
}

// 0x7F6760
void CIFCASUserAnswer::DestroyObject(CIFCASUserAnswer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCASUserAnswer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F6870)
void* CIFCASUserAnswer::GetClassMetadataAddress()
{
    return &g_CIFCASUserAnswerRuntimeClass;
}

// slot 1 (0x7F6890): the dword at record+0x0C (0xEEC874).
INT_PTR CIFCASUserAnswer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCASUserAnswerRuntimeClass.pParent;
}

// slot 3 (0x7F6780)
void* CIFCASUserAnswer::GetSharedDispatchMetadata()
{
    return &g_CIFCASUserAnswerMessageMap;
}

// slot 10 (0x7F69C0)
char CIFCASUserAnswer::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_SUBJECT, true))->AddEditStyle(SUBJECT_EDIT_STYLE);
    CIFEdit* pContents = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_CONTENTS, true));
    pContents->AddEditStyle(CONTENTS_EDIT_STYLE);
    RECT rcContents;   // {x, y, cx, cy}
    pContents->GetRect(&rcContents);
    pContents->SetWidth(rcContents.right);

    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->FontTexture().SetColorSlot(TITLE_COLOR_SLOT, TITLE_COLOR);
    m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_STT_CAS_CUSTOMER_CENTER_HELP_REPLY")->c_str());

    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    // (The original then fills a 16x16 rect at the frame's top-right corner that nothing uses.)
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);
    return 1;
}

// 0x7F6790
char CIFCASUserAnswer::OnClose()
{
    return CloseWindow();
}

// 0x7F67A0
void CIFCASUserAnswer::RefreshAnswerText()
{
    m_resource.FindValueByKey(CONTROL_SUBJECT, true)->SetText(m_strSubject.c_str());
    m_resource.FindValueByKey(CONTROL_CONTENTS, true)->SetText(m_strContents.c_str());
}
