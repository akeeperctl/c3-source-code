#include "StdAfx.h"

#include "FrontEnd/MenuDataMPServerList.h"
#include "FrontEnd/MenuDataPlaylists.h"
#include "IFlashPlayer.h"
#include "HUD/HUDUtils.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/UIServerList.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "PlaylistManager.h"
#include "ILevelSystem.h"
#include "IGameRulesSystem.h"
#include "TypeInfo_impl.h"

#include "DLCManager.h"


//////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////////

CMenuServerlistFilterDropDown::CMenuServerlistFilterDropDown()
{
	m_doUpdate = false;
	m_filterType = CUIServerList::eSLFT_Invalid;
}


CMenuServerlistFilterDropDown::~CMenuServerlistFilterDropDown()
{
}


void CMenuServerlistFilterDropDown::Announce(IFlashPlayer* pFlashPlayer)
{
	if (m_filterType == CUIServerList::eSLFT_Invalid)
	{
		CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
		CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
		if (pServerList)
		{
			m_filterType = pServerList->GetFilterTypeByName(m_dropDownId.c_str());
		}
	}
}

void CMenuServerlistFilterDropDown::AnnounceDropDownCurrentValue()
{
	CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
	CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
	if (pServerList)
	{
		const char* startValue = pServerList->GetServerFilterDataString(m_filterType);
		m_object->Invoke1("SelectOptionByValue", SFlashVarValue(startValue));
	}
}


void CMenuServerlistFilterDropDown::Update(float frameTime)
{
	inherited::Update(frameTime);

	if (m_doUpdate && m_announced)
	{
		AnnounceDropDown();

		m_doUpdate = false;
	}
}

void CMenuServerlistFilterDropDown::OnCommand(const char* command, const char* param)
{
	if (stricmp("mp_serverlist_filters_updated", command) == 0)
	{
		m_doUpdate = true;
	}
	else
	{
		inherited::OnCommand(command, param);
	}
}

