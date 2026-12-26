#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"

struct SEERuntimeClass;

// SEFControllerRegistry (no RTTI; global object 0x01119E28, filled by the EasyFx start-up 0xCA0500
// through 0xCA0180 / 0xCA0300). The controller classes the effect tool can put on a stored effect
// node: by registry name ("NormalTimeLife", "Program", "LinkMode", ...) their runtime class and sort
// order, by runtime class their registry name, the names per category ("Basic", "Position",
// "Decoration") and per name the controllers that exclude each other.
struct SEFControllerRegistry
{
    // A registered controller class (the value of m_types).
    struct SType
    {
        const SEERuntimeClass*  pClass;     // +00
        DWORD                   dwOrder;    // +04 becomes CEFController::m_sortKey
    };

    // A list of names per name (m_categories, m_exclusions, the program command groups of the EasyFx
    // start-up).
    typedef LMap<LString, LList<LString>::Type>::Type NameLists;

    // 0xCA0D30 / 0xCA0E10: the (compiler-generated) constructor and destructor of the four maps.

    // 0xCA0180: the controller class pClass under name with the sort order dwOrder, listed under
    // category.
    void Register(const char* category, const char* name, DWORD dwOrder, const SEERuntimeClass* pClass);

    // 0xCA0300 (cdecl, the names end with NULL): every named controller excludes every other one.
    void __cdecl AddExclusions(const char* name, ...);

    LMap<LString, SType>::Type                      m_types;        // +00
    LMap<const SEERuntimeClass*, LString>::Type     m_names;        // +0C
    NameLists                                       m_categories;   // +18
    NameLists                                       m_exclusions;   // +24
};

// 0xCA0020: the names (ending with NULL) appended to the list of key in *pLists.
// The list ends with (const char*)NULL: a plain NULL is a 32-bit 0 and only half an argument on x64.
void __cdecl AppendEFNameList(SEFControllerRegistry::NameLists* pLists, const char* key, ...);

C_ASSERT(sizeof(SEFControllerRegistry::SType) == 8);
C_ASSERT(offsetof(SEFControllerRegistry, m_names)      == 0x0C);
C_ASSERT(offsetof(SEFControllerRegistry, m_exclusions) == 0x24);
C_ASSERT(sizeof(SEFControllerRegistry) == 0x30);

// 0x01119E28
extern SEFControllerRegistry g_EFControllerRegistry;

// 0x01119EAC: non-zero in the effect tool (controller mode): stored objects load and keep their
// controllers. The game passes 0 to the EasyFx start-up, so the controller blocks are skipped.
extern BOOL g_bEFControllerMode;
