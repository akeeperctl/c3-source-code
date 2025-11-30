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
#include "StdAfx.h"
#include "MPLoadingHints.h"
#include "GameRules.h"
#include "Utility/CryDebugLog.h"
#include "HUD/HUDUtils.h"
#include "FrontEnd/FrontEndDefines.h"
#include "Network/Lobby/GameLobby.h"
#ifndef _RELEASE
#include "HUD/HUDCVars.h"
#include "HUD/HUD.h"
#endif // #ifndef _RELEASE

#define GENERAL_HINT_KEY "ui_menu_mp_loading_pool_hint"

CMPLoadingHints::CMPLoadingHints()
{
	SGameModeData newStringData;
	SGameModeRuleData newRuleData;

	CRY_DEBUG_LOG(jim, "CMPLoadingHints::CMPLoadingHints()");

	// fill up the CryFixedArray with empty slots for every gamemode
	for (int i=0; i<eGM_NUM_GAMEMODES; i++)
	{
		m_gameModeStrings.push_back(newStringData);
		m_gameModeRules.push_back(newRuleData);
		m_gamemodesBackgroundImgPaths.push_back("");
	}

	const char *filePath="Scripts/UI/UI2_cw2_loading_hints.xml";
	XmlNodeRef hintStrings = GetISystem()->LoadXmlFromFile(filePath);
	if (hintStrings)
	{
		//XmlNodeRef hints = hintStrings->findChild("UI2_cw2_loading_hints");

		//if (hints)
		{
			int numGameModes = hintStrings->getChildCount();
			for (int i=0; i<numGameModes; i++)
			{
				XmlNodeRef gameModeStringsNode = hintStrings->getChild(i);
				if(gameModeStringsNode)
				{
						const char *gameModeStr=NULL;
						if (gameModeStringsNode->getAttr("name", &gameModeStr))
						{
							CRY_DEBUG_LOG(jim, "CMPLoadingHints::CMPLoadingHints() found gamemode=%s", gameModeStr);

							EGameMode gameMode=GetGameModeFromString(gameModeStr);
							if (gameMode == eGM_INVALID_GAMEMODE)
							{
								FrontendWarning("Failed to find a gamemode from name=%s in load hints file", gameModeStr);
							}
							else
							{
								SGameModeData &gameModeData = m_gameModeStrings[gameMode];
								SGameModeRuleData &ruleData = m_gameModeRules[gameMode];

								unsigned int numStrings=gameModeStringsNode->getChildCount();
								if (numStrings > gameModeData.m_strings.max_size())
								{
									FrontendWarning("there are too many strings %d (max=%d) for gamemode=%s in load hints file", numStrings, gameModeData.m_strings.max_size(), gameModeStr);
									numStrings=gameModeData.m_strings.max_size();
								}

								TFixedString newStr;
								for (unsigned int j=0; j<numStrings; j++)
								{
									XmlNodeRef stringNode=gameModeStringsNode->getChild(j);

									if (stringNode)
									{
										if(!stricmp(stringNode->getTag(), "hint"))
										{
											const char *gameModeHintStr=NULL;
											if (stringNode->getAttr("string", &gameModeHintStr))
											{
												newStr.Format("@%s", gameModeHintStr);
												gameModeData.m_strings.push_back(newStr);
											}
											else
											{
												FrontendWarning("failed to find a string attribute for gamemode=%s in load hints file", gameModeStr);
											}
										}
										else if(!stricmp(stringNode->getTag(), "rule"))
										{
											const char *gameModeHintStr=NULL;
											const char *iconStr=NULL;
											if (stringNode->getAttr("string", &gameModeHintStr))
											{
												if(stringNode->getAttr("icon", &iconStr))
												{
													SGameModeRule newRule;
													newRule.m_stringid.Format("@%s", gameModeHintStr);
													newRule.m_icon.Format("%s", iconStr);
													ruleData.m_rules.push_back(newRule);
												}
											}
										}
										else if(!stricmp(stringNode->getTag(), "bgimg"))
										{
											const char *path=NULL;
											if (stringNode->getAttr("path", &path))
											{
												m_gamemodesBackgroundImgPaths[gameMode] = path;
											}
										}
										else
										{
											FrontendWarning("unknown node in mp loading hints");
										}
									}
								}
							}
						}
						else
						{
							FrontendWarning("failed to find a gameMode attribute in load hints file");
						}
					}
			}
		}
		//else
		//{
		//	FrontendWarning("Failed to find UI2_cw2_loading_hints node in hints file");
		//}
	}
	else
	{
		FrontendWarning("Failed to load hints file %s", filePath);
	}

	// not needed reset everytime we pick a random string
	//for (int i=0; i<eGM_NUM_GAMEMODES; i++)
	//{
	//	ResetRandomStringsForGameModeIfRequired(i);
	//}
}

