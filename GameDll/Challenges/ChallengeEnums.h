/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#ifndef __CHALLENGEENUMS_H__
#define __CHALLENGEENUMS_H__

namespace Challenge
{
	enum EStatType
	{
		eST_Invalid = -1,
		eST_Int,
		eST_Float,
		eST_StreakInt,
		eST_StreakFloat,
		eST_Map,
		eST_DerivedInt,
		eST_DerivedFloat,
		eST_DerivedIntMap,
		eST_DerivedFloatMap,
		eST_Max
	};

#ifndef _RELEASE
	static const char* s_challengeStatTypeNames[] = 
	{
		"Int",
		"Float",
		"StreakInt",
		"StreakFloat",
		"Map",
		"DerivedInt",
		"DerivedFloat",
		"DerivedIntMap",
		"DerivedFloatMap",
		"Max"
	};
#endif //#ifndef_RELEASE

	enum EType
	{
		eCT_Invalid = -1,
		eCT_Social,
		eCT_Chance,
		eCT_Squad,
		eCT_Lobby,
		eCT_Max
	};

#ifndef _RELEASE
	static const char* s_challengeTypeNames[] = 
	{
		"Social",
		"Chance",
		"Squad",
		"Lobby",
	};
#endif //#ifndef_RELEASE

	enum ERewardType
	{
		eRT_Invalid = -1,
		eRT_XP,               // you get this much XP as a reward
		eRT_Dogtag,           // you get this dog tag as a reward
		eRT_Max
	};

#ifndef _RELEASE
	static const char* s_challengeRewardTypeNames[] = 
	{
		"XP",
		"Max",
	};
#endif //#ifndef_RELEASE

}//namespace Challenge

#endif //#ifndef __CHALLENGEENUMS_H__
