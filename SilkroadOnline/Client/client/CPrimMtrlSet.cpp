#include "CPrimMtrlSet.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "CPrimMtrl.h"    // the child materials
#include <string.h>   // memcpy
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive slot 10)

// The archive reader is the ported CJArchiveFm, opened through the real IFileManager::OpenArchive.

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBF82C0
CPrimMtrlSet::CPrimMtrlSet()
{
    // CPrim::CPrim already ran (base ctor). Select the "JMXVBMT" format so CheckFileSignature binds the
    // .bmt magic/version instead of the base's 0xFFFF "no format" default.
    m_formatType = 0;
}

// 0xBF82E0 (scalar-deleting thunk 0xBF8500, compiler re-emitted)
CPrimMtrlSet::~CPrimMtrlSet()
{
    // Release every child material, then CPrim::~CPrim frees m_elements/m_name. The original reinstalls
    // the CPrimMtrlSet vftable at entry (compiler-emitted base-dtor sequence) and calls ClearElements.
    ClearElements();
}

// ------------------------------------------------------------------------------------------------
// Load (vtable slot 1)
// ------------------------------------------------------------------------------------------------

// 0xBF9950
int CPrimMtrlSet::OnQueryName(void* pNamePath, INT_PTR nContext)
{
    // Base stores pNamePath into m_name (CPrim::OnQueryName = m_name.assign(pNamePath)).
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    int loaded = 0;

    // Real CJArchiveFm (inline ctor: no file manager, no handle, read position 0, end at the buffer end).
    CJArchiveFm ar;

    IFileManager* fm = g_GlobalObj.GetFileManager(0);
    const char* path = ((LString*)pNamePath)->c_str();

    if (fm->OpenArchive(&ar, path, 0x80000000 /*GENERIC_READ*/, 0) && CheckFileSignature(&ar))
    {
        int count = 0;
        ar.ReadValue(count);                                         // one 4-byte material count
        m_elements.resize(count, 0);                                 // reserve one slot per material

        if (count <= 0)
        {
            loaded = 1;
        }
        else
        {
            for (int i = 0; i < count; ++i)
            {
                CPrimMtrl* mat = reinterpret_cast<CPrimMtrl*>(CPrim::CreatePrimByFormat(0, 0));  // new CPrimMtrl (format 0)
                if (!mat->Load(&ar, this))                                   // slot 1
                {
                    CPrim::ReleaseElement((INT_PTR)mat);
                    break;
                }
                m_elements[i] = (INT_PTR)mat;
                if (i + 1 >= count)
                {
                    loaded = 1;
                    break;
                }
            }
        }
    }

    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return loaded;
}

// ------------------------------------------------------------------------------------------------
// Queries
// ------------------------------------------------------------------------------------------------

// 0xBF8D60
int CPrimMtrlSet::FindMaterialIndex(const char* pszName)
{
    // Linear scan; each child material exposes its name string through its vtable slot 2. The original's
    // checked-iterator (secure SCL) asserts are debug-only and dropped.
    int index = 0;
    for (LVector<INT_PTR>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it, ++index)
    {
        CPrimMtrl* mat = reinterpret_cast<CPrimMtrl*>(*it);
        const LString* matName = mat->GetName();                    // slot 2
        if (!_stricmp(matName->c_str(), pszName))
            return index;
    }
    return -1;
}

// ------------------------------------------------------------------------------------------------
// Save (0xBF8AD0) - dead in retail (no callers), retained for completeness.
// ------------------------------------------------------------------------------------------------

// 0xBF8AD0
int CPrimMtrlSet::Save()
{
    CJArchiveFm ar;

    IFileManager* fm = g_GlobalObj.GetFileManager(0);
    const char* path = m_name.c_str();

    int result;
    if (fm->OpenArchive(&ar, path, 0x40000000 /*GENERIC_WRITE*/, 0))
    {
        char header[12];
        memcpy(header, "JMXVBMT 0102", sizeof(header));
        ar.Write(header, sizeof(header));

        int count = (int)m_elements.size();
        ar.WriteRaw(&count, sizeof(count));

        for (LVector<INT_PTR>::Type::iterator it = m_elements.begin(); it != m_elements.end(); ++it)
            ar << reinterpret_cast<const CPrimMtrl*>(*it)->m_data;   // 0xBF8970: each material's record

        result = 1;
    }
    else
    {
        // Dev builds pop BSAssertDialog("Material File[%s] Open Failed."); suppressed in retail.
        result = 0;
    }

    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return result;
}
