/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
History:
- 12:05:2010   Created by Steve Humphreys
*************************************************************************/

#include "StdAfx.h"

#include "Nodes/G2FlowBaseNode.h"
#include "Network/Lobby/GameAchievements.h"
#include "Network/Lobby/GameLobbyData.h"
#include "PersistantStats.h"
#include "FrontEnd/ProfileOptions.h"
#include "FrontEnd/MenuDataCollectables.h"
#include "FrontEnd/DatabaseManager.h"
#include "FrontEnd/StoryInfoPopup.h"
#include <ILevelSystem.h>
#include "HUD/HUDUtils.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDTypes.h"

class CAchievementNode : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Trigger = 0,
		EIP_Achievement,
		EIP_LevelComplete,
	};

public:
	CAchievementNode( SActivationInfo * pActInfo )
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual void GetConfiguration( SFlowNodeConfig &config )
	{
		static const SInputPortConfig in_config[] = {
			InputPortConfig_Void( "Trigger",_HELP("Trigger to give the achievement") ),
			InputPortConfig<int>( "Achievement",0, _HELP("The achievement to trigger"), _HELP("Achievement"), 
				_UICONFIG("enum_string:Tutorial=0,JailBreak_WelcomeToTheJungle=1,Fields=2,Canyon=3,Swamp=4,River=5,Island=6,Cave=7,Fields_CanYouHearMe=24,JailBreak_WhoNeedsRockets=25,Canyon_WhiteRider=26,River_RoadKiller=27,Islands_PingPong=28,TheImproviser=32") ),
			InputPortConfig_Void( "LevelComplete", _HELP("Trigger this at the end of each level"), _HELP("LevelComplete") ),
			{0}
		};
		static const SOutputPortConfig out_config[] = {
			{0}
		};
		config.sDescription = _HELP( "Triggers an achievement/trophy for the local player" );
		config.pInputPorts = in_config;
		config.pOutputPorts = out_config;
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent(EFlowEvent event, SActivationInfo *pActInfo)
	{
		switch (event)
		{
		case eFE_Activate:
			{
				if(IsPortActive(pActInfo, EIP_LevelComplete))
				{
					// Send the level name to the persistant stats system.
					//Achievements are figured out there (see SkillAssessments.xml)
					ILevelSystem* pLS = g_pGame->GetIGameFramework()->GetILevelSystem();
					ILevel* pLevel = pLS ? pLS->GetCurrentLevel() : NULL;
					ILevelInfo* pLevelInfo = pLevel ? pLevel->GetLevelInfo() : NULL;
					if(pLevelInfo)
					{
						// level name case differs (lowercase on ps3, initial caps on xbox) so force lower here
						stack_string levelName = pLevelInfo->GetName();
						levelName.MakeLower();
						if(AccountLevelForStats( levelName.c_str() ))
						{
							g_pGame->GetPersistantStats()->OnSPLevelComplete( levelName.c_str() );
						}
					}
				}

				if(IsPortActive(pActInfo, EIP_Trigger))
				{
					int achievementId = -1;
					int input = GetPortInt(pActInfo, EIP_Achievement);

					COMPILE_TIME_ASSERT( 0 == eC3A_Tutorial );
					COMPILE_TIME_ASSERT( 7 == eC3A_Cave );
					
					COMPILE_TIME_ASSERT( 24 == eC3A_SPLevel_CanYouHearMe );
					COMPILE_TIME_ASSERT( 25 == eC3A_SPLevel_Jailbreak_Rockets );
					COMPILE_TIME_ASSERT( 26 == eC3A_SPLevel_Donut_Surf );
					COMPILE_TIME_ASSERT( 27 == eC3A_SPLevel_Roadkill );
					COMPILE_TIME_ASSERT( 28 == eC3A_SPLevel_Pingers );
					COMPILE_TIME_ASSERT( 32 == eC3A_SPSkill_Improviser );

					if((input >= 0 && input <= 7) || (input >= 24 && input <= 28) || (input == eC3A_SPSkill_Improviser) )
					{
						achievementId = input;
					}
					else
					{
						assert(false);
					}

					if(achievementId != -1)
					{
						g_pGame->GetGameAchievements()->GiveAchievement((ECrysis3Achievement)achievementId);
					}
				}
				break;
			}
		}
	}

private:

	bool AccountLevelForStats( const char* levelName ) const
	{
		return (strcmp(levelName, "tutorial") != 0);
	}
};

