#ifndef __HUDDEFINES_H__
#define __HUDDEFINES_H__

#include "Utility/FlashUtils.h"

// Enable/disable extra HUD debug.
#if /*!defined(PROFILE) && */!defined(_RELEASE)
#define ENABLE_HUD_EXTRA_DEBUG 1
#else
#define ENABLE_HUD_EXTRA_DEBUG 0
#endif

#if ENABLE_HUD_EXTRA_DEBUG 
#include "IStatoscope.h"
#define HUD_STATOSCOPE(...)                        \
	if(gEnv->pStatoscope)                            \
	{                                                \
		string tmp;                                    \
		tmp.Format(__VA_ARGS__);                       \
		gEnv->pStatoscope->AddUserMarker("HUD", tmp.c_str()); \
	}                                                
#else
#define HUD_STATOSCOPE(...) (0)
#endif // ENABLE_HUD_EXTRA_DEBUG 

#define ENABLE_HUD_PIX_PROFILING 0

// Enable Pix Profiling on XBox
// "USE_PIX" must be forced defined in pix.h for 
// also "XAPILIB.lib" must be exlcuded from libs
// this to work, which it won't be by default on 
// profile 360 builds.
#if ENABLE_HUD_PIX_PROFILING
#define HUD_PIXBEGIN(col, name) { \
	CryProfile::PushProfilingMarker(name); \
	gEnv->pRenderer->PushProfileMarker(name); \
}
#define HUD_PIXEND(name) \
{ \
	CryProfile::PopProfilingMarker();  \
	gEnv->pRenderer->PopProfileMarker(name); \
}
#define HUD_PIXMARKER(...) { CryProfile::SetProfilingEvent( __VA_ARGS__ ); }
#else
#define HUD_PIXBEGIN(col, name) {}
#define HUD_PIXEND(name) {}
#define HUD_PIXMARKER(...) {}
#endif // ENABLE_HUD_PIX_PROFILING

// Nightly HUD TRC tests.
#if !defined(_RELEASE)
#define ENABLE_HUD_TESTS 1
#else
#define ENABLE_HUD_TESTS 0
#endif

// Register here for extra HUD debug messages.
#if (ENABLE_HUD_EXTRA_DEBUG || ENABLE_HUD_TESTS) && ( defined(USER_frankh) || defined(USER_jann) || defined(USER_tomh) || defined(USER_laurens) || defined(USER_Benjo) || defined(USER_jim) || defined(USER_benp) || defined(USER_dean) || defined(USER_sergi))
#define IS_HUD_DEV 1
#else
#define IS_HUD_DEV 0
#endif

#if !defined(_RELEASE)
#define HUD_DEV_ASSERT(cond, ...) { CRY_ASSERT_TRACE("[HUD]" && cond, ("HUD: %s", string().Format(__VA_ARGS__).c_str() )); }
#else
#define HUD_DEV_ASSERT(cond, ...) 
#endif

// HUD Developer get warnings as asserts and warnings.
#if ENABLE_HUD_EXTRA_DEBUG
#define HUDWarning(...)                             \
	{                                                 \
		HUD_DEV_ASSERT(!"Warning", __VA_ARGS__);        \
		string tmp;                                     \
		tmp.Format(__VA_ARGS__);                        \
		HUDDefines::LogError(tmp.c_str());              \
	}
#else
#define HUDWarning(...) { GameWarning(__VA_ARGS__); }
#endif

//////////////////////////////////////////////////////////////////////////

// Utility define for unregistering a HUD FlashVariableObject
//                        IFlashVariableObject*
#define HUD_FLASHOBJ_SAFERELEASE( flashObj )                                      \
	HUDDefines::SafeReleaseHUDFlashObj(this, flashObj, #flashObj); 

// Utility for registering a HUD FlashVariableObject
//                          IHUDAsset*, char*, IFlashVariableObject*
#define HUD_FLASHVAROBJ_REG(  pHudAsset,  path, flashObj )                 \
	HUDDefines::RegisterHUDFlashObj(this, pHudAsset, path, flashObj, true, #flashObj);   

// Utility for registering a HUD FlashVariableObject from an IFlashPlayer*r
//                           IFlashPlayer*, char*, IFlashVariableObject*
#define HUD_FLASHPLAYER_FLASHVAROBJ_REG(  pFlashPlayer, path, flashObj )   \
	FlashUtils::RegisterFlashObj(this, pFlashPlayer, path, flashObj, true, HUDDefines::GetAllocTracker(), #flashObj);                                                          

//-----------------------------------------

#define OBJECTIVES_MIN_PIXEL_FROM_EDGE 60.0f

#define MAX_STEREO_PARALAX 0.0125f

//-----------------------------------------

struct IFlashVariableObject;
struct IHUDAsset;
namespace FlashUtils 
{
	struct SFlashAllocTracker;
}

typedef std::vector<string> THUDErrors;
typedef THUDErrors* THUDErrorsPtr;
//---------------------------------------------

namespace HUDDefines {

	void Init();
	void ClearFlashLogs();
	void ClearErrorLogs();

	void SafeReleaseHUDFlashObj(void *pThis, IFlashVariableObject* &pOutFlashVarObj, const char *pFlashVarName);
	void RegisterHUDFlashObj(void *pThis, IHUDAsset* pHUDAsset, const char* pPath, IFlashVariableObject* &pOutFlashVarObj, const bool bUseNullObj, const char *pFlashVarName);

	SC_API void LogError(const char* msg);
	SC_API void CheckPath(IHUDAsset* pAsset, const char* msg);
	void Tick();

	THUDErrorsPtr GetErrorMessages();

	FlashUtils::SFlashAllocTracker* GetAllocTracker();
};

//---------------------------------------------

#if ENABLE_HUD_EXTRA_DEBUG
#define HUD_CRYDEBUGWATCH( HUDCVAR, HUDPREFIX, ... )         \
{                                                            \
	if( g_pGame->GetHUD()->GetCVars()->HUDCVAR )               \
	{                                                          \
		string tmp;                                              \
		tmp.Format(__VA_ARGS__);                                 \
		CryWatch( "%s: %s", HUDPREFIX, tmp.c_str() );            \
	}                                                          \
}
#define HUD_CRYDEBUGWATCH_EQU( LEVEL, HUDCVAR, HUDPREFIX, ... )         \
{                                                            \
	if( g_pGame->GetHUD()->GetCVars()->HUDCVAR == LEVEL  )     \
	{                                                          \
		string tmp;                                              \
		tmp.Format(__VA_ARGS__);                                 \
		CryWatch( "%s: %s", HUDPREFIX, tmp.c_str() );            \
	}                                                          \
}
#define HUD_DEBUGSPHERE( pos ) { gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere( pos, 0.03f, ColorF(1.0f,0.8f,0.0f), true ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define HUD_CRYDEBUGWATCH( HUDCVAR, HUDPREFIX, ... ) {}
#define HUD_DEBUGSPHERE( pos ) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

#endif // __HUDDEFINES_H__
