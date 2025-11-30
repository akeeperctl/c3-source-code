#include "StdAfx.h"

#include "FrontEnd/MenuDataMultiplayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/FrontendUtils.h"
#include "IFlashPlayer.h"
#include "IGameRulesSystem.h"
#include "DogTagProgression.h"
#include "PlaylistManager.h"
#include "ProfileOptions.h"
#include "GameRules.h"
#include "Network/Lobby/GameLobby.h"
#include "EquipmentLoadout.h"
#include "Network/Squad/SquadManager.h"
#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/ControllerButtons.h"
#include "SkillAssessments.h"
#include "TypeInfo_impl.h"
#include "DLCManager.h"

#include <GameXmlParamReader.h>

CCustomVariantOption::TSwitchGamemodeOptionArray CCustomVariantOption::s_gamemodeSwitchesArray;	// Array of all gamemode switches
CMenuGamemodesFilter::TMenuGamemodeFiltersArray CMenuGamemodesFilter::s_gamemodeFiltersArray;	// Array of all gamemode filter objects

//////////////////////////////////////////////////////////////////////////

CCustomVariantOption::~CCustomVariantOption()
{
	s_gamemodeSwitchesArray.clear();	// When destructing, clear all. If one's deleting we don't need to keep track of individual instances.
}

void CCustomVariantOption::Initialize( const XmlNodeRef paramNode )
{
	s_gamemodeSwitchesArray.push_back(this);

	inherited::Initialize(paramNode);
}

//////////////////////////////////////////////////////////////////////////

CMenuSwitchGamemodeOption::CMenuSwitchGamemodeOption() : m_gamemodeSpecific(false)
{
}

bool CMenuSwitchGamemodeOption::IsProfileOptionName(const char *pOptionName)
{
	CryFixedStringT<32> profileOption;
	if (m_gamemodeSpecific)
	{
		profileOption.Format("MP/Options/%%s/%s", m_action.c_str());
	}
	else
	{
		profileOption.Format("MP/Options/%s", m_action.c_str());
	}

	return (pOptionName && stricmp(profileOption.c_str(), pOptionName)==0);
}

void CMenuSwitchGamemodeOption::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		int val = 0;
		if (paramNode->getAttr("useGamemode", val))
		{
			m_gamemodeSpecific = (val!=0);
		}

		m_defaultOptionCaption = paramNode->getAttr("defaultCaption");
	}

	inherited::Initialize(paramNode);
}

void CMenuSwitchGamemodeOption::Announce(IFlashPlayer* pPlayer)
{
	CryFixedStringT<32> profileOption;
	GetProfileOptionName(profileOption);

	if(pPlayer)
	{
		CryFixedStringT<64> action;
		action.Format("%s|%s", "mp_lobby_gamemode_option", profileOption.c_str());

		CryFixedStringT<32> optionValue;
		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		if (pPlaylistManager)
		{
			pPlaylistManager->GetGameModeOption(profileOption.c_str(), optionValue);
		}

		SFlashVarValue addSwitchArgs[5] = {
			m_caption.c_str()
			, m_tooltip.c_str()
			, action.c_str()
			, m_disabled
			, optionValue.c_str()
		};

		pPlayer->Invoke("addSwitchLongText", addSwitchArgs, 5);

		CMenuSwitch::TOptions::const_iterator it = m_options.begin();
		CMenuSwitch::TOptions::const_iterator end = m_options.end();
		for(; it!=end; ++it)
		{
			SFlashVarValue addSwitchOptionArgs[3] = {
				action.c_str()
				, it->m_caption.c_str()
				, it->m_value.c_str()
			};

			pPlayer->Invoke("addSwitchOption", addSwitchOptionArgs, 3);
		}
	}
}

void CMenuSwitchGamemodeOption::CheckForValueChange(IFlashPlayer *pPlayer)
{
	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	if (pPlayer && pPlaylistManager)
	{
		CryFixedStringT<32> profileOption;
		GetProfileOptionName(profileOption);

		CryFixedStringT<64> action;
		action.Format("%s|%s", "mp_lobby_gamemode_option", profileOption.c_str());

		CryFixedStringT<32> optionValue;
		pPlaylistManager->GetGameModeOption(profileOption.c_str(), optionValue);

		SFlashVarValue args[2] = { action.c_str(), optionValue.c_str() };
		pPlayer->Invoke("setSwitchOption", args, 2);
	}
}