class CCollectiblesNode : public CFlowBaseNode<eNCT_Instanced>
{
public:
	enum INPUTS
	{
		EIP_TriggerHideStatus = 0,
		EIP_TriggerPickup,
		EIP_CollectibleType,
		EIP_CollectibleID,
		EIP_AllowPopupPromptOnPickup,
	};

	enum OUTPUTS
	{
		EOP_HideCollectible = 0,
		EOP_PickupCollectible,
	};

	CCollectiblesNode( SActivationInfo * pActInfo )
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CCollectiblesNode(pActInfo);
	}

	virtual void GetConfiguration( SFlowNodeConfig &config )
	{
		static const SInputPortConfig in_config[] = {
			InputPortConfig_Void( "TriggerHide", _HELP("Trigger to refresh the hide output port")),
			InputPortConfig_Void( "TriggerPickUp",_HELP("Trigger when the player collects the collectible specified")),
			InputPortConfig<string>("CollectibleType", "emails", _HELP("Type of collectible"), "", _UICONFIG("enum_string:emails=emails,audiologs=audiologs,music=music,videos=videos,interestvideos=interestvideos,souvenirs=souvenirs,flashbacks=flashbacks,dogtags=dogtags,vehiclekeys=vehiclekeys,speedcameras=speedcameras")),
			InputPortConfig<string>("CollectibleID", _HELP("ID string which identifies the collectible")),
			InputPortConfig<bool>( "DisablePopupPromptOnPickup",_HELP("Disables showing the popup prompt on pickup")),
			{0}
		};
		static const SOutputPortConfig out_config[] = {
			OutputPortConfig<bool>( "HideCollectible", "On activated, hides the associated collectible"),
			OutputPortConfig_Void( "PickupCollectible", "On pickup activated"),
			{0}
		};
		config.sDescription = _HELP( "Handles collectible items placed in the level" );
		config.pInputPorts = in_config;
		config.pOutputPorts = out_config;
		config.SetCategory(EFLN_APPROVED);
	}

	bool GetLevelName(CryFixedStringT<64>& name)
	{
		ILevelSystem* pLS = g_pGame->GetIGameFramework()->GetILevelSystem();
		ILevel* pLevel = pLS ? pLS->GetCurrentLevel() : NULL;
		ILevelInfo* pLevelInfo = pLevel ? pLevel->GetLevelInfo() : NULL;
		if(pLevelInfo)
		{
			// level name case differs (lowercase on ps3, initial caps on xbox) so force lower here
			name = pLevelInfo->GetName();
			return true;
		}
		return false;
	}

	bool GetCollectibleID(SActivationInfo *pActInfo, EMapPersistantStats collectibleType, CryFixedStringT<64>& id)
	{
		CRY_ASSERT(pActInfo != NULL);
		if (pActInfo == NULL)
			return false;

		const string& collectibleIDFromInput = GetPortString(pActInfo, EIP_CollectibleID);

		if (collectibleType == EMPS_SPSouvenirsByLevel) // Allow empty str to fetch current level name
		{
			if (collectibleIDFromInput.empty())
			{
				GetLevelName(id);
			}
			else
			{
				id = collectibleIDFromInput.c_str();
			}
		}
		else
		{
			id = collectibleIDFromInput.c_str();
		}

		if (id.empty())
		{
			GameWarning("CCollectiblesRevisedNode::GetCollectibleID: Has blank collectibleID input");
			return false;
		}

		id.MakeLower(); // Just in case

		return true;
	}

	void ActivateHideCollectible(SActivationInfo *pActInfo)
	{
		CRY_ASSERT(pActInfo != NULL);
		if (pActInfo == NULL)
			return;

		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);
		if (pStats == NULL)
			return;

		const string& collectibleTypeStr = GetPortString(pActInfo, EIP_CollectibleType);
		EMapPersistantStats collectibleType = CMenuAssetScreen::GetMapAssetTypeFromStr(collectibleTypeStr);
		if (collectibleType == EMPS_Invalid)
		{
			GameWarning("CCollectiblesRevisedNode::ActivateHideCollectible: FAILED, invalid collectible type: %s", collectibleTypeStr.c_str());
			return;
		}
		
		CryFixedStringT<64> collectibleID;
		bool bResult = GetCollectibleID(pActInfo, collectibleType, collectibleID);
		if (!bResult)
		{
			GameWarning("CCollectiblesRevisedNode::ActivateHideCollectible: FAILED get collectible ID for, collectible type: %s", collectibleTypeStr.c_str());
			return;
		}

		int found = pStats->GetStat(collectibleID.c_str(), collectibleType);
		ActivateOutput(pActInfo, EOP_HideCollectible, (found != 0));
	}

	virtual void Serialize(SActivationInfo *pActInfo, TSerialize ser)
	{
		if (ser.IsReading())
		{
			ActivateHideCollectible(pActInfo);
		}
	}

	virtual void ProcessEvent(EFlowEvent event, SActivationInfo *pActInfo)
	{
		switch (event)
		{
		case eFE_Activate:
			{	
				if(IsPortActive(pActInfo, EIP_TriggerHideStatus))
				{
					ActivateHideCollectible(pActInfo);
				}
				else if(IsPortActive(pActInfo, EIP_TriggerPickup))
				{
					CryFixedStringT<64> unlockMsg;
					bool saveProfile = true;

					CPersistantStats* pStats = g_pGame->GetPersistantStats();
					CRY_ASSERT(pStats != NULL);
					if (pStats == NULL)
						return;

					const string& collectibleTypeStr = GetPortString(pActInfo, EIP_CollectibleType);
					const bool bDisablePopupPromptOnPickup = GetPortBool(pActInfo, EIP_AllowPopupPromptOnPickup);
					EMapPersistantStats collectibleType = CMenuAssetScreen::GetMapAssetTypeFromStr(collectibleTypeStr);
					if (collectibleType == EMPS_Invalid)
					{
						GameWarning("CCollectiblesRevisedNode::ActivateHideCollectible: FAILED, invalid collectible type: %s", collectibleTypeStr.c_str());
						return;
					}

					CryFixedStringT<64> collectibleIDStr;
					bool bResult = GetCollectibleID(pActInfo, collectibleType, collectibleIDStr);
					if (!bResult)
					{
						GameWarning("CCollectiblesRevisedNode::ActivateHideCollectible: FAILED get collectible ID for, collectible type: %s", collectibleTypeStr.c_str());
						return;
					}

					const char* collectibleID = collectibleIDStr.c_str();
					bool bPickedup = false;

					switch (collectibleType)
					{
					case EMPS_SPSouvenirsByLevel:
						{
							// mark the souvenir as collected
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPSouvenirsByLevel) == 0);
							pStats->SetMapStat(EMPS_SPSouvenirsByLevel, collectibleID, eDatabaseStatValueFlag_Available);

							// Show hud unlock msg
							CryFixedStringT<32> levelNameParseStr;
							levelNameParseStr.Format("@menu_levelname_%s", collectibleID);
							SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_souvenir", levelNameParseStr.c_str());
							SHUDEventWrapper::PlayUnlockSoundRare();

							bPickedup = true;
						}
						break;
					case EMPS_SPFlashbacksByName:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPFlashbacksByName) == 0);
							pStats->SetMapStat(EMPS_SPFlashbacksByName, collectibleID, eDatabaseStatValueFlag_Available);

							// Show hud unlock msg
							CryFixedStringT<64> tmpString;
							tmpString.Format("@%s", collectibleID);
							SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_flashback", tmpString.c_str());
							SHUDEventWrapper::PlayUnlockSound();

							bPickedup = true;
						}
						break;
					case EMPS_SPDogtagsByCharacter:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPDogtagsByCharacter) == 0);
							pStats->SetMapStat(EMPS_SPDogtagsByCharacter, collectibleID, eDatabaseStatValueFlag_Available);

							// Show hud unlock msg
							CryFixedStringT<64> tmpString;
							tmpString.Format("@%s", collectibleID);
							SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_dogtag", tmpString.c_str());
							SHUDEventWrapper::PlayUnlockSound();

							bPickedup = true;
						}
						break;
					case EMPS_SPKeysByVehicle:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPKeysByVehicle) == 0);
							pStats->SetMapStat(EMPS_SPKeysByVehicle, collectibleID, eDatabaseStatValueFlag_Available);

							// Show hud unlock msg
							CryFixedStringT<64> tmpString;
							tmpString.Format("@%s", collectibleID);
							SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_carkey", tmpString.c_str());
							SHUDEventWrapper::PlayUnlockSound();

							bPickedup = true;
						}
						break;
					case EMPS_SPMusicByName:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPMusicByName) == 0);
							pStats->SetMapStat(EMPS_SPMusicByName, collectibleID, eDatabaseStatValueFlag_Available);

							// Show hud unlock msg
							SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_music", collectibleID);

							bPickedup = true;
						}
						break;
					case EMPS_SPVideoByName:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPVideoByName) == 0);
							pStats->SetMapStat(EMPS_SPVideoByName, collectibleID, eDatabaseStatValueFlag_Available);

							// Show hud unlock msg
							SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_video", collectibleID);

							bPickedup = true;
						}
						break;
					case EMPS_SPEmailByName:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPEmailByName) == 0);
							CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
							if(pMgr)
							{
								pMgr->ChangeUnlock(eDatabaseStatValueFlag_Available, collectibleID);

								// Show hud unlock msg

								// Get database entry to show group name + header name
								const SDatabaseEntry* pDatabaseEntry = pMgr->Get(collectibleID);
								if (pDatabaseEntry)
								{
									const SDatabaseEntry* pParentDatabaseEntry = pMgr->Get(pDatabaseEntry->m_parentId);
									if (pParentDatabaseEntry)
									{
										SHUDEventWrapper::DisplayInfo(eInfo_Info, 3.0f, "@hud_unlock_email", pParentDatabaseEntry->m_header.c_str());
										if (!bDisablePopupPromptOnPickup)
										{
											CStoryInfoPopup::SetStoredFocusContentId(collectibleID);
											SHUDEvent customActionEvent(eHUDEvent_OnSetCustomInputAction);
											customActionEvent.AddData(SHUDEventData("storyinfo_openitem"));
											const float fStoryInfoOpenItemTime = GetGameConstCVar(g_storyinfo_openitem_time);
											customActionEvent.AddData(SHUDEventData(fStoryInfoOpenItemTime)); // Action active time
											customActionEvent.AddData(SHUDEventData(true));
											CHUDEventDispatcher::CallEvent(customActionEvent);
										}
									}
								}

								SHUDEventWrapper::PlayUnlockSound();
								bPickedup = true;
							}
						}
						break;
					case EMPS_SPInterestVideoByName:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPInterestVideoByName) == 0);
							CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
							if(pMgr)
							{
								pMgr->ChangeUnlock(eDatabaseStatValueFlag_Available, collectibleID);

								// Get database entry to show group name + header name
								const SDatabaseEntry* pDatabaseEntry = pMgr->Get(collectibleID);
								if (pDatabaseEntry)
								{
									const char* szUnlockStr;
									if (pDatabaseEntry->m_type == eDBCT_Character)
									{
										szUnlockStr = "@hud_unlock_unitdata";
									}
									else if (pDatabaseEntry->m_type == eDBCT_Weapon)
									{
										szUnlockStr = "@hud_unlock_weapon";
									}
									else
									{
										szUnlockStr = "@hud_unlock_miscellaneousdata";
									}

									SHUDEventWrapper::DisplayInfo(eInfo_Info, 2.0f, szUnlockStr, pDatabaseEntry->m_header.c_str());

									if (!bDisablePopupPromptOnPickup)
									{
										CStoryInfoPopup::SetStoredFocusContentId(collectibleID);
										SHUDEvent customActionEvent(eHUDEvent_OnSetCustomInputAction);
										customActionEvent.AddData(SHUDEventData("storyinfo_openitem"));
										const float fStoryInfoOpenItemTime = GetGameConstCVar(g_storyinfo_openitem_time);
										customActionEvent.AddData(SHUDEventData(fStoryInfoOpenItemTime)); // Action active time
										customActionEvent.AddData(SHUDEventData(true));
										CHUDEventDispatcher::CallEvent(customActionEvent);
									}
								}
							}

							SHUDEventWrapper::PlayUnlockSound();
							bPickedup = true;
						}
						break;
					case EMPS_SPAudiologByName:
						{
							CRY_ASSERT(pStats->GetStat(collectibleID, EMPS_SPAudiologByName) == 0);
							CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
							if(pMgr)
							{
								pMgr->ChangeUnlock(eDatabaseStatValueFlag_Available, collectibleID);

								// Get database entry to show group name + header name
								const SDatabaseEntry* pDatabaseEntry = pMgr->Get(collectibleID);
								if (pDatabaseEntry)
								{
									const SDatabaseEntry* pParentDatabaseEntry = pMgr->Get(pDatabaseEntry->m_parentId);
									if (pParentDatabaseEntry)
									{
										SHUDEventWrapper::DisplayInfo(eInfo_Info, 3.0f, "@hud_unlock_audiolog", pParentDatabaseEntry->m_header.c_str());
										if (!bDisablePopupPromptOnPickup)
										{
											CStoryInfoPopup::SetStoredFocusContentId(collectibleID);
											SHUDEvent customActionEvent(eHUDEvent_OnSetCustomInputAction);
											customActionEvent.AddData(SHUDEventData("storyinfo_openitem"));
											const float fStoryInfoOpenItemTime = GetGameConstCVar(g_storyinfo_openitem_time);
											customActionEvent.AddData(SHUDEventData(fStoryInfoOpenItemTime)); // Action active time
											customActionEvent.AddData(SHUDEventData(true));
											CHUDEventDispatcher::CallEvent(customActionEvent);
										}
									}
								}
							}

							SHUDEventWrapper::PlayUnlockSound();
							bPickedup = true;
						}
						break;
					case EMPS_SPSpeedCameraByName:
						{
							int currentStat = pStats->GetStat(collectibleID, EMPS_SPSpeedCameraByName);
							if(currentStat == 0)
							{
								pStats->SetMapStat(EMPS_SPSpeedCameraByName, collectibleID, eDatabaseStatValueFlag_Available);

								SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_speeding_ticket");
								SHUDEventWrapper::PlayUnlockSound();
								bPickedup = true;
							}
							else
							{
								saveProfile = false;	// no need to save if the stat didn't change
							}
						}
						break;
					default:
						{
							GameWarning("CCollectiblesRevisedNode::ProcessEvent: Unhandled collectible type: %s", collectibleTypeStr.c_str());
							return;
						}
					}

					if (bPickedup)
					{
						ActivateOutput(pActInfo, EOP_PickupCollectible, true);
					}

					if(saveProfile)
					{
						g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
					}
				}
			}
			break;
		}
	}
};


