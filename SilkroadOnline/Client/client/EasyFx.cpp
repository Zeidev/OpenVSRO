#include "EasyFx.h"

#include <d3dx9math.h>

#include "BSLib/PoolStl.h"
#include "EngineCommon/EngineMath.h"    // Vector4
#include "CEEBlend.h"
#include "CEEGlobalData.h"
#include "CEFCBAN.h"
#include "CEFCDiffuseGraph.h"
#include "CEFCLinkMode.h"
#include "CEFCNormalTimeLife.h"
#include "CEFCNormalTimeLoopLife.h"
#include "CEFCProgram.h"
#include "CEFCScaleGraph.h"
#include "CEFCShape.h"
#include "CEFCStaticEmit.h"
#include "CEFCViewMode.h"
#include "CEFSystem.h"
#include "CEFUpdater.h"
#include "defblend.h"
#include "diffuseblend.h"
#include "EFGlobal.h"                   // AllocateEFStagingBuffers
#include "Matrix.h"
#include "SEECCodeP0.h"
#include "SEECCodeP1.h"
#include "SEECFuncP0.h"
#include "SEECFuncP1.h"
#include "SEEConvertParameter.h"
#include "SEEParameter.h"
#include "SEERefreshParameter.h"
#include "SEESourceRecord.h"
#include "SEETypeRegistry.h"
#include "SEFControllerRegistry.h"
#include "SEFStaticEmit.h"
#include "Vector.h"

class CPrimAnimation;

typedef CEEBlend<Vector, defblend<Vector> >     EFScaleBlend;
typedef CEEBlend<unsigned long, diffuseblend>   EFDiffuseBlend;
typedef LVector<CPrimAnimation*>::Type          EFAnimationList;

IFileManager* g_pEFFileManager = NULL;   // 0x01119EA8
int  g_nForcedLodLevel = -1;         // 0x01114D54
int  g_nForcedLodDistance = -1;      // 0x01114D58
bool g_bEasyFxInitialized = false;   // 0x01114D5C

// 0x01119E1C: the commands the effect tool offers per program group ("Program" -> its groups,
// "ProgramPosition" / "ProgramDecoration" -> their commands, "ViewMode" / "RenderShape" -> the modes).
SEFControllerRegistry::NameLists g_EFProgramCommandNames;

// ---- the conversion / refresh functions of the parameter types -------------------------------------

static float DegreesToRadians(float fDegrees)
{
    return fDegrees * D3DX_PI / 180.0f;
}

// 0xC8E7B0 ("AngleVector1"): the cone (length range, angle) with the angle in radians.
static void __cdecl ConvertAngleVector(const Vector* pInput, Vector* pOutput, SEESourceRecord* /*pSource*/)
{
    pOutput->x = pInput->x;
    pOutput->y = pInput->y;
    pOutput->z = DegreesToRadians(pInput->z);
}

// 0xC8E7E0 ("BlendScaleGraphPointer"): the scale graph of the source's effect node.
static void __cdecl RefreshScaleGraphPointer(EFScaleBlend** ppGraph, SEESourceRecord* pSource)
{
    *ppGraph = static_cast<EFScaleBlend*>(pSource->m_pGlobalData->GetValue("BlendScaleGraph"));
}

// 0xC90820 ("AxisVector4"): the rotation by w degrees about the axis xyz.
static void __cdecl ConvertAxisRotation(const Vector4* pInput, Matrix* pOutput, SEESourceRecord* /*pSource*/)
{
    Vector vAxis(pInput->x, pInput->y, pInput->z);
    D3DXMatrixIdentity(pOutput);
    pOutput->SetRotationAxis(&vAxis, DegreesToRadians(pInput->w));
}

// 0xC92030 ("RotVector"): x, then y, then z (degrees). The original Y helper has
// _13 = sin and _31 = -sin, opposite to D3DXMatrixRotationY; X and Z use the D3DX signs.
static void __cdecl ConvertEulerRotation(const Vector* pInput, Matrix* pOutput, SEESourceRecord* /*pSource*/)
{
    Matrix matRotation;
    D3DXMatrixRotationX(pOutput, DegreesToRadians(pInput->x));
    Matrix44_RotationY(reinterpret_cast<Matrix44*>(&matRotation), DegreesToRadians(pInput->y));
    *pOutput *= matRotation;
    D3DXMatrixRotationZ(&matRotation, DegreesToRadians(pInput->z));
    *pOutput *= matRotation;
}

