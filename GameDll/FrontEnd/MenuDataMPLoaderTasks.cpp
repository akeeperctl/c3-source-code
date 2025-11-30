
#include "StdAfx.h"

#include "FrontEnd/MenuDataMPLoaderTasks.h"
#include "GameCVars.h"
#include "MyCrysis.h"
#include "ICrySignIn.h"
#include "PersistantStats.h"
#include "DLCManager.h"
#include "Challenges/ChallengeManager.h"

/////////////////////////////////////////
IMenuMultiplayerLoaderTask::IMenuMultiplayerLoaderTask(CMenuMultiplayerLoader* pLoader, const bool required)
{
	m_pLoader = pLoader;
	m_status = ES_NotStarted;
	m_required = required;
}

//---------------------------------------
IMenuMultiplayerLoaderTask::~IMenuMultiplayerLoaderTask()
{
	m_pLoader = NULL;
}

//---------------------------------------
void IMenuMultiplayerLoaderTask::Start()
{
	m_status = ES_Running;
}

//---------------------------------------
void IMenuMultiplayerLoaderTask::Cancel()
{
	m_status = ES_Cancelled;
}

//---------------------------------------
const IMenuMultiplayerLoaderTask::EStatus IMenuMultiplayerLoaderTask::GetStatus() const
{
	return m_status;
}

//---------------------------------------
const bool IMenuMultiplayerLoaderTask::IsRequired() const
{
	return m_required;
}

//---------------------------------------
void IMenuMultiplayerLoaderTask::OnCompleted()
{
	// guard against double completion calls from loader tasks - it throws the task counts out of whack
	if (m_status!=ES_Complete && m_status!=ES_Error)
	{
		m_status = ES_Complete;
		m_pLoader->OnTaskComplete(this);
	}
}

//---------------------------------------
void IMenuMultiplayerLoaderTask::OnError(ECryLobbyError error, bool genericFatalFail)
{
	// guard against double completion calls from loader tasks - it throws the task counts out of whack
	if (m_status!=ES_Complete && m_status!=ES_Error)
	{
		m_status = ES_Error;
		m_pLoader->OnTaskError(this, error, genericFatalFail);
	}
}

/////////////////////////////////////////
CCheckPrivilegesTask::CCheckPrivilegesTask(CMenuMultiplayerLoader* pLoader, const bool required) : IMenuMultiplayerLoaderTask(pLoader, required)
{
	m_lobbyTaskID = CryLobbyInvalidTaskID;
}

//---------------------------------------
void CCheckPrivilegesTask::Start()
{
	IMenuMultiplayerLoaderTask::Start();

	unsigned int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	ECryLobbyError error = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserPrivileges(userIndex, &m_lobbyTaskID, CCheckPrivilegesTask::UserPrivilegeCallback, this);
	if(error != eCLE_Success)
	{
		OnError(error, true);
	}
}

//---------------------------------------
void CCheckPrivilegesTask::Cancel()
{
	if (m_lobbyTaskID!=CryLobbyInvalidTaskID)
	{
		gEnv->pNetwork->GetLobby()->GetLobbyService()->CancelTask(m_lobbyTaskID);
		m_lobbyTaskID = CryLobbyInvalidTaskID;
	}

	IMenuMultiplayerLoaderTask::Cancel();
}

//---------------------------------------
void CCheckPrivilegesTask::UserPrivilegeCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 privilege, void* pArg)
{
	CryLog("CCheckPrivilegesTask::UserPrivilegeCallback error:%d", error);

	CCheckPrivilegesTask *pTask = static_cast<CCheckPrivilegesTask*>(pArg);
	if (pTask->m_lobbyTaskID == taskID)
	{
		pTask->m_lobbyTaskID = CryLobbyInvalidTaskID;
	}

	if (error == eCLE_Success)
	{
		// Consoles set the CLPF_BlockMultiplayerSessons only on errors that should block multiplayer, so error on eCLE_InsufficientPrivileges.
		if(privilege & CLPF_BlockMultiplayerSessons)
		{
			pTask->OnError(eCLE_InsufficientPrivileges, false);
		}
		else
		{
			pTask->OnCompleted();
		}
	}
	else
	{
		pTask->OnError(error, true);
	}
}


