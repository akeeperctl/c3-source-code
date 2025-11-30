/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description:  Contains parameterization for the suit
-------------------------------------------------------------------------
History:
- 6-11-2008: Benito G.R.

*************************************************************************/

#pragma once

#ifndef _NANOSUIT_PARAMS_H_
#define _NANOSUIT_PARAMS_H_

#include "NanoSuitDefs.h"
#include "Audio/AudioSignalPlayer.h"
#include <IForceFeedbackSystem.h>
#include <IMaterialEffects.h>
#include "BasePerk.h"
#include "Utility/CryHash.h"
#include "ItemString.h"

class CNanoSuit;
class CPlayer;

class CNanoSuitParams
{
public:

	struct SActionCost
	{
		SActionCost()
			: energyCost(0.0f)
		{
		}

		float energyCost;
	};

	struct SActionFFeedback
	{
		SActionFFeedback()
			: delay(0.0f)
			, fxId(InvalidForceFeedbackFxId)
		{

		}

		void GetMemoryUsage(ICrySizer* s) const
		{
		}

		float delay;
		ForceFeedbackFxId fxId;
	};

	struct SActionScreenFX
	{
		SActionScreenFX()
			: blendOutTime(0.0f)
			, fxId(InvalidEffectId)
		{

		}

		void GetMemoryUsage(ICrySizer* s) const
		{

		}

		float			 blendOutTime;
		TMFXEffectId	fxId;
	};

	struct SActionSound
	{
		SActionSound()
			: perkMuteSuitSoundTier(CBasePerk::eTierInvalid)
			, setTeamParam(false)
		{
		}

		CAudioSignalPlayer	audioSignals[2];
		CBasePerk::EPerkTier		perkMuteSuitSoundTier;
		bool								setTeamParam;
	};

	typedef std::pair<EPerks, SActionSound> TPerkSound;
	typedef std::vector<TPerkSound> TPerkSoundArray;

	struct SSoundChoice
	{
		SActionSound& GetBestSoundChoice( const CPlayer& ownerPlayer );
		void StopSoundsForSlot( const EntityId ownerId, const bool fpSoundsSlot );
		void StopAllSounds( const EntityId ownerId );

		void GetMemoryUsage(ICrySizer* s) const 
		{
			s->AddContainer( perkSounds );
		}

		SActionSound defaultSound;
		TPerkSoundArray perkSounds;
	};

	struct SActionCameraShake
	{
		SActionCameraShake()
			: time(0)
			, frequency(0)
			, shift(0, 0, 0)
			, rotate(0, 0, 0)
			, viewAngleAttenuation(true)
			, randomDirection(false) {}

		void GetMemoryUsage(ICrySizer* s) const {}

		Vec3		shift;
		Vec3		rotate;
		float		time;
		float		frequency;
		bool		viewAngleAttenuation;
		bool		randomDirection;
	};

	struct SNanoSuitAction
	{
		SNanoSuitAction()
		{
		}

		void GetMemoryUsage(ICrySizer* s) const
		{
			s->AddObject(screenFX);
			s->AddObject(fFeedback);
			s->AddObject(cameraShake);
			soundChoice.GetMemoryUsage(s);
		}

		SActionCost					cost;
		SActionFFeedback		fFeedback;
		SActionScreenFX			screenFX;
		SActionCameraShake	cameraShake;
		SSoundChoice				soundChoice;
	};

	struct SNanoSuitSpecialStateReadability
	{
		SNanoSuitSpecialStateReadability()
		{
		}

		void GetMemoryUsage(ICrySizer* s) const
		{
			soundChoice.GetMemoryUsage(s);
		}

		SSoundChoice soundChoice;
		SActionFFeedback ffeedBack;
	};

	struct SNanoSuitSpecialState
	{
		SNanoSuitSpecialState()
			: bAllowRestart(false)
			, bRunning(false)
			, fTime(0.0f)
			, fExternalTimer(0.0f)
			, fRunningTime(0.0f)
		{
		}
	
