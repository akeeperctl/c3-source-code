#ifndef __ONLINE_PROFILE_MANAGER_H__
#define __ONLINE_PROFILE_MANAGER_H__

#include "ICryLobby.h"
#include "ICrysis3Lobby.h"

#define ONLINE_PROFILE_MAX_SETTINGS			4			// Can be increased to 8 if we need before having to modify the blaze server config

#define ONLINE_PROFILE_SETTING_LOADOUT	"loadout"
#define ONLINE_PROFILE_SETTING_ENABLE_DDC "ddc_on"

#define ONLINE_PROFILE_EXPECTED_LISTENERS_COUNT		2

class IOnlineProfileListener
{
public:
	virtual ~IOnlineProfileListener() {}

	virtual void OnOnlineProfileDownloaded() = 0;
	virtual void OnOnlineProfileDownloadFailed() = 0;
};

class COnlineProfileManager
{
public:	enum EProfileState
	{
		ePS_Initialised,
		ePS_Downloading,
		ePS_Ready,
		ePS_Failed,
	};

	COnlineProfileManager();
	~COnlineProfileManager();

	EProfileState GetState() const { return m_state; }

	void DownloadProfile();
	const char *GetSetting(const char *pKey) const;
	void SetSetting(const char *pKey, const char *pValue, bool bSave);

	void AddListener(IOnlineProfileListener *pListener, const char *who);
	void RemoveListener(IOnlineProfileListener *pListener);

private:
	struct SSetting
	{
		string m_key;
		string m_value;
	};

	typedef CryFixedArray<SSetting, ONLINE_PROFILE_MAX_SETTINGS> TSettingsArray;
	typedef CListenerSet<IOnlineProfileListener*> TProfileListenerSet;

	void SaveSetting(const char *pKey, const char *pValue);
	void LoadSetting(const char *pKey);
	void LoadAllSettings();

	void OnSettingChanged(const char *pKey, const char *pValue);
	void SetState(EProfileState state);

	static void SettingsSaveCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void SettingsLoadCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3SettingsLoadResult *pResults, uint32 numResults, void *arg);

#ifndef _RELEASE
	static void CmdSaveSetting( IConsoleCmdArgs* pArgs );
	static void CmdLoadSetting( IConsoleCmdArgs* pArgs );
	static void CmdLoadAllSettings( IConsoleCmdArgs* pArgs );

	void DeleteSetting(const char *pKey);
	static void SettingsDeleteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void CmdDeleteSetting( IConsoleCmdArgs* pArgs );
#endif

	TProfileListenerSet m_listeners;
	TSettingsArray m_settings;

	CryLobbyTaskID m_currentTaskId;
	EProfileState m_state;
};

#endif //__ONLINE_PROFILE_MANAGER_H__