// 0xC98C20 ("FrameScale"): a scale per frame of the source, sampled from the node's scale graph
// (1, 1, 1 without one).
static void __cdecl RefreshFrameScales(LVector<Vector>::Type* pScales, SEESourceRecord* pSource)
{
    int nFirst, nLast;
    float fStep;
    int nCount = pSource->GetFrameRange(&nFirst, &fStep, &nLast);
    if (!nCount)
    {
        pScales->clear();
        return;
    }

    pScales->resize(nCount, Vector());
    for (int i = 0; i < nCount; ++i)
        (*pScales)[i] = Vector(1.0f, 1.0f, 1.0f);
    EFScaleBlend* pGraph = static_cast<EFScaleBlend*>(pSource->m_pGlobalData->GetValue("BlendScaleGraph"));
    if (pGraph)
        pGraph->SampleUniform(*pScales);
}

// 0xC98D60 ("FrameDiffuse"): a colour per frame of the source, sampled from the node's diffuse graph
// (white without one).
static void __cdecl RefreshFrameDiffuses(LVector<unsigned long>::Type* pDiffuses, SEESourceRecord* pSource)
{
    int nFirst, nLast;
    float fStep;
    int nCount = pSource->GetFrameRange(&nFirst, &fStep, &nLast);
    if (!nCount)
    {
        pDiffuses->clear();
        return;
    }

    pDiffuses->resize(nCount, 0);
    for (int i = 0; i < nCount; ++i)
        (*pDiffuses)[i] = 0xFFFFFFFF;
    EFDiffuseBlend* pGraph = static_cast<EFDiffuseBlend*>(pSource->m_pGlobalData->GetValue("BlendDiffuseGraph"));
    if (pGraph)
        pGraph->SampleUniform(*pDiffuses);
}

// The animation *pIndex of the node's "BSAnimation" list, NULL when there is none (rewrite helper of
// the two functions below).
static CPrimAnimation* FindIndexedAnimation(const float* pIndex, SEESourceRecord* pSource)
{
    EFAnimationList* pAnimations = static_cast<EFAnimationList*>(pSource->m_pGlobalData->GetValue("BSAnimation"));
    unsigned int nIndex = (unsigned int)(int)*pIndex;
    if (!pAnimations || *pIndex < 0.0f || nIndex >= pAnimations->size())
        return NULL;
    return (*pAnimations)[nIndex];
}

// 0xC98E30 ("FrameBANPosition"): a position per frame of the source from the node's animation
// *pIndex (option % 3 == 0: as the step from the previous frame); the origin without one.
static void __cdecl ConvertFrameAnimationPositions(const float* pIndex, LVector<Vector>::Type* pPositions,
                                                   SEESourceRecord* pSource)
{
    int nFirst, nLast;
    float fStep;
    int nCount = pSource->GetFrameRange(&nFirst, &fStep, &nLast);
    if (!nCount)
    {
        pPositions->clear();
        return;
    }

    pPositions->resize(nCount, Vector());
    CPrimAnimation* pAnimation = FindIndexedAnimation(pIndex, pSource);
    if (pAnimation)
    {
        SampleAnimationPositions(pAnimation, pPositions, nCount);
        if (pSource->m_byOption % 3 == 0)
        {
            for (int i = nCount - 1; i; --i)
                (*pPositions)[i] -= (*pPositions)[i - 1];
        }
        return;
    }
    for (int i = 0; i < nCount; ++i)
        (*pPositions)[i] = Vector(0.0f, 0.0f, 0.0f);
}

// 0xC9BD40 ("FrameBANRotation"): a matrix per frame of the source from the node's animation *pIndex
// (option 1: as the change from the previous frame); the identity without one.
static void __cdecl ConvertFrameAnimationRotations(const float* pIndex, LVector<Matrix>::Type* pMatrices,
                                                   SEESourceRecord* pSource)
{
    int nFirst, nLast;
    float fStep;
    int nCount = pSource->GetFrameRange(&nFirst, &fStep, &nLast);
    if (!nCount)
    {
        pMatrices->clear();
        return;
    }

    pMatrices->resize(nCount, Matrix());
    CPrimAnimation* pAnimation = FindIndexedAnimation(pIndex, pSource);
    if (pAnimation)
    {
        BuildAnimationSampleMatrices(pAnimation, pMatrices, nCount);
        if (pSource->m_byOption == 1)
        {
            for (int i = nCount - 1; i; --i)
            {
                Matrix matPrevInverse((*pMatrices)[i - 1]);
                D3DXMatrixInverse(&matPrevInverse, NULL, &matPrevInverse);
                (*pMatrices)[i] = matPrevInverse * (*pMatrices)[i];
            }
        }
        return;
    }
    for (int i = 0; i < nCount; ++i)
        D3DXMatrixIdentity(&(*pMatrices)[i]);
}

