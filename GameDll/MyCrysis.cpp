/*************************************************************************
	Crytek Source File.
	Copyright (C), Crytek Studios, 2001-2010.
	-------------------------------------------------------------------------
	$Id$
	$DateTime$
	Description: Manager to handle MyCrysis.com related functionality

-------------------------------------------------------------------------
	History:
		- 19/11/2010 : Created by Mark Tully

 *************************************************************************/

#include "StdAfx.h"
#include "MyCrysis.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "Network/GameNetworkUtils.h"
#include "FrontEnd/ProfileOptions.h"
#include "Utility/CryWatch.h"
#include "StatsRecordingMgr.h"
#include "FrontEnd/MenuDataMPLoader.h"
#include "GameCVars.h"
#include "DLCManager.h"

// SECRET
#if defined(XENON)
#define k_enckey																	"\x4d\xf6\xa8\xc1\xe3\x2f\xd8\x5e\xd6\x44\x18\xe7\x46\x24\x06\x90\x26\xa4\x6e\x4a\xa8\x17\xe9\xc4\xb4\x4e\xe2\x15\xe5\x4e\xc9\xa8\xa7\x8b\x4e\x54\x64"
#elif defined(PS3)
#define k_enckey																	"\xa1\xb2\x2c\x57\xf9\x06\x51\xaa\xab\xb3\x22\xc0\xe0\xc3\x21\xe3\x2b\xab\x0b\x0a\xe6\x74\xa8\xbc\x97\x2a\x4e\xff\xf2\x8f\x24\xe3\x05\x16\xef\xea\x87"
#else
#define k_enckey																	"\x03\xa9\x7e\xd2\x83\xaa\x68\x08\x69\xaf\x68\x50\xc4\x45\xaf\xf2\xf4\x80\xc9\x86\x7c\xaa\x7c\x8b\x07\x7c\xf2\xca\xf1\x1e\x7a\x98\xb7\xec\xe9\xf5\x8a"
#endif
// SECRET

CMyCrysisManager::CMyCrysisManager() :
	GAME_MECH_CONS
	m_sentState(k_notSent),
	m_allowCrytekMarketing(false),
	m_allowEAMarketing(false),
	m_eulaRevisionAgreedTo(0),
	m_sendDependencies(k_requiredForSend)
{
#if GATHER_PII
	m_piiStatus=k_pii_notRequested;
	GetISystem()->GetPlatformOS()->AddListener(this,"MyCrysis");
#endif

	if (CStatsRecordingMgr *pSR=g_pGame->GetStatsRecorder())
	{
		SetAllowAccountPosting((pSR->GetSubmitPermissions()&CStatsRecordingMgr::k_submitAccounts)!=0);
	}

	gEnv->pNetwork->GetLobby()->RegisterEventInterest(eCLSE_OnlineState, CMyCrysisManager::OnlineCallback, this);
	
	ExclusiveControllerUserChanged();

	IPlayerProfileManager		*pPlayerProfileManager=g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	pPlayerProfileManager->AddListener(this,true);
}

// do not delete directly, call Release()
CMyCrysisManager::~CMyCrysisManager()
{
#if GATHER_PII
	IPlatformOS		*pOS=GetISystem()->GetPlatformOS();
	if (pOS)
	{
		pOS->RemoveListener(this);
	}
#endif
	IPlayerProfileManager		*pPlayerProfileManager=g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if (pPlayerProfileManager)
	{
		pPlayerProfileManager->RemoveListener(this);
	}
	if (gEnv->pNetwork && gEnv->pNetwork->GetLobby())
	{
		gEnv->pNetwork->GetLobby()->UnregisterEventInterest(eCLSE_OnlineState, CMyCrysisManager::OnlineCallback, this);
	}
}

void CMyCrysisManager::SetAllowAccountPosting(
	bool								inAllow)
{
	if (inAllow)
	{
		m_sendDependencies&=~k_bit_waitingForOnlinePermissions;
		CheckForSend();
	}
	else
	{
		m_sendDependencies|=k_bit_waitingForOnlinePermissions;
	}
}

