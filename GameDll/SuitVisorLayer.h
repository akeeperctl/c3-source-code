/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Suit visor implementation
-------------------------------------------------------------------------
History:
- 3-2-2009: Created by Benito G.R.
- 15-4-2010: From CNanoModeTactical to CSuitVisorLayer

*************************************************************************/

#ifndef _SUIT_VISOR_LAYER_H_
#define _SUIT_VISOR_LAYER_H_

#include "NanoSuitDefs.h"
#include "Audio/AudioSignalPlayer.h"

class CNanoSuit;

class CSuitVisorLayer
{
public:

	enum EVisionMode
	{
		eVisionMode_None,
		eVisionMode_NanoVision,
		eVisionMode_HackVision,
		eVisionMode_TechVision,
		eVisionMode_Last,
	};

	enum EEnergyMode
	{
		EEnergyMode_Free,
		EEnergyMode_Normal,
	};

	CSuitVisorLayer();

	void InitWithSuit(CNanoSuit* pNanoSuit);
	void Reset();
	void ToggleVisor();
	void ToggleVisionMode();
	void DisableVisionMode();
	void ActivateVisionMode(const EVisionMode nextVisionMode, const bool playSuitVoice = true);
	void Update(float frameTime);

	void SetExclusiveVisionMode(EVisionMode mode);
	EVisionMode GetExclusiveVisionMode() const;

	bool CanActivateVisor() const;

	void AllowVisionMode(EVisionMode mode, bool allow);
	ILINE EVisionMode GetActiveVisionMode()const{return m_currentVisionMode;}
	EEnergyMode GetEnergyMode()const;

	void AllowVisor(bool allow);

	void Serialize( TSerialize ser );

	void HostMigrationForceSetVisor(bool bEnabled);

	void GetMemoryUsage(ICrySizer * s) const {s->Add(*this);}

	ILINE void DrainEnergy()
	{
		m_fVisionModeEnergy = 0.0f;

		AllowVisionMode(eVisionMode_NanoVision, false);
	}

	ILINE float GetVisionModeEnergy () const {return m_fVisionModeEnergy/kMaxVisionModeEnergy;}

	ILINE void SetInfiniteEnergy(bool bInfiniteEnergy)	{ m_bInfiniteEnergy = bInfiniteEnergy;
																												if(bInfiniteEnergy)
																													m_fVisionModeEnergy = kMaxVisionModeEnergy;
																											}
	ILINE void AllowRecharge(bool bAllow)								{ m_bRechargeAllowed = bAllow; }

private:
	const char* GetVisionModePostEffect(const EVisionMode visionMode) const;
	EVisionMode GetNextVisionMode();
	
	void OnVisionModeChangeAudioFeedback(const EVisionMode previousMode, const EVisionMode newMode, const bool playSuitVoice);

	void HandleVisorEnergy(float frameTime);

	CNanoSuit*	m_pNanoSuit;
	EVisionMode	m_currentVisionMode;

	CAudioSignalPlayer m_nanoVisionAmbience;

	static const float kMaxVisionModeEnergy;
	float m_fVisionModeEnergy;

	bool m_allowVisionMode[eVisionMode_Last];
	bool m_visorAllowed;
	bool m_bRechargeAllowed;
	bool m_bInfiniteEnergy;
};

#endif
