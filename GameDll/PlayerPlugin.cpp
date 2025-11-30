#include "StdAfx.h"
#include "PlayerPlugin.h"
#include "Player.h"
#include "GameCVars.h"
#include "PlayerPluginEventDistributor.h"

#if PLAYER_PLUGIN_DEBUGGING
AUTOENUM_BUILDNAMEARRAY(CPlayerPlugin::s_playerPluginEventNames, PlayerPluginEventList);
#endif

CPlayerPlugin::CPlayerPlugin()
{
	m_ownerPlayer = NULL;
	m_entered = false;
	m_InRequiredSuitMode = false;
	m_requiredSuitMode = eNanoSuitMultiplayerMappedMode_Last;
}

CPlayerPlugin::~CPlayerPlugin()
{
	CRY_ASSERT_MESSAGE(!m_entered, ("[PLAYER PLUG-IN] <%s %s \"%s\"> %s", m_ownerPlayer->IsClient() ? "Local" : "Remote", m_ownerPlayer->GetEntity()->GetClass()->GetName(), m_ownerPlayer->GetEntity()->GetName(), string().Format("Player plug-in is being destroyed without having been shut down cleanly!").c_str()));
	CRY_ASSERT_MESSAGE(!m_InRequiredSuitMode, ("[PLAYER PLUG-IN] <%s %s \"%s\"> %s", m_ownerPlayer->IsClient() ? "Local" : "Remote", m_ownerPlayer->GetEntity()->GetClass()->GetName(), m_ownerPlayer->GetEntity()->GetName(), string().Format("Player plug-in being destroyed without having been told it's no longer active!").c_str()));
}

void CPlayerPlugin::SetIsNowActive(bool nowOn)
{
	if (nowOn != m_InRequiredSuitMode)
	{
		PlayerPluginAssert (m_entered, "Shouldn't activate/deactivate a player plug-in which hasn't been entered!");
		m_InRequiredSuitMode = nowOn;
		InformActiveHasChanged();
	}
}

void CPlayerPlugin::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	PlayerPluginLog ("Entering");
	PlayerPluginAssert(m_entered == false, "Entering a player plug-in which is entered already!");
	PlayerPluginAssert(m_InRequiredSuitMode == false, "Already active even though only just being entered!");

	m_entered = true;

	HandleEvent(EPE_Reset);

	const SNanoSuitGameParameters& suitParams = m_ownerPlayer->GetActorSuitGameParameters();

	ENanoSuitState suitState = suitParams.GetState();
	HandleEvent(EPE_ChangedSuitState, &suitState);

	if(InRequiredSuitMode())
	{
		ENanoSuitMode suitMode = suitParams.GetMode();
		HandleEvent(EPE_ChangedSuitMode, &suitMode);
	}

	pEventDist->RegisterEvents(this, EPE_ChangedSuitMode, EPE_ChangedSuitState);
}

void CPlayerPlugin::Leave()
{
	CPlayerPluginEventDistributor* pEventDist = m_ownerPlayer->GetPlayerPluginEventDistributor();
	pEventDist->UnregisterReceiver(this);

	PlayerPluginLog ("Leaving");
	PlayerPluginAssert(m_entered == true, "Leaving a player plug-in which is not entered!");
	SetIsNowActive(false);
	m_entered = false;
}

void CPlayerPlugin::HandleEvent(EPlayerPlugInEvent theEvent, void * data)
{
	switch(theEvent)
	{
		case EPE_ChangedSuitMode:
		case EPE_ChangedSuitState:
		{
			const SNanoSuitGameParameters& nanosuitParams = m_ownerPlayer->GetActorSuitGameParameters();
			if( m_requiredSuitMode == eNanoSuitMultiplayerMappedMode_Last || m_requiredSuitMode == nanosuitParams.GetMultiplayerMappedMode() )
			{
				SetIsNowActive(true);
			}
			else
			{
				SetIsNowActive(false);
			}

			break;
		}
	}
}

void CPlayerPlugin::SetRequiredSuitMode(ENanoSuitMultiplayerMappedMode suitMode)
{
	m_requiredSuitMode = suitMode;
}

const void* CPlayerPlugin::DefaultData(EPlayerPlugInData dataType)
{
	const static bool  m_defaultBool  = false;
	const static float m_defaultFloat = 0.0f;
	const static float m_defaultFloatOne = 1.0f;
	const static int   m_defaultInt = 0;

	switch(dataType)
	{
		case EPD_ProximityDistance:
		case EPD_PhantomTimeToKill:
		case EPD_SilentFeetRange:
		case EPD_ECMRange:
		case EPD_CloakAwarenessTimeFromUnCloak:
		case EPD_ElectronicInterferenceAmount:
		case EPD_CounterMeasuresEffectAmount:
		case EPD_GetCloakTimeDelay:
		case EPD_SuperChargeTime:
		{
			return &m_defaultFloat;
		}
		case EPD_GetCloakBlendSpeedScale:
		{
			return &m_defaultFloatOne;
		}
		case EPD_Stamp:
		case EPD_MuteFootsteps:
		case EPD_MuteJumping:
		case EPD_SuitBoostActive:
		case EPD_ActivatableTeamPerk:
		case EPD_IgnoreRadarJammed:
		{
			return &m_defaultBool;
		}
		case EPD_SuperChargesCounter:
		{
			return &m_defaultInt;
		}
	}

	CRY_ASSERT_MESSAGE(NULL, "We always want to provide default data");
	return NULL;
}

