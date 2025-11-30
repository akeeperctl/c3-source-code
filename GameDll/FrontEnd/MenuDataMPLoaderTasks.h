#ifndef __MENUDATA_MP_LOADER_TASKS_H__
#define __MENUDATA_MP_LOADER_TASKS_H__

#include "FrontEnd/MenuDataMPLoader.h"
#include "ICryLobby.h"
#include "ICrySignIn.h"
#include <IPlayerProfiles.h>
#include "PlaylistManager.h"
#include "DataPatchDownloader.h"
#include "Network/OnlineProfile/OnlineProfileManager.h"
#include "Challenges/ChallengeManager.h"

/////////////////////////////////////////
class IMenuMultiplayerLoaderTask
{
public:
	enum EStatus
	{
		ES_NotStarted,
		ES_Running,
		ES_Error,
		ES_Complete,
		ES_Cancelled
	};

	IMenuMultiplayerLoaderTask(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~IMenuMultiplayerLoaderTask();

	virtual const EMPLoaderTasks GetTaskType() const = 0;
	virtual const char* GetCompleteText() const = 0;

	virtual void Start();
	virtual void Cancel();
	virtual void Update() {}

	const EStatus GetStatus() const;
	const bool IsRequired() const;

	void OnCompleted();
	void OnError(ECryLobbyError error, bool genericFatalFail);

protected:
	CMenuMultiplayerLoader* m_pLoader;
	EStatus m_status;
	bool m_required;
};

/////////////////////////////////////////
class CCheckPrivilegesTask : public IMenuMultiplayerLoaderTask
{
public:
	CCheckPrivilegesTask(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~CCheckPrivilegesTask() {}
	const EMPLoaderTasks GetTaskType() const { return EMPLT_CheckPrivileges; }
	const char* GetCompleteText() const { return "@ui_menu_mp_loading_status_privileges"; }

	void Start();
	void Cancel();

protected:
	static void UserPrivilegeCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 privilege, void* pArg);

	CryLobbyTaskID					m_lobbyTaskID;		// Only 1 at a time. Required to clear task if page is removed
};

/////////////////////////////////////////
class CRequestGameDataPatch : public IMenuMultiplayerLoaderTask, public IDataPatcherListener
{
protected:
	void RemoveListener();
	void DataPatchNotAvailable();
	void DataPatchAvailable();
public:
	CRequestGameDataPatch(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~CRequestGameDataPatch();
	const EMPLoaderTasks GetTaskType() const { return EMPLT_RequestGameDataPatch; }
	const char* GetCompleteText() const { return "@ui_menu_mp_loading_status_playlists"; }			// this string doesn't really matter + the wrong string is displayed for the outstanding tasks anyway...

	void OnCompleted();
	void Start();
	void Cancel();
};

/////////////////////////////////////////
class CLoadOnlineAttributesTask : public IMenuMultiplayerLoaderTask
#if USE_BLAZE
																	, public IOnlineProfileListener
#else
																	, public IOnlineAttributesListener
#endif
{
public:
	CLoadOnlineAttributesTask(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~CLoadOnlineAttributesTask();
	const EMPLoaderTasks GetTaskType() const { return EMPLT_LoadOnlineAttributes; }
	const char* GetCompleteText() const { return "@ui_menu_mp_loading_status_load_online_attributes"; }

	void Start();

#if USE_BLAZE
	virtual void Update();

	virtual void OnOnlineProfileDownloaded();
	virtual void OnOnlineProfileDownloadFailed();
#else
	virtual void OnlineAttributeState(IOnlineAttributesListener::EEvent event, IOnlineAttributesListener::EState newState);
#endif

private:
#if USE_BLAZE
	bool m_bProfileLoaded;
#endif
};

/////////////////////////////////////////
class CCheckPurchaseHistoryTask : public IMenuMultiplayerLoaderTask
{
public:
	CCheckPurchaseHistoryTask(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~CCheckPurchaseHistoryTask();
	const EMPLoaderTasks GetTaskType() const { return EMPLT_CheckPurchaseHistory; }
	const char* GetCompleteText() const { return "@ui_menu_mp_loading_status_privileges"; }

	void Start();

	void DLCPurchaseHistoryStatus( bool done );

protected:

	bool m_historyCheckDone;
};

/////////////////////////////////////////
class CRequestChallengeManagerDownloadConfig : public IMenuMultiplayerLoaderTask, public IChallengeConfigListener
{
protected:
	void RemoveListener();

public:
	CRequestChallengeManagerDownloadConfig(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~CRequestChallengeManagerDownloadConfig();
	const EMPLoaderTasks GetTaskType() const { return EMPLT_RequestChallengeConfig; }
	const char* GetCompleteText() const { return "@ui_menu_mp_loading_status_challenges"; }			

	void OnCompleted();
	void Start();
	void Cancel();

	// IChallengeConfigListener
	void ObtainOnlineConfigCompleted();
	// ~IChallengeConfigListener
};


/////////////////////////////////////////

#if USE_CRYLOBBY_GAMESPY

class CGetUserCredentialsTask : public IMenuMultiplayerLoaderTask
{
public:
	CGetUserCredentialsTask(CMenuMultiplayerLoader* pLoader, const bool required);
	virtual ~CGetUserCredentialsTask();
	const EMPLoaderTasks GetTaskType() const { return EMPLT_GetUserCredentials; }
	const char* GetCompleteText() const { return "@ui_menu_mp_loading_status_privileges"; }

	virtual void Start();
	virtual void Cancel();
	virtual void OnCompleted();

protected:
	
	static void GetUserCredentialsCallback( CryLobbyTaskID taskID, ECryLobbyError error, uint32 user, DynArray< SUserCredential >* pCredentials, void* pArg );

	CryLobbyTaskID	m_taskID;
};

#endif

#endif