void CMenuSwitchGamemodeOption::GetProfileOptionName( CryFixedStringT<32> &result )
{
	if (m_gamemodeSpecific)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		IGameRulesSystem *pGameRulesSystem = gEnv->pGame->GetIGameFramework()->GetIGameRulesSystem();

		const char * sv_gamerules = gEnv->pConsole->GetCVar("sv_gamerules")->GetString();
		const char * gameLobbyRules = (pGameLobby != NULL && pGameLobby->IsCurrentlyInSession()) ? pGameLobby->GetCurrentGameModeName() : 0;

		const char * fullGameRulesName = gameLobbyRules ? gameLobbyRules : pGameRulesSystem->GetGameRulesName(sv_gamerules);

		if (fullGameRulesName)
			result.Format("MP/Options/%s/%s", fullGameRulesName, m_action.c_str());
		else
			return;
	}
	else
	{
		result.Format("MP/Options/%s", m_action.c_str());
	}
}

//////////////////////////////////////////////////////////////////////////


CMenuGamemodesFilter::CMenuGamemodesFilter()
{
}


CMenuGamemodesFilter::~CMenuGamemodesFilter()
{
	for (std::vector<CMenuObject*>::iterator it = m_objects.begin(), itEnd = m_objects.end(); it != itEnd; ++ it)
		delete *it;

	s_gamemodeFiltersArray.clear();	// When destructing, clear all. If one's deleting we don't need to keep track of individual instances.
}


void CMenuGamemodesFilter::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		int numAttributes = paramNode->getNumAttributes();
		for(int attr = 0; attr < numAttributes; ++attr)		
		{
			const char* key = NULL;
			const char* gamemode = NULL;
			paramNode->getAttributeByIndex(attr, &key, &gamemode);
			if(key && (strstr(key, "name")!=0) && gamemode)
			{
				int  modeidx;
				bool modeOk = AutoEnum_GetEnumValFromString(gamemode, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &modeidx);
				if (modeOk && ((modeidx >= 0) && (modeidx < eGM_NUM_GAMEMODES)))
				{
					m_gamemodes.push_back((EGameMode)modeidx);
				}
			}
		}

		CRY_ASSERT_MESSAGE(m_gamemodes.size()>0, "CMenuGamemodesFilter has not valid gamemodes");

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_objects.reserve( paramReader.GetFilteredChildCount() );
		for(int j = 0; j < numChildren; ++j)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(j);
			if((childNode != NULL) && CMenuScreen::ShouldInitialize(childNode))
			{
				const char *childName = childNode->getTag();

				CMenuObject* pCreatedObject = NULL;
				if (pCreatedObject = CMenuScreen::CreateCommonMenuObject(childName)) // Created common menu object
				{
					pCreatedObject->Initialize(childNode);
					m_objects.push_back(pCreatedObject);
				}
				else
				{
					CRY_ASSERT_MESSAGE(0,"Unknown gamemode menu object to loaded");
				}
			}
		}

		s_gamemodeFiltersArray.push_back(this);
	}
}


void CMenuGamemodesFilter::Announce(IFlashPlayer* pPlayer)
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	IGameRulesSystem *pGameRulesSystem = gEnv->pGame->GetIGameFramework()->GetIGameRulesSystem();

	const char * sv_gamerules = gEnv->pConsole->GetCVar("sv_gamerules")->GetString();
	const char * gameLobbyRules = (pGameLobby != NULL && pGameLobby->IsCurrentlyInSession()) ? pGameLobby->GetCurrentGameModeName() : 0;

	const char * fullGameRulesName = gameLobbyRules ? gameLobbyRules : pGameRulesSystem->GetGameRulesName(sv_gamerules);

	int  modeidx;
	bool modeOk = AutoEnum_GetEnumValFromString(fullGameRulesName, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &modeidx);
	if (modeOk && ((modeidx >= 0) && (modeidx < eGM_NUM_GAMEMODES)))
	{
		EGameMode curGamemode = (EGameMode)modeidx;

		const int numGamemodes = m_gamemodes.size();
		for(int i = 0; i < numGamemodes; ++i)
		{
			if (curGamemode == m_gamemodes[i])
			{
				TObjects::const_iterator it = m_objects.begin();
				TObjects::const_iterator end = m_objects.end();
				for(; it!=end; ++it)
				{
					CMenuObject* pObject = (*it);
					pObject->Announce(pPlayer);
				}

				break;
			}
		}
	}
}

