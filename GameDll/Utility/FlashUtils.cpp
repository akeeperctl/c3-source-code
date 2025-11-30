#include "StdAfx.h"
#include "Utility/FlashUtils.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDNULLFlashVariableObject.h"

#include "IFlashPlayer.h"

#if FLASHUTILS_TRACKALLOCS
#include "Utility/CryWatch.h"
#include "HUD/HUDObjectManager.h"
#endif // FLASHUTILS_TRACKALLOCS


/////////////////////////////////////////////////////////

namespace FlashUtils
{
	static CNULLFlashVariableObject g_flashUtilsNullFlashVariableObject;

	IFlashVariableObject* GetNullFlashVariableObject() { return &g_flashUtilsNullFlashVariableObject; }
}

/////////////////////////////////////////////////////////

/*explicit*/ FlashUtils::CScopedFlashVariableObjectRef::CScopedFlashVariableObjectRef(IFlashPlayer* pFlashPlayer, const char* path )
: m_pFlashObject(NULL)
{
	if( pFlashPlayer )
	{
		pFlashPlayer->GetVariable( path, m_pFlashObject );
		if( !m_pFlashObject )
		{
			GameWarning( "Could not register flashvar obj \"%s\"", path );
			m_pFlashObject = &g_flashUtilsNullFlashVariableObject;
			FlashUtils::CheckPath(pFlashPlayer,  path);
		}
	}
	else
	{
		GameWarning( "Could not register flashvar obj \"%s\"", path );
		m_pFlashObject = &g_flashUtilsNullFlashVariableObject;
	}
}

FlashUtils::CScopedFlashVariableObjectRef::~CScopedFlashVariableObjectRef()
{
	SAFE_RELEASE( m_pFlashObject );
}


/////////////////////////////////////////////////////////

void FlashUtils::SafeReleaseFlashObj(void *pThis, IFlashVariableObject* &pOutFlashVarObj, SFlashAllocTracker *pAllocTracker, const char *pFlashVarName)
{
	if(pOutFlashVarObj)
	{
#if FLASHUTILS_TRACKALLOCS
		if (pAllocTracker)
		{
			pAllocTracker->LogDataRelease(pThis, pOutFlashVarObj, pFlashVarName);
		}
#endif
		pOutFlashVarObj->Release();
		pOutFlashVarObj = NULL;
	}
}

void FlashUtils::RegisterFlashObj(void *pThis, IFlashPlayer *pFlashPlayer, const char* pPath, IFlashVariableObject* &pOutFlashVarObj, const bool bUseNullObj, SFlashAllocTracker *pAllocTracker, const char *pFlashVarName)
{
	SafeReleaseFlashObj(pThis, pOutFlashVarObj, pAllocTracker, pFlashVarName);

	if(pFlashPlayer)
	{
		pFlashPlayer->GetVariable(pPath, pOutFlashVarObj);
		if(!pOutFlashVarObj)
		{
			GameWarning("Could not register flashvar obj \"%s\"", pPath);
			if (bUseNullObj)
			{
				pOutFlashVarObj = FlashUtils::GetNullFlashVariableObject();
			}
			FlashUtils::CheckPath(pFlashPlayer,  pPath);
		}
#if FLASHUTILS_TRACKALLOCS
		else if (pAllocTracker)
		{
			pAllocTracker->LogDataRegistration(pThis, pOutFlashVarObj, pPath, pFlashVarName);
		}
#endif
	}
	else
	{
		GameWarning("Could not register flashvar obj \"%s\"", pPath);
		if (bUseNullObj)
		{
			pOutFlashVarObj = FlashUtils::GetNullFlashVariableObject();
		}
	} 
}

/////////////////////////////////////////////////////////

