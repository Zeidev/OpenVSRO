#include "PunishmentTemplateList.h"

#include <memory>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ServerFramework/GdiUtil.h"
#include "PunishmentUtil.h"

using namespace ServerFramework;

// The owner of a template that is being read (C++17 removed auto_ptr, VC++ 2005 has no unique_ptr).
#if _MSC_VER < 1900
typedef std::auto_ptr<UP_PUNISH_TEMPLATE> UP_TEMPLATE_PTR;
#else
typedef std::unique_ptr<UP_PUNISH_TEMPLATE> UP_TEMPLATE_PTR;
#endif

// The buffers of Load.
enum
{
    UP_TEMPLATE_LINE_SIZE   = 4096,
    UP_TEMPLATE_FIELD_SIZE  = 512,
};

// 0x10001310
UP_PUNISH_TEMPLATE::UP_PUNISH_TEMPLATE()
{
    dwCount = 0;
    dwUnit = 0;
}

// 0x10001560
UP_PUNISH_TEMPLATE::~UP_PUNISH_TEMPLATE()
{
}

// 0x100013B0
CPunishmentTemplateList::CPunishmentTemplateList()
{
    m_pBuffer = NULL;
    m_dwPos = 0;
    m_dwField = 0;
}

// 0x10001420
CPunishmentTemplateList::~CPunishmentTemplateList()
{
    if (m_pBuffer)
    {
        operator delete(m_pBuffer);
        m_pBuffer = NULL;
    }
    int nCount = (int)m_vecTemplate.size();
    for (int i = 0; i < nCount; ++i)
    {
        if (m_vecTemplate[i])
        {
            delete m_vecTemplate[i];
            m_vecTemplate[i] = NULL;
        }
    }
    m_vecTemplate.clear();
}

// 0x10001C70
BOOL CPunishmentTemplateList::ReadLine(const char* pBuffer, DWORD dwSize, char* pszLine)
{
    if (m_dwPos >= dwSize)
        return FALSE;
    DWORD start = m_dwPos;
    while (m_dwPos < dwSize && pBuffer[m_dwPos] != '\r' && pBuffer[m_dwPos] != '\n')
        ++m_dwPos;
    DWORD length = m_dwPos - start;
    if (length >= UP_TEMPLATE_LINE_SIZE)
        return FALSE;
    memcpy(pszLine, pBuffer + start, length);
    pszLine[length] = '\0';
    if (m_dwPos < dwSize && pBuffer[m_dwPos] == '\r')
        ++m_dwPos;
    if (m_dwPos < dwSize && pBuffer[m_dwPos] == '\n')
        ++m_dwPos;
    m_dwField = 0;
    return TRUE;
}

// 0x10001CE0
BOOL CPunishmentTemplateList::ReadField(const char* pszLine, DWORD dwLen, char* pszField)
{
    if (!dwLen || m_dwField > dwLen)
        return FALSE;
    int nOut = 0;
    bool quoted = false;
    while (m_dwField < dwLen)
    {
        char c = pszLine[m_dwField];
        if (!quoted && c == ',')
            break;
        ++m_dwField;
        if (c == '"')
            quoted = !quoted;
        else if (quoted || c != ' ')
        {
            if (nOut >= UP_TEMPLATE_FIELD_SIZE - 1)
                return FALSE;
            pszField[nOut++] = c;
        }
    }
    pszField[nOut] = '\0';
    ++m_dwField;
    return !quoted;
}

// 0x10001610
BOOL CPunishmentTemplateList::Load(const char* pszFileName)
{
    DWORD dwSize = 0;
    char szDir[MAX_PATH];
    char szPath[MAX_PATH];
    memset(szDir, 0, sizeof(szDir));
    memset(szPath, 0, sizeof(szPath));
    GetCurrentDirectoryA(MAX_PATH, szDir);
    sprintf_s(szPath, MAX_PATH, "%s\\%s", szDir, pszFileName);
    if (!File_ReadAll(szPath, &m_pBuffer, &dwSize))
        return FALSE;
    while (m_dwPos < dwSize)
    {
        UP_TEMPLATE_PTR pTemplate(new UP_PUNISH_TEMPLATE);
        char szLine[UP_TEMPLATE_LINE_SIZE];
        memset(szLine, 0, sizeof(szLine));
        if (!ReadLine(m_pBuffer, dwSize, szLine))
            break;

        char szField[UP_TEMPLATE_FIELD_SIZE];
        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->strName.assign(szField, strlen(szField));

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->strType.assign(szField, strlen(szField));

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->dwCount = atol(szField);

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        if (!lstrcmpiA("MM", szField))
            pTemplate->dwUnit = UP_DURATION_MINUTE;
        else if (!lstrcmpiA("HH", szField))
            pTemplate->dwUnit = UP_DURATION_HOUR;
        else if (!lstrcmpiA("DD", szField))
            pTemplate->dwUnit = UP_DURATION_DAY;
        else if (!lstrcmpiA("MO", szField))
            pTemplate->dwUnit = UP_DURATION_MONTH;
        else if (!lstrcmpiA("YY", szField))
            pTemplate->dwUnit = UP_DURATION_YEAR;

        memset(szField, 0, sizeof(szField));
        if (!ReadField(szLine, lstrlenA(szLine), szField))
            break;
        pTemplate->strGuide.assign(szField, strlen(szField));
        m_vecTemplate.push_back(pTemplate.get());
        pTemplate.release();
    }
    return TRUE;
}

// 0x10001A10: the units are Korean (code page 949): minutes, hours, days, months, years. An
// unknown unit keeps the one of the template before.
void CPunishmentTemplateList::FillComboBox(HWND hCombo)
{
    int nCount = (int)m_vecTemplate.size();
    std::string strUnit;
    for (int i = 0; i < nCount; ++i)
    {
        UP_PUNISH_TEMPLATE* pTemplate = m_vecTemplate[i];
        switch (pTemplate->dwUnit)
        {
        case UP_DURATION_MINUTE:
            strUnit.assign("\xba\xd0", 2);
            break;
        case UP_DURATION_HOUR:
            strUnit.assign("\xbd\xc3\xb0\xa3", 4);
            break;
        case UP_DURATION_DAY:
            strUnit.assign("\xc0\xcf", 2);
            break;
        case UP_DURATION_MONTH:
            strUnit.assign("\xb4\xde", 2);
            break;
        case UP_DURATION_YEAR:
            strUnit.assign("\xb3\xe2", 2);
            break;
        }
        ComboBox_AddStringFmtWithData(hCombo, (LPARAM)pTemplate, "%s ( %s, %d%s, %s )",
                                      pTemplate->strName.c_str(), pTemplate->strType.c_str(),
                                      pTemplate->dwCount, strUnit.c_str(),
                                      pTemplate->strGuide.c_str());
    }
}