CMPLoadingHints::~CMPLoadingHints()
{
	CRY_DEBUG_LOG(jim, "CMPLoadingHints::~CMPLoadingHints()");
}

void CMPLoadingHints::ResetRandomStringsForGameModeIfRequired(EGameMode inGameMode)
{
	SGameModeData &gameModeData = m_gameModeStrings[inGameMode];

	if (gameModeData.m_randomIndexes.size() == 0)
	{
		int numStrings = gameModeData.m_strings.size();

		for (int i=0; i<numStrings; i++)
		{
			gameModeData.m_randomIndexes.push_back(i);
		}
	}
}

int CMPLoadingHints::GetRandomIndexForGameMode(EGameMode inGameMode)
{
	int index=-1;
	SGameModeData &gameModeData = m_gameModeStrings[inGameMode];

	ResetRandomStringsForGameModeIfRequired(inGameMode);

	int numRandomChoices=gameModeData.m_randomIndexes.size();
	
	if (numRandomChoices > 0)
	{
		int choice = cry_rand() % numRandomChoices;
		index = gameModeData.m_randomIndexes[choice];
		gameModeData.m_randomIndexes.removeAt(choice);
	}
	else
	{
		FrontendWarning("CMPLoadingHints::GetRandomIndexForGameMode() has failed to find any random choices. This should not happen!");
	}
	
	return index;
}

const char *CMPLoadingHints::GetLoadingHintForGameMode(EGameMode inGameMode)
{
#ifdef _RELEASE
	const char *hintStr = "";
#else
	const char *hintStr = "No valid HINT found!";
#endif
	SGameModeData &gameModeData = m_gameModeStrings[inGameMode];

	int index = GetRandomIndexForGameMode(inGameMode);

	if (index >= 0)
	{
		hintStr = gameModeData.m_strings[index].c_str();
	}

#ifndef _RELEASE
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	const char* szOverrideMsg = pCvars->hud_loadingmsgs_overridemsg_mp->GetString();
	if (szOverrideMsg[0])
	{
		hintStr = szOverrideMsg;
	}
#endif // #ifndef _RELEASE

 return hintStr;
}

const char *CMPLoadingHints::GetBGImgForGameMode(EGameMode inGameMode) const
{
	return m_gamemodesBackgroundImgPaths[inGameMode].c_str();
}

const char *CMPLoadingHints::GetLoadingHintForGameMode(const char *inGameModeStr)
{
#ifdef _RELEASE
	const char *hintStr = "";
#else
	const char *hintStr = "No valid HINT found!";
#endif

	int gameModeInt=eGM_INVALID_GAMEMODE;
	const bool modeOk = AutoEnum_GetEnumValFromString(inGameModeStr, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &gameModeInt);

	CRY_ASSERT_MESSAGE(modeOk, string().Format("getloadingHintForGameMode() failed to get the gamemode from string %s", inGameModeStr).c_str());
	if (modeOk)
	{
		hintStr=GetLoadingHintForGameMode((EGameMode)gameModeInt);
	}

	return hintStr;
}

const char *CMPLoadingHints::GetBGImgForGameMode(const char *inGameModeStr)const
{
	int gameModeInt=eGM_INVALID_GAMEMODE;
	const bool modeOk = AutoEnum_GetEnumValFromString(inGameModeStr, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &gameModeInt);

	CRY_ASSERT_MESSAGE(modeOk, string().Format("GetBGImgForGameMode() failed to get the gamemode from string %s", inGameModeStr).c_str());
	if (modeOk)
	{
		return GetBGImgForGameMode((EGameMode)gameModeInt);
	}

	return "";
}