#if FLASHUTILS_TRACKALLOCS
/*static*/ void FlashUtils::SFlashAllocTracker::LogDataRegistration(void* pObject, IFlashVariableObject* pFlashObject, const char* path, const char* variableName)
{
	THUDFlashInfo info;
	info.pFlashObject = pFlashObject;
	info.path = path;
	info.varname = variableName;

	if(CHUD* pHud = g_pGame->GetHUD())
	{
		if(CHUDCVars* pHudCvars = pHud->GetCVars())
		{
			if(pHudCvars->hud_om_debug)
			{
				const char* name = g_pGame->GetHUD()->GetObjectManager()->FindObjectName((IHUDObject*)pObject);
				CryLogAlways("Logging Registration by %s(%p) for variable '%s' at path '%s'", name, pObject, variableName, path);
			}
		}
	}

	TRegInfos::iterator existing = s_reginfos.find(pObject);
	if( existing == s_reginfos.end() )
	{
		const size_t startSize = s_reginfos.size();
		TFlashInfos infoVec;
		infoVec.push_back( info );
		s_reginfos[pObject] = infoVec;
		const size_t endSize = s_reginfos.size();
		assert( endSize == (startSize+1) );
	}
	else
	{
		TFlashInfos& existingInfo = existing->second;
		const size_t startSize = existingInfo.size();
		existingInfo.push_back(info);
		const size_t endSize = existingInfo.size();
		assert( endSize == (startSize+1) );
	}
}

/////////////////////////////////////////////////////////

/*static*/ void FlashUtils::SFlashAllocTracker::LogDataRelease(void* pObject, IFlashVariableObject* pFlashObject, const char* variableName)
{
	if(CHUD* pHud = g_pGame->GetHUD())
	{
		if(CHUDCVars* pHudCvars = pHud->GetCVars())
		{
			if(pHudCvars->hud_om_debug)
			{
				const char* name = g_pGame->GetHUD()->GetObjectManager()->FindObjectName((IHUDObject*)pObject);
				CryLogAlways("Logging Release by %s(%p) for variable '%s'", name, pObject, variableName);
			}
		}
	}

	bool releaseHappened = false;

	TRegInfos::iterator pObjectIt = s_reginfos.find(pObject);
	if( pObjectIt != s_reginfos.end() )
	{
		TFlashInfos& infosVec = pObjectIt->second;
		TFlashInfos::iterator it = infosVec.begin();
		const TFlashInfos::const_iterator end = infosVec.end();
		for(;it!=end;++it)
		{
			THUDFlashInfo& info = *it;
			if( info.pFlashObject == pFlashObject )
			{
				break;// found;
			}
		}

		if( it!=end )
		{
			THUDFlashInfo& info = *it;

			infosVec.erase(it);
			releaseHappened = true;
			if( infosVec.size() == 0 )
			{
				s_reginfos.erase(pObjectIt);
			}
		}
	}
	else if(pFlashObject != &g_flashUtilsNullFlashVariableObject)
	{
		assert(releaseHappened && "Unable to log data release!");
	}
}

/*static*/ void FlashUtils::SFlashAllocTracker::ReportUnreleasedVars( void )
{
	TFlashInfos nullFlashObjects;
	nullFlashObjects.reserve(s_reginfos.size());

	string tmp;
		
	TRegInfos::iterator pObjectIt = s_reginfos.begin();
	const TRegInfos::const_iterator pObjectEnd = s_reginfos.end();
	for( ; pObjectIt!= pObjectEnd; ++pObjectIt )
	{
		TFlashInfos& infosVec = pObjectIt->second;
		TFlashInfos::const_iterator it = infosVec.begin();
		const TFlashInfos::const_iterator end = infosVec.end();
		for(;it!=end;++it)
		{
			const THUDFlashInfo& info = *it;
			if( info.pFlashObject != &g_flashUtilsNullFlashVariableObject )
			{
				if(!gEnv->IsEditor())
				{
					tmp.Format("<FLASH>: UNRELEASED Variable '%s' at path '%s'!", info.varname.c_str(), info.path.c_str());
					CRY_ASSERT_MESSAGE( !"<UNRELEASED FLASH MEMORY>", tmp.c_str() );
				}
			}
			else
			{
				TFlashInfos infoVec;
				nullFlashObjects.push_back( info );
			}
		}
	}
	s_reginfos.clear();


	if(!gEnv->IsEditor())
	{
		TFlashInfos::const_iterator it = nullFlashObjects.begin();
		const TFlashInfos::const_iterator end = nullFlashObjects.end();
		for(;it!=end;++it)
		{
			const THUDFlashInfo& info = *it;
			tmp.Format( "<FLASH>: UNRELEASED Variable '%s' at path '%s' (a ref to g_flashUtilsNullFlashVariableObject)!", info.varname.c_str(), info.path.c_str() );
			CRY_ASSERT_MESSAGE( !"UNRELEASED FLASH MEMORY", tmp.c_str() );
		}
	}
}