/////////////////////////////////////////
CLoadOnlineAttributesTask::CLoadOnlineAttributesTask(CMenuMultiplayerLoader* pLoader, const bool required) : IMenuMultiplayerLoaderTask(pLoader, required)
{
#if !USE_BLAZE
	IPlayerProfileManager *pManager = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pManager)
	{
		pManager->AddOnlineAttributesListener(this);
	}
#endif
}

//---------------------------------------
CLoadOnlineAttributesTask::~CLoadOnlineAttributesTask()
{
#if USE_BLAZE
	COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
	if (pOnlineProfileManager)
	{
		pOnlineProfileManager->RemoveListener(this);
	}
#else
	IPlayerProfileManager *pManager = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pManager)
	{
		pManager->RemoveOnlineAttributesListener(this);
	}
#endif
}

//---------------------------------------
void CLoadOnlineAttributesTask::Start()
{
	IMenuMultiplayerLoaderTask::Start();

#if USE_BLAZE
	m_bProfileLoaded = false;

	COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
	pOnlineProfileManager->AddListener(this, "CLoadOnlineAttributesTask");
	pOnlineProfileManager->DownloadProfile();

	g_pGame->GetPersistantStats()->LoadOnlineStats();
#else
	IPlayerProfileManager *pProfileManager = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pProfileManager)
	{
		IOnlineAttributesListener::EState state = eOAS_None;
		pProfileManager->GetOnlineAttributesState(IOnlineAttributesListener::eOAE_Register, state);

		CRY_ASSERT(state == IOnlineAttributesListener::eOAS_Success || state == IOnlineAttributesListener::eOAS_Processing);

		//Already been done - let us continue
		if(state == IOnlineAttributesListener::eOAS_Success)
		{
			pProfileManager->GetOnlineAttributesState(IOnlineAttributesListener::eOAE_Load, state);

			//If failed previously (or we haven't done it yet) - let us try again
			if(state == IOnlineAttributesListener::eOAS_Failed || state == IOnlineAttributesListener::eOAS_None)
			{
				const char* currentUser = pProfileManager->GetCurrentUser();
				IPlayerProfile *pProfile = currentUser ? pProfileManager->GetCurrentProfile(currentUser) : NULL;
				if(pProfile)
				{
					pProfileManager->LoadOnlineAttributes(pProfile);
				}
				else
				{
					OnError(eCLE_InternalError, true);
				}
			}
			//Already been done - let us continue
			else if(state == IOnlineAttributesListener::eOAS_Success)
			{
				//tell the DLC Manager this is done
				CDLCManager* pDLCMan = g_pGame->GetDLCManager();
				if( pDLCMan )
				{
					pDLCMan->OnlineAttributesRead();
				}

				OnCompleted();
			}
		}
		else
		{
			OnError(eCLE_InternalError, true);
		}
	}
	else
	{
		OnError(eCLE_InternalError, true);
	}
#endif
}

#if USE_BLAZE
//---------------------------------------
void CLoadOnlineAttributesTask::Update()
{
	if (m_bProfileLoaded)
	{
		CPersistantStats::EProfileDownloadState state = g_pGame->GetPersistantStats()->GetOnlineProfileState();
		if (state == CPersistantStats::ePDS_Done)
		{
			//tell the DLC Manager this is done
			CDLCManager* pDLCMan = g_pGame->GetDLCManager();
			if( pDLCMan )
			{
				pDLCMan->OnlineAttributesRead();
			}

			OnCompleted();
		}
		else if (state == CPersistantStats::ePDS_Failed)
		{
			OnError(eCLE_InternalError, true);
		}
	}
}

//---------------------------------------
void CLoadOnlineAttributesTask::OnOnlineProfileDownloaded()
{
	m_bProfileLoaded = true;
}

//---------------------------------------
void CLoadOnlineAttributesTask::OnOnlineProfileDownloadFailed()
{
	OnError(eCLE_InternalError, true);
}
#else
//---------------------------------------
void CLoadOnlineAttributesTask::OnlineAttributeState(IOnlineAttributesListener::EEvent event, IOnlineAttributesListener::EState state)
{
	if(state == IOnlineAttributesListener::eOAS_Success)
	{
		if(event == IOnlineAttributesListener::eOAE_Load)
		{
			//tell the DLC Manager this is done
			CDLCManager* pDLCMan = g_pGame->GetDLCManager();
			if( pDLCMan )
			{
				pDLCMan->OnlineAttributesRead();
			}

			OnCompleted();
		}
	}
	else if(state == IOnlineAttributesListener::eOAS_Failed)
	{
		OnError(eCLE_InternalError, true);
	}
}
#endif