bool CMenuGamemodesFilter::HasObjectAndIsGamemode(CMenuObject *pObject, const char* pGamemode, bool& outFound)
{
	int  modeidx;
	bool modeOk = AutoEnum_GetEnumValFromString(pGamemode, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &modeidx);
	if (modeOk && ((modeidx >= 0) && (modeidx < eGM_NUM_GAMEMODES)))
	{
		TObjects::const_iterator it = m_objects.begin();
		TObjects::const_iterator end = m_objects.end();
		for(; it!=end; ++it)
		{
			CMenuObject* pCurObject = (*it);
			if (pObject == pCurObject)
			{
				outFound = true;

				const int numGamemodes = m_gamemodes.size();
				for(int i = 0; i < numGamemodes; ++i)
				{
					if ((EGameMode)modeidx == m_gamemodes[i])
					{
						return true;
					}
				}

				return false;
			}
		}
	}

	return false;
}


//////////////////////////////////////////////////////////////////////////


CMenuDogtagGrid::CMenuDogtagGrid()
: m_object(NULL)
, m_tabIndex(0)
{
}



CMenuDogtagGrid::~CMenuDogtagGrid()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
}



void CMenuDogtagGrid::Announce(IFlashPlayer* pPlayer)
{
	bool bHasSpecialFrames = false;

	CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance();
	if(pDogTagProgression)
	{
		bHasSpecialFrames = pDogTagProgression->HasSpecialDogtags();
	}

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_object);

	CFlashFrontEnd * pFFE = g_pGame->GetFlashMenu();
	if (pFFE)
	{
		CPadButtonsDisplay * pPadButtonsDisplay = pFFE->GetPadButtonDisplay();
		if (pPadButtonsDisplay)
		{
			pPadButtonsDisplay->AddTemporaryButton("x", bHasSpecialFrames? "@menu_nav_caption_toggle_special_dogtag" : "");
		}
	}

#if (!defined(PS3) && !defined(XENON))
	IFlashVariableObject*	toggleSpecialButton = NULL;
	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".PCButtons.PCToggleSpecialBtn", toggleSpecialButton);
	toggleSpecialButton->SetVisible(bHasSpecialFrames);
	FE_FLASHOBJ_SAFERELEASE(toggleSpecialButton);
#endif
}


void CMenuDogtagGrid::Close()
{
	m_tabIndex = 0;

	m_dogTagFlash.Clear(false);

	FE_FLASHOBJ_SAFERELEASE(m_object);
}

void CMenuDogtagGrid::PushData()
{
	if ((m_tabIndex < 0) || (m_tabIndex >= CDogtag::SStyle::NUM))
	{
		CRY_ASSERT_MESSAGE(0, "Invalid dogtag tab index");
		m_tabIndex = 0;
	}
	
	if (!m_object)
	{
		FE_FLASHVAROBJ_REG(g_pGame->GetFlashMenu()->GetFlash(), FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_object);
	}

	CDogtag::SStyle::EEnum dogtagStyle = (CDogtag::SStyle::EEnum)m_tabIndex;

	const char* styleHeading = CDogtag::GetStyleName(dogtagStyle);

	SFlashVarValue args[3] = { m_tabIndex, (int)dogtagStyle, styleHeading?styleHeading:"" };
	m_object->Invoke("SetTabActive", args, 3);

	if (CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance())
	{
		pDogTagProgression->UpdateFlashDogtagGrid(dogtagStyle, m_object);
	}
}

