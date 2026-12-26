#include "SEFControllerRegistry.h"

#include <stdarg.h>

// 0x01119E28
SEFControllerRegistry g_EFControllerRegistry;

// 0x01119EAC (set by the EasyFx start-up 0xCA0500)
BOOL g_bEFControllerMode = FALSE;

// 0xCA0020
void __cdecl AppendEFNameList(SEFControllerRegistry::NameLists* pLists, const char* key, ...)
{
    LList<LString>::Type& names = (*pLists)[LString(key)];
    va_list args;
    va_start(args, key);
    for (const char* name = va_arg(args, const char*); name; name = va_arg(args, const char*))
        names.push_back(LString(name));
    va_end(args);
}

// 0xCA0180
void SEFControllerRegistry::Register(const char* category, const char* name, DWORD dwOrder,
                                     const SEERuntimeClass* pClass)
{
    LString strName(name);
    SType& type = m_types[strName];
    type.pClass = pClass;
    type.dwOrder = dwOrder;
    m_names.insert(std::make_pair(pClass, strName));
    AppendEFNameList(&m_categories, category, name, (const char*)NULL);
}

// 0xCA0300
void __cdecl SEFControllerRegistry::AddExclusions(const char* name, ...)
{
    LList<LString>::Type names;
    va_list args;
    va_start(args, name);
    for (const char* next = name; next; next = va_arg(args, const char*))
        names.push_back(LString(next));
    va_end(args);

    for (LList<LString>::Type::iterator itName = names.begin(); itName != names.end(); ++itName)
    {
        for (LList<LString>::Type::iterator itOther = names.begin(); itOther != names.end(); ++itOther)
        {
            if (itName != itOther)
                AppendEFNameList(&m_exclusions, itName->c_str(), itOther->c_str(), (const char*)NULL);
        }
    }
}
