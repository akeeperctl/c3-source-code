#include "StdAfx.h"
#include "AudioSignalPlayer.h"
#include "Game.h"
#include "GameAudioUtils.h"

//////////////////////////////////////////////////////////////////////////

/*static*/ CAudioSignalPlayer::SRtpcParam CAudioSignalPlayer::SRtpcParam::Create(const char* paramName, const float value)
{
	SRtpcParam rtpcParam;
	gEnv->pAudioSystem->GetAudioRtpcID(paramName, rtpcParam.id);
	rtpcParam.value = value;

	return rtpcParam;
}

/*static*/ CAudioSignalPlayer::SSwitchStateParam CAudioSignalPlayer::SSwitchStateParam::Create(const char* switchName, const char* stateName)
{
	SSwitchStateParam switchParam;
	if(gEnv->pAudioSystem->GetAudioSwitchID(switchName, switchParam.id))
	{
		gEnv->pAudioSystem->GetAudioSwitchStateID(switchParam.id, stateName, switchParam.state);
	}

	return switchParam;
}

//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::Play( const EntityId entityId, const SPlaybackParams& params /*= SPlaybackParams()*/ )
{
	const CGameAudio::CAudioSignal* pAudioSignal = g_pGame->GetGameAudio()->GetAudioSignal( m_audioSignalId );
	if (!pAudioSignal)
		return;
	
	// Stop any running audio
	Stop(entityId);
	
	const size_t triggerCount = pAudioSignal->m_triggers.size();
	
	if(pAudioSignal->m_flags & CGameAudio::CAudioSignal::eF_PlayRandom)
	{
		if(triggerCount > 0)
		{
			m_playingAudioTriggers.reserve( 1 );
	
			const size_t triggerIndex = Random((uint32)triggerCount);
			const CGameAudio::CAudioTrigger& trigger = pAudioSignal->m_triggers[triggerIndex];
			if (PlayTrigger(entityId, trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), params))
			{
				SRunningAudioInstance audioInstance( trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Stop) );
				m_playingAudioTriggers.push_back(audioInstance);
			}
		}
		else
		{
			GameWarning( "AudioSignalPlayer: PlayRandom flag on but no sounds '%s'", pAudioSignal->m_signalName.c_str());
		}
	}
	else
	{
		m_playingAudioTriggers.reserve( triggerCount );
	
		for (size_t triggerIndex = 0; triggerIndex < triggerCount; ++triggerIndex)
		{
			const CGameAudio::CAudioTrigger& trigger = pAudioSignal->m_triggers[triggerIndex];
			if (PlayTrigger(entityId, trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), params))
			{
				SRunningAudioInstance audioInstance( trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Stop) );
				m_playingAudioTriggers.push_back(audioInstance);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::ExecuteCommands( EntityId entityID, const CGameAudio::CAudioSignal* pAudioSignal )
{
	if (entityID!=0 && g_pGame->GetIGameFramework()->GetClientActorId()!=entityID)
		return;
	
	uint32 numCommands = pAudioSignal->m_commands.size();
	
	for (uint32 i=0; i<numCommands; ++i)
	{
		const CGameAudio::CCommand* pCommand = pAudioSignal->m_commands[i];
		assert( pCommand && pCommand->IsACommand() );  // only good initialized commands should get into the audiosignal on load, anyway
		
		pCommand->Execute();
	}
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::Stop( const EntityId entityId )
{
	for (size_t i = 0; i < m_playingAudioTriggers.size(); ++i)
	{
		StopTrigger(entityId, m_playingAudioTriggers[i]);
	}
	
	m_playingAudioTriggers.clear();
}

//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetPaused( EntityId entityID , const bool paused)
{
	/*IEntityAudioProxy* pProxy = CGameAudioUtils::GetEntityAudioProxy( entityID );

	const size_t numSounds = m_playingSoundIDs.size();
	for (size_t s=0; s<numSounds; ++s)
	{
		ISound* pSound = GetSoundInterface( pProxy, m_playingSoundIDs[s] );
		if (pSound)
		{
			pSound->GetInterfaceExtended()->SetPaused(paused);
		}
	}*/
}

//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetSignal( const char* pName )
{
	CRY_ASSERT(pName && pName[0]);

	m_audioSignalId = g_pGame->GetGameAudio()->GetSignalID( pName );
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetSignalSafe( const char* pName )
{
	if (pName && pName[0]!=0)
		SetSignal( pName );
	else
		SetSignal( INVALID_AUDIOSIGNAL_ID );
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetSignal( TAudioSignalID signalID )
{
	m_audioSignalId = signalID;
}


//////////////////////////////////////////////////////////////////////////

bool CAudioSignalPlayer::IsPlaying( EntityId entityID ) const
{
	/*IEntityAudioProxy* pProxy = CGameAudioUtils::GetEntityAudioProxy( entityID );
		
	const size_t numSounds = m_playingSoundIDs.size();
	for (size_t s=0; s<numSounds; ++s)
	{
		ISound* pSound = GetSoundInterface( pProxy, m_playingSoundIDs[s] );
		if (pSound && pSound->IsPlaying())
			return true;
	}*/
	
	// Note: This is not totally correct. In order to do this properly we need to setup callbacks from audio system
	return (m_playingAudioTriggers.size() > 0);
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetVolume( EntityId entityID, float vol )
{
	/*IEntityAudioProxy* pProxy = CGameAudioUtils::GetEntityAudioProxy( entityID );

	const size_t numSounds = m_playingSoundIDs.size();
	for (size_t s=0; s<numSounds; ++s)
	{
		ISound* pSound = GetSoundInterface( pProxy, m_playingSoundIDs[s] );
		if (pSound)
			pSound->GetInterfaceExtended()->SetVolume( vol );
	}*/
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetOffsetPos( EntityId entityID, const Vec3& pos )
{
	/*IEntityAudioProxy* pProxy = CGameAudioUtils::GetEntityAudioProxy( entityID );
	if (pProxy)
	{
		const size_t numSounds = m_playingSoundIDs.size();
		for (size_t s=0; s<numSounds; ++s)
		{
			pProxy->SetSoundPos( m_playingSoundIDs[s], pos );
		}
	}*/
}



//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetCurrentSamplePos( EntityId entityID, float relativePosition )
{
	/*IEntityAudioProxy* pProxy = CGameAudioUtils::GetEntityAudioProxy( entityID );

	const size_t numSounds = m_playingSoundIDs.size();
	for (size_t s=0; s<numSounds; ++s)
	{
		ISound* pSound = GetSoundInterface( pProxy, m_playingSoundIDs[s] );
		if (pSound)
		{
			const unsigned int newPos = int_round((float)pSound->GetLengthMs() * relativePosition);
			pSound->GetInterfaceExtended()->SetCurrentSamplePos(newPos, true);
		}
	}*/
}


//////////////////////////////////////////////////////////////////////////

float CAudioSignalPlayer::GetCurrentSamplePos( EntityId entityID )
{
	float position = 0.0f;
	/*IEntityAudioProxy* pProxy = CGameAudioUtils::GetEntityAudioProxy( entityID );

	const size_t numSounds = m_playingSoundIDs.size();
	for (size_t s=0; s<numSounds; ++s)
	{
		ISound* pSound = GetSoundInterface( pProxy, m_playingSoundIDs[s] );
		if (pSound)
		{
			const int length = pSound->GetLengthMs();
			if(length>0)
			{
				position = ((float)pSound->GetInterfaceExtended()->GetCurrentSamplePos(true) / (float)length);
				break;
			}
		}
	}*/
	return position;
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::SetRtpc( const EntityId entityId, const SRtpcParam& param )
{
	IEntity* pOwnerEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (pOwnerEntity)
	{
		IEntityAudioProxyPtr pIEntityAudioProxy = crycomponent_cast<IEntityAudioProxyPtr>(pOwnerEntity->CreateProxy(ENTITY_PROXY_AUDIO));
		CRY_ASSERT(pIEntityAudioProxy);

		if (param.id != INVALID_AUDIO_CONTROL_ID)
		{
			pIEntityAudioProxy->SetRtpcValue(param.id, param.value);
		}
	}
}


//////////////////////////////////////////////////////////////////////////

void CAudioSignalPlayer::Reset()
{
	stl::free_container(m_playingAudioTriggers);
}


//////////////////////////////////////////////////////////////////////////
// static function, provides a way to play signals using just IDs. the limitation is that signals can only be played, not stopped.
// for signals that need the posibility to be stoped, need to use a real CAudioSignalPlayer object

void CAudioSignalPlayer::JustPlay( const char* signal, EntityId entityId /*= 0*/, const SPlaybackParams& params /*= SPlaybackParams()*/)
{
	JustPlay(g_pGame->GetGameAudio()->GetSignalID(signal), entityId, params);
}

void CAudioSignalPlayer::JustPlay( TAudioSignalID signalID, EntityId entityId /*= 0*/, const SPlaybackParams& params /*= SPlaybackParams()*/)
{
	const CGameAudio::CAudioSignal* pAudioSignal = g_pGame->GetGameAudio()->GetAudioSignal( signalID );
	if (!pAudioSignal)
		return;

	const size_t triggerCount = pAudioSignal->m_triggers.size();
	
	if(pAudioSignal->m_flags & CGameAudio::CAudioSignal::eF_PlayRandom)
	{
		if(triggerCount > 0)
		{
			const size_t triggerIndex = Random((uint32)triggerCount);
			const CGameAudio::CAudioTrigger& trigger = pAudioSignal->m_triggers[triggerIndex];
			PlayTrigger(entityId, trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), params);
		}
		else
		{
			GameWarning( "AudioSignalPlayer: PlayRandom flag on but no sounds '%s'", pAudioSignal->m_signalName.c_str());
		}
	}
	else
	{
		for (size_t triggerIndex = 0; triggerIndex < triggerCount; ++triggerIndex)
		{
			const CGameAudio::CAudioTrigger& trigger = pAudioSignal->m_triggers[triggerIndex];
			PlayTrigger(entityId, trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), params);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
// when need to play the signal at a 3D pos, but cant use an entity proxy for some reason


void CAudioSignalPlayer::JustPlay( const char* signal, const Vec3& position )
{
	JustPlay(g_pGame->GetGameAudio()->GetSignalID(signal), position);
}

void CAudioSignalPlayer::JustPlay( TAudioSignalID signalID, const Vec3& position )
{
	const CGameAudio::CAudioSignal* pAudioSignal = g_pGame->GetGameAudio()->GetAudioSignal( signalID );
	if (!pAudioSignal)
		return;

		const size_t triggerCount = pAudioSignal->m_triggers.size();
	
	if(pAudioSignal->m_flags & CGameAudio::CAudioSignal::eF_PlayRandom)
	{
		if(triggerCount > 0)
		{
			const size_t triggerIndex = Random((uint32)triggerCount);
			const CGameAudio::CAudioTrigger& trigger = pAudioSignal->m_triggers[triggerIndex];
			PlayTrigger(trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), position);
		}
		else
		{
			GameWarning( "AudioSignalPlayer: PlayRandom flag on but no sounds '%s'", pAudioSignal->m_signalName.c_str());
		}
	}
	else
	{
		for (size_t triggerIndex = 0; triggerIndex < triggerCount; ++triggerIndex)
		{
			const CGameAudio::CAudioTrigger& trigger = pAudioSignal->m_triggers[triggerIndex];
			PlayTrigger(trigger.GetTriggerId(CGameAudio::CAudioTrigger::eTT_Play), position);
		}
	}
}

namespace
{
	void ApplyPlaybackParams(IEntityAudioProxy* pIAudioProxy, const CAudioSignalPlayer::SPlaybackParams& params)
	{
		if ((params.switchState.id != INVALID_AUDIO_CONTROL_ID) && (params.switchState.state != INVALID_AUDIO_SWITCH_STATE_ID))
		{
			pIAudioProxy->SetSwitchState(params.switchState.id, params.switchState.state);
		}

		for (size_t i = 0; i < params.rtpcParams.size(); ++i)
		{
			if (params.rtpcParams[i].id != INVALID_AUDIO_CONTROL_ID)
			{
				pIAudioProxy->SetRtpcValue(params.rtpcParams[i].id, params.rtpcParams[i].value);
			}
		}
	}
}

/*static*/ bool CAudioSignalPlayer::PlayTrigger( const EntityId entityId, const TAudioControlID triggerId, const SPlaybackParams& params )
{
	IEntity* pOwnerEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (pOwnerEntity)
	{
		IEntityAudioProxyPtr pIEntityAudioProxy = crycomponent_cast<IEntityAudioProxyPtr>(pOwnerEntity->CreateProxy(ENTITY_PROXY_AUDIO));
		CRY_ASSERT(pIEntityAudioProxy);

		ApplyPlaybackParams(pIEntityAudioProxy.get(), params);

		pIEntityAudioProxy->ExecuteTrigger(triggerId, eLSM_None);

		return true;
	}
	else
	{
		// Probably a 2D sound, position does not matter
		PlayTrigger(triggerId, ZERO);

		return false;
	}
}

/*static*/ void CAudioSignalPlayer::PlayTrigger( const TAudioSignalID triggerId, const Vec3& position )
{
	IAudioProxy* pIAudioProxy = gEnv->pAudioSystem->GetFreeAudioProxy();
	if (pIAudioProxy != NULL)
	{
		pIAudioProxy->Initialize("AudioSignal");

		pIAudioProxy->SetPosition(position);
		pIAudioProxy->SetObstructionCalcType(eAOOCT_SINGLE_RAY);
		pIAudioProxy->SetCurrentEnvironments();
		pIAudioProxy->ExecuteTrigger(triggerId, eLSM_None);
	}
	SAFE_RELEASE(pIAudioProxy);
}

void CAudioSignalPlayer::StopTrigger( const EntityId entityId, const SRunningAudioInstance& audioInstance )
{
	IEntity* pOwnerEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (pOwnerEntity)
	{
		IEntityAudioProxyPtr pIEntityAudioProxy = crycomponent_cast<IEntityAudioProxyPtr>(pOwnerEntity->CreateProxy(ENTITY_PROXY_AUDIO));
		CRY_ASSERT(pIEntityAudioProxy);

		if (audioInstance.stopTriggerId != INVALID_AUDIO_CONTROL_ID)
			pIEntityAudioProxy->ExecuteTrigger(audioInstance.stopTriggerId, eLSM_None);
		else
			pIEntityAudioProxy->StopTrigger(audioInstance.triggerId);
	}
}

float CAudioSignalPlayer::GetSignalLength(TAudioSignalID signalID)
{
	float length = 0.0f;

	/*const CGameAudio::CAudioSignal* pAudioSignal = g_pGame->GetGameAudio()->GetAudioSignal( signalID );
	if(pAudioSignal)
	{
		const int soundsSize = pAudioSignal->m_sounds.size();
		for(int i = 0; i < soundsSize; i++)
		{
			const CGameAudio::CSound& sound = pAudioSignal->m_sounds[i];
			ISound* pSound = gEnv->pAudioSystem->CreateSound( sound.m_name.c_str(), sound.m_flags | FLAG_SOUND_LOAD_SYNCHRONOUSLY, 0, FLAG_SOUND_PRECACHE_UNLOAD_NOW );
			if(pSound)
			{
				length = max(pSound->GetLengthMs()/1000.0f, length);
				pSound->Stop(ESoundStopMode_AtOnce);
			}
		}
	}*/

	return length;
}

#if GAME_AUDIO_DEBUG || defined(RELEASE_LOGGING)
//////////////////////////////////////////////////////////////////////////
// for debug purposes


/*static*/ const char* CAudioSignalPlayer::GetSignalName(TAudioSignalID signalId)
{
	const CGameAudio::CAudioSignal* pAudioSignal = g_pGame->GetGameAudio()->GetAudioSignal( signalId );

	if (!pAudioSignal)
		return "NULL";
		
	return pAudioSignal->m_signalName.c_str();
}

const char* CAudioSignalPlayer::GetSignalName()
{
	return GetSignalName(m_audioSignalId);
}
#endif