void CMenuDogtagGrid::OnCommand(const char* command, const char* param)
{
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();
	if (stricmp("mp_dogtag_set_tab", command) == 0)
	{
		const int newTabIndex = atoi(param);
		CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance();
		if ((newTabIndex != m_tabIndex) && pDogTagProgression != NULL)
		{
			pDogTagProgression->RemoveViewedUINewDisplaysForStyle((CDogtag::SStyle::EEnum)m_tabIndex); // remove any new items
		}

		m_tabIndex = newTabIndex;

		PushData();
	}
	else if (stricmp("mp_dogtag_screen_update", command) == 0)
	{
		CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance();
		if (pDogTagProgression != NULL && pDogTagProgression->HasPendingUpdate())
		{
			PushData();
		}
	}
	else if (stricmp("mp_dogtag_screen_loaded", command) == 0)
	{
		CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance();
		pFlashPlayer->Advance(0.f);
	
		CryFixedStringT<64> tabName;
		for (int i=0; i < CDogtag::SStyle::NUM; ++i)
		{
			bool bHasNewUnlocks = pDogTagProgression? pDogTagProgression->HasNewUnlocks((CDogtag::SStyle::EEnum)i) : false;
			pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("TabBar.AddNewTab"), bHasNewUnlocks);
		}

		CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
		if (pDogTagProgression != NULL)
		{
			if (!m_object)
			{
				FE_FLASHVAROBJ_REG(g_pGame->GetFlashMenu()->GetFlash(), FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_object);
			}

			IFlashVariableObject* pPushArray = NULL;
			if (m_object->GetMember("m_newDisplays", pPushArray))
			{
				pPushArray->ClearElements();
				for (int i=0; i < CDogtag::SStyle::NUM; ++i)
				{
					bool bHasNewDisplay = pDogTagProgression->HasUINewDisplay((CDogtag::SStyle::EEnum)i);
					pPushArray->PushBack(bHasNewDisplay);
				}

				FE_FLASHOBJ_SAFERELEASE(pPushArray);
				pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SetUINewDisplays"));
			}
		}
		PushData();
	}
	else if (stricmp("mp_dogtaggrid_dogtag_loaded", command) == 0)
	{
		if (!m_dogTagFlash.HasInited())
		{
			CryFixedStringT<32> path;
			path.Format("%s.",param);
	
			m_dogTagFlash.InitWithPath(pFlashPlayer, path.c_str(), false);
	
			CDogTagProgression::GetInstance()->GetClientDogtagInfo(m_localDogTagInfo);
			m_dogTagFlash.ShowDogtag(m_localDogTagInfo, false);
		}
	}
	else if (stricmp("mp_dogtag_highlighted", command) == 0)
	{
		if (CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance())
		{
			const char *result = param;
			char index[4];
			size_t sizeRead = cry_copyStringUntilFindChar(index, result, sizeof(index), '|');
			if (sizeRead>0)
			{
				CDogtag::SStyle::EEnum style = (CDogtag::SStyle::EEnum)atoi(index);
				int id = atoi(result+sizeRead);

				m_localDogTagInfo.m_currentSkin = id;
				m_localDogTagInfo.m_currentSkinStyle = style;
				m_localDogTagInfo.m_special = pDogTagProgression->GetCurrentDogTagSpecial();

				const bool bShowDetails = ((pDogTagProgression->GetCurrentDogTagSkinStyle() == style) && (pDogTagProgression->GetCurrentDogTagSkinId() == id));
				m_dogTagFlash.ShowDogtag(m_localDogTagInfo, bShowDetails);
			}
		}
	}
	else if (stricmp("mp_dogtag_set_next_special", command) == 0)
	{
		if (CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance())
		{
			m_localDogTagInfo.m_special = pDogTagProgression->GetCurrentDogTagSpecial();
			m_dogTagFlash.ShowDogtag(m_localDogTagInfo);
		}
	}
}


//////////////////////////////////////////////////////////////////////////

CMenuSwitchWeaponOption::CMenuSwitchWeaponOption()
{
}

void CMenuSwitchWeaponOption::Initialize(const XmlNodeRef paramNode)
{
	inherited::Initialize(paramNode);

	if (!m_action.empty())
	{
		m_action.Format("MP/Options/%s", m_action.c_str());
	}

	m_defaultOption = CHUDUtils::LocalizeString("@menu_mp_options_disabled");
}

void CMenuSwitchWeaponOption::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		CryFixedStringT<64> action;
		action.Format("%s|%s", "mp_lobby_gamemode_option", m_action.c_str());

		CryFixedStringT<32> optionValue;
		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		if (pPlaylistManager)
		{
			pPlaylistManager->GetGameModeOption(m_action.c_str(), optionValue);
		}

		// Setup the switch with current value
		SFlashVarValue switchArgs[5] = {
			m_caption.c_str()
			, m_tooltip.c_str()
			, action.c_str()
			, m_disabled
			, optionValue.c_str()
		};
		pPlayer->Invoke("addSwitchLongText", switchArgs, 5);

		// Add default option (disabled)
		SFlashVarValue defaultOptionArgs[3] = {
				action.c_str()
				, m_defaultOption.c_str()
				, "-1"
		};
		pPlayer->Invoke("addSwitchOption", defaultOptionArgs, 3);

		CEquipmentLoadout *pLoadout = g_pGame->GetEquipmentLoadout();
		if (pLoadout)
		{
			const CEquipmentLoadout::TWeaponsVec &weaponsVec = pLoadout->GetWeaponsList();
			CEquipmentLoadout::TWeaponsVec::const_iterator it = weaponsVec.begin();
			CEquipmentLoadout::TWeaponsVec::const_iterator end = weaponsVec.end();
			for(; it!=end; ++it)
			{
				if (it->m_showSwitchWeapon)
				{
					optionValue.Format("%d", it->m_id);
					SFlashVarValue args[3] = {
						action.c_str()
						, it->m_displayName.c_str()
						, optionValue.c_str()
					};
	
					pPlayer->Invoke("addSwitchOption", args, 3);
				}
			}
		}
	}
}

