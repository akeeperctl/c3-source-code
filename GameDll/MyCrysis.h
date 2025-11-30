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

#ifndef __MYCRYSIS_H__
#define __MYCRYSIS_H__

#if !defined(_RELEASE) && defined(USER_marktu)
#define MYCRYSIS_DEBUGGING				1
#else
#define MYCRYSIS_DEBUGGING				0
#endif

#if MYCRYSIS_DEBUGGING
#define GAME_MECH									, public CGameMechanismBase
#define GAME_MECH_CONS						CGameMechanismBase("MyCrysisMgr"),
#else
#define GAME_MECH
#define GAME_MECH_CONS
#endif

#ifdef XENON
#define GATHER_PII								1
#else
#define GATHER_PII								0
#endif

#include <IPlayerProfiles.h>
#include <IPlatformOS.h>
#include "GameMechanismManager/GameMechanismBase.h"

#if GATHER_PII
#include <xonline.h>
#define PLATFORM_INTERFACE , public IPlatformOS::IPlatformListener
#else
#define PLATFORM_INTERFACE
#endif

class CMyCrysisManager : public _reference_target_t, public IPlayerProfileListener PLATFORM_INTERFACE GAME_MECH
{
	protected:
		enum ESendState
		{
			k_notSent,
			k_sending,
			k_received,
			k_failed
		};
		string													m_userEmail;
		string													m_userPass;
#if USE_CRYLOBBY_GAMESPY
		string													m_sentCDKey;
		string													m_sentUniqueNick;
#endif
		ESendState											m_sentState;
		int															m_eulaRevisionAgreedTo;
		bool														m_allowCrytekMarketing;
		bool														m_allowEAMarketing;

		enum
		{
			k_bit_waitingForEULA					= BIT(0),
			k_bit_waitingForPreferences		= BIT(1),
			k_bit_waitingForPII						= BIT(2),
			k_bit_waitingForGUID					= BIT(3),
			k_bit_waitingForMPTelemetry		= BIT(4),
			k_bit_waitingForOnlinePermissions = BIT(5),

#if GATHER_PII
			k_requiredForSend							= (k_bit_waitingForEULA|k_bit_waitingForPreferences|k_bit_waitingForGUID|k_bit_waitingForMPTelemetry|k_bit_waitingForOnlinePermissions|k_bit_waitingForPII)
#else
			k_requiredForSend							= (k_bit_waitingForEULA|k_bit_waitingForPreferences|k_bit_waitingForGUID|k_bit_waitingForMPTelemetry|k_bit_waitingForOnlinePermissions)
#endif
		};
		uint32													m_sendDependencies;

		void														CheckForSend();
		static void											AccountSubmitCallback(
																			void								*inUserData,
																			bool								inWasSuccessful,
																			const char					*pInResponseData,
																			int									inLen);

		static void											OnlineCallback(	
																			UCryLobbyEventData	eventData,
																			void								*userParam);
		virtual void										OnlineSignedIn();
		virtual void										OnlineSignedOut();

#if GATHER_PII
		// IPlatformOS
		virtual void										OnPlatformEvent(
																			const IPlatformOS::SPlatformEvent& event);
#endif

		// IPlayerProfileListener
		virtual void										SaveToProfile(
																			IPlayerProfile			*pProfile,
																			bool								online,
																			unsigned int				reason) {}
		virtual void										LoadFromProfile(
																			IPlayerProfile			*pProfile,
																			bool								online,
																			unsigned int				reason);

		void														SaveToProfile(unsigned int reason);
		void														LoadFromProfile(unsigned int reason);

		void														SendToTelemetryServer();
		void														TelemetryFailed();
		void														TelemetryReceivedOK();

#if GATHER_PII
		SUserPII												m_pii;
		EUserPIIStatus									m_piiStatus;
		void														CheckForPII();
#endif

#if MYCRYSIS_DEBUGGING
		virtual void										Update(float dt)			{ DebugUpdate(); }
		void														DebugUpdate();
#endif

#if USE_CRYLOBBY_GAMESPY
		void														CheckForGameSpyCredentialsChange();
#endif

		// do not delete directly, call Release()
		virtual													~CMyCrysisManager();

	public:
																		CMyCrysisManager();

		void														SetUserPreferences(
																			string		inUserEmail,
																			string		inUserPassword,
																			bool			inAllowCrytekMarketing,
																			bool			inAllowEAMarketing,
																			int				inEULARevisionAgreedTo);

		void														SetMPTelemetryCollectorAvailable(
																			bool			inIsAvailable);

		void														ExclusiveControllerUserChanged();
		void														SetAllowAccountPosting(
																			bool			inAllow);

		bool														HasUserAgreedToEULA(
																			int				inVersion);

		bool														VerifyEmailAddress(
																			const char *sEmail);

		bool														VerifyPassword(
																			const char *sPassword);
};

#endif // __MYCRYSIS_H__