void CMyCrysisManager::OnlineCallback(UCryLobbyEventData eventData, void *arg)
{
	if (eventData.pOnlineStateData)
	{
		CMyCrysisManager *pMyCrysis=static_cast<CMyCrysisManager*>(arg);
		CRY_ASSERT(eventData.pOnlineStateData->m_user < MAX_LOCAL_USERS);

		if (eventData.pOnlineStateData->m_user==g_pGame->GetExclusiveControllerDeviceIndex())
		{
			if (eventData.pOnlineStateData->m_curState==eOS_SignedIn)
			{
				pMyCrysis->OnlineSignedIn();
			}
			else if(eventData.pOnlineStateData->m_curState!=eOS_SigningIn)
			{
				pMyCrysis->OnlineSignedOut();
			}
		}
	}
}

void CMyCrysisManager::ExclusiveControllerUserChanged()
{
	CGameLobbyManager		*pLobby=g_pGame->GetGameLobbyManager();
	unsigned int				user=g_pGame->GetExclusiveControllerDeviceIndex();
	bool								signOut=true;

	if (pLobby != NULL  && user!=INVALID_CONTROLLER_INDEX)
	{
		if (pLobby->GetOnlineState(user)==eOS_SignedIn)
		{
			signOut=false;
			OnlineSignedIn();
		}
	}

	if (signOut)
	{
		OnlineSignedOut();
	}
}

void CMyCrysisManager::CheckForSend()
{
	if (m_sendDependencies==0 && m_sentState!=k_received && m_sentState!=k_sending && g_pGame->GetITelemetryCollector())
	{
		SendToTelemetryServer();
	}
}

void CMyCrysisManager::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if (!online)
	{
		LoadFromProfile(reason);
	}
}

#if GATHER_PII
void CMyCrysisManager::CheckForPII()
{
	IPlatformOS		*pOS=GetISystem()->GetPlatformOS();

	m_piiStatus=pOS->GetUserPII(g_pGame->GetExclusiveControllerDeviceIndex(),&m_pii);

	if (m_piiStatus!=k_pii_pending)
	{
		m_sendDependencies&=~k_bit_waitingForPII;
		CheckForSend();
	}
}

void CMyCrysisManager::OnPlatformEvent(
	const IPlatformOS::SPlatformEvent& event)
{
	if (event.m_eEventType==IPlatformOS::SPlatformEvent::eET_PIIRetrieved && event.m_user==g_pGame->GetExclusiveControllerDeviceIndex())
	{
		CheckForPII();
	}
}
#endif

void CMyCrysisManager::OnlineSignedIn()
{
#if !defined(DLC_LOAD_ON_CONSTRUCTION) && (!defined(XENON)  && !defined(PS3))
	// PC only - Consoles assume you are signed in already if you are in MP, PC can't as you might not be - so the PC LoadDLC is here, & the same console LoadDLC is in CGame::InitGameType MP.
	// Console version is in InitGameType because it does CRC checks which are slow, so were moved to be part of the SP->MP stall.
	CDLCManager* pDLCManager = g_pGame->GetDLCManager();
	if(pDLCManager)
	{
		pDLCManager->LoadDownloadableContent();
	}
#endif

	m_sendDependencies&=~k_bit_waitingForGUID;
	LoadFromProfile(ePR_Options);

#if GATHER_PII
	if (m_sendDependencies&k_bit_waitingForPII)
	{
		CheckForPII();
	}
#endif

	CheckForSend();
}

void CMyCrysisManager::OnlineSignedOut()
{
	m_sendDependencies|=k_bit_waitingForGUID;

#if !defined(DLC_LOAD_ON_CONSTRUCTION)
	//PC and Xbox disable DLC after this sign out acknowledgment
	CDLCManager* pDLCManager = g_pGame->GetDLCManager();
	if(pDLCManager)
	{
		pDLCManager->DisableDownloadableContent();
	}
#endif

#if GATHER_PII
	m_sendDependencies|=k_bit_waitingForPII;
	m_piiStatus=k_pii_notRequested;
#endif
}

