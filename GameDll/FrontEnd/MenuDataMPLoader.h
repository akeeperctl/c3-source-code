#ifndef __MENUDATA_MP_LOADER_H__
#define __MENUDATA_MP_LOADER_H__

#include "FrontEnd/MenuData.h"
#include "ICryLobby.h"
//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;
class IMenuMultiplayerLoaderTask;

//////////////////////////////////////////////////////////////////////////
enum EMPLoaderTasks
{
	EMPLT_CheckPrivileges,
	EMPLT_LoadOnlineAttributes,
	EMPLT_CheckPurchaseHistory,
	EMPLT_RequestGameDataPatch,
	EMPLT_RequestChallengeConfig,
#if USE_CRYLOBBY_GAMESPY
	EMPLT_GetUserCredentials,
#endif
	EMPLT_Size
};

class CMenuMultiplayerLoader: public CMenuObject
{
public:

	enum EMPLoaderStates
	{
		eMPLS_InitTasks = 0,
		eMPLS_Start,
		eMPLS_CheckForSerial,
		eMPLS_RequiredSynchronousTasks,
		eMPLS_OptionalSynchronousTasks,
		eMPLS_CheckInviteStatus,
		eMPLS_InitSquad,
		eMPLS_End,
		eMPLS_Error,
	};

	CMenuMultiplayerLoader();
	virtual ~CMenuMultiplayerLoader();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

	void OnTaskComplete(IMenuMultiplayerLoaderTask* pTask);
	void OnTaskError(IMenuMultiplayerLoaderTask* pTask, ECryLobbyError error, bool genericFatalFail);

	static CMenuMultiplayerLoader	*Get()	{ return s_pLoader; }
	
	bool		IsDeferringMPSaves()					{ return m_currentState!=eMPLS_End; }
	
private:
	void StartTask(EMPLoaderTasks task);
	IMenuMultiplayerLoaderTask* NewTask(EMPLoaderTasks task);
	void OnTaskEnded(IMenuMultiplayerLoaderTask* pTask);
	void CancelAllTasks();

	void SetState(EMPLoaderStates newState);
	bool HandleError(ECryLobbyError error, bool genericFatalFail);

	static CMenuMultiplayerLoader	*s_pLoader;
	
	IMenuMultiplayerLoaderTask* m_tasks[EMPLT_Size];

	float										m_timer;

	EMPLoaderStates					m_currentState;
	ECryLobbyService				m_lobbyService;
	int											m_requiredSynchronousTasks;
	int											m_optionalSynchronousTasks;

	IFlashVariableObject *	m_pRoot;
	IFlashVariableObject *	m_pStatusText;
};


#endif