//////////////////////////////////////////////////////////////////////////

class CTutorialPlayedSPNode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	enum INPUTS
	{
		EIP_FlagTutorialAsPlayed = 0,
		EIP_FlagTutorialAsNOTPlayed,
		EIP_GetFlagState
	};

	enum OUTPUTS
	{
		OUT_HasBeenPlayed = 0
	};

	CTutorialPlayedSPNode( SActivationInfo * pActInfo )
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual void GetConfiguration( SFlowNodeConfig &config )
	{
		static const SInputPortConfig in_config[] = 
		{
			InputPortConfig_Void( "FlagTutorialAsPlayed", _HELP("Trigger to flag the tutorial as already played")),
			InputPortConfig_Void( "FlagTutorialAsNOTPlayed", _HELP("Trigger to flag the tutorial as not played (intended as development tool only)")),
			InputPortConfig_Void( "GetFlagState", _HELP("Trigger to get the flag state (played/notplayed)")),
			{0}
		};
		static const SOutputPortConfig out_config[] = 
		{
			OutputPortConfig<bool>( "HasBeenPlayed", "true = already played, false = not yet played"),
			{0}
		};
		config.sDescription = _HELP( "Manages the player profile tutorial flag (SINGLE PLAYER)" );
		config.pInputPorts = in_config;
		config.pOutputPorts = out_config;
		config.SetCategory(EFLN_APPROVED);
	}


	virtual void ProcessEvent(EFlowEvent event, SActivationInfo *pActInfo)
	{
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);
		if (!pStats)
			return;

		switch (event)
		{
			case eFE_Activate:
			{	
				bool saveProfile = false;
				if (IsPortActive(pActInfo, EIP_FlagTutorialAsPlayed))
				{
					int val = pStats->GetStat( EIPS_TutorialAlreadyPlayed );
					pStats->SetClientStat( EIPS_TutorialAlreadyPlayed, val + 1 );
					saveProfile = true;
				}
				if (IsPortActive(pActInfo, EIP_FlagTutorialAsNOTPlayed))
				{
					pStats->SetClientStat( EIPS_TutorialAlreadyPlayed, 0 );
					saveProfile = true;
				}
				if (IsPortActive(pActInfo, EIP_GetFlagState))
				{
					int val = pStats->GetStat( EIPS_TutorialAlreadyPlayed );
					ActivateOutput( pActInfo, OUT_HasBeenPlayed, val!=0 );
				}
				if (saveProfile)
					g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
			}
			break;
		}
	}
};

