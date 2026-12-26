#include "CMessageBoxManager.h"

#include "CGWnd.h"
#include "CIFMessageBox.h"   // CIFMessageBox, g_CIFMessageBoxRuntimeClass (0x00EE95A0)
#include "CGInterface.h"     // g_pCGInterface (RaiseOverlayWindows)

// 0x6EBF50
CMessageBoxManager::CMessageBoxManager()
{
}

// 0x6EC550
CMessageBoxManager::~CMessageBoxManager()
{
    ClearMessageBoxes();
}

// 0x6EC400
bool CMessageBoxManager::HasMessageBox(int nType) const
{
    return FindMessageBox(nType) != NULL;
}

// 0x6EC4B0
CIFMessageBox* CMessageBoxManager::FindMessageBox(int nType) const
{
    for (LList<CIFMessageBox*>::Type::const_iterator it = m_listBoxes.begin(); it != m_listBoxes.end(); ++it)
    {
        if ((*it)->m_nMsgType == nType)
            return *it;
    }
    return NULL;
}

// 0x6EC5D0
CIFMessageBox* CMessageBoxManager::CreateMessageBox(CGWnd* pParent, int nType, DWORD_PTR dwParam, DWORD dwTargetId,
                                                    LWString strText)
{
    if (HasMessageBox(nType))
        return NULL;

    RECT rcParent = { 0, 0, 0, 0 };
    pParent->GetRect(&rcParent);                // {x, y, cx, cy}
    RECT rcBox;
    rcBox.left   = rcParent.right / 2 - 154;
    rcBox.top    = rcParent.bottom / 2 - 74;
    rcBox.right  = 308;
    rcBox.bottom = nType == 6 ? 160 : 148;

    size_t nOpen = m_listBoxes.size();

    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(pParent, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
    pBox->SwitchBoxType(1);
    if (!strText.empty())
        pBox->m_wstrName = strText;                 // inline setter 0x63D780
    if (nOpen)
    {
        POINT pt;
        pBox->GetPosition(&pt);
        pBox->MoveToAlias(pt.x + 20, pt.y + 20);    // slot 39
    }
    pBox->m_dwTargetId = dwTargetId;                // inline setter 0x63B6C0
    pBox->SetupMessageBox(nType, dwParam);
    m_listBoxes.push_back(pBox);
    g_pCGInterface->RaiseOverlayWindows();         // 0x79A620 on the singleton
    return pBox;
}

// 0x6EC7F0
void CMessageBoxManager::CloseMessageBox(int nType)
{
    for (LList<CIFMessageBox*>::Type::iterator it = m_listBoxes.begin(); it != m_listBoxes.end(); ++it)
    {
        if ((*it)->m_nMsgType == nType)
        {
            CGWnd::ScheduleWindowDelete(*it);
            m_listBoxes.erase(it);
            return;
        }
    }
}

// 0x6EC860
bool CMessageBoxManager::CloseMessageBoxByWnd(CIFMessageBox* pBox)
{
    if (!pBox)
        return false;
    for (LList<CIFMessageBox*>::Type::iterator it = m_listBoxes.begin(); it != m_listBoxes.end(); ++it)
    {
        if (*it == pBox)
        {
            CGWnd::ScheduleWindowDelete(pBox);
            m_listBoxes.erase(it);
            return true;
        }
    }
    return false;
}

// 0x6EC8D0
void CMessageBoxManager::CloseGameplayMessageBoxes()
{
    CloseMessageBox(8);
    CloseMessageBox(6);
    CloseMessageBox(7);
    CloseMessageBox(15);
    CloseMessageBox(29);
    CloseMessageBox(14);
}

// 0x6EC440
void CMessageBoxManager::ClearMessageBoxes()
{
    for (LList<CIFMessageBox*>::Type::iterator it = m_listBoxes.begin(); it != m_listBoxes.end(); ++it)
    {
        if (*it)
            CGWnd::ScheduleWindowDelete(*it);
    }
    m_listBoxes.clear();
}
