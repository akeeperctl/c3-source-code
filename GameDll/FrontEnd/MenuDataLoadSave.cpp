#include "StdAfx.h"

#include "FrontEnd/MenuDataLoadSave.h"

#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "IPlayerProfiles.h"
#include "Utility/StringUtils.h"
#include "HUD/HUDUtils.h"


//////////////////////////////////////////////////////////////////////////


CMenuLoad::CMenuLoad()
: m_object(NULL)
{
}



CMenuLoad::~CMenuLoad()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
}



void CMenuLoad::Initialize(const XmlNodeRef paramNode)
{
}


#if defined(SONY_ANTI_TAMPER_ENABLED)
	DWORD g_dwEvaluationVar1 = (DWORD)&g_dwEvaluationVar1;
	DWORD g_dwTriggerValue1 = (DWORD)&g_dwTriggerValue1; 
#endif

void CMenuLoad::Announce(IFlashPlayer* pPlayer)
{
	FE_FLASHVAROBJ_REG(pPlayer, "_root", m_object);

	IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(!pProfileMgr)
		return;

	const char* userName = pProfileMgr->GetCurrentUser();
	if(!userName || !userName[0])
		return;

	IPlayerProfile* pProfile = pProfileMgr->GetCurrentProfile(userName);
	if(!pProfile)
		return;

#if defined(SONY_ANTI_TAMPER_ENABLED) 
	//g_dwEvaluationVar1 is a global variable containing a value != to g_dwTriggerValue1 
	//an injected spotcheck will set the global variable to g_dwTriggerValue1 if a crack is detected 

	if(g_dwEvaluationVar1 == g_dwTriggerValue1) { 
		//crack detected 
		return;
	} 
#endif 

	ISaveGameEnumeratorPtr pSGE = pProfile->CreateSaveGameEnumerator();

	ISaveGameEnumerator::SGameDescription desc;	
	CryFixedStringT<64> defaultLevelCheck;

	std::vector<SSaveGameRepresentation> sortedSavegames;

	const int numSaveGames = pSGE->GetCount();
	for (int i=0; i<numSaveGames; ++i)
	{
		if (pSGE->GetDescription(i, desc))
		{
			defaultLevelCheck.Format("%s_%s_crysis%s", pProfile->GetName(), desc.metaData.levelName, CRY_SAVEGAME_FILE_EXT);
			if(!defaultLevelCheck.compare(desc.name))
				continue;

			sortedSavegames.push_back(SSaveGameRepresentation(desc.metaData.loadTime, i));
		}
	}

	std::sort(sortedSavegames.begin(), sortedSavegames.end());

	time_t time = (time_t) 0;
	wstring dateOfSaveStr;
	wstring timeOfSaveStr;
	CryFixedWStringT<32> timeAndDateOfSave;
	SFlashVarValue argsButton[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	CryFixedStringT<8> index;
	CryFixedStringT<128> cmd;
	CryFixedWStringT<128> playedTimeTooltip;
	ILocalizationManager* pLocalizationManager = gEnv->pSystem->GetLocalizationManager();
	CRY_ASSERT(pLocalizationManager != NULL);

	const int numSortedSaveGames = sortedSavegames.size();
	for (int i=0; i<numSortedSaveGames; ++i)
	{
		const SSaveGameRepresentation& save = sortedSavegames[i];
		if (pSGE->GetDescription(save.savegameIndex, desc))
		{
			time = desc.metaData.saveTime;

			pLocalizationManager->LocalizeDate(time, true, true, true, dateOfSaveStr);
			pLocalizationManager->LocalizeTime(time, true, false, timeOfSaveStr);

			index.Format("%02.0f", (float)(numSortedSaveGames - i));

			cmd.Format("%s\n%s", desc.humanName, desc.name);

			CryFixedStringT<128> saveGameName = desc.humanName;
			size_t underscoreLastPos = saveGameName.rfind('_');
			size_t underscoreFirstPos = saveGameName.find('_');
			CryFixedStringT<128> levelName = saveGameName.substr(underscoreFirstPos + 1, underscoreLastPos - underscoreFirstPos - 1);
			levelName.insert(0, "@menu_levelname_");
			levelName.MakeLower();
			CryFixedStringT<64> playedTimeStr = saveGameName.substr(underscoreLastPos + 1, saveGameName.size() - underscoreLastPos).c_str();
			double playedTime = atof(playedTimeStr.c_str());

			timeAndDateOfSave.Format(L"%s - %s", dateOfSaveStr.c_str(), timeOfSaveStr.c_str());
			playedTimeTooltip.Format(L"%s: %s", CHUDUtils::LocalizeStringW("@menu_profile_info_b1"), GetTimeStringW((float)playedTime, false, true, true));
			
			argsButton[0] = levelName.c_str();
			argsButton[1] = playedTimeTooltip.c_str();
			argsButton[2] = "load_savegame";
			argsButton[3] = cmd.c_str();
			argsButton[4] = index.c_str();
			argsButton[5] = timeAndDateOfSave.c_str();
			argsButton[6] = false;
			argsButton[7] = false;
			m_object->Invoke("addProfileButton", argsButton, 8);
		}
	}
}



void CMenuLoad::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
}



void CMenuLoad::OnCommand(const char* command, const char* param)
{
}


//////////////////////////////////////////////////////////////////////////