bool CMenuSwitchWeaponOption::IsProfileOptionName(const char *pOptionName)
{
	return (pOptionName && stricmp(m_action.c_str(), pOptionName)==0);
}

const char* CMenuSwitchWeaponOption::GetOptionString(int intValue, float floatValue, const char *pStringValue)
{
	if (intValue == -1)
	{
		return m_defaultOption.c_str();
	}

	CEquipmentLoadout *pLoadout = g_pGame->GetEquipmentLoadout();
	if (pLoadout)
	{
		const CEquipmentLoadout::TWeaponsVec &weaponsVec = pLoadout->GetWeaponsList();
		CEquipmentLoadout::TWeaponsVec::const_iterator it = weaponsVec.begin();
		CEquipmentLoadout::TWeaponsVec::const_iterator end = weaponsVec.end();
		for(; it!=end; ++it)
		{
			if (intValue == it->m_id)
			{
				return it->m_displayName.c_str();
			}
		}
	}

	return NULL;
}

void CMenuSwitchWeaponOption::CheckForValueChange(IFlashPlayer *pPlayer)
{
	if (pPlayer)
	{
		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		if (pPlayer && pPlaylistManager)
		{
			CryFixedStringT<64> action;
			action.Format("%s|%s", "mp_lobby_gamemode_option", m_action.c_str());

			CryFixedStringT<32> optionValue;
			pPlaylistManager->GetGameModeOption(m_action.c_str(), optionValue);

			SFlashVarValue args[2] = { action.c_str(), optionValue.c_str() };
			pPlayer->Invoke("setSwitchOption", args, 2);
		}
	}
}

//////////////////////////////////////////////////////////////////////////


CMenuReincarnation::CMenuReincarnation()
{
}


CMenuReincarnation::~CMenuReincarnation()
{
}