		void GetMemoryUsage(ICrySizer* s) const
		{
			onEnterAction.GetMemoryUsage(s);
			onLeaveAction.GetMemoryUsage(s);
			s->AddObject(readability);
		}

		SNanoSuitSpecialStateReadability readability;
		CryHashStringId onEnterAction;
		CryHashStringId onLeaveAction;

		float fTime, fExternalTimer, fRunningTime;
		bool bAllowRestart;
		bool bRunning;
	};

	struct SSuitLayerEffects
	{
		SSuitLayerEffects()
		{
			layerEffect[eNanoSuitMode_Default].Set(0.0f, 0.0f, 0.0f);
			layerEffect[eNanoSuitMode_Armor].Set(0.0f, 1.0f, 0.0f);
			layerEffect[eNanoSuitMode_Stealth].Set(0.0f, 0.0f, 0.0f);
		}

		~SSuitLayerEffects()
		{

		}

		const Vec3& GetLayerConfig(int index) const 
		{ 
			assert((index >= 0) && (index<eNanoSuitMode_Last));

			return layerEffect[index];
		}

		Vec3				layerEffect[eNanoSuitMode_Last];
	};

	struct SSuitDisruptorParams
	{
		SSuitDisruptorParams() {}

		CAudioSignalPlayer disruptorLoop;
		CAudioSignalPlayer disruptorStop;
	};

	struct SArmorParams
	{
		SArmorParams()
			: energyCostPerHitPoint(0.0f)
			, minEnergyCostPerHit(0.0f)
			, maxEnergyCostPerHit(0.0f)
		{

		}

		float energyCostPerHitPoint;
		float minEnergyCostPerHit;
		float maxEnergyCostPerHit;
	};

	struct SSuitVoiceParams
	{
		enum
		{
			Unlimited = (uint32)~0
		};

		SSuitVoiceParams()
			: maxRepetitions(Unlimited)
		{

		}

		ILINE bool IsUnlimited() const { return (maxRepetitions == Unlimited); }

		uint32 maxRepetitions;
	};

	typedef std::map<CryHashStringId, SNanoSuitAction>			TNanoSuitActions;
	typedef std::map<CryHashStringId, SNanoSuitSpecialState> TNanoSuitSpecialStates;
	typedef std::map<CryHashStringId, SActionCost>			TActionCostPresets;
	typedef std::map<CryHashStringId, SActionScreenFX>		TActionScreenFXPresets;
	typedef std::map<CryHashStringId, SActionCameraShake>	TActionCameraShakePresets;
	typedef std::set<CNanoSuit*>	TSuitOwners;

public:

	CNanoSuitParams();
	~CNanoSuitParams();

	void LoadXMLData(const char* file);
	
	ILINE bool IsDataLoaded() const { return m_dataLoaded; }
	void InvalidateData();

	ILINE const SSuitVoiceParams& GetVoiceParams() const { return m_suitVoiceParams; }

	ILINE const TNanoSuitSpecialStates& GetSuitStates() const { return m_specialStatesMap; }
	ILINE const TNanoSuitActions& GetSuitActions() const { return m_actionsMap; }
	ILINE TNanoSuitActions& GetSuitActions() { return m_actionsMap; }

	ILINE const SNanoSuitGameParameters& GetDefaultGameParams() const { return m_defaultGameParams; } 

	ILINE const SNanoSuitEnergyParams& GetModeEnergyMod(int index) const { return m_modeEnergyMods[index]; }
	ILINE const SNanoSuitProperties& GetModePropertiesMod(int index) const { return m_modePropertyMods[index]; }

	ILINE const SSuitLayerEffects& GetLayerEffectParams() const { return m_layerEffectParams; }
	ILINE const SArmorParams& GetArmorModeParams() const { return m_armorParams; }
	
	ILINE SSuitDisruptorParams& GetSuitDisruptorParams() { return m_suitDisruptorParams; }

	ILINE float GetCloakExplosionHighlightDuration() const { return m_cloakHighlightExplosionDuration; }
	ILINE float GetCloakExplosionHighlightFadeSpeed() const { return m_cloakHighlightExplosionFadeSpeed; }

