/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Multiplayer UI loading hints

-------------------------------------------------------------------------
History:
- 10/2010: Created by James Bamford

*************************************************************************/
#ifndef __MP_LOADING_HINTS_H__
#define __MP_LOADING_HINTS_H__

#pragma once

#include "GameRulesTypes.h"

class CMPLoadingHints 
{
public:
	static const int k_maxNumGameModeRulesStrings=3;
	
	struct SGameModeRule
	{
		CryFixedStringT<64> m_stringid;
		CryFixedStringT<32> m_icon;
	};

	typedef CryFixedArray<SGameModeRule, k_maxNumGameModeRulesStrings> TGameModeRules;

public:
	CMPLoadingHints();
	~CMPLoadingHints();

	const char *GetLoadingHintForGameMode(EGameMode inGameMode);
	const char *GetLoadingHintForGameMode(const char *inGameModeStr);
	const char *GetBGImgForGameMode(EGameMode inGameMode) const;
	const char *GetBGImgForGameMode(const char *inGameModeStr) const;
	void GetGeneralLoadingHint(CryFixedStringT<64> &hintStr);

	void GetRulesForGameMode(const char *inGameModeStr, TGameModeRules &outRules);

#ifndef _RELEASE
	void Debug();
#endif

protected:

	void ResetRandomStringsForGameModeIfRequired(EGameMode inGameMode);
	int GetRandomIndexForGameMode(EGameMode inGameMode);
	EGameMode GetGameModeFromString(const char *inGameModeString);

	void ResetRandomStringsForGeneralHintsIfRequired();
	int	GetRandomIndexforGeneralHint();

protected:

	static const int k_maxNumGameModeStrings=10;

	typedef CryFixedStringT<64> TFixedString;
	typedef CryFixedArray<TFixedString, k_maxNumGameModeStrings> TGameModeStrings;
	typedef CryFixedArray<uint8, k_maxNumGameModeStrings> TRandomChoices;
	struct SGameModeData
	{
		TGameModeStrings m_strings;
		TRandomChoices m_randomIndexes;
	};

	typedef CryFixedArray<SGameModeData, eGM_NUM_GAMEMODES> TGameModeStringSets;

	TGameModeStringSets m_gameModeStrings;		// indexed by gamemode
	
	static const int k_maxNumGeneralStrings=66;
	typedef CryFixedArray<uint8, k_maxNumGeneralStrings> TGeneralRandomChoices;
	TGeneralRandomChoices m_generalRandomIndexes;

	struct SGameModeRuleData
	{
		TGameModeRules m_rules;
	};
	typedef CryFixedArray<SGameModeRuleData, eGM_NUM_GAMEMODES> TGameModeRuleSets;
	TGameModeRuleSets m_gameModeRules;		// indexed by gamemode

	typedef CryFixedStringT<128> TBackgroundImgPath;
	typedef CryFixedArray<TBackgroundImgPath, eGM_NUM_GAMEMODES> TGameModesBackgroundImgPaths;
	TGameModesBackgroundImgPaths m_gamemodesBackgroundImgPaths;

};

#endif /*__MP_LOADING_HINTS_H__ */