void CMenuReincarnation::PushData()
{
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();

	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		int reincarnations = pPlayerProgression->GetData(EPP_Reincarnate);

#ifndef _RELEASE
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
		{
			reincarnations = 5;
		}
#endif

		if (CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments())
		{
			const char* ASSESSMENT_DOGTAG_SET_NAME = "@sa_dogtag_medals_category";
			const char* ASSESSMENT_DOGTAG_REINCARNATION_NAME = "@sa_reincarnation";

			const int assessmentSetIdx = pSkillAssessments->FindSetIdx(ASSESSMENT_DOGTAG_SET_NAME);
			if (assessmentSetIdx>0)
			{
				if (const CSkillAssessments::SSet* pAssesmentCategory = pSkillAssessments->GetSet( assessmentSetIdx ))
				{
					const int assessmentGroupIdx = pAssesmentCategory->FindGroupIdx(ASSESSMENT_DOGTAG_REINCARNATION_NAME);
					if (const CSkillAssessments::SGroup* pAssesmentGroup = pAssesmentCategory->GetGroup( assessmentGroupIdx ))
					{
						// Rank Unlocks
						IFlashVariableObject *pUnlocksArray = NULL;
						FE_FLASHVAROBJ_REG( pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_unlocks"), pUnlocksArray );

						pUnlocksArray->ClearElements();

						const int assessmentCount = pAssesmentGroup->GetAssessmentCount();
						for (int i=0; i<assessmentCount; ++i)
						{
							if (const CSkillAssessments::SAssessment* pAssessment = pAssesmentGroup->GetAssessment(i))
							{
								if (pAssessment->m_target == reincarnations)
								{
									IFlashVariableObject *pNewObject = NULL;
									CRY_ASSERT(pFlashPlayer);
									if (pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
									{
										CDogTagProgression* pDogTagProgression = CDogTagProgression::GetInstance();

										//get the reincarnation dogtag name. these are all in special style/cat
										char  name[64];

										const CSkillAssessments::SReward& reward = pAssessment->m_reward.m_rewards[0];
										pDogTagProgression->GetName( CDogtag::SStyle::EEnum(reward.SDogtagUnlock.m_dtStyle), reward.SDogtagUnlock.m_dtId, name, sizeof(name) );

										pNewObject->SetMember("Name", name);
										pNewObject->SetMember("Type", SUnlock::GetUnlockTypeDescriptionString(eUT_Dogtag));
										pNewObject->SetMember("TypeName", SUnlock::GetUnlockTypeName(eUT_Dogtag));	 	
										pUnlocksArray->PushBack(pNewObject);

										FE_FLASHOBJ_SAFERELEASE( pNewObject );
									}
								}
							}
						}
						FE_FLASHOBJ_SAFERELEASE( pUnlocksArray );
					}
				}
			}
		}
	}

	IFlashVariableObject *pSubScreen = NULL;
	FE_FLASHVAROBJ_REG( pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen );
	pSubScreen->SetMember("stringHeading", CHUDUtils::LocalizeString("@ui_reincarnation_boot_heading"));
	pSubScreen->SetMember("stringDone",  string().Format(".....%s", CHUDUtils::LocalizeString("@ui_reincarnation_boot_done")).c_str());
	pSubScreen->SetMember("string1",  CHUDUtils::LocalizeString("@ui_reincarnation_boot_string1"));
	pSubScreen->SetMember("string2",  CHUDUtils::LocalizeString("@ui_reincarnation_boot_string2"));
	pSubScreen->SetMember("string3",  CHUDUtils::LocalizeString("@ui_reincarnation_boot_string3"));
	pSubScreen->SetMember("string4",  CHUDUtils::LocalizeString("@ui_reincarnation_boot_string4"));
	pSubScreen->SetMember("string5",  CHUDUtils::LocalizeString("@ui_reincarnation_boot_string5"));
	pSubScreen->SetMember("string6",  CHUDUtils::LocalizeString("@ui_reincarnation_boot_string6"));
	pSubScreen->Invoke0("StartAnimation");
	FE_FLASHOBJ_SAFERELEASE( pSubScreen );
}

void CMenuReincarnation::OnCommand(const char* command, const char* param)
{
	if (stricmp("mp_reincarnation_loaded", command) == 0)
	{
		PushData();
	}
}


//////////////////////////////////////////////////////////////////////////


CMenuButtonCustomEquipment::CMenuButtonCustomEquipment()
{
}


CMenuButtonCustomEquipment::~CMenuButtonCustomEquipment()
{
}


void CMenuButtonCustomEquipment::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		if (!ShouldAnnounce())
			return;

		bool bLocked = true;
		bool bAvailable = true;

		CryFixedStringT<128> unlockReason;
		CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
		if (pPlayerProgression)
		{
			SPPHaveUnlockedQuery customResults;
			pPlayerProgression->HaveUnlocked(eUT_CreateCustomClass, "Nanosuit_Custom", customResults);

			if (!customResults.exists || customResults.unlocked)
			{
				bLocked = false;
			}
			else if (customResults.exists && customResults.unlocked==false)
			{
				//Not particularly pretty special case, string says when class customization is unlocked, instead of custom class (that is returned from Have Unlocked)
				unlockReason = CHUDUtils::LocalizeString("@ui_loadout_unlock_custom_class");
			}
		}

		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		bAvailable = pGameLobby ? pGameLobby->AllowCustomiseEquipment() : true;

		if (bLocked)
		{
			FrontEndUtils::AddLockedButton( pPlayer, m_caption.c_str(), unlockReason.c_str(), (m_actions.size()>0)?m_actions[0].m_action.c_str():"", (m_actions.size()>0)?m_actions[0].m_param.c_str():"", "", "", m_highlightAction.c_str(), m_highlightParam.c_str() );
		}
		else if(!bAvailable)
		{
			// disabled
			FrontEndUtils::AddButton( pPlayer, m_caption.c_str(), "@menu_tooltip_custom_equipment_na", (m_actions.size()>0)?m_actions[0].m_action.c_str():"", (m_actions.size()>0)?m_actions[0].m_param.c_str():"", true, m_highlightAction.c_str(), m_highlightParam.c_str() );
		}
		else
		{
			inherited::Announce(pPlayer);	//CMenuButtonNewDisplay
		}
	}
}


//////////////////////////////////////////////////////////////////////////

bool CMenuButtonPii::ShouldAnnounce()
{
	bool shouldShow = false;

	CDLCManager * pDLCMgr = g_pGame->GetDLCManager();
	if (pDLCMgr)
	{
		shouldShow = !pDLCMgr->IsPIIEntitlementSet ();
	}

	return shouldShow && CMenuButton::ShouldAnnounce();
}
