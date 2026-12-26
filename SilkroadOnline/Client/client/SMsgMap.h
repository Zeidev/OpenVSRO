#pragma once

#include <stddef.h>   // offsetof
#include "SMsgMapEntry.h"

// SMsgMap: a CObjChild-family message map (8 bytes), the object CObjChild slot 3
// (GetSharedDispatchMetadata) returns: the base class's map and the class's own entry table
// (e.g. CIFWnd 0xD9E6CC = {CObjChild's map 0xE08E2C, entries 0xEB6A68}).
// CObjChild::DispatchMessageToHandlers (0xB92790) searches the own entries first, then the base
// maps. Struct and member names are ours.
struct SMsgMap
{
    const SMsgMap*      pBaseMap;   // +0x00 NULL for the root map
    const SMsgMapEntry* pEntries;   // +0x04 ends with an entry whose nSig is 0
};

C_ASSERT(sizeof(SMsgMap) == 8);
C_ASSERT(offsetof(SMsgMap, pEntries) == 4);

// ---------------------------------------------------------------------------------------------------
// Defining a class's message map (in the class's .cpp):
//
//   BEGIN_MSGMAP(CIFAutoPotion, CIFMainFrame)
//       MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFAutoPotion::OnTogglePotion)   // 0x741460
//       MSGMAP_NULL_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V)
//   END_MSGMAP()
//
// defines g_CIFAutoPotionMessageMap = {&g_CIFMainFrameMessageMap, g_CIFAutoPotionMessageEntries}; the
// class's GetSharedDispatchMetadata returns &g_CIFAutoPotionMessageMap. A base class's header declares
// its map (`extern SMsgMap g_CIFMainFrameMessageMap;`). The map itself is a constant initializer; the
// entries hold member-function pointers and are filled by the CRT dynamic initializer, as in the
// original. An entry is {notify code, command, first id, last id, signature, handler}; the dispatched
// message selects it (see CObjChild::DispatchMessageToHandlers) and InvokeMessageHandler calls the
// handler with the argument list of the signature. MSGMAP_ENTRY checks at compile time that the
// handler takes as many arguments as the signature passes and returns a value when the signature
// uses the result. Macro names are ours.
// ---------------------------------------------------------------------------------------------------

// Number of handler arguments InvokeMessageHandler pushes for a signature (-1: unknown signature).
#define MSGSIG_ARG_COUNT(sig) \
    ( ((sig) == MSGSIG_V || (sig) == MSGSIG_I) ? 0 \
    : ((sig) == MSGSIG_I_ID || (sig) == MSGSIG_V_ID || (sig) == MSGSIG_V_MSG_RESULT \
       || (sig) == MSGSIG_V_MSG || (sig) == MSGSIG_I_MSG) ? 1 \
    : ((sig) == MSGSIG_V_WPARAM_LPARAM || (sig) == MSGSIG_V_MESSAGE_HWND || (sig) == MSGSIG_I_MESSAGE_HWND \
       || (sig) == MSGSIG_V_MSG_ID_RESULT) ? 2 \
    : ((sig) == MSGSIG_I_WPARAM_LOWORD_LPARAM || (sig) == MSGSIG_V_WPARAM_POINT \
       || (sig) == MSGSIG_V_ID_MESSAGE_HWND || (sig) == MSGSIG_I_ID_MESSAGE_HWND) ? 3 \
    : -1 )

// 1 when InvokeMessageHandler returns the handler's result for the signature.
#define MSGSIG_USES_RESULT(sig) \
    ( (sig) == MSGSIG_I_ID || (sig) == MSGSIG_I_WPARAM_LOWORD_LPARAM || (sig) == MSGSIG_I \
      || (sig) == MSGSIG_I_MESSAGE_HWND || (sig) == MSGSIG_I_ID_MESSAGE_HWND || (sig) == MSGSIG_I_MSG )

// Result-type probe (only used inside sizeof, never defined): 1 for void, 2 for any other type.
char (&MsgMapResultKind(void* pVoidResult))[1];
template <class TResult>
char (&MsgMapResultKind(TResult* pResult))[2];

