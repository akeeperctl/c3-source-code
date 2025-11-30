#include "StdAfx.h"
#include "FrontEnd/FrontEndDefines.h"
#include "IFlashPlayer.h"
#include "HUD/HUDNULLFlashVariableObject.h"

#if FRONTEND_ENABLE_ALLOC_TRACKING
static FlashUtils::SFlashAllocTracker* s_frontendAllocTracker;
#endif // FRONTEND_ENABLE_ALLOC_TRACKING

namespace FrontEndDefines
{
	FlashUtils::SFlashAllocTracker* GetAllocTracker() { 
#if FRONTEND_ENABLE_ALLOC_TRACKING
		return s_frontendAllocTracker;
#else
		return NULL;
#endif
	}

	void Init()
	{
#if FRONTEND_ENABLE_ALLOC_TRACKING
		if(!s_frontendAllocTracker)
		{
			s_frontendAllocTracker = new FlashUtils::SFlashAllocTracker;
		}
#endif // FRONTEND_ENABLE_ALLOC_TRACKING
	}

	void ClearFlashLogs()
	{
#if FRONTEND_ENABLE_ALLOC_TRACKING
		SAFE_DELETE(s_frontendAllocTracker);
#endif // FRONTEND_ENABLE_ALLOC_TRACKING
	}
}