void CMyCrysisManager::SaveToProfile(unsigned int reason)
{
	if(reason & ePR_Options)
	{
		CProfileOptions *pProfileOptions=g_pGame->GetProfileOptions();

		if (pProfileOptions)
		{
	//		pProfileOptions->SetOptionValue("MP/MyCrysis/SentPII",m_sentPIIState);
			pProfileOptions->SetOptionValue("MP/MyCrysis/SentState",(m_sentState==k_sending)?k_notSent:m_sentState);
			pProfileOptions->SetOptionValue("MP/MyCrysis/Email",m_userEmail);
			pProfileOptions->SetOptionValue("MP/MyCrysis/Password",m_userPass);
			pProfileOptions->SetOptionValue("MP/MyCrysis/ContactCrytek",m_allowCrytekMarketing);
			pProfileOptions->SetOptionValue("MP/MyCrysis/ContactEA",m_allowEAMarketing);
			pProfileOptions->SetOptionValue("MP/MyCrysis/TOSAccepted",m_eulaRevisionAgreedTo);
#if USE_CRYLOBBY_GAMESPY
			pProfileOptions->SetOptionValue("MP/MyCrysis/SentCDKey",m_sentCDKey);
			pProfileOptions->SetOptionValue("MP/MyCrysis/SentUniqueNick",m_sentUniqueNick);
#endif

			CMenuMultiplayerLoader		*pLoader=CMenuMultiplayerLoader::Get();
			if (pLoader != NULL  && pLoader->IsDeferringMPSaves())
		
			{
				pProfileOptions->SetDeferredMPSave(true);
			}
			else
			{
				pProfileOptions->SetDeferredMPSave(false);
				pProfileOptions->SaveProfile();
			}
		}
	}
}

#if USE_CRYLOBBY_GAMESPY
void CMyCrysisManager::CheckForGameSpyCredentialsChange()
{
	if (CProfileOptions *pProfileOptions=g_pGame->GetProfileOptions())
	{
		// read last sent CD key and unique nick
		m_sentCDKey=pProfileOptions->GetOptionValue("MP/MyCrysis/SentCDKey");
		m_sentUniqueNick=pProfileOptions->GetOptionValue("MP/MyCrysis/SentUniqueNick");

		bool		changed=false;

		if (m_sentCDKey!=g_pGameCVars->g_gamespy_cdkey->GetString() && *g_pGameCVars->g_gamespy_cdkey->GetString())
		{
			CryLog("CD key change - trigger resend");
			changed=true;
		}

		if (m_sentUniqueNick!=g_pGameCVars->g_gamespy_unique_nick->GetString() && *g_pGameCVars->g_gamespy_unique_nick->GetString())
		{
			CryLog("Unique nick change - trigger resend");
			changed=true;
		}

		if (m_userEmail!=g_pGameCVars->g_gamespy_email->GetString() && *g_pGameCVars->g_gamespy_email->GetString())
		{
			CryLog("Email change - trigger resend");
			changed=true;
		}

		if (m_userPass!=g_pGameCVars->g_gamespy_password->GetString() && *g_pGameCVars->g_gamespy_password->GetString())
		{
			CryLog("Password change - trigger resend");
			changed=true;
		}

		// cd key change, or we've not sent one before, trigger resend
		if (changed && m_sentState==k_received)
		{
			m_sentState=k_notSent;
		}
	}
}
#endif

