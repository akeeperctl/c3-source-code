#include "StdAfx.h"
#include "OnlineProfileManager.h"

//-------------------------------------------------------------------------
COnlineProfileManager::COnlineProfileManager()
	: m_listeners(ONLINE_PROFILE_EXPECTED_LISTENERS_COUNT)
	, m_currentTaskId(CryLobbyInvalidTaskID)
	, m_state(ePS_Initialised)
{
#ifndef _RELEASE
	REGISTER_COMMAND("g_onlineProfile_saveSetting", CmdSaveSetting, VF_NULL, "");
	REGISTER_COMMAND("g_onlineProfile_loadSetting", CmdLoadSetting, VF_NULL, "");
	REGISTER_COMMAND("g_onlineProfile_loadAllSettings", CmdLoadAllSettings, VF_NULL, "");
	REGISTER_COMMAND("g_onlineProfile_deleteSetting", CmdDeleteSetting, VF_NULL, "");
#endif
}

//-------------------------------------------------------------------------
COnlineProfileManager::~COnlineProfileManager()
{
#ifndef _RELEASE
	gEnv->pConsole->RemoveCommand("g_onlineProfile_saveSetting");
	gEnv->pConsole->RemoveCommand("g_onlineProfile_loadSetting");
	gEnv->pConsole->RemoveCommand("g_onlineProfile_loadAllSettings");
	gEnv->pConsole->RemoveCommand("g_onlineProfile_deleteSetting");
#endif

	if (m_currentTaskId != CryLobbyInvalidTaskID)
	{
		ICrysis3Lobby *pCrysis3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
		ICrysis3UserSettings *pUserSettings = pCrysis3Lobby->GetUserSettings();
		pUserSettings->CancelTask(m_currentTaskId);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::DownloadProfile()
{
	LoadAllSettings();
}

//-------------------------------------------------------------------------
const char * COnlineProfileManager::GetSetting( const char *pKey ) const
{
	int numSettings = m_settings.size();
	for (int i = 0; i < numSettings; ++ i)
	{
		if (!stricmp(m_settings[i].m_key.c_str(), pKey))
		{
			return m_settings[i].m_value.c_str();
		}
	}
	return NULL;
}

//-------------------------------------------------------------------------
void COnlineProfileManager::SetSetting( const char *pKey, const char *pValue, bool bSave )
{
	OnSettingChanged(pKey, pValue);
	if (bSave)
	{
		SaveSetting(pKey, pValue);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::SaveSetting( const char *pKey, const char *pValue )
{
	CRY_ASSERT(m_currentTaskId == CryLobbyInvalidTaskID);

	ICryLobbyService * pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online);
	ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
	ICrysis3UserSettings *pUserSettings = pCrysis3Lobby->GetUserSettings();
	int user = g_pGame->GetExclusiveControllerDeviceIndex();
	ECryLobbyError result = pUserSettings->SettingsSave(user, pLobbyService->GetUserID(user), pKey, pValue, &m_currentTaskId, SettingsSaveCallback, this);
	if (result == eCLE_Success)
	{
		CryLog("Saving setting key:'%s', value:'%s'", pKey, pValue);
	}
	else
	{
		CryLog("Failed to save setting key:'%s', error=%u", pKey, result);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::LoadSetting( const char *pKey )
{
	CRY_ASSERT(m_currentTaskId == CryLobbyInvalidTaskID);

	ICryLobbyService * pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online);
	ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
	ICrysis3UserSettings *pUserSettings = pCrysis3Lobby->GetUserSettings();
	int user = g_pGame->GetExclusiveControllerDeviceIndex();
	ECryLobbyError result = pUserSettings->SettingsLoad(user, pLobbyService->GetUserID(user), pKey, &m_currentTaskId, SettingsLoadCallback, this);
	if (result == eCLE_Success)
	{
		CryLog("Loading setting key:'%s'", pKey);
	}
	else
	{
		CryLog("Failed to load setting key:'%s', error=%u", pKey, result);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::LoadAllSettings()
{
	CRY_ASSERT(m_currentTaskId == CryLobbyInvalidTaskID);

	ICryLobbyService * pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online);
	ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
	ICrysis3UserSettings *pUserSettings = pCrysis3Lobby->GetUserSettings();
	int user = g_pGame->GetExclusiveControllerDeviceIndex();
	ECryLobbyError result = pUserSettings->SettingsLoadAll(user, pLobbyService->GetUserID(user), &m_currentTaskId, SettingsLoadCallback, this);
	if (result == eCLE_Success)
	{
		CryLog("Loading all settings");
		SetState(ePS_Downloading);
	}
	else
	{
		CryLog("Failed to load all settings");
		SetState(ePS_Failed);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::OnSettingChanged( const char *pKey, const char *pValue )
{
	int numSettings = m_settings.size();
	for (int i = 0; i < numSettings; ++ i)
	{
		if (!stricmp(m_settings[i].m_key.c_str(), pKey))
		{
			m_settings[i].m_value = pValue;
			return;
		}
	}

	m_settings.push_back();
	SSetting &newSetting = m_settings[numSettings];
	newSetting.m_key = pKey;
	newSetting.m_value = pValue;
}

//-------------------------------------------------------------------------
void COnlineProfileManager::SettingsSaveCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	COnlineProfileManager *pThis = (COnlineProfileManager*) arg;

	CryLog("COnlineProfileManager::SettingsSaveCallback, result=%u", error);
	CRY_ASSERT(pThis->m_currentTaskId == taskID);
	pThis->m_currentTaskId = CryLobbyInvalidTaskID;
}

//-------------------------------------------------------------------------
void COnlineProfileManager::SettingsLoadCallback( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3SettingsLoadResult *pResults, uint32 numResults, void *arg )
{
	COnlineProfileManager *pThis = (COnlineProfileManager*) arg;

	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	CryLog("COnlineProfileManager::SettingsLoadCallback, result=%u", error);
	if (error == eCLE_Success)
	{
		for (uint32 i = 0; i < numResults; ++ i)
		{
			CryLog("  %s : %s", pResults[i].pKey, pResults[i].pValue);
			pThis->OnSettingChanged(pResults[i].pKey, pResults[i].pValue);
		}
	
		pThis->m_currentTaskId = CryLobbyInvalidTaskID;

		pThis->SetState(ePS_Ready);
	}
	else
	{
		pThis->SetState(ePS_Failed);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::SetState( EProfileState state )
{
	m_state = state;

	if (state == ePS_Ready)
	{
		for (TProfileListenerSet::Notifier notifier(m_listeners); notifier.IsValid(); notifier.Next())
		{
			notifier->OnOnlineProfileDownloaded();
		}
	}
	else if (state == ePS_Failed)
	{
		for (TProfileListenerSet::Notifier notifier(m_listeners); notifier.IsValid(); notifier.Next())
		{
			notifier->OnOnlineProfileDownloadFailed();
		}
	}
}

//------------------------------------------------------------------------
void COnlineProfileManager::AddListener(IOnlineProfileListener *pListener, const char *who)
{
	m_listeners.Add(pListener, who);
#ifndef _RELEASE
	if (m_listeners.ValidListenerCount() > ONLINE_PROFILE_EXPECTED_LISTENERS_COUNT)
	{
		CryFatalError("Too many listeners, need to up ONLINE_PROFILE_EXPECTED_LISTENERS_COUNT");
	}
#endif
}

//------------------------------------------------------------------------
void COnlineProfileManager::RemoveListener(IOnlineProfileListener *pListener)
{
	m_listeners.Remove(pListener);
}

#ifndef _RELEASE
//-------------------------------------------------------------------------
void COnlineProfileManager::CmdSaveSetting( IConsoleCmdArgs* pArgs )
{
	COnlineProfileManager *pThis = g_pGame->GetOnlineProfileManager();

	if (pArgs->GetArgCount() >= 3)
	{
		const char *pKey = pArgs->GetArg(1);
		const char *pValue = pArgs->GetArg(2);

		pThis->SaveSetting(pKey, pValue);
	}
	else
	{
		CryLogAlways("Usage: g_onlineProfile_saveSetting <key> <value>");
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::CmdLoadSetting( IConsoleCmdArgs* pArgs )
{
	COnlineProfileManager *pThis = g_pGame->GetOnlineProfileManager();
	
	if (pArgs->GetArgCount() >= 2)
	{
		const char *pKey = pArgs->GetArg(1);

		pThis->LoadSetting(pKey);
	}
	else
	{
		CryLogAlways("Usage: g_onlineProfile_loadSetting <key>");
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::CmdLoadAllSettings( IConsoleCmdArgs* pArgs )
{
	COnlineProfileManager *pThis = g_pGame->GetOnlineProfileManager();
	pThis->LoadAllSettings();
}

//-------------------------------------------------------------------------
void COnlineProfileManager::DeleteSetting( const char *pKey )
{
	CRY_ASSERT(m_currentTaskId == CryLobbyInvalidTaskID);

	ICryLobbyService * pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online);
	ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
	ICrysis3UserSettings *pUserSettings = pCrysis3Lobby->GetUserSettings();
	int user = g_pGame->GetExclusiveControllerDeviceIndex();
	ECryLobbyError result = pUserSettings->SettingsDelete(user, pLobbyService->GetUserID(user), pKey, &m_currentTaskId, SettingsDeleteCallback, this);
	if (result == eCLE_Success)
	{
		CryLog("Deleting setting key:'%s'", pKey);
	}
	else
	{
		CryLog("Failed to delete setting key:'%s', error=%u", pKey, result);
	}
}

//-------------------------------------------------------------------------
void COnlineProfileManager::SettingsDeleteCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	COnlineProfileManager *pThis = (COnlineProfileManager*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	pThis->m_currentTaskId = CryLobbyInvalidTaskID;

	CryLog("COnlineProfileManager::SettingsDeleteCallback() result=%u", error);
}

//-------------------------------------------------------------------------
void COnlineProfileManager::CmdDeleteSetting( IConsoleCmdArgs* pArgs )
{
	COnlineProfileManager *pThis = g_pGame->GetOnlineProfileManager();
	
	if (pArgs->GetArgCount() >= 2)
	{
		const char *pKey = pArgs->GetArg(1);

		pThis->DeleteSetting(pKey);
	}
	else
	{
		CryLogAlways("Usage: g_onlineProfile_deleteSetting <key>");
	}
}
#endif
