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


#include "StdAfx.h"

#include "MastermindInstanceSimpleEffect.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindInstanceSimpleEffect -- MastermindInstanceSimpleEffect --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindInstanceSimpleEffect::MastermindInstanceSimpleEffect() :
	m_ParticleEffect()
	, m_ParticleEmitter(NULL)
{
}



MastermindInstanceSimpleEffect::~MastermindInstanceSimpleEffect()
{
	ReleaseAll(); // Safety code.
}


// ============================================================================
//	Update the effect (if needed).
//
void MastermindInstanceSimpleEffect::Update()
{		
	if (m_ParticleEmitter != NULL)
	{
		m_ParticleEmitter->Update();
	}	
}


// ============================================================================
//	Release all resources (if needed).
//
void MastermindInstanceSimpleEffect::ReleaseAll()
{
	ReleaseParticleEffect();
	ReleaseParticleEmitter();	
}


// ============================================================================
//	Set the particle effect file name (will immediately be loaded).
//
//	In:		The particle file name (NULL or an empty string will abort!)
//
void MastermindInstanceSimpleEffect::SetParticleEffectName(const char* particleFileName)
{
	if (particleFileName == NULL)
	{
		return;
	}
	if (*particleFileName == '\0')
	{
		return;
	}

	IParticleEffect* particleEffect = gEnv->pParticleManager->FindEffect(particleFileName, "MastermindInstanceSimpleEffect::SetParticleEffect");
	if (particleEffect == NULL)
	{
		CryLog("MastermindInstanceSimpleEffect::SetParticleEffect(): Unable to load particle effect '%s'!", particleFileName);
		return;
	}

	m_ParticleEffect = particleEffect;
}


// ============================================================================
//	Show the effect at a position (this will spawn the particle emitter if 
//	needed).
//
//	In:		The world-space position of the effect.
//
void MastermindInstanceSimpleEffect::SetPosition(const Vec3& pos)
{
	IParticleEmitter* emitter = GetParticleEmitter(pos);
	if (emitter == NULL)
	{
		return;
	}

	Matrix34 matrix = Matrix34::CreateTranslationMat(pos);
	emitter->SetMatrix(matrix);
}


// ============================================================================
//	Stop the particle emitter (if needed).
//
//	This function will not release all resources so that we can quickly
//	start emitting again.
//
void MastermindInstanceSimpleEffect::StopEmitter()
{
	ReleaseParticleEmitter();
}


// ============================================================================
//	Get the particle emitter (create one if needed).
//
//	In:		The world-space start position of the effect (will be used when we
//			create the particle emitter for the first time).
//
//	Returns:	The particle emitter or NULL if none could be obtained.
//
IParticleEmitter* MastermindInstanceSimpleEffect::GetParticleEmitter(const Vec3& startPos)
{
	if (m_ParticleEmitter != NULL)
	{
		return m_ParticleEmitter;
	}

	// Create a new particle emitter now.
	if (m_ParticleEffect.get() != NULL)
	{
		Matrix34 startTransform = Matrix34::CreateTranslationMat(startPos);

		m_ParticleEmitter = m_ParticleEffect->Spawn(false, startTransform);	
		if (m_ParticleEmitter != NULL)
		{
			m_ParticleEmitter->AddRef();
			return m_ParticleEmitter;
		}		
	}

	return NULL;
}


// ============================================================================
//	Release the particle effect (if needed).
//
void MastermindInstanceSimpleEffect::ReleaseParticleEffect()
{
	m_ParticleEffect = NULL;
}


// ============================================================================
//	Release the particle emitter (if needed).
//
void MastermindInstanceSimpleEffect::ReleaseParticleEmitter()
{	
	if (m_ParticleEmitter != NULL)
	{
		gEnv->pParticleManager->DeleteEmitter(m_ParticleEmitter);
	}

	SAFE_RELEASE(m_ParticleEmitter);
}


} // namespace Mastermind