/////////////////////////////////////////
CCheckPurchaseHistoryTask::CCheckPurchaseHistoryTask( CMenuMultiplayerLoader* pLoader, const bool required )
: IMenuMultiplayerLoaderTask(pLoader, required)
, m_historyCheckDone(false)
{
}

CCheckPurchaseHistoryTask::~CCheckPurchaseHistoryTask()
{
#if ENTITLEMENTS_AUTHORATIVE	
	CDLCManager* pDLCMan = g_pGame->GetDLCManager();
	if( pDLCMan )
	{
		pDLCMan->SetPurchaseHistoryLoadTask( NULL );
	}
#endif
}

//---------------------------------------
void CCheckPurchaseHistoryTask::Start()
{
	IMenuMultiplayerLoaderTask::Start();



#if ENTITLEMENTS_AUTHORATIVE
	//On PC, we need to get purchase history, so we know what DLC to use before going into multiplayer
	CDLCManager* pDLCMan = g_pGame->GetDLCManager();
	if( pDLCMan )
	{
		m_historyCheckDone = pDLCMan->AllowedDLCUpToDate() || pDLCMan->AllowedDLCCheckFailed();

		if( m_historyCheckDone == true )
		{
			OnCompleted();
		}
		else
		{
			//Ask DLC manager to tell us when the purchase history has been aquired
			pDLCMan->SetPurchaseHistoryLoadTask( this );
		}
	}
	else
	{
		//no DLC manager, bad
		OnError(eCLE_InternalError, true);
	}
#else
	//On consoles dlc access rights are handled differently, so nothing to check here
	m_historyCheckDone = true;
	OnCompleted();
#endif

	
}

//---------------------------------------
void CCheckPurchaseHistoryTask::DLCPurchaseHistoryStatus( bool done )
{
#if ENTITLEMENTS_AUTHORATIVE
	m_historyCheckDone = done;

	if( m_historyCheckDone == true && GetStatus() == ES_Running )
	{
		OnCompleted();
	}
#endif
}

CRequestGameDataPatch::CRequestGameDataPatch(CMenuMultiplayerLoader* pLoader, const bool required) :
	IMenuMultiplayerLoaderTask(pLoader,required)
{
}

CRequestGameDataPatch::~CRequestGameDataPatch()
{
	CRY_ASSERT_MESSAGE(m_status!=ES_Running,"tearing down MP loader task without cancelling it first - MP only partially initialized!");

	RemoveListener();
}

void CRequestGameDataPatch::RemoveListener()
{
	if (CDataPatchDownloader *pDP=g_pGame->GetDataPatchDownloader())
	{
		pDP->RemoveListener(this);
	}
}

void CRequestGameDataPatch::Start()
{
	IMenuMultiplayerLoaderTask::Start();

	if (CDataPatchDownloader *pDP=g_pGame->GetDataPatchDownloader())
	{
		CDownloadableResourcePtr pRes = pDP->GetDownloadableResource();
		if (pRes)
		{
			if (pRes->GetState() & CDownloadableResource::k_dataPermanentFailMask)
			{
				pRes->Purge();
				pRes->StartDownloading();
			}
		}
		pDP->AddListener(this);
	}
}

void CRequestGameDataPatch::OnCompleted()
{
	IMenuMultiplayerLoaderTask::OnCompleted();
}

void CRequestGameDataPatch::DataPatchAvailable()
{
	RemoveListener();

	OnCompleted();
}

void CRequestGameDataPatch::DataPatchNotAvailable()
{
	RemoveListener();

	OnCompleted();
}

void CRequestGameDataPatch::Cancel()
{
	if (m_status==ES_Running)								// this path will be taken if the game data patch download times out
	{
		if (CDataPatchDownloader *pDP=g_pGame->GetDataPatchDownloader())
		{
			pDP->CancelDownload();
		}
		if (gEnv->bMultiplayer)		// If we've left multiplayer then we'll have already initialised the modules due to entering SP
		{
			g_pGame->InitPatchableModules(true);
		}
	}

	IMenuMultiplayerLoaderTask::Cancel();
	RemoveListener();
}

//---------------------------------------

#if USE_CRYLOBBY_GAMESPY

CGetUserCredentialsTask::CGetUserCredentialsTask( CMenuMultiplayerLoader* pLoader, const bool required )
: IMenuMultiplayerLoaderTask( pLoader, required ),
	m_taskID( CryLobbyInvalidTaskID )
{
}