	void AddNanoSuit(CNanoSuit* pNanoSuit);
	void RemoveNanoSuit(CNanoSuit* pNanoSuit);
	
	ILINE int		GetNumUsers() { return m_nanoSuitOwners.size(); }
	ILINE void	SetCanUnload(bool bCanUnload) { m_bCanUnload = bCanUnload; }

	CAudioSignalPlayer* GetEnergyBarAudioSignal() {return &m_energyBarAudio;}

	const SRendererCloakParams& GetRenderCloakParams() const { return m_renderCloakParams; }

private:

	void NotifyDataChanged();

	void ReadSuitVoiceParams(const XmlNodeRef& params);
	void ReadNanoSuitEnergyParams(const XmlNodeRef& params);
	void ReadNanoSuitGameParams(const XmlNodeRef& params);
	void ReadCostPerHitParams(const XmlNodeRef& params, SNanoSuitProperties& properties, const char* valueString);
	void ReadSuitActions(const XmlNodeRef& params);
	void ReadAction(const XmlNodeRef& params, SNanoSuitAction& action);
	void ReadSuitStates(const XmlNodeRef& params);
	void ReadState(const XmlNodeRef& params, SNanoSuitSpecialState& state);

	void ReadActionCost(const XmlNodeRef& params, SActionCost* pCost);
	void ReadActionFFeedback(const XmlNodeRef& params, SActionFFeedback* pFfeedback);
	void ReadActionScreenFx(const XmlNodeRef& params, SActionScreenFX* pScreenFx);
	void ReadActionCameraShake(const XmlNodeRef& params, SActionCameraShake* pCameraShake);
	void ReadSoundChoice(const XmlNodeRef& params, SActionSound* pActionSound);
	void ReadPerkSoundChoices(const XmlNodeRef& params, SSoundChoice* pSoundChoice);

	void ReadModeParams(ENanoSuitMode mode, const XmlNodeRef& params);
	void ReadModeEnergyMod(const XmlNodeRef& params, SNanoSuitEnergyParams& energyMod);
	void ReadModeGameParamsMod(const XmlNodeRef& params, SNanoSuitProperties& propertiesMod);
	void ReadArmorModeParams(const XmlNodeRef& params);

	void ReadCloakParams(const XmlNodeRef& params);
	void SetCloakParams(const XmlNodeRef& cloakParams);
	void ReadSuitDisruptorParams(const XmlNodeRef& params);

	void ReadPerkTier(const char* attrName, const XmlNodeRef& params, CBasePerk::EPerkTier& tier);

	void SetCVarCallbackAndValue(const char* cvarName,ConsoleVarFunc pChangeFuncCallback,const XmlNodeRef& params);

	SNanoSuitGameParameters m_defaultGameParams;

	TNanoSuitActions			m_actionsMap;
	TActionCostPresets		m_actionCostPresets;
	TActionScreenFXPresets  m_actionScreenFXPresets;
	TActionCameraShakePresets m_actionCameraShakePresets;
	TNanoSuitSpecialStates		m_specialStatesMap;

	SSuitLayerEffects			m_layerEffectParams;
	SArmorParams					m_armorParams;

	SSuitVoiceParams			m_suitVoiceParams;

	SNanoSuitEnergyParams m_modeEnergyMods[eNanoSuitMode_Last];
	SNanoSuitProperties		m_modePropertyMods[eNanoSuitMode_Last];
	SRendererCloakParams	m_renderCloakParams;

	CAudioSignalPlayer		m_energyBarAudio;

	SSuitDisruptorParams	m_suitDisruptorParams;
	
	// For suit reloading parameters
	TSuitOwners m_nanoSuitOwners;

	float	m_cloakHighlightExplosionDuration;
	float m_cloakHighlightExplosionFadeSpeed;

	bool	m_dataLoaded;		
	bool	m_bCanUnload;
};

#endif //_NANOSUIT_PARAMS_H_