EGameMode CMPLoadingHints::GetGameModeFromString(const char *inGameModeString)
{
	EGameMode mode=eGM_INVALID_GAMEMODE;

	const char** modeNamesArray = CGameRules::S_GetGameModeNamesArray();
	
	for (int i=0; i<eGM_NUM_GAMEMODES; i++)
	{
		if (strcmp(inGameModeString, modeNamesArray[i]) == 0)
		{
			mode=static_cast<EGameMode>(i);
			break;
		}
	}

	return mode;
}

void CMPLoadingHints::ResetRandomStringsForGeneralHintsIfRequired()
{
	if (m_generalRandomIndexes.size() == 0)
	{
		// string id's start from 1 in the string table, so
		// we need to account for that when adding the indices
		int numStrings = k_maxNumGeneralStrings+1;

		for (int i=1; i<numStrings; i++)
		{
			m_generalRandomIndexes.push_back(i);
		}
	}
}

int CMPLoadingHints::GetRandomIndexforGeneralHint()
{
	int index=-1;

	ResetRandomStringsForGeneralHintsIfRequired();

	int numRandomChoices = m_generalRandomIndexes.size();
	
	if (numRandomChoices > 0)
	{
		int choice = cry_rand() % numRandomChoices;
		index = m_generalRandomIndexes[choice];
		m_generalRandomIndexes.removeAt(choice);
	}
	else
	{
		FrontendWarning("CMPLoadingHints::GetRandomIndexForGeneralHint() has failed to find any random choices. This should not happen!");
	}
	
	return index;
}

void CMPLoadingHints::GetGeneralLoadingHint(CryFixedStringT<64> &hintStr)
{
#ifndef _RELEASE
	hintStr.Format("No VALID hint found");
#endif

	int index = GetRandomIndexforGeneralHint();

	if (index >= 0)
	{
		hintStr.Format("@%s%d", GENERAL_HINT_KEY, index);
	}
}

void CMPLoadingHints::GetRulesForGameMode(const char *inGameModeStr, TGameModeRules &outRules)
{
	int gameModeInt=eGM_INVALID_GAMEMODE;
	TGameModeRules *pRules = NULL;
	const bool modeOk = AutoEnum_GetEnumValFromString(inGameModeStr, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &gameModeInt);

#if defined(WIN32)
	CRY_ASSERT_MESSAGE(g_pGame->GetGameLobby()->IsServer() || modeOk, string().Format("getNumRulesForGameMode() failed to get the gamemode from string %s", inGameModeStr).c_str());
#else
	CRY_ASSERT_MESSAGE(modeOk, string().Format("getNumRulesForGameMode() failed to get the gamemode from string %s", inGameModeStr).c_str());
#endif

	if(modeOk)
	{
		TGameModeRules &ruleData = m_gameModeRules[gameModeInt].m_rules;
		int size = ruleData.size();
		
		for(int i=0; i < size; i++)
		{
			SGameModeRule ruleCopy;
			ruleCopy.m_stringid = ruleData[i].m_stringid;
			ruleCopy.m_icon = ruleData[i].m_icon;
			outRules.push_back(ruleCopy);
		}
	}
}

#ifndef _RELEASE
void CMPLoadingHints::Debug()
{
	int numGameModes=m_gameModeStrings.size();
	const char** modeNamesArray = CGameRules::S_GetGameModeNamesArray();

	for (int i=0; i<numGameModes; i++)
	{
		int numStrings=m_gameModeStrings[i].m_strings.size();
		CryLogAlways("GameMode: %s; numStrings=%d", modeNamesArray[i], numStrings);

		for (int j=0; j<numStrings; j++)
		{
			const char *str=m_gameModeStrings[i].m_strings[j];
			const char *localisedString=CHUDUtils::LocalizeString(str);
			CryLogAlways("    string[%d]: %s [%s]", j, str, localisedString);
		}
	}
}
#endif