CGetUserCredentialsTask::~CGetUserCredentialsTask()
{
	Cancel();
}

void CGetUserCredentialsTask::Start()
{
	IMenuMultiplayerLoaderTask::Start();

	ECryLobbyError		error = eCLE_InvalidRequest;
	ICryLobby*				pLobby = gEnv->pNetwork->GetLobby();

	if ( pLobby )
	{
		ICryLobbyService*	pLobbyService = pLobby->GetLobbyService();

		if ( pLobbyService )
		{
			ICrySignIn*       pSignIn = pLobbyService->GetSignIn();

			if ( pSignIn )
			{
				unsigned int			userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

				error = pSignIn->GetUserCredentials( userIndex, &m_taskID, GetUserCredentialsCallback, this );
			}
		}
	}

	if ( error != eCLE_Success )
	{
		OnError( error, true );
	}
}

void CGetUserCredentialsTask::Cancel()
{
	if ( m_taskID != CryLobbyInvalidTaskID )
	{
		ICryLobby*				pLobby = gEnv->pNetwork->GetLobby();

		if ( pLobby )
		{
			ICryLobbyService*	pLobbyService = pLobby->GetLobbyService();

			if ( pLobbyService )
			{
				ICrySignIn*       pSignIn = pLobbyService->GetSignIn();

				if ( pSignIn )
				{
					pSignIn->CancelTask( m_taskID );
				}
			}
		}

		m_taskID = CryLobbyInvalidTaskID;
	}

	IMenuMultiplayerLoaderTask::Cancel();
}

void CGetUserCredentialsTask::OnCompleted()
{
	if (CMyCrysisManager *pMyCrysis=g_pGame->GetMyCrysisManager())
	{
		// must have successfully retrieved the user's email before we go to post their account
		// details to the telemetry server
		pMyCrysis->SetMPTelemetryCollectorAvailable(true);
	}
	
	IMenuMultiplayerLoaderTask::OnCompleted();
}

void CGetUserCredentialsTask::GetUserCredentialsCallback( CryLobbyTaskID taskID, ECryLobbyError error, uint32 user, DynArray< SUserCredential >* pCredentials, void* pArg )
{
	CGetUserCredentialsTask*	pThis = static_cast< CGetUserCredentialsTask* >( pArg );

	pThis->m_taskID = CryLobbyInvalidTaskID;

	if ( error == eCLE_Success )
	{
		DynArray< SUserCredential >::iterator end = pCredentials->end();
		DynArray< SUserCredential >::iterator it = pCredentials->begin();

		while ( ( it != end ) && ( it->type != eCLUC_Email ) )
		{
			++it;
		}

		if ( it != end )
		{
 			g_pGameCVars->g_gamespy_email->Set( it->value );
			pThis->OnCompleted();
		}
		else
		{
			pThis->OnError( error, false );
		}
	}
	else
	{
		pThis->OnError( error, false );
	}
}

#endif


CRequestChallengeManagerDownloadConfig::CRequestChallengeManagerDownloadConfig(CMenuMultiplayerLoader* pLoader, const bool required) :
IMenuMultiplayerLoaderTask(pLoader,required)
{
}

CRequestChallengeManagerDownloadConfig::~CRequestChallengeManagerDownloadConfig()
{
	CRY_ASSERT_MESSAGE(m_status!=ES_Running,"tearing down MP loader task without cancelling it first - MP only partially initialized!");

	RemoveListener();
}

void CRequestChallengeManagerDownloadConfig::RemoveListener()
{
	CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
	if (pChallengeManager)
	{
		pChallengeManager->RemoveObtainOnlineConfigListener();
	}
}

void CRequestChallengeManagerDownloadConfig::Start()
{
	IMenuMultiplayerLoaderTask::Start();

	CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
	if (pChallengeManager)
	{
		pChallengeManager->CommenceObtainOnlineConfig(this);
	}
}

void CRequestChallengeManagerDownloadConfig::OnCompleted()
{
	IMenuMultiplayerLoaderTask::OnCompleted();
}

void CRequestChallengeManagerDownloadConfig::Cancel()
{
	IMenuMultiplayerLoaderTask::Cancel();
	RemoveListener();
}

void CRequestChallengeManagerDownloadConfig::ObtainOnlineConfigCompleted()
{
	RemoveListener();
	OnCompleted();
}