void CMyCrysisManager::LoadFromProfile(unsigned int reason)
{
	if(reason & ePR_Options)
	{
		CProfileOptions *pProfileOptions=g_pGame->GetProfileOptions();

		if (pProfileOptions)
		{
			if (m_sentState!=k_sending)
			{
				// a profile load can occur mid send, which even though it is reloading the same data can cause
				// the game to resend the same account data
				// don't reset the state here. if the values loaded are different from the current game spy values
				// it will detect it next time CheckForGameSpyCredentialsChange() is called (as next time we won't be sending)
				m_sentState=ESendState(pProfileOptions->GetOptionValueAsInt("MP/MyCrysis/SentState"));
				m_userEmail=pProfileOptions->GetOptionValue("MP/MyCrysis/Email");
				m_userPass=pProfileOptions->GetOptionValue("MP/MyCrysis/Password");
				m_allowCrytekMarketing=(pProfileOptions->GetOptionValueAsInt("MP/MyCrysis/ContactCrytek")!=0);
				m_allowEAMarketing=(pProfileOptions->GetOptionValueAsInt("MP/MyCrysis/ContactEA")!=0);
				m_eulaRevisionAgreedTo=pProfileOptions->GetOptionValueAsInt("MP/MyCrysis/TOSAccepted");
#if USE_CRYLOBBY_GAMESPY
				CheckForGameSpyCredentialsChange();
#endif

				if (m_eulaRevisionAgreedTo)
				{
					m_sendDependencies&=~k_bit_waitingForEULA;
				}
				else
				{
					m_sendDependencies|=k_bit_waitingForEULA;
				}

				// On PC we don't submit the username and password via this route
				// so don't require them to be non-empty
#if defined(PS3) || defined(XENON)
				if (!m_userEmail.empty())			// empty email signifies they've never specified one to us
				{
					m_sendDependencies&=~k_bit_waitingForPreferences;
				}
				else
				{
					m_sendDependencies|=k_bit_waitingForPreferences;
				}
#else
				m_sendDependencies&=~k_bit_waitingForPreferences;
#endif

				CheckForSend();
			}
		}
	}
}

// the mp telemetry collector is configured to point to the right place etc
// the sp one is for dev only and will be null in release anyway
void CMyCrysisManager::SetMPTelemetryCollectorAvailable(
	bool				inAvailable)
{
	if (inAvailable)
	{
		m_sendDependencies&=~k_bit_waitingForMPTelemetry;
		CheckForSend();
	}
	else
	{
		m_sendDependencies|=k_bit_waitingForMPTelemetry;
	}
}

// static
void CMyCrysisManager::AccountSubmitCallback(
	void					*inUserData,
	bool					inWasSuccessful,
	const char		*pInResponseData,
	int						inLen)
{
	CMyCrysisManager		*pMgr=g_pGame->GetMyCrysisManager();

	if (pMgr)
	{
		// can't always rely on http error codes with php and time outs
		// seems sometimes apache just says 200 despite the script having not completed
		// odd
		if (inWasSuccessful && inLen>=2 && strncmp(pInResponseData,"OK",2)==0)
		{
			pMgr->TelemetryReceivedOK();
		}
		else
		{
			pMgr->TelemetryFailed();
		}
	}
}