void CMenuServerlistFilterDropDown::SelectedOption(const char* option)
{
	CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
	CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
	if (pServerList)
	{
		pServerList->SetServerFilterData(m_filterType, option);
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuVariantServerlistFilterDropDown::AnnounceDropDownOptions()
{
	SFlashVarValue pAllArgs[] = { "@ui_serverlist_any", "" };
	m_object->Invoke("AddOption", pAllArgs, ARRAY_COUNT(pAllArgs));

	CPlaylistManager *pPlaylistMgr = g_pGame->GetPlaylistManager();
	CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
	CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
	if (pServerList != NULL && pPlaylistMgr != NULL)
	{
		const char *currentGameMode = pServerList->GetServerFilterDataString(CUIServerList::eSLFT_GameType);

		if (currentGameMode == NULL || currentGameMode[0] == 0)
		{
			const CPlaylistManager::TVariantsVec& allVariants = pPlaylistMgr->GetVariants();

			const int numVariants = allVariants.size();
			for (int i = 0; i < numVariants; ++i)
			{
				const SGameVariant *pVariant = &allVariants[i];

				SFlashVarValue pArgs[] = { pVariant->m_localName.c_str(), pVariant->m_name.c_str() };
				m_object->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
			}
		}
		else
		{
			CPlaylistManager::TVariantsPtrVec supportedVariants;
			pPlaylistMgr->GetVariantsForGameMode(currentGameMode, supportedVariants);

			const int numVariants = supportedVariants.size();
			for (int i = 0; i < numVariants; ++i)
			{
				const SGameVariant *pVariant = supportedVariants[i];

				SFlashVarValue pArgs[] = { pVariant->m_localName.c_str(), pVariant->m_name.c_str() };
				m_object->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////


void CMenuMapListServerlistFilterDropDown::AnnounceDropDownOptions()
{
	SFlashVarValue pAllArgs[] = { "@ui_serverlist_all", "" };
	m_object->Invoke("AddOption", pAllArgs, ARRAY_COUNT(pAllArgs));

	IGameRulesSystem *pGameRulesSystem = gEnv->pGame->GetIGameFramework()->GetIGameRulesSystem();
	ILevelSystem *pLevelSystem = gEnv->pGame->GetIGameFramework()->GetILevelSystem();

	CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
	CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
	if (pServerList != NULL && pGameRulesSystem != NULL && pLevelSystem != NULL)
	{
		CMenuMPLevelList::TLevelButtonInfo levelList;

		const char *currentGameMode = pServerList->GetServerFilterDataString(CUIServerList::eSLFT_GameType);

		bool allGameModes = (!currentGameMode || currentGameMode[0] == 0);

		const int levelCount = pLevelSystem->GetLevelCount();
		for (int i=0; i<levelCount; ++i) 
		{
			ILevelInfo *pLevelInfo = pLevelSystem->GetLevelInfo(i);
			if (pLevelInfo && (allGameModes || pLevelInfo->SupportsGameType(currentGameMode)))
			{
				if (allGameModes)
				{
					// If no gamemode is set it needs to look in the right dirs for maps. All gamemodes should have the same map locations so just use InstantAction.. 
					currentGameMode = "InstantAction";
				}

				int j=0;
				const char *loc=0;
				while(loc=pGameRulesSystem->GetGameRulesLevelLocation(currentGameMode, j++))
				{
					// Check the level is in a valid gamemode directory
					if (strnicmp(loc, pLevelInfo->GetName(), strlen(loc))==0)
					{
						//also need to check we have DLC for level
						CDLCManager* pDLCManager = g_pGame->GetDLCManager();
						int requiredDlCs = pDLCManager->GetRequiredDLCsForLevel( pLevelInfo->GetName() );

						if( requiredDlCs == 0 || pDLCManager->MeetsDLCRequirements( requiredDlCs, pDLCManager->GetLoadedDLCs() ) )
						{
							CryFixedStringT<128> displayName = pLevelInfo->GetDisplayName();
							if (displayName.empty())
							{
								displayName = pLevelInfo->GetName();
							}
							displayName = CHUDUtils::LocalizeString(displayName.c_str());

							levelList.push_back(CMenuMPLevelList::SLevelButtonInfo(displayName.c_str(), pLevelInfo->GetName(), requiredDlCs));
						}
					}
				}
			}
		}



		std::sort(levelList.begin(), levelList.end(), CMenuMPLevelList::SLevelButtonInfo::Compare);

		const int levelButtonCount = levelList.size();
		for(int i = 0; i < levelButtonCount; i++)
		{
			const CMenuMPLevelList::SLevelButtonInfo& info = levelList[i];
			SFlashVarValue pArgs[] = { info.m_displayName.c_str(), info.m_infoName };
			m_object->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
		}

	}
}

//////////////////////////////////////////////////////////////////////////

CMenuServerlistFilterCheckBox::CMenuServerlistFilterCheckBox()
{
	m_filterType = CUIServerList::eSLFT_Invalid;
	m_object = NULL;
	m_announced = false;
}


CMenuServerlistFilterCheckBox::~CMenuServerlistFilterCheckBox()
{
}

void CMenuServerlistFilterCheckBox::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_path = paramNode->getAttr("path");
		m_filterTypeString = paramNode->getAttr("id");
		m_caption = paramNode->getAttr("caption");
	}
}


void CMenuServerlistFilterCheckBox::Announce(IFlashPlayer* pFlashPlayer)
{
	if (m_filterType == CUIServerList::eSLFT_Invalid)
	{
		CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
		CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
		if (pServerList)
		{
			m_filterType = pServerList->GetFilterTypeByName(m_filterTypeString.c_str());
		}
	}
}

void CMenuServerlistFilterCheckBox::AnnounceCheckBox()
{
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();
	FE_FLASHVAROBJ_REG(pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("%s"),m_path.c_str()).c_str(), m_object);

	m_object->SetMember("CaptionText", SFlashVarValue(m_caption.c_str()));
	m_object->SetMember("CheckBoxId", SFlashVarValue(m_filterTypeString.c_str()));

	CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
	CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
	if (pServerList)
	{
		int startValue = pServerList->GetServerFilterDataInt(m_filterType);
		SFlashVarValue pArgs[] = { startValue, false };
		m_object->Invoke("SetValue", pArgs, ARRAY_COUNT(pArgs));
	}

	m_announced = true;
}


void CMenuServerlistFilterCheckBox::Close()
{
	inherited::Close();

	m_announced = false;

	FE_FLASHOBJ_SAFERELEASE(m_object);
}

void CMenuServerlistFilterCheckBox::OnCommand(const char* command, const char* param)
{
	if (stricmp("mp_subscreen_loaded", command) == 0)
	{
		AnnounceCheckBox();
	}
	else if (stricmp("mp_checkbox_changed", command) == 0)
	{
		if (m_announced)
		{
			char checkBoxId[32];
			size_t sizeRead = cry_copyStringUntilFindChar(checkBoxId, param, sizeof(checkBoxId), '|');
			if (sizeRead>0 && stricmp(checkBoxId, m_filterTypeString.c_str())==0)
			{
				int checkValue = atoi(param+sizeRead);

				CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
				CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
				if (pServerList)
				{
					pServerList->SetServerFilterData(m_filterType, checkValue);
				}
			}
		}
	}
	else if (stricmp("mp_serverlist_filters_updated", command) == 0)
	{
		if (m_announced)
		{
			AnnounceCheckBox();
		}
	}
}


//////////////////////////////////////////////////////////////////////////

CMenuServerlistFilterTextField::CMenuServerlistFilterTextField()
{
	m_filterType = CUIServerList::eSLFT_Invalid;
	m_maxChars = 32;
	m_object = NULL;
	m_doUpdate;
	m_announced = false;
}


CMenuServerlistFilterTextField::~CMenuServerlistFilterTextField()
{
}

void CMenuServerlistFilterTextField::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_path = paramNode->getAttr("path");
		m_filterTypeString = paramNode->getAttr("id");
		m_caption = paramNode->getAttr("caption");

		paramNode->getAttr("maxChars", m_maxChars);
	}
}


void CMenuServerlistFilterTextField::Announce(IFlashPlayer* pFlashPlayer)
{
	if (m_filterType == CUIServerList::eSLFT_Invalid)
	{
		CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
		CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
		if (pServerList)
		{
			m_filterType = pServerList->GetFilterTypeByName(m_filterTypeString.c_str());
		}
	}
}

void CMenuServerlistFilterTextField::AnnounceTextField()
{
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();
	FE_FLASHVAROBJ_REG(pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("%s"),m_path.c_str()).c_str(), m_object);

	m_object->SetMember("CaptionText", SFlashVarValue(m_caption.c_str()));
	m_object->SetMember("TextFieldId", SFlashVarValue(m_filterTypeString.c_str()));
	m_object->Invoke1("SetMaxChars", SFlashVarValue(m_maxChars));

	CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
	CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
	if (pServerList)
	{
		const char* startValue = pServerList->GetServerFilterDataString(m_filterType);
		m_object->Invoke1("SetFilterText", SFlashVarValue(startValue));
	}

	m_announced = true;
}