// 0xC9BFD0 ("FrameTextureSlide"): a texture rectangle (u, v, width, height) per frame of the source on
// a sheet of x columns and y rows, advancing z tiles per frame; no frames without a sheet.
static void __cdecl ConvertFrameTextureSlides(const Vector* pSheet, LVector<Vector4>::Type* pRects,
                                              SEESourceRecord* pSource)
{
    int nFirst, nLast;
    float fStep;
    int nCount = pSource->GetFrameRange(&nFirst, &fStep, &nLast);
    if (nCount)
    {
        pRects->resize(nCount, Vector4());
        int nColumns = (int)pSheet->x;
        int nRows = (int)pSheet->y;
        if (nColumns && nRows)
        {
            float fTile = 0.0f;
            for (int i = 0; i < nCount; ++i)
            {
                int nTile = (int)fTile;
                Vector4& rect = (*pRects)[i];
                rect.x = (float)(nTile % nColumns) / (float)nColumns;
                rect.y = (float)(nTile / nColumns % nRows) / (float)nRows;
                rect.z = 1.0f / (float)nColumns;
                rect.w = 1.0f / (float)nRows;
                fTile += pSheet->z;
            }
            return;
        }
    }
    pRects->clear();
}

// ---- the parameter factories (SEETypeRegistry::RegisterParameter) ----------------------------------

// 0xC90800 ("SEFStaticEmit")
static IEEParameter* __cdecl CreateStaticEmitParameter(void* /*pReserved*/)
{
    return new SEEParameter<SEFStaticEmit>;
}

// 0xC90890 ("BlendScaleGraphPointer")
static IEEParameter* __cdecl CreateScaleGraphPointerParameter(void* /*pReserved*/)
{
    return new SEERefreshParameter<EFScaleBlend*>(&RefreshScaleGraphPointer);
}

// 0xC91F30 ("float")
static IEEParameter* __cdecl CreateFloatParameter(void* /*pReserved*/)
{
    return new SEEParameter<float>;
}

// 0xC91F50 ("Vector")
static IEEParameter* __cdecl CreateVectorParameter(void* /*pReserved*/)
{
    return new SEEParameter<Vector>;
}

// 0xC920F0 ("AngleVector1")
static IEEParameter* __cdecl CreateAngleVectorParameter(void* /*pReserved*/)
{
    return new SEEConvertParameter<Vector, Vector>(&ConvertAngleVector);
}

// 0xC93090 ("Matrix")
static IEEParameter* __cdecl CreateMatrixParameter(void* /*pReserved*/)
{
    return new SEEParameter<Matrix>;
}

// 0xC930D0 ("AxisVector4")
static IEEParameter* __cdecl CreateAxisVectorParameter(void* /*pReserved*/)
{
    return new SEEConvertParameter<Vector4, Matrix>(&ConvertAxisRotation);
}

// 0xC93120 ("RotVector")
static IEEParameter* __cdecl CreateRotationVectorParameter(void* /*pReserved*/)
{
    return new SEEConvertParameter<Vector, Matrix>(&ConvertEulerRotation);
}

// 0xC9BBF0 ("FrameScale")
static IEEParameter* __cdecl CreateFrameScaleParameter(void* /*pReserved*/)
{
    return new SEERefreshParameter<LVector<Vector>::Type>(&RefreshFrameScales);
}

// 0xC9BC60 ("FrameDiffuse")
static IEEParameter* __cdecl CreateFrameDiffuseParameter(void* /*pReserved*/)
{
    return new SEERefreshParameter<LVector<unsigned long>::Type>(&RefreshFrameDiffuses);
}

// 0xC9BCD0 ("BSAnimation")
static IEEParameter* __cdecl CreateAnimationListParameter(void* /*pReserved*/)
{
    return new SEEParameter<EFAnimationList>;
}

