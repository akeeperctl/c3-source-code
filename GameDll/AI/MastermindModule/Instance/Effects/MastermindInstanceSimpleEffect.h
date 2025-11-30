// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance: Simple Effect.
// ====
// ==== Support class for the Mastermind Module Instance to render a simple
// ==== effect.
// ====
//


#pragma once

#if !defined(MastermindInstanceSimpleEffect_h)
#define MastermindInstanceSimpleEffect_h


#include "smartptr.h"


namespace Mastermind
{


// A simple effect that will be rendered at a position in the world.
class MastermindInstanceSimpleEffect
{
public:

	MastermindInstanceSimpleEffect();
	~MastermindInstanceSimpleEffect();

	// Configuration:
	void                                   SetParticleEffectName(const char* particleFileName);

	// Life-cycle:
	void                                   Update();
	void                                   ReleaseAll();

	// Control:
	void                                   SetPosition(const Vec3& pos);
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


}; // namespace Mastermind


#endif // !defined(MastermindInstanceSimpleEffect_h)