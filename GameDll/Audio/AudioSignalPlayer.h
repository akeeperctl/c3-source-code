#pragma once

#ifndef AUDIO_SIGNAL_PLAYER
#define AUDIO_SIGNAL_PLAYER

#include "GameAudio.h"


class CAudioSignalPlayer
{
private:
	struct SRunningAudioInstance
	{
		SRunningAudioInstance( const TAudioControlID _triggerId, const TAudioControlID _stopTriggerId )
			: triggerId(_triggerId)
			, stopTriggerId(_stopTriggerId)
		{

		}

		TAudioControlID triggerId;
		TAudioControlID stopTriggerId;
	};

public:
	struct SRtpcParam
	{
		SRtpcParam()
			: id(INVALID_AUDIO_CONTROL_ID)
			, value(0.0f)
		{
		}

		static SRtpcParam Create(const char* paramName, const float value);

		TAudioControlID id;
		float           value;
	};

	struct SSwitchStateParam
	{
		SSwitchStateParam()
			: id(INVALID_AUDIO_CONTROL_ID)
			, state(INVALID_AUDIO_SWITCH_STATE_ID)
		{
		}

		static SSwitchStateParam Create(const char* switchName, const char* stateName);

		TAudioControlID id;
		TAudioSwitchStateID state;
	};

	struct SPlaybackParams
	{
		void SetSwitchState( const char* switchName, const char* stateName )
		{
			switchState = SSwitchStateParam::Create(switchName, stateName);
		}

		void AddRtpc( const char* param, const float value )
		{
			if (!rtpcParams.isfull())
			{
				rtpcParams.push_back(SRtpcParam::Create(param, value));
			}
		}

		SSwitchStateParam            switchState;
		CryFixedArray<SRtpcParam, 2> rtpcParams;
	};

public:
	CAudioSignalPlayer()
	: m_audioSignalId( INVALID_AUDIOSIGNAL_ID )
	{}

	friend class CGameAudioUtils;
	
	// TODO: only Play should need the entityId param.

	SC_API void SetSignal( const char* pName );
	SC_API void SetSignalSafe( const char* pName );
	SC_API void SetSignal( TAudioSignalID signalID );
	SC_API void Play( const EntityId entityId, const SPlaybackParams& params = SPlaybackParams() );
	SC_API void SetPaused( EntityId entityID, const bool paused );
	SC_API void Stop( const EntityId entityId );
	SC_API bool IsPlaying( EntityId entityID = 0 ) const;
	SC_API void SetVolume( EntityId entityID, float vol );
	SC_API void SetRtpc( const EntityId entityID, const SRtpcParam& param );
	SC_API bool HasValidSignal() const { return m_audioSignalId!=INVALID_AUDIOSIGNAL_ID; }
	SC_API void InvalidateSignal() { SetSignal( INVALID_AUDIOSIGNAL_ID ); }
	SC_API void SetOffsetPos( EntityId entityID, const Vec3& pos );
	
	SC_API static void JustPlay( TAudioSignalID signalID, EntityId entityId = 0, const SPlaybackParams& params = SPlaybackParams() );
	SC_API static void JustPlay( const char* signal, EntityId entityId = 0, const SPlaybackParams& params = SPlaybackParams() );
	SC_API static void JustPlay( TAudioSignalID signalID, const Vec3& pos );
	SC_API static void JustPlay( const char* signal, const Vec3& pos );

	void SetCurrentSamplePos( EntityId entityID, float relativePosition );
	float GetCurrentSamplePos( EntityId entityID );

	static float GetSignalLength(TAudioSignalID signalID);
	#if GAME_AUDIO_DEBUG || defined(RELEASE_LOGGING)
	static const char* GetSignalName(TAudioSignalID signalId); // for debug purposes
	const char* GetSignalName();  // for debug purposes
	#endif

	TAudioSignalID GetSignalID() const { return m_audioSignalId; };

	void Reset();

	void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddContainer(m_playingAudioTriggers);
	}

private:	
	static bool PlayTrigger( const EntityId entityId, const TAudioControlID triggerId, const SPlaybackParams& params );
	static void PlayTrigger( const TAudioSignalID triggerId, const Vec3& position );
	void StopTrigger( const EntityId entityId, const SRunningAudioInstance& audioInstance );
	static void ExecuteCommands( EntityId entityID, const CGameAudio::CAudioSignal* pAudioSignal );
	
private:
	TAudioSignalID m_audioSignalId;
	std::vector<SRunningAudioInstance> m_playingAudioTriggers;
};

#endif