// 0xC9BF60 ("FrameBANPosition")
static IEEParameter* __cdecl CreateFrameAnimationPositionParameter(void* /*pReserved*/)
{
    return new SEEConvertParameter<float, LVector<Vector>::Type>(&ConvertFrameAnimationPositions);
}

// 0xC9D180 ("FrameBANRotation")
static IEEParameter* __cdecl CreateFrameAnimationRotationParameter(void* /*pReserved*/)
{
    return new SEEConvertParameter<float, LVector<Matrix>::Type>(&ConvertFrameAnimationRotations);
}

// 0xC9D1F0 ("FrameTextureSlide")
static IEEParameter* __cdecl CreateFrameTextureSlideParameter(void* /*pReserved*/)
{
    return new SEEConvertParameter<Vector, LVector<Vector4>::Type>(&ConvertFrameTextureSlides);
}

// 0xC9F560 ("BlendDiffuseGraph")
static IEEParameter* __cdecl CreateDiffuseGraphParameter(void* /*pReserved*/)
{
    return new SEEParameter<EFDiffuseBlend>;
}

// 0xC9F9C0 ("BlendScaleGraph")
static IEEParameter* __cdecl CreateScaleGraphParameter(void* /*pReserved*/)
{
    return new SEEParameter<EFScaleBlend>;
}

// ---- the command factories (SEETypeRegistry::RegisterCommand) --------------------------------------
// The key commands are SEECCodeP0 / SEECCodeP1<T> with the command id <base> + the option byte of the
// source; CEFElement::ApplyKeyCommands and the view / render switches dispatch on it.

// 0xC92110 ("NeverExtinct")
static IEECommand* __cdecl CreateNeverExtinctCommand(BYTE /*byOption*/)
{
    return new SEECFuncP0<CEFUpdater>(&CEFUpdater::AgeElementsNeverExtinct);
}

// 0xC92130 ("NormalTimeExtinct")
static IEECommand* __cdecl CreateNormalTimeExtinctCommand(BYTE /*byOption*/)
{
    return new SEECFuncP0<CEFUpdater>(&CEFUpdater::AgeElementsExtinct);
}

// 0xC92150 ("NormalTimeLoop")
static IEECommand* __cdecl CreateNormalTimeLoopCommand(BYTE /*byOption*/)
{
    return new SEECFuncP0<CEFUpdater>(&CEFUpdater::AgeElementsLoop);
}

// 0xC92170 ("ProgramUpdate")
static IEECommand* __cdecl CreateProgramUpdateCommand(BYTE /*byOption*/)
{
    return new SEECFuncP0<CEFUpdater>(&CEFUpdater::RunUserProgram);
}

// 0xC92190 ("ViewNone")
static IEECommand* __cdecl CreateViewNoneCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption);
}

// 0xC921B0 ("ViewBillboard")
static IEECommand* __cdecl CreateViewBillboardCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 1);
}

// 0xC921E0 ("ViewYBillboard")
static IEECommand* __cdecl CreateViewYBillboardCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 2);
}

// 0xC92210 ("ViewVBillboard")
static IEECommand* __cdecl CreateViewVBillboardCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 3);
}

// 0xC92240 ("RenderNone")
static IEECommand* __cdecl CreateRenderNoneCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption);
}

// 0xC92260 ("RenderPlate")
static IEECommand* __cdecl CreateRenderPlateCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 1);
}

// 0xC92290 ("RenderMesh")
static IEECommand* __cdecl CreateRenderMeshCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 2);
}

// 0xC922C0 ("RenderLinkDPipe")
static IEECommand* __cdecl CreateRenderLinkDPipeCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 3);
}

// 0xC922F0 ("RenderLinkPipe")
static IEECommand* __cdecl CreateRenderLinkPipeCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 4);
}

// 0xC92320 ("RenderLinkObj")
static IEECommand* __cdecl CreateRenderLinkObjCommand(BYTE byOption)
{
    return new SEECCodeP0(byOption + 5);
}

// 0xC93170 ("StaticEmit")
static IEECommand* __cdecl CreateStaticEmitCommand(BYTE /*byOption*/)
{
    return new SEECFuncP1<CEFUpdater, SEFStaticEmit>(&CEFUpdater::StaticEmit);
}

