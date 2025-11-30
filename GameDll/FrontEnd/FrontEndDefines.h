#ifndef __FRONTENDDEFINES_H__
#define __FRONTENDDEFINES_H__

//////////////////////////////////////////////////////////////////////////

#include "Utility/FlashUtils.h"

#define FRONTEND_SUBSCREEN_PATH_NO_POSTFIX "_root.Root.SubScreenCurrent"
#define FRONTEND_SUBSCREEN_PATH FRONTEND_SUBSCREEN_PATH_NO_POSTFIX "."
#define FRONTEND_SUBSCREEN_PATH_SET(a) FRONTEND_SUBSCREEN_PATH a

//////////////////////////////////////////////////////////////////////////

#if defined(XENON)
#define GAMERCARD_STRING "@menu_nav_caption_gamercard"
#elif defined(PS3)
#define GAMERCARD_STRING "@menu_nav_caption_psnprofile"
#else
#define GAMERCARD_STRING ""
#endif

//////////////////////////////////////////////////////////////////////////

#if FLASHUTILS_TRACKALLOCS && FRONTEND_ENABLE_EXTRA_DEBUG
#define FRONTEND_ENABLE_ALLOC_TRACKING 1
#else
#define FRONTEND_ENABLE_ALLOC_TRACKING 0
#endif

#define MIN_ASPECT_RATIO (16.0f / 9.0f)

//////////////////////////////////////////////////////////////////////////

// Enable/disable extra frontend debug information.
#if /*!defined(PROFILE) && */!defined(_RELEASE)
#define FRONTEND_ENABLE_EXTRA_DEBUG 1
#else
#define FRONTEND_ENABLE_EXTRA_DEBUG 0
#endif

#if FRONTEND_ENABLE_EXTRA_DEBUG
#include "IStatoscope.h"
#define FE_STATOSCOPE(...)                         \
	if(gEnv->pStatoscope)                            \
	{                                                \
		string tmp;                                    \
		tmp.Format(__VA_ARGS__);                       \
		gEnv->pStatoscope->AddUserMarker("Menu", tmp.c_str()); \
	}                                                
#else
#define FE_STATOSCOPE(...) (0)
#endif // FRONTEND_ENABLE_EXTRA_DEBUG

// FrontEnd logs
#if FRONTEND_ENABLE_EXTRA_DEBUG
#define FE_LOG( ... )                                    \
{                                                        \
	string temp;                                            \
	temp.Format(__VA_ARGS__);                               \
	CryLogAlways( "[UI] %s", temp.c_str() );                \
}
#else
#define FE_LOG(...)
#endif

// Register here for extra HUD debug messages.
#if FRONTEND_ENABLE_EXTRA_DEBUG && ( defined(USER_frankh) || defined(USER_jann) || defined(USER_tomh) || defined(USER_laurens) || defined(USER_Benjo) || defined(USER_jim) || defined(USER_benp) || defined(USER_dean))
#define FE_IS_DEV 1
#else
#define FE_IS_DEV 0
#endif



#if FE_IS_DEV
#define FE_DEV_ASSERT(cond, ...) { CRY_ASSERT_MESSAGE("[FE]" && cond, "FE: "__VA_ARGS__); }
#define FE_DEV_LOG(...) { FE_LOG(__VA_ARGS__); }
#else
#define FE_DEV_ASSERT(cond, ...) {}
#define FE_DEV_LOG(...) {}
#endif

// FrontEnd developers get warnings as asserts _and_ warnings.
#if FRONTEND_ENABLE_EXTRA_DEBUG
#define FrontendWarning( ... )                    \
	{                                               \
		FE_DEV_ASSERT( !"Warning", __VA_ARGS__ );     \
	}
#else
#define FrontendWarning( ... ) { GameWarning( __VA_ARGS__ ); }
#endif

//////////////////////////////////////////////////////////////////////////

// Utility define for unregistering a FrontEnd FlashVariableObject
//                       char*, IFlashVariableObject*
#define FE_FLASHOBJ_SAFERELEASE( flashObj )                                \
	FlashUtils::SafeReleaseFlashObj(this, flashObj, FrontEndDefines::GetAllocTracker(), #flashObj);  

// Utility for registering a FrontEnd FlashVariableObject from an IFlashPlayer*r
//                           IFlashPlayer*, char*, IFlashVariableObject*
#define FE_FLASHVAROBJ_REG(  pFlashPlayer, path, flashObj )                \
	FlashUtils::RegisterFlashObj(this, pFlashPlayer, path, flashObj, true, FrontEndDefines::GetAllocTracker(), #flashObj);                                                                      

// Utility for registering a FrontEnd FlashVariableObject from an IFlashPlayer*r
//                           IFlashPlayer*, char*, IFlashVariableObject*
#define FE_FLASHVAROBJ_REG_NO_NULL_OBJ(  pFlashPlayer, path, flashObj )    \
	FlashUtils::RegisterFlashObj(this, pFlashPlayer, path, flashObj, false, FrontEndDefines::GetAllocTracker(), #flashObj);    

//-----------------------------------------

struct IFlashVariableObject;
namespace FlashUtils 
{
	struct SFlashAllocTracker;
}

//---------------------------------------------

namespace FrontEndDefines
{
	void Init();
	void ClearFlashLogs();

	FlashUtils::SFlashAllocTracker* GetAllocTracker();
}

//---------------------------------------------

#endif // __FRONTENDDEFINES_H__
