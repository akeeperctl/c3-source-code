#ifndef __RESISTANTPERK_H__
#define __RESISTANTPERK_H__

#include "BasePerk.h"
#include "Effects/GameEffects/DeflectionGameEffect.h"
#include "Audio/AudioSignalPlayer.h" 

struct HitInfo; 

class CResistantPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CResistantPerk);

	CResistantPerk(	EPlayerPlugInEvent type, 
									const char* hitType, 
									const float* pDamageMultiplier,
									const float* pDamageMultiplierMaximum,
									const char* feedbackSignal, 
									const char* particleName, 
									const char* screenEffectLib = NULL, 
									const char* screenEffect = NULL,
									const float* pSuitOverrideR = NULL,
									const float* pSuitOverrideG = NULL,
									const float* pSuitOverrideB = NULL,
									const float* pSuitOverrideTimer = NULL);

	virtual ~CResistantPerk();

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);

	void SpawnDeflectedBullet( const HitInfo& hitInfo ) const;

	int                   m_hitTypeId;
	const float*					m_pDamageMultiplier;
	const float*					m_pDamageMultiplierMaximum;
	const float*					m_pSuitOverrideR;
	const float*					m_pSuitOverrideG;
	const float*					m_pSuitOverrideB;
	const float*					m_pSuitOverrideTimer;
	const char*						m_particleEffectName;
	CDeflectionGameEffect	m_deflectionScreenEffect;
	CAudioSignalPlayer    m_feedback;
	CAudioSignalPlayer    m_bullectDeflectedFeedback;
	EPlayerPlugInEvent		m_damageModifierType;
	const IEntityClass*		m_pDeflectionBulletClass;
	bool									m_hasScreenEffect;
	bool									m_bulletDeflectionEnabled;
	uint8									m_bulletDeflectionCounter;
};

#endif