// 0xC93190 ("SetRotationMat")
static IEECommand* __cdecl CreateSetRotationMatCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption);
}

// 0xC931B0 ("SetRVelocityMat")
static IEECommand* __cdecl CreateSetRVelocityMatCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 4);
}

// 0xC931E0 ("SetRotation")
static IEECommand* __cdecl CreateSetRotationCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 5);
}

// 0xC93210 ("SetBANRot")
static IEECommand* __cdecl CreateSetBANRotCommand(BYTE byOption)
{
    return new SEECCodeP1<LVector<Matrix>::Type>(byOption + 15);
}

// 0xC93240 ("SetRVelocity")
static IEECommand* __cdecl CreateSetRVelocityCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 9);
}

// 0xC93270 ("SetRotationAxis")
static IEECommand* __cdecl CreateSetRotationAxisCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 10);
}

// 0xC932A0 ("SetRVelocityAxis")
static IEECommand* __cdecl CreateSetRVelocityAxisCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 14);
}

// 0xC932D0 ("SetPosition")
static IEECommand* __cdecl CreateSetPositionCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 19);
}

// 0xC93300 ("SetConePos")
static IEECommand* __cdecl CreateSetConePosCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 31);
}

// 0xC93330 ("SetSpherePos")
static IEECommand* __cdecl CreateSetSpherePosCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 55);
}

// 0xC93360 ("SetBANPos")
static IEECommand* __cdecl CreateSetBANPosCommand(BYTE byOption)
{
    return new SEECCodeP1<LVector<Vector>::Type>(byOption + 43);
}

// 0xC93390 ("SetVelocity")
static IEECommand* __cdecl CreateSetVelocityCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 58);
}

// 0xC933C0 ("SetConeVel")
static IEECommand* __cdecl CreateSetConeVelCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 62);
}

// 0xC933F0 ("Force")
static IEECommand* __cdecl CreateForceCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 66);
}

// 0xC93420 ("ConeForce")
static IEECommand* __cdecl CreateConeForceCommand(BYTE byOption)
{
    return new SEECCodeP1<Vector>(byOption + 70);
}

// 0xC93450 ("Attraction")
static IEECommand* __cdecl CreateAttractionCommand(BYTE byOption)
{
    return new SEECCodeP1<float>(byOption + 74);
}

// 0xC93480 ("TextureSlide")
static IEECommand* __cdecl CreateTextureSlideCommand(BYTE byOption)
{
    return new SEECCodeP1<LVector<Vector4>::Type>(byOption + 76);
}

// 0xC934B0 ("SetGraphScale")
static IEECommand* __cdecl CreateSetGraphScaleCommand(BYTE byOption)
{
    return new SEECCodeP1<LVector<Vector>::Type>(byOption + 77);
}

// 0xC934E0 ("SetGraphRandomScale")
static IEECommand* __cdecl CreateSetGraphRandomScaleCommand(BYTE byOption)
{
    return new SEECCodeP1<EFScaleBlend*>(byOption + 78);
}

// 0xC93510 ("SetGraphDiffuse")
static IEECommand* __cdecl CreateSetGraphDiffuseCommand(BYTE byOption)
{
    return new SEECCodeP1<LVector<unsigned long>::Type>(byOption + 79);
}

// 0xC93540 ("SetShapeRot")
static IEECommand* __cdecl CreateSetShapeRotCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 80);
}

// 0xC93570 ("SetShapeRotVel")
static IEECommand* __cdecl CreateSetShapeRotVelCommand(BYTE byOption)
{
    return new SEECCodeP1<Matrix>(byOption + 81);
}

// ---- start-up / shut-down ---------------------------------------------------------------------------