//////////////////////////////////////////////////////////////////////////

class CChallengesPlayedSPNode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	enum INPUTS
	{
		EIP_SetArmorNumber = 0,
		EIP_SetCloakNumber,
		EIP_SetPerksNumber,
		EIP_GetValues
	};

	enum OUTPUTS
	{
		OUT_ArmorNumber = 0,
		OUT_CloakNumber,
		OUT_PerksNumber
	};

	CChallengesPlayedSPNode( SActivationInfo * pActInfo )
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual void GetConfiguration( SFlowNodeConfig &config )
	{
		static const SInputPortConfig in_config[] = 
		{
			InputPortConfig<int>( "SetArmorChallengeDone", _HELP("Set the number of armor challenges done")),
			InputPortConfig<int>( "SetCloakChallengeDone", _HELP("Set the number of cloak challenges done")),
			InputPortConfig<int>( "SetPerkChallengeDone", _HELP("Set the number of perk challenges done")),
			InputPortConfig_Void( "GetValues", _HELP("Trigger to get the numbers of the challenges done")),
			{0}
		};
		static const SOutputPortConfig out_config[] = 
		{
			OutputPortConfig<int>( "ArmorChallengesDone", "Number of armor challenges done"),
			OutputPortConfig<int>( "CloakChallengesDone", "Number of cloak challenges done"),
			OutputPortConfig<int>( "PerkChallengesDone", "Number of Perks challenges done"),
			{0}
		};
		config.sDescription = _HELP( "Manages the player profile flags for finished challenges (SINGLE PLAYER)" );
		config.pInputPorts = in_config;
		config.pOutputPorts = out_config;
		config.SetCategory(EFLN_APPROVED);
	}


	virtual void ProcessEvent(EFlowEvent event, SActivationInfo *pActInfo)
	{
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);
		if (!pStats)
			return;

		switch (event)
		{
		case eFE_Activate:
			{	
				bool saveProfile = false;
				if (IsPortActive(pActInfo, EIP_SetArmorNumber))
				{
					pStats->SetClientStat( EIPS_ChallengesArmorPlayed, GetPortInt( pActInfo, EIP_SetArmorNumber ));
					saveProfile = true;
				}
				if (IsPortActive(pActInfo, EIP_SetCloakNumber))
				{
					pStats->SetClientStat( EIPS_ChallengesCloakPlayed, GetPortInt( pActInfo, EIP_SetCloakNumber ) );
					saveProfile = true;
				}
				if (IsPortActive(pActInfo, EIP_SetPerksNumber))
				{
					pStats->SetClientStat( EIPS_ChallengesPerkPlayed, GetPortInt( pActInfo, EIP_SetPerksNumber ) );
					saveProfile = true;
				}
				if (IsPortActive(pActInfo, EIP_GetValues))
				{
					ActivateOutput( pActInfo, OUT_ArmorNumber, pStats->GetStat( EIPS_ChallengesArmorPlayed ) );
					ActivateOutput( pActInfo, OUT_CloakNumber, pStats->GetStat( EIPS_ChallengesCloakPlayed ) );
					ActivateOutput( pActInfo, OUT_PerksNumber, pStats->GetStat( EIPS_ChallengesPerkPlayed ) );
				}
				if (saveProfile)
					g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
			}
			break;
		}
	}
};



REGISTER_FLOW_NODE( "Game:GiveAchievement", CAchievementNode);
REGISTER_FLOW_NODE( "Game:Collectibles", CCollectiblesNode);
REGISTER_FLOW_NODE( "Game:TutorialPlayedSP", CTutorialPlayedSPNode);
REGISTER_FLOW_NODE( "Game:ChallengesPlayedSP", CChallengesPlayedSPNode);