void CMenuServerlistFilterTextField::Update(float frameTime)
{
	inherited::Update(frameTime);

	if (m_doUpdate && m_announced)
	{
		CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
		CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
		if (pServerList)
		{
			const char* currentValue = pServerList->GetServerFilterDataString(m_filterType);
			m_object->Invoke1("SetFilterText", SFlashVarValue(currentValue));
		}

		m_doUpdate = false;
	}
}

void CMenuServerlistFilterTextField::Close()
{
	inherited::Close();

	m_announced = false;

	FE_FLASHOBJ_SAFERELEASE(m_object);
}

void CMenuServerlistFilterTextField::OnCommand(const char* command, const char* param)
{
	if (stricmp("mp_subscreen_loaded", command) == 0)
	{
		AnnounceTextField();
	}
	else if (stricmp("mp_textfield_changed", command) == 0)
	{
		if (m_announced)
		{
			char textFieldId[32];
			size_t sizeRead = cry_copyStringUntilFindChar(textFieldId, param, sizeof(textFieldId), '|');
			if (sizeRead>0 && stricmp(textFieldId, m_filterTypeString.c_str())==0)
			{
				const char* text = (param+sizeRead);

				CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
				CUIServerList *pServerList = pMPMenuHub ? pMPMenuHub->GetServerListUI() : NULL;
				if (pServerList)
				{
					pServerList->SetServerFilterData(m_filterType, text);
				}
			}
		}
	}
	else if (stricmp("mp_serverlist_filters_updated", command) == 0)
	{
		m_doUpdate = true;
	}
}

//////////////////////////////////////////////////////////////////////////