// 0xCA0500: keep pFM / bControllerMode, size the renderer staging buffers, register the controller
// classes, parameter types, commands and the program command groups of the library.
static BOOL __stdcall InitializeEffectSystem(IFileManager* pFM, int bControllerMode)
{
    g_pEFFileManager = pFM;
    g_bEFControllerMode = bControllerMode;
    AllocateEFStagingBuffers();

    SEFControllerRegistry& controllers = g_EFControllerRegistry;
    controllers.Register("Basic", "NormalTimeLife", 0, &CEFCNormalTimeLife::classCEFCNormalTimeLife);
    controllers.Register("Basic", "NormalTimeLoopLife", 0, &CEFCNormalTimeLoopLife::classCEFCNormalTimeLoopLife);
    controllers.Register("Basic", "StaticEmit", 0, &CEFCStaticEmit::classCEFCStaticEmit);
    controllers.Register("Basic", "Program", 128, &CEFCProgram::classCEFCProgram);
    controllers.Register("Position", "LinkMode", 256, &CEFCLinkMode::classCEFCLinkMode);
    controllers.Register("Position", "BAN", 64, &CEFCBAN::classCEFCBAN);
    controllers.Register("Decoration", "ViewMode", 256, &CEFCViewMode::classCEFCViewMode);
    controllers.Register("Decoration", "Shape", 256, &CEFCShape::classCEFCShape);
    controllers.Register("Decoration", "ScaleGraph", 64, &CEFCScaleGraph::classCEFCScaleGraph);
    controllers.Register("Decoration", "DiffuseGraph", 64, &CEFCDiffuseGraph::classCEFCDiffuseGraph);
    controllers.AddExclusions("NormalTimeLife", "NormalTimeLoopLife", (const char*)NULL);
    controllers.AddExclusions("Plate", "LinkPipe", "LinkObj", "LinkDPipe", (const char*)NULL);
    controllers.AddExclusions("ProgramPosition", (const char*)NULL);

    SEETypeRegistry& types = g_EETypeRegistry;
    types.RegisterParameter("float", &CreateFloatParameter);
    types.RegisterParameter("Vector", &CreateVectorParameter);
    types.RegisterParameter("Matrix", &CreateMatrixParameter);
    types.RegisterParameter("SEFStaticEmit", &CreateStaticEmitParameter);
    types.RegisterParameter("AxisVector4", &CreateAxisVectorParameter);
    types.RegisterParameter("RotVector", &CreateRotationVectorParameter);
    types.RegisterParameter("AngleVector1", &CreateAngleVectorParameter);
    types.RegisterParameter("FrameScale", &CreateFrameScaleParameter);
    types.RegisterParameter("BlendScaleGraph", &CreateScaleGraphParameter);
    types.RegisterParameter("BlendScaleGraphPointer", &CreateScaleGraphPointerParameter);
    types.RegisterParameter("FrameDiffuse", &CreateFrameDiffuseParameter);
    types.RegisterParameter("BlendDiffuseGraph", &CreateDiffuseGraphParameter);
    types.RegisterParameter("FrameBANRotation", &CreateFrameAnimationRotationParameter);
    types.RegisterParameter("FrameBANPosition", &CreateFrameAnimationPositionParameter);
    types.RegisterParameter("BSAnimation", &CreateAnimationListParameter);
    types.RegisterParameter("FrameTextureSlide", &CreateFrameTextureSlideParameter);

    types.RegisterCommand("NeverExtinct", false, NULL, NULL, &CreateNeverExtinctCommand);
    types.RegisterCommand("NormalTimeExtinct", false, NULL, NULL, &CreateNormalTimeExtinctCommand);
    types.RegisterCommand("NormalTimeLoop", false, NULL, NULL, &CreateNormalTimeLoopCommand);
    types.RegisterCommand("StaticEmit", false, NULL, "SEFStaticEmit", &CreateStaticEmitCommand);
    types.RegisterCommand("ProgramUpdate", true, NULL, NULL, &CreateProgramUpdateCommand);
    types.RegisterCommand("SetRotationMat", false, NULL, "Matrix", &CreateSetRotationMatCommand);
    types.RegisterCommand("SetRVelocityMat", false, NULL, "Matrix", &CreateSetRVelocityMatCommand);
    types.RegisterCommand("SetRotation", false, NULL, "RotVector", &CreateSetRotationCommand);
    types.RegisterCommand("SetBANRot", false, NULL, "FrameBANRotation", &CreateSetBANRotCommand);
    types.RegisterCommand("SetRVelocity", false, NULL, "RotVector", &CreateSetRVelocityCommand);
    types.RegisterCommand("SetRotationAxis", false, NULL, "AxisVector4", &CreateSetRotationAxisCommand);
    types.RegisterCommand("SetRVelocityAxis", false, NULL, "AxisVector4", &CreateSetRVelocityAxisCommand);
    types.RegisterCommand("SetPosition", false, NULL, "Vector", &CreateSetPositionCommand);
    types.RegisterCommand("SetConePos", false, NULL, "AngleVector1", &CreateSetConePosCommand);
    types.RegisterCommand("SetBANPos", false, NULL, "FrameBANPosition", &CreateSetBANPosCommand);
    types.RegisterCommand("SetSpherePos", false, NULL, "Vector", &CreateSetSpherePosCommand);
    types.RegisterCommand("SetVelocity", false, NULL, "Vector", &CreateSetVelocityCommand);
    types.RegisterCommand("SetConeVel", false, NULL, "AngleVector1", &CreateSetConeVelCommand);
    types.RegisterCommand("Force", false, NULL, "Vector", &CreateForceCommand);
    types.RegisterCommand("ConeForce", false, NULL, "AngleVector1", &CreateConeForceCommand);
    types.RegisterCommand("Attraction", false, NULL, "float", &CreateAttractionCommand);
    types.RegisterCommand("TextureSlide", false, NULL, "FrameTextureSlide", &CreateTextureSlideCommand);
    types.RegisterCommand("SetGraphScale", false, NULL, "FrameScale", &CreateSetGraphScaleCommand);
    types.RegisterCommand("SetGraphRandomScale", false, NULL, "BlendScaleGraphPointer", &CreateSetGraphRandomScaleCommand);
    types.RegisterCommand("SetGraphDiffuse", false, NULL, "FrameDiffuse", &CreateSetGraphDiffuseCommand);
    types.RegisterCommand("SetShapeRot", false, NULL, "AxisVector4", &CreateSetShapeRotCommand);
    types.RegisterCommand("SetShapeRotVel", false, NULL, "AxisVector4", &CreateSetShapeRotVelCommand);
    types.RegisterCommand("ViewNone", false, NULL, NULL, &CreateViewNoneCommand);
    types.RegisterCommand("ViewBillboard", false, NULL, NULL, &CreateViewBillboardCommand);
    types.RegisterCommand("ViewYBillboard", false, NULL, NULL, &CreateViewYBillboardCommand);
    types.RegisterCommand("ViewVBillboard", false, NULL, NULL, &CreateViewVBillboardCommand);
    types.RegisterCommand("RenderNone", false, NULL, NULL, &CreateRenderNoneCommand);
    types.RegisterCommand("RenderPlate", false, NULL, NULL, &CreateRenderPlateCommand);
    types.RegisterCommand("RenderMesh", false, NULL, NULL, &CreateRenderMeshCommand);
    types.RegisterCommand("RenderLinkDPipe", false, NULL, NULL, &CreateRenderLinkDPipeCommand);
    types.RegisterCommand("RenderLinkPipe", false, NULL, NULL, &CreateRenderLinkPipeCommand);
    types.RegisterCommand("RenderLinkObj", false, NULL, NULL, &CreateRenderLinkObjCommand);

    AppendEFNameList(&g_EFProgramCommandNames, "Program", "Position", "Decoration", (const char*)NULL);
    AppendEFNameList(&g_EFProgramCommandNames, "ProgramPosition", "SetRotation", "SetBANRot", "SetRVelocity",
                     "SetPosition", "SetConePos", "SetBANPos", "SetSpherePos", "SetVelocity", "SetConeVel",
                     "Force", "ConeForce", "Attraction", (const char*)NULL);
    AppendEFNameList(&g_EFProgramCommandNames, "ProgramDecoration", "SetGraphScale", "SetGraphRandomScale",
                     "SetGraphDiffuse", "TextureSlide", "SetShapeRot", "SetShapeRotVel", (const char*)NULL);
    AppendEFNameList(&g_EFProgramCommandNames, "ViewMode", "None", "Billboard", "YBillboard", "VBillboard", (const char*)NULL);
    AppendEFNameList(&g_EFProgramCommandNames, "RenderShape", "None", "Plate", "LinkPipe", "LinkDPipe",
                     "LinkObj", "Mesh", (const char*)NULL);
    return TRUE;
}

// 0xC85030
BOOL InitializeEasyFx(IEasyFxSystem** ppSystem, IFileManager* pFM, int bControllerMode)
{
    InitializeEffectSystem(pFM, bControllerMode);
    *ppSystem = &g_EFSystem;
    g_bEasyFxInitialized = true;
    return TRUE;
}

// 0xC85060
void ShutdownEasyFx()
{
    g_EFSystem.Shutdown();
    g_bEasyFxInitialized = false;
}