void FlashUtils::SFlashAllocTracker::Watch() const
{
	size_t numberOfAllocsMade = 0;

	TRegInfos::const_iterator pObjectIt = s_reginfos.begin();
	const TRegInfos::const_iterator pObjectEnd = s_reginfos.end();
	for( ; pObjectIt!= pObjectEnd; ++pObjectIt )
	{
		const TFlashInfos& infosVec = pObjectIt->second;

		numberOfAllocsMade += infosVec.size();
	}

	CryWatch( "%d object have %d allocations", s_reginfos.size(), numberOfAllocsMade );

	pObjectIt = s_reginfos.begin();
	for( ; pObjectIt!= pObjectEnd; ++pObjectIt )
	{
		void* pObject = pObjectIt->first;
		const TFlashInfos& infosVec = pObjectIt->second;
		TFlashInfos::const_iterator it = infosVec.begin();
		const TFlashInfos::const_iterator end = infosVec.end();
		CryWatch( "Allocs for $3%p", pObject );
		for(;it!=end;++it)
		{
			const THUDFlashInfo& info = *it;
			CryWatch( "\t%s, $3%s $o(flash ptr $4%p$o)",info.path.c_str(), info.varname.c_str(), info.pFlashObject );
		}
	}
}
#endif // FLASHUTILS_TRACKALLOCS

/////////////////////////////////////////////////////////

bool FlashUtils::DoesPathExist(IFlashPlayer *pPlayer, const char *szPath)
{
	bool exists=false;
	IFlashVariableObject *object=NULL;

	if (pPlayer->GetVariable(szPath, object))
	{
		if (object)
		{
			exists=true;
			SAFE_RELEASE(object);
		}
	}

	return exists;
}

void FlashUtils::CheckPath(IFlashPlayer* pPlayer, const char* szPath) 
{
#if FLASHUTILS_TRACKALLOCS && (FE_IS_DEV || IS_HUD_DEV)
	if( !g_pGame->GetHUD()->GetCVars()->hud_findDeepestWorkingPathOnGetVariableFail )
	{
		return;
	}

	std::vector<string> paths;
	string path(szPath);
	int dotPos=path.length();
	paths.push_back(path);
	do
	{
		dotPos--;
		assert(dotPos>=0);
		if( szPath[dotPos]=='.')
		{
			string subpath = path.substr(0,dotPos);
			paths.push_back( subpath );
			assert(subpath[subpath.length()-1]!='.');
		}
	}
	while(dotPos>0);

	CryLog("Flash: Searching for deepest working path :");
	std::vector<string>::iterator it = paths.begin();
	std::vector<string>::const_iterator end = paths.end();
	for(;it!=end;++it)
	{
		const string& s = *it;
		IFlashVariableObject* object = NULL;
		CryLog("        Checking path '%s'", s.c_str());
		if(pPlayer->GetVariable( s.c_str(), object ) )
		{
			assert(object);
			object->Release();
			break;
		}
	}
	if(it==end)
	{
		GameWarning( "<FLASH>: No part of '%s' is a valid part for asset.", szPath );
	}
	else
	{
		string& s = *it;
		GameWarning( "<FLASH>: '%s' is the last valid part of '%s'.", s.c_str(), szPath );
	}
#endif // FLASHUTILS_TRACKALLOCS && FE_IS_DEV && IS_HUD_DEV
}
