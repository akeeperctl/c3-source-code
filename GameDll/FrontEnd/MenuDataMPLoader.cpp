#include "StdAfx.h"

#include "FrontEnd/MenuDataMPLoader.h"
#include "FrontEnd/MenuDataMPLoaderTasks.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/ProfileOptions.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "FrontEnd/FrontEndDefines.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Squad/SquadManager.h"
#include "Network/Lobby/GameBrowser.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "GameCVars.h"
#include "Utility/GameSerialKeyFileUtils.h"
#include "Utility/CryWatch.h"
#include "PlayerProgression.h"
#include "SkillAssessments.h"
#include "DLCManager.h"

CMenuMultiplayerLoader *CMenuMultiplayerLoader::s_pLoader=NULL;

//////////////////////////////////////////////////////////////////////////

CMenuMultiplayerLoader::CMenuMultiplayerLoader() : m_timer(0.f), m_lobbyService(eCLS_Online) 
{
	assert(!s_pLoader);
	s_pLoader=this;

	m_currentState = eMPLS_InitTasks;
	m_requiredSynchronousTasks = 0;
	m_optionalSynchronousTasks = 0;

	m_pStatusText = NULL;
	m_pRoot = NULL;

	for(int i = 0; i < EMPLT_Size; i++)
	{
		m_tasks[i] = NewTask((EMPLoaderTasks) i);
	}
}

CMenuMultiplayerLoader::~CMenuMultiplayerLoader()
{
	if (s_pLoader==this)
	{
		s_pLoader=NULL;
	}
	for(int i = 0; i < EMPLT_Size; i++)
	{
		SAFE_DELETE(m_tasks[i]);
	}
}

void CMenuMultiplayerLoader::Initialize(const XmlNodeRef paramNode)
{
}

void CMenuMultiplayerLoader::Announce(IFlashPlayer* pPlayer)
{
	// Start state
	m_currentState = eMPLS_InitTasks;
	m_timer = 0.f;
	m_lobbyService = gEnv->pNetwork->GetLobby()->GetLobbyServiceType();

	pPlayer->Advance(0.f);

	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("LoadingSpinner.StatusText"), m_pStatusText);
	FE_FLASHVAROBJ_REG(pFlashPlayer, "_root", m_pRoot);

	m_pStatusText->SetText("@ui_menu_mp_loading_status_start");
}

void CMenuMultiplayerLoader::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pStatusText);
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);

	CancelAllTasks();
}


void CMenuMultiplayerLoader::CancelAllTasks()
{
	for(int i = 0; i < EMPLT_Size; i++)
	{
		if(m_tasks[i])
		{
			m_tasks[i]->Cancel();
		}
	}

	m_requiredSynchronousTasks = 0;
	m_optionalSynchronousTasks = 0;
}

