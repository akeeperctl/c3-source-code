#include "StdAfx.h"
#include "Flash.h"

#include "FrontEnd/FrontEndDefines.h"
#include "GameCVars.h"

/*static*/ CFlashPlayerNull CFlash::s_flashPlayerNull;
/*static*/ CFlash::TFlashMovieGroups CFlash::s_movieGroups;
/*static*/ EFrontEndPreloadGroup CFlash::s_currentPreloadGroup = eFrontEndPreloadGroup_Init;


/*static*/ void CFlash::Preload(const char* path)
{
#if !defined(_RELEASE)
	if(g_pGameCVars->g_preloadUIAssets==0)
	{
		return;
	}
#endif

	CryFixedStringT<128> tmp(path);
	tmp.MakeLower();

	CRY_ASSERT(s_currentPreloadGroup < eFrontEndPreloadGroup_Num);

	TFlashMovieGroups::iterator groupIter = s_movieGroups.find(s_currentPreloadGroup);
	if (groupIter == s_movieGroups.end())
	{
		s_movieGroups[s_currentPreloadGroup] = TFlashMovieViewMap();
		groupIter = s_movieGroups.find(s_currentPreloadGroup);
	}

	CRY_ASSERT(groupIter != s_movieGroups.end());

	TFlashMovieViewMap& movieViews = groupIter->second;

	TFlashMovieViewMap::const_iterator found = movieViews.find(CONST_TEMP_STRING(tmp.c_str()));
	TFlashMovieViewMap::const_iterator end = movieViews.end();
	if(found != end)
	{
		FE_LOG("CFlash::Preload preload bootstrap for '%s' - group: %d already exists.", path, s_currentPreloadGroup);
		return;
	}

	FE_DEV_LOG("CFlash::Preload adding preload bootstrap for '%s' - group: %d", path, s_currentPreloadGroup);

	IFlashPlayerBootStrapper* pBootDef = gEnv->pSystem->CreateFlashPlayerBootStrapper();
	if (pBootDef == NULL)
		return;
	const bool success = pBootDef->Load(tmp.c_str());
	movieViews.insert(std::make_pair(tmp.c_str(), pBootDef));
}



/*static*/ IFlashPlayer* CFlash::CreateSafeFlashPlayerInstance(const char* path, unsigned int cat)
{
	CryFixedStringT<128> tmp(path);
	tmp.MakeLower();

	IFlashPlayer* pPlayer = NULL;

	// Search all groups
	TFlashMovieGroups::iterator groupIter = s_movieGroups.begin();
	const TFlashMovieGroups::const_iterator groupIterEnd = s_movieGroups.end();
	while (groupIter != groupIterEnd)
	{
		TFlashMovieViewMap& movieViews = groupIter->second;

		TFlashMovieViewMap::const_iterator found = movieViews.find(CONST_TEMP_STRING(tmp.c_str()));
		const TFlashMovieViewMap::const_iterator end = movieViews.end();
		if(found != end)
		{
			pPlayer = found->second->CreatePlayerInstance(IFlashPlayer::DEFAULT, cat);
			//The bootstrapper can return a NULL pointer, which we don't want to return from this safe function
			if( pPlayer == NULL )
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Failed to return a valid player from s_movieViews in CFlash::CreateSafeFlashPlayerInstance. Movie path is %s", path );
				pPlayer = GetNullPlayer();
			}
			return pPlayer;
		}

		++groupIter;
	}

	FE_LOG("CFlash::CreateSafeFlashPlayerInstance no preload bootstrap found for '%s' so creating flash player now.", path);

	pPlayer = CreateSafeFlashPlayerInstance();
	pPlayer->Load(path);
	return pPlayer;
}



/*static*/ void CFlash::UnloadByGroup(const EFrontEndPreloadGroup preloadGroup)
{
	TFlashMovieGroups::iterator groupIter = s_movieGroups.find(preloadGroup);
	if (groupIter != s_movieGroups.end())
	{
		TFlashMovieViewMap& movieViews = groupIter->second;
		Unload(movieViews);
	}
}



/*static*/ void CFlash::Unload(TFlashMovieViewMap& movieViews)
{
	TFlashMovieViewMap::iterator it = movieViews.begin();
	TFlashMovieViewMap::const_iterator end = movieViews.end();
	for(; it!=end; ++it)
	{
		IFlashPlayerBootStrapper* pBootDef = it->second;

		FE_DEV_LOG("CFlash::Unload unloading bootstrap for '%s'", it->first.c_str());

		SAFE_RELEASE(it->second);
	}
}



/*static*/ void CFlash::UnloadAll()
{
	TFlashMovieGroups::iterator groupIter = s_movieGroups.begin();
	const TFlashMovieGroups::const_iterator groupIterEnd = s_movieGroups.end();
	while (groupIter != groupIterEnd)
	{
		TFlashMovieViewMap& movieViews = groupIter->second;
		Unload(movieViews);

		++groupIter;
	}
}



/*static*/ void CFlash::ReloadByGroup(const EFrontEndPreloadGroup preloadGroup)
{
	TFlashMovieGroups::iterator groupIter = s_movieGroups.find(preloadGroup);
	if (groupIter != s_movieGroups.end())
	{
		TFlashMovieViewMap& movieViews = groupIter->second;
		Reload(movieViews);
	}
}



/*static*/ void CFlash::ReloadAll()
{
	TFlashMovieGroups::iterator groupIter = s_movieGroups.begin();
	const TFlashMovieGroups::const_iterator groupIterEnd = s_movieGroups.end();
	while (groupIter != groupIterEnd)
	{
		TFlashMovieViewMap& movieViews = groupIter->second;
		Reload(movieViews);

		++groupIter;
	}
}



/*static*/ void CFlash::Reload(TFlashMovieViewMap& movieViews)
{
	Unload(movieViews);

	TFlashMovieViewMap::iterator it = movieViews.begin();
	const TFlashMovieViewMap::const_iterator end = movieViews.end();
	for(; it!=end; ++it)
	{
		CRY_ASSERT(it->second == NULL);

		IFlashPlayerBootStrapper* pBootDef = gEnv->pSystem->CreateFlashPlayerBootStrapper();
		if (pBootDef == NULL)
			continue;
		const bool success = pBootDef->Load(it->first.c_str());
		it->second = pBootDef;

		FE_DEV_LOG("CFlash::ReloadAll reloading bootstrap for '%s' - global", it->first.c_str());
	}
}



/*static*/ void CFlash::Clear()
{
	//clears all views
	UnloadAll();

	TFlashMovieGroups::iterator groupIter = s_movieGroups.begin();
	const TFlashMovieGroups::const_iterator groupIterEnd = s_movieGroups.end();
	while (groupIter != groupIterEnd)
	{
		TFlashMovieViewMap& movieViews = groupIter->second;
		stl::free_container(movieViews);

		++groupIter;
	}

	s_movieGroups.clear();
}



/*static*/ void CFlash::ClearByGroup(const EFrontEndPreloadGroup preloadGroup)
{
	TFlashMovieGroups::iterator groupIter = s_movieGroups.find(preloadGroup);
	if (groupIter != s_movieGroups.end())
	{
		TFlashMovieViewMap& movieViews = groupIter->second;
		Unload(movieViews);
		stl::free_container(movieViews);
		s_movieGroups.erase(groupIter);
	}
}

//////////////////////////////////////////////////////////////////////////