void CMyCrysisManager::SendToTelemetryServer()
{
	CRY_ASSERT_MESSAGE(m_sentState!=k_sending,"CMyCrysisManager::SendToTelemetryServer() multiple concurrent sends attempted!");

	CTelemetryCollector		*pTC=static_cast<CTelemetryCollector*>(g_pGame->GetITelemetryCollector());

	if (pTC)
	{
		CryUserID							guid=gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());

		if (guid.IsValid())
		{
			string							guidStr;
			string							payload;
			string							pcExtraBit;

#if USE_CRYLOBBY_GAMESPY
			string							escapedCDKey(g_pGameCVars->g_gamespy_cdkey->GetString());
			string							escapedUniqueNick(g_pGameCVars->g_gamespy_unique_nick->GetString());
			GameNetworkUtils::WebSafeEscapeString(&escapedCDKey);
			GameNetworkUtils::WebSafeEscapeString(&escapedUniqueNick);
			pcExtraBit.Format(" cdkey=\"%s\" uniquenick=\"%s\"",escapedCDKey.c_str(),escapedUniqueNick.c_str());

			// record the sent values for all game spy variables so we can detect if they are changed
			// between runs and resend them
			// on PC, set user email and password from gamespy credentials
			m_sentCDKey=g_pGameCVars->g_gamespy_cdkey->GetString();
			m_sentUniqueNick=g_pGameCVars->g_gamespy_unique_nick->GetString();
			m_userEmail=g_pGameCVars->g_gamespy_email->GetString();
			m_userPass=g_pGameCVars->g_gamespy_password->GetString();
#endif

			string							escapedEmail(m_userEmail);
			string							escapedPassword(m_userPass);

#if defined(XENON)
			static const char		*k_platform="360";
#elif defined(PS3)
			static const char		*k_platform="ps3";
#elif defined(WIN32) || defined(WIN64)
			static const char		*k_platform="pc";
#elif defined(DURANGO)
			static const char		*k_platform="durango";
#elif defined(ORBIS)
			static const char		*k_platform="orbis";
#elif defined(MAC)
			static const char		*k_platform="mac";
#elif defined(LINUX)
			static const char		*k_platform="linux";
#else
			static const char		*k_platform="unknown";
#error unknown platform?
#endif

			string							pii;

#if GATHER_PII
			switch (m_piiStatus)
			{
				case k_pii_available:
					{
						SUserPII						escapedCopy(m_pii);

						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.firstName);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.lastName);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.email);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.address.street1);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.address.street2);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.address.city);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.address.district);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.address.state);
						GameNetworkUtils::WebSafeEscapeString(&escapedCopy.address.postCode);

						pii.Format("pii_result=\"available\" pii_firstName=\"%s\" pii_lastName=\"%s\" pii_email=\"%s\" pii_xboxLanguageID=\"%d\" pii_xboxCountryID=\"%d\" pii_age=\"%d\" pii_street1=\"%s\" pii_street2=\"%s\" pii_city=\"%s\" pii_district=\"%s\" pii_state=\"%s\" pii_postCode=\"%s\"",
							escapedCopy.firstName.c_str(),
							escapedCopy.lastName.c_str(),
							escapedCopy.email.c_str(),
							escapedCopy.languageId,
							escapedCopy.countryId,
							escapedCopy.age,
							escapedCopy.address.street1.c_str(),
							escapedCopy.address.street2.c_str(),
							escapedCopy.address.city.c_str(),
							escapedCopy.address.district.c_str(),
							escapedCopy.address.state.c_str(),
							escapedCopy.address.postCode.c_str());
					}
					break;

				case k_pii_notPermittedByUser:
					pii="pii_result=\"user_denied\"";
					break;

				case k_pii_notPermittedByOS:
					pii="pii_result=\"os_denied\"";
					break;

				default:
					pii="pii_result=\"error\"";
					break;
			}
#endif

			GameNetworkUtils::WebSafeEscapeString(&guidStr);
			GameNetworkUtils::WebSafeEscapeString(&escapedEmail);
			GameNetworkUtils::WebSafeEscapeString(&escapedPassword);

			guidStr=guid.get()->GetGUIDAsString().c_str();

			payload.Format("<account guid=\"%s\" email=\"%s\" allowCrytekMarketing=\"%d\" allowEAMarketing=\"%d\" eulaVersionAgreed=\"%d\" platform=\"%s\" password=\"%s\" %s%s/>",
				guidStr.c_str(),
				escapedEmail.c_str(),
				m_allowCrytekMarketing,
				m_allowEAMarketing,
				m_eulaRevisionAgreedTo,
				k_platform,
				escapedPassword.c_str(),
				pii.c_str(),
				pcExtraBit.c_str());

			ITelemetryProducer		*pProd=new CTelemetryStrProducer(payload);

			if (pProd)
			{
				ITelemetryProducer	*pNew=new CTelemetryStreamCipher(pProd,k_enckey,sizeof(k_enckey)-1);
				if (pNew)
				{
					pProd=pNew;
				}
				else
				{
					delete pProd;
					pProd=NULL;
				}
			}

			if (pProd)
			{
				AddRef();						// this will stop this mgr getting released whilst the transfer is in progress
				if (!pTC->SubmitTelemetryProducer(pProd,guidStr+".account",AccountSubmitCallback,NULL))
				{
					TelemetryFailed();
				}
				else
				{
					m_sentState=k_sending;
				}
			}
		}
	}
}

