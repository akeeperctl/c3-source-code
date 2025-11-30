// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance: Linked Effect.
// ====
// ==== Support class for the Mastermind Module Instance to render effects 
// ==== between 2 world-space positions.
// ====
//


#pragma once

#if !defined(MastermindInstanceLinkedEffect_h)
#define MastermindInstanceLinkedEffect_h

#include "../../MastermindConfig.h"

#include "smartptr.h"
#include "LightningBolt.h"


namespace Mastermind
{


#if !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)

// An effect that will be rendered between 2 entities.
class MastermindInstanceLinkedEffect
{
public:

	MastermindInstanceLinkedEffect();
	~MastermindInstanceLinkedEffect();

	// Configuration:
	void                                   SetParticleEffectName(const char* particleFileName);

	// Life-cycle:
	void                                   Update();
	void                                   ReleaseAll();

	// Control:
	void                                   BetweenPoints(const Vec3& startPos, const Vec3& endPos);
	void                                   StopEmitter();
	

private:

	// Pointer to the particle effect (NULL if none).
	typedef _smart_ptr<IParticleEffect> TParticleEffectPtr;
	TParticleEffectPtr                     m_ParticleEffect;

	// Pointer to the particle emitter (will be manually reference counted)
	// (NULL if there is none).
	IParticleEmitter*                      m_ParticleEmitter;


private:

	// Resource management:
	IParticleEmitter*                      GetParticleEmitter(const Vec3& startPos);
	inline void                            ReleaseParticleEffect();
	inline void                            ReleaseParticleEmitter();	
};


#else


class MastermindModuleInstanceConfigLightningEffect;


// An effect that will be rendered between 2 entities.
class MastermindInstanceLinkedEffect
{
public:

	MastermindInstanceLinkedEffect();
	~MastermindInstanceLinkedEffect();

	// Configuration:
	void                                   SetLightningEffect(const MastermindModuleInstanceConfigLightningEffect* effectConfig);

	// Life-cycle:
	void                                   Update();
	void                                   ReleaseAll();

	// Control:
	void                                   BetweenPoints(const Vec3& startPos, const Vec3& endPos);
	void                                   StopEmitter();


private:

	// The lightning spark ID (-1 if none).
	CLightningGameEffect::TIndex           m_LightningID;

	// The lighting effect configuration (NULL if not initialized yet).
	const MastermindModuleInstanceConfigLightningEffect* m_EffectConfig;

	// The amount of time left before we should restart the particle (>= 0.0f) (in seconds).
	float                                  m_RestartDelay;
};


#endif

}; // namespace Mastermind


#endif // !defined(MastermindInstanceLinkedEffect_h)