void CMenuMultiplayerLoader::Update(float frameTime)
{
	if (!m_pRoot) // Don't start ticking until the UI is loaded.
	{
		CryLog("Waiting for MP Loader UI to be loaded");
		return;
	}

	if (m_currentState!=eMPLS_CheckForSerial)
	{
		m_timer += frameTime;
	}

#if !defined(_RELEASE)
	if(g_pGame->GetHUD()->GetCVars()->menu_debugWatches)
	{
		CryWatch("CMenuMultiplayerLoader curState:%d timer:%f", (int)m_currentState, m_timer);
	}
#endif
	
	if (m_currentState != eMPLS_Error)
	{
		ECryLobbyService lobbyService = gEnv->pNetwork->GetLobby()->GetLobbyServiceType();
		if (lobbyService != m_lobbyService)
		{
			HandleError(eCLE_InternalError, true);
			// Start again? SetState(eMPLS_Start)
		}

		if ((m_currentState!=eMPLS_End) && (m_timer > g_pGameCVars->g_mpLoaderScreenMaxTime)) // Must bail if taking too long, TRC fail
		{
			CryLog("CMenuMultiplayerLoader taking too long to complete, returning to main menu");

			CryLog("    CurrentState:%d MP Loader Tasks:", (int)m_currentState);
			for(int i = 0; i < EMPLT_Size; i++)
			{
				CryLog("    %d type:%d %s state:%d", i, (int)m_tasks[i]->GetTaskType(), (m_tasks[i]->GetStatus()==IMenuMultiplayerLoaderTask::ES_Complete)?"COMPLETE":"NOT COMPLETE", (int)m_tasks[i]->GetStatus());
			}

			HandleError(eCLE_InternalError, true);
		}
	}

	switch(m_currentState)
	{
	case eMPLS_InitTasks:
		{
			// this is enforcing a 1-frame stall so that we can process
			// any system events that have come in, i.e. sign-out, before starting
			// the mp loader
			SetState(eMPLS_Start);
		}
		break;
	case eMPLS_Start:
		{
			// Start online checks
			if (m_lobbyService == eCLS_Online)
			{
				bool bCheckForSerial = false;

#if USE_CRYLOBBY_GAMESPY
				const char* serial = g_pGameCVars ? g_pGameCVars->g_gamespy_cdkey->GetString() : NULL;
				bCheckForSerial  = (!serial || serial[0] == 0);
#endif
				if (bCheckForSerial)
				{
					SetState(eMPLS_CheckForSerial);
				}
				else
				{
					SetState(eMPLS_RequiredSynchronousTasks);
				}
			}
			else if (m_lobbyService == eCLS_LAN)
			{
				SetState(eMPLS_End);
			}
			else
			{
				CRY_ASSERT_MESSAGE(0, "Unknown Lobby Service");
				HandleError(eCLE_InternalError, true);
			}
		}
		break;
	case eMPLS_RequiredSynchronousTasks:
		{
			for (int i = 0; i < EMPLT_Size; ++ i)
			{
				if (m_tasks[i]->GetStatus() == IMenuMultiplayerLoaderTask::ES_Running)
				{
					m_tasks[i]->Update();
				}
			}
		}
		break;
	case eMPLS_CheckInviteStatus:
		{
			CGame::EInviteAcceptedState inviteState = g_pGame->GetInviteAcceptedState();
			if (inviteState)
			{
				CRY_ASSERT(inviteState <= CGame::eIAS_WaitForInitOnline);

				if(inviteState == CGame::eIAS_WaitForInitOnline || inviteState == CGame::eIAS_WaitForSquadManagerEnabled)	// need to wait for the invite state machine to be in the correct place before allowing it to move forward
				{
					SetState(eMPLS_InitSquad);
				}
			}
			else
			{
				SetState(eMPLS_InitSquad);
			}
		}
		break;
	case eMPLS_InitSquad:
		{
			// Wait for a squad being created
			if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
			{
				if (pSquadManager->InSquad() && !pSquadManager->IsLeavingSquad())
				{
					if (m_optionalSynchronousTasks==0)
					{
						SetState(eMPLS_End);
					}
					else
					{
						SetState(eMPLS_OptionalSynchronousTasks);
					}
				}
				else if (pSquadManager->SquadCreateFailed())
				{
					HandleError(eCLE_InternalError, true);
				}
			}
		}
		break;
	case eMPLS_OptionalSynchronousTasks:
		if (m_optionalSynchronousTasks==0)
		{
			SetState(eMPLS_End);
		}
		else if (m_timer>g_pGameCVars->g_mpLoaderScreenMaxTimeSoftLimit)
		{
			// time out remaining optional tasks
#if !defined(_RELEASE)
			CryLog("Timing out optional MP loading tasks that are still running:");
			for (int i = 0; i < EMPLT_Size; i++)
			{
				IMenuMultiplayerLoaderTask::EStatus		state=m_tasks[i]->GetStatus();
				if (state!=IMenuMultiplayerLoaderTask::ES_Error && state!=IMenuMultiplayerLoaderTask::ES_Complete && state!=IMenuMultiplayerLoaderTask::ES_Cancelled)
				{
					CryLog("    type:%d state:%d", (int)m_tasks[i]->GetTaskType(), (int)m_tasks[i]->GetStatus());
				}
			}
#endif
			SetState(eMPLS_End);
		}
		break;
	}
}

//-------------------------------------------------------------------------
void CMenuMultiplayerLoader::OnCommand(const char* command, const char* param)
{
#if USE_CRYLOBBY_GAMESPY
	if (stricmp(command, "mp_loader_serial_update") == 0)
	{
		if (m_currentState == eMPLS_CheckForSerial)
		{
			SetState(eMPLS_RequiredSynchronousTasks);
		}
	}
	else if (stricmp(command, "mp_loader_serial_cancel") == 0)
	{ 
		HandleError(eCLE_CDKeyUnknown, false);
	}
#endif
}

void CMenuMultiplayerLoader::SetState(EMPLoaderStates newState)
{
	CryLog("MultiplayerLoader : SetState newState:%d", (int)newState);
	assert(newState != m_currentState);

	m_currentState = newState;

	switch(newState)
	{
	case eMPLS_CheckForSerial:
		{
			g_pGame->GetWarnings()->AddInputFieldWarning("SerialEnter", g_pGame->GetFlashMenu(), FE_SOLID_SHIELD_MAX_LENGTH, NULL, FE_SOLID_SHEILD_INPUT_RESTRICT);
		}
		break;
	case eMPLS_RequiredSynchronousTasks:
		{
			StartTask(EMPLT_CheckPrivileges);
			StartTask(EMPLT_LoadOnlineAttributes);
			StartTask(EMPLT_RequestGameDataPatch);
			StartTask(EMPLT_CheckPurchaseHistory);
			StartTask(EMPLT_RequestChallengeConfig);
#if USE_CRYLOBBY_GAMESPY
			StartTask(EMPLT_GetUserCredentials);
#endif
		}
		break;
	case eMPLS_InitSquad:
		{
			CGame::EInviteAcceptedState inviteState = g_pGame->GetInviteAcceptedState();
			const bool allowJoinMultipleSessions = gEnv->pNetwork->GetLobby()->GetLobbyServiceFlag(m_lobbyService, eCLSF_AllowMultipleSessions);

			if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
			{
				const bool allowSquadCreate = true;
				pSquadManager->Enable(allowJoinMultipleSessions, allowSquadCreate); // Start creating squad
			}

			if (m_pStatusText)
			{
				m_pStatusText->SetText("@ui_menu_mp_loading_status_squad");
			}
		}
		break;
	case eMPLS_Error:
		{
			if (m_pStatusText)
			{
				m_pStatusText->SetText("@ui_menu_mp_loading_status_error");
			}
		}
		break;
	case eMPLS_End:
		{
			bool bSaved = false;
			
#if USE_CRYLOBBY_GAMESPY
			// Save Serial, as at this point it is valid 
			if (IPlayerProfileManager *pPlayerProfileManager = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
			{
				const char *user = pPlayerProfileManager->GetCurrentUser();
				if(IPlayerProfile *pProfile = pPlayerProfileManager->GetCurrentProfile(user))
				{
					const char* serial = g_pGameCVars ? g_pGameCVars->g_gamespy_cdkey->GetString() : NULL;
					if (GameSerialKeyFileUtils::VerifySerialSyntax(serial))
					{
						string profileSerial = serial;
						pProfile->SetAttribute("GameSpy.serial", profileSerial); 
						IPlayerProfileManager::EProfileOperationResult result;
						pPlayerProfileManager->SaveProfile(user, result, ePR_Options);
						bSaved = true;
					}
				}
			}
#endif
		
			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			if (pProfileOptions && pProfileOptions->ShouldDeferredMPSave())
			{
				if (!bSaved)	// Might of already saved above
				{
					pProfileOptions->SaveProfile(ePR_All);
				}
				pProfileOptions->SetDeferredMPSave(false);
			}

			bool bShowingChatRestrictedMessage = false;
			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			pFlashMenu->CheckChatRestricted(bShowingChatRestrictedMessage);

			//work out if we should show PII Screen
			bool gotoLobbyScreen = true;

#if USE_BLAZE && ! defined(DEDICATED_SERVER)
			const ECryLobbyService lobbyService = gEnv->pNetwork->GetLobby()->GetLobbyServiceType();
			if( lobbyService == eCLS_Online )
			{
				COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
				const char *pSetting = pOnlineProfileManager->GetSetting( ONLINE_PROFILE_SETTING_PII_SEEN );
				//if setting doesn't exist or is false
				bool showScreen = ! pSetting || stricmp( pSetting, "0" ) == 0;
#if !defined(_RELEASE)
				if( g_pGameCVars->menu_forceShowPii )
				{
					showScreen = true;
				}
#endif
				if( showScreen )
				{
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "pii_optin");
					gotoLobbyScreen = false;
				}
			}
#endif //USE_BLAZE && ! defined(DEDICATED_SERVER)

			if( gotoLobbyScreen )
			{
				if( CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub() )
				{
					pMPMenu->GoToCurrentLobbyServiceScreen(); // go to correct lobby service screen - play_online or play_lan
				}
			}

			if (CDataPatchDownloader * pPatchDownloader = g_pGame->GetDataPatchDownloader())
			{
				//For debugging, load a patch like so: pPatchDownloader->LoadPatchFromFile("D:\\builds\\C3UK\\C3\\datapatch.xml");
				CDownloadableResourcePtr pRes = pPatchDownloader->GetDownloadableResource();
				if (pRes && pRes->GetState() == CDownloadableResource::k_dataAvailable)
				{
					pPatchDownloader->SetPatchingEnabled(true);
				}
				else
				{
					pPatchDownloader->CancelDownload();
				}
			}
			g_pGame->InitPatchableModules(true);

			//now that skill assessments exist, init presales and update unlocks
			CPlayerProgression* pProgression = CPlayerProgression::GetInstance();
			pProgression->OnFinishMPLoading();
			
#if USE_BLAZE
			//Update perk tiers etc. from skill assessments now we have loaded
			CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();
			if( pSkillAssessments )
			{
				SCrysis3AssessmentStats *pStats = CPersistantStats::GetInstance()->GetClientRemoteStats()->GetAssessmentStats();
				if (pStats)
				{
					pSkillAssessments->ReadAssessmentStats(pStats);
				}
				pSkillAssessments->UpdateAllAssessments();
				pSkillAssessments->RemoveAllSetsNewDisplays();
			}
			else
			{
				CryLog( "CMenuMultiplayerLoader::SetState eMPLS_End Panic! Skill assessments don't exist yet for unlocking" );
			}
#endif

			//clean up new state flags (we've just loaded)
			if( CDogTagProgression* pDogtags = CDogTagProgression::GetInstance() )
			{
				for( int iStyle = CDogtag::SStyle::general; iStyle < CDogtag::SStyle::NUM; iStyle++ )
				{
					pDogtags->RemoveViewedUINewDisplaysForStyle( (CDogtag::SStyle::EEnum)iStyle );
				}
			}

			pProgression->RemoveUINewDisplayFlags( FLASHMENUBUTTON_NEW_DISPLAY_FLAGS_ALL );
						
	
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if (pChallengeManager)
			{
				pChallengeManager->MPLoaderComplete();
			}

			CGame::EInviteAcceptedState inviteState = g_pGame->GetInviteAcceptedState();
			if (inviteState && !bShowingChatRestrictedMessage)
			{
				CRY_ASSERT_MESSAGE(inviteState==CGame::eIAS_WaitForInitOnline || inviteState == CGame::eIAS_WaitForSquadManagerEnabled,"Trying to join squad, invite is in an incorrect state");

				g_pGame->SetInviteAcceptedState(CGame::eIAS_Accept);
			}
		}
		break;
	};
}

bool CMenuMultiplayerLoader::HandleError(ECryLobbyError error, bool genericFatalFail)
{
	CryLog("MultiplayerLoader : HandleError %d", (int)error);

	CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
	if (pErrorHandling)
	{
		const unsigned int deviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		const bool bIsSignedIn = (deviceIndex != IPlatformOS::Unknown_User) && GetISystem()->GetPlatformOS()->UserIsSignedIn(deviceIndex);

		CErrorHandling::EFatalError disconnectError = CErrorHandling::eFE_GeneralMPLoaderError;

		if (bIsSignedIn)
		{
			if (genericFatalFail)
			{
				// MP Loader fatally failed, send a generic error
				disconnectError = CErrorHandling::eFE_CannotConnectToMultiplayer;
			}
			else
			{
				disconnectError = CErrorHandling::GetFatalErrorFromLobbyError(error);
			}
		}

		if(g_pGame->GetInviteAcceptedState() != CGame::eIAS_None)
		{
			g_pGame->InvalidateInviteData();
		}

		if (bIsSignedIn)
		{
			pErrorHandling->OnFatalError(disconnectError);
		}

		CancelAllTasks();
		if (m_currentState != eMPLS_Error)
		{
			SetState(eMPLS_Error);
		}

		return false;
	}

	return true;
}

IMenuMultiplayerLoaderTask* CMenuMultiplayerLoader::NewTask(EMPLoaderTasks task)
{
#define RETURN_NEW_LOADER_TASK(LoaderType, required)\
	IMenuMultiplayerLoaderTask* pTask = new LoaderType(this, required); \
	CRY_ASSERT(pTask); \
	CRY_ASSERT(pTask->GetTaskType() == task); \
	CRY_ASSERT(pTask->GetCompleteText()); \
	CRY_ASSERT(pTask->IsRequired() == required); \
	return pTask;

	switch (task)
	{
	case EMPLT_CheckPrivileges:
		{
			RETURN_NEW_LOADER_TASK(CCheckPrivilegesTask, true);
		}
		break;
	case EMPLT_LoadOnlineAttributes:
		{
			RETURN_NEW_LOADER_TASK(CLoadOnlineAttributesTask, true);
		}
		break;
	case EMPLT_RequestGameDataPatch:
		{
			RETURN_NEW_LOADER_TASK(CRequestGameDataPatch, false);
		}
		break;
	case EMPLT_CheckPurchaseHistory:
		{
			RETURN_NEW_LOADER_TASK(CCheckPurchaseHistoryTask, true);
		}
		break;
	case EMPLT_RequestChallengeConfig:
		{
			RETURN_NEW_LOADER_TASK(CRequestChallengeManagerDownloadConfig, false);
		}
		break;
#if USE_CRYLOBBY_GAMESPY
	case EMPLT_GetUserCredentials:
		{
			RETURN_NEW_LOADER_TASK(CGetUserCredentialsTask, true);
		}
		break;
#endif
	default:
		{
			CRY_ASSERT(0);
		}
		break;
	}

	return NULL;


#undef RETURN_NEW_LOADER_TASK
}

void CMenuMultiplayerLoader::StartTask(EMPLoaderTasks task)
{
	if(m_tasks[task]->IsRequired())
	{
		m_requiredSynchronousTasks++;
	}
	else
	{
		m_optionalSynchronousTasks++;
	}
	m_tasks[task]->Start();
}

void CMenuMultiplayerLoader::OnTaskComplete(IMenuMultiplayerLoaderTask* pTask)
{
	if(m_pStatusText)
	{
		m_pStatusText->SetText(pTask->GetCompleteText());
	}
	
	OnTaskEnded(pTask);
}

void CMenuMultiplayerLoader::OnTaskError(IMenuMultiplayerLoaderTask* pTask, ECryLobbyError error, bool genericFatalFail)
{
	HandleError(error, genericFatalFail);
	OnTaskEnded(pTask);
}

void CMenuMultiplayerLoader::OnTaskEnded(IMenuMultiplayerLoaderTask* pTask)
{
	if(pTask->IsRequired())
	{
		m_requiredSynchronousTasks--;

		if (m_requiredSynchronousTasks==0)
		{
			SetState(eMPLS_CheckInviteStatus);
		}
	}
	else
	{
		m_optionalSynchronousTasks--;
	}
}