void CMyCrysisManager::TelemetryFailed()
{
	m_sentState=k_failed;
	//SaveToProfile();			// no need to save this, the saved state will already indicate that we need to resend from previously
	Release();
}

void CMyCrysisManager::TelemetryReceivedOK()
{
	m_sentState=k_received;
//	m_sentPIIState=m_piiState;
	SaveToProfile(ePR_Options);				// if this callback fires in game, it may trigger a profile save in game. if this causes problems we'll have to defer it until the front end or something
	Release();
}

void CMyCrysisManager::SetUserPreferences(
	string		inUserEmail,
	string		inUserPassword,
	bool			inAllowCrytekMarketing,
	bool			inAllowEAMarketing,
	int				inEULARevisionAgreedTo)
{
	if (m_userEmail!=inUserEmail || m_userPass!=inUserPassword || m_allowEAMarketing!=inAllowEAMarketing || m_allowCrytekMarketing!=inAllowCrytekMarketing || m_eulaRevisionAgreedTo!=inEULARevisionAgreedTo)
	{
		// new info, mark for resend
		if (m_sentState==k_received)
		{
			m_sentState=k_notSent;
		}
		else if (m_sentState==k_sending)
		{
			// TODO, consider options here, could set a flag to trigger a new send when the current send finishes?
			// seems an unlikely occurence
			CryLog("MyCrysisMgr - new user data specified but data already in transit");
		}
		m_userEmail=inUserEmail;
		m_userPass=inUserPassword;
		m_allowCrytekMarketing=inAllowCrytekMarketing;
		m_allowEAMarketing=inAllowEAMarketing;
		m_eulaRevisionAgreedTo=inEULARevisionAgreedTo;
		m_sendDependencies&=~(k_bit_waitingForPreferences);
		if (m_eulaRevisionAgreedTo)
		{
			m_sendDependencies&=~(k_bit_waitingForEULA);
		}
		else
		{
			m_sendDependencies|=k_bit_waitingForEULA;
		}
		SaveToProfile(ePR_Options);		// user preference values are already saved by UI
		CheckForSend();
	}
}

bool CMyCrysisManager::HasUserAgreedToEULA(
	int				inVersion)
{
	return inVersion<=m_eulaRevisionAgreedTo;
}

bool CMyCrysisManager::VerifyEmailAddress(
	const char *sEmail)
{
	if( sEmail == NULL )
		return false;

	//Ensure practical minimum length '<letter>@<host>.<domain>' == 5 characters
	size_t emailLen = strlen(sEmail);
	if( emailLen < 5 )
		return false;

	//Check it has the basic contents of an address, otherwise be extremely liberal
	const char *sAt = strchr( sEmail, '@' );
	const char *sDomain = strrchr( sEmail, '.' );
	if( (sAt == NULL) || (sDomain == NULL) || (sAt == sEmail) || (sAt > sDomain) || (sAt+1 == sDomain) || (sDomain == (sEmail+emailLen) ) )
	{
		return false;
	}

	return true;
}

bool CMyCrysisManager::VerifyPassword(
	const char *sPassword)
{
	if( sPassword == NULL || strlen(sPassword) == 0 )
		return false;

	size_t len = strlen(sPassword);
	bool bAllSpaces = true;
	for( uint i = 0;i<len;i++ )
	{
		if( sPassword[i] != ' ' )
		{
			bAllSpaces = false;
		}
	}
	return !bAllSpaces;
}

#if MYCRYSIS_DEBUGGING
void CMyCrysisManager::DebugUpdate()
{
	CryWatch("MyCrysisMgr : sentState = %d , email = %s, sendDeps = 0x%x",m_sentState,m_userEmail.c_str(),m_sendDependencies);
}
#endif
