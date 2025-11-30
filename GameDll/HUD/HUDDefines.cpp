#include "StdAfx.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/IHUDAsset.h"
#include "IFlashPlayer.h"
#include "HUD/HUDNULLFlashVariableObject.h"

#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
static THUDErrors s_errorMsgs;
static FlashUtils::SFlashAllocTracker* s_hudAllocTracker;
#endif // ENABLE_HUD_EXTRA_DEBUG

/////////////////////////////////////////////////////////

namespace HUDDefines
{
	FlashUtils::SFlashAllocTracker* GetAllocTracker() { 
#if ENABLE_HUD_EXTRA_DEBUG
		return s_hudAllocTracker;
#else
		return NULL;
#endif
	}
}

/////////////////////////////////////////////////////////

void HUDDefines::SafeReleaseHUDFlashObj(void *pThis, IFlashVariableObject* &pOutFlashVarObj, const char *pFlashVarName)
{
	if(pOutFlashVarObj)
	{
#if FLASHUTILS_TRACKALLOCS
		if (s_hudAllocTracker)
		{
			s_hudAllocTracker->LogDataRelease(pThis, pOutFlashVarObj, pFlashVarName);
		}
#endif
		pOutFlashVarObj->Release();
		pOutFlashVarObj = NULL;
	}
}

void HUDDefines::RegisterHUDFlashObj(void *pThis, IHUDAsset* pHUDAsset, const char* pPath, IFlashVariableObject* &pOutFlashVarObj, const bool bUseNullObj, const char *pFlashVarName)
{
	SafeReleaseHUDFlashObj(pThis, pOutFlashVarObj, pFlashVarName);

	if( pHUDAsset && pHUDAsset!=CHUD::s_pHUDAssetNULL )  
	{
		pHUDAsset->GetVariable(pPath, pOutFlashVarObj);
		if(!pOutFlashVarObj)
		{
			HUDWarning("Could not register flashvar obj \"%s\"", pPath);
			if (bUseNullObj)
			{
				pOutFlashVarObj = FlashUtils::GetNullFlashVariableObject();
			}
			HUDDefines::CheckPath(pHUDAsset,  pPath);
		}
#if FLASHUTILS_TRACKALLOCS
		else if (s_hudAllocTracker)
		{
			s_hudAllocTracker->LogDataRegistration(pThis, pOutFlashVarObj, pPath, pFlashVarName);
		}
#endif
	}
	else
	{
		HUDWarning("Could not register flashvar obj \"%s\"", pPath);
		if (bUseNullObj)
		{
			pOutFlashVarObj = FlashUtils::GetNullFlashVariableObject();
		}
	} 
}

/////////////////////////////////////////////////////////

void HUDDefines::Init()
{
	ClearErrorLogs();
#if ENABLE_HUD_EXTRA_DEBUG
	assert(!s_hudAllocTracker);
	if(!s_hudAllocTracker)
	{
		s_hudAllocTracker = new FlashUtils::SFlashAllocTracker;
	}
#endif // ENABLE_HUD_EXTRA_DEBUG
}

void HUDDefines::ClearFlashLogs()
{
#if ENABLE_HUD_EXTRA_DEBUG
	SAFE_DELETE(s_hudAllocTracker);
#endif // ENABLE_HUD_EXTRA_DEBUG
}

void HUDDefines::ClearErrorLogs()
{
#if ENABLE_HUD_EXTRA_DEBUG
	s_errorMsgs.clear();
#endif // ENABLE_HUD_EXTRA_DEBUG
}

void HUDDefines::LogError(const char* msg)
{
#if ENABLE_HUD_EXTRA_DEBUG
	if( CHUD* pHud = g_pGame->GetHUD() )
	{
		if( CHUDCVars* pCvars = pHud->GetCVars() )
		{
			if( pCvars->hud_errors_show )
			{
				string tmp;
				tmp.Format( "[HUDERR]: %s", msg );
				s_errorMsgs.push_back( tmp );
			}

			if( pCvars->hud_errors_designer_warnings )
			{
				GameWarning( "!%s", msg );
			}
			else
			{
				GameWarning( "%s", msg );
			}
			return;
		}
	}
#endif // ENABLE_HUD_EXTRA_DEBUG
	GameWarning( msg );
}

THUDErrorsPtr HUDDefines::GetErrorMessages()
{
#if ENABLE_HUD_EXTRA_DEBUG
	return &s_errorMsgs;
#else
	return NULL;
#endif // ENABLE_HUD_EXTRA_DEBUG
}

/////////////////////////////////////////////////////////

void HUDDefines::CheckPath(IHUDAsset* pAsset, const char* szPath)
{
#if ENABLE_HUD_EXTRA_DEBUG
	assert(pAsset);
	if( pAsset == CHUD::s_pHUDAssetNULL ) 
	{
		return;
	}

	FlashUtils::CheckPath(pAsset->GetFlashPlayer(), szPath);
#endif //ENABLE_HUD_EXTRA_DEBUG
}

void HUDDefines::Tick()
{
#if ENABLE_HUD_EXTRA_DEBUG
	if( CHUD* pHud = g_pGame->GetHUD() )
	{
		if( CHUDCVars* pCvars = pHud->GetCVars() )
		{
#if FLASHUTILS_TRACKALLOCS
			if( pCvars->hud_alloc_show )
			{
				s_hudAllocTracker->Watch();
			}
#endif //~FLASHUTILS_TRACKALLOCS


			if( pCvars->hud_errors_show )
			{
				const THUDErrorsPtr pHudErrors = HUDDefines::GetErrorMessages();
				if( pHudErrors )
				{
					std::vector<string>::const_iterator msg = pHudErrors->begin();
					const std::vector<string>::const_iterator end = pHudErrors->end();
					for( ; msg!=end; ++msg)
					{
						CryWatch( msg->c_str() );
					}
				}
			}
		}
	}
#endif //~ENABLE_HUD_EXTRA_DEBUG
}