#define MSGMAP_CHECK_HANDLER(nSig, nArgs, TResult) \
    typedef char HandlerArgumentCountMatchesSignature[MSGSIG_ARG_COUNT(nSig) == (nArgs) ? 1 : -1]; \
    typedef char HandlerReturnsTheSignatureResult \
        [!MSGSIG_USES_RESULT(nSig) || sizeof(MsgMapResultKind((TResult*)0)) == 2 ? 1 : -1]

// The SMsgMapHandler image of any member-function pointer: the code address is the pointer's first
// member in every MSVC representation, the this adjustment (an int) its second one (multiple /
// virtual / unknown inheritance; the single-inheritance form has none).
template <class TMemberFn>
inline SMsgMapHandler MsgMapHandlerFromPointer(TMemberFn pfnMember)
{
    union
    {
        TMemberFn   pfn;
        struct
        {
            void*   pfnCode;
            int     anAdjust[4];
        } parts;
    } image;
    image.parts.pfnCode = NULL;
    image.parts.anAdjust[0] = image.parts.anAdjust[1] = 0;
    image.parts.anAdjust[2] = image.parts.anAdjust[3] = 0;
    image.pfn = pfnMember;

    SMsgMapHandler handler;
    handler.pfn = image.parts.pfnCode;
    handler.nThisAdjust = sizeof(TMemberFn) > sizeof(void*) ? image.parts.anAdjust[0] : 0;
    handler.nVbPtrOffset = 0;
    handler.nVbIndex = 0;
    return handler;
}

template <int nSig, class TClass, class TResult>
inline SMsgMapHandler MsgMapHandler(TResult (TClass::*pfnMember)())
{
    MSGMAP_CHECK_HANDLER(nSig, 0, TResult);
    return MsgMapHandlerFromPointer(pfnMember);
}

template <int nSig, class TClass, class TResult, class TArg1>
inline SMsgMapHandler MsgMapHandler(TResult (TClass::*pfnMember)(TArg1))
{
    MSGMAP_CHECK_HANDLER(nSig, 1, TResult);
    return MsgMapHandlerFromPointer(pfnMember);
}

template <int nSig, class TClass, class TResult, class TArg1, class TArg2>
inline SMsgMapHandler MsgMapHandler(TResult (TClass::*pfnMember)(TArg1, TArg2))
{
    MSGMAP_CHECK_HANDLER(nSig, 2, TResult);
    return MsgMapHandlerFromPointer(pfnMember);
}

template <int nSig, class TClass, class TResult, class TArg1, class TArg2, class TArg3>
inline SMsgMapHandler MsgMapHandler(TResult (TClass::*pfnMember)(TArg1, TArg2, TArg3))
{
    MSGMAP_CHECK_HANDLER(nSig, 3, TResult);
    return MsgMapHandlerFromPointer(pfnMember);
}

// The null member pointer {NULL, 0, 0, -1}: the entry consumes its message without a call.
inline SMsgMapHandler MsgMapNullHandler()
{
    SMsgMapHandler handler = { NULL, 0, 0, -1 };
    return handler;
}

#define BEGIN_MSGMAP(theClass, baseClass) \
    extern SMsgMapEntry g_##theClass##MessageEntries[]; \
    SMsgMap g_##theClass##MessageMap = { &g_##baseClass##MessageMap, g_##theClass##MessageEntries }; \
    SMsgMapEntry g_##theClass##MessageEntries[] = {

// The root map (CObjChild's): no base map.
#define BEGIN_ROOT_MSGMAP(theClass) \
    extern SMsgMapEntry g_##theClass##MessageEntries[]; \
    SMsgMap g_##theClass##MessageMap = { NULL, g_##theClass##MessageEntries }; \
    SMsgMapEntry g_##theClass##MessageEntries[] = {

#define MSGMAP_ENTRY(code, command, firstId, lastId, sig, memberFn) \
        { (code), (command), (firstId), (lastId), (sig), 0, MsgMapHandler<(sig)>(&memberFn) },

// An entry whose handler is the null member pointer (it consumes the message, nothing is called).
#define MSGMAP_NULL_ENTRY(code, command, firstId, lastId, sig) \
        { (code), (command), (firstId), (lastId), (sig), 0, MsgMapNullHandler() },

#define END_MSGMAP() \
        { 0, 0, 0, 0, 0, 0, MsgMapNullHandler() } \
    };
