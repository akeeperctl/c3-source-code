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


#include "StdAfx.h"

#include "MastermindInstanceLinkedEffect.h"

#include "../MastermindInstanceShared.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindInstanceLinkedEffect -- MastermindInstanceLinkedEffect --
//
// ============================================================================
// ============================================================================
// ============================================================================


#if !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)

MastermindInstanceLinkedEffect::MastermindInstanceLinkedEffect() :
	m_ParticleEffect()
	, m_ParticleEmitter(NULL)
{
}



MastermindInstanceLinkedEffect::~MastermindInstanceLinkedEffect()
{
	ReleaseAll(); // Safety code.
}


// ============================================================================
//	Update the effect (if needed).
//
void MastermindInstanceLinkedEffect::Update()
{		
	if (m_ParticleEmitter != NULL)
	{
		m_ParticleEmitter->Update();
	}	
}


// ============================================================================
//	Release all resources (if needed).
//
void MastermindInstanceLinkedEffect::ReleaseAll()
{
	ReleaseParticleEffect();
	ReleaseParticleEmitter();	
}


// ============================================================================
//	Set the particle effect file name (will immediately be loaded).
//
//	In:		The particle file name (NULL or an empty string will abort!)
//
void MastermindInstanceLinkedEffect::SetParticleEffectName(const char* particleFileName)
{
	if (particleFileName == NULL)
	{
		return;
	}
	if (*particleFileName == '\0')
	{
		return;
	}

	IParticleEffect* particleEffect = gEnv->pParticleManager->FindEffect(particleFileName, "MastermindInstanceLinkedEffect::SetParticleEffect");
	if (particleEffect == NULL)
	{
		CryLog("MastermindInstanceLinkedEffect::SetParticleEffect(): Unable to load particle effect '%s'!", particleFileName);
		return;
	}

	m_ParticleEffect = particleEffect;
}


// ============================================================================
//	Show the effect between 2 points (this will spawn the particle emitter if 
//	needed).
//
//	In:		The world-space start position of the effect.
//	In:		The world-space end position of the effect.
//
void MastermindInstanceLinkedEffect::BetweenPoints(const Vec3& startPos, const Vec3& endPos)
{
	IParticleEmitter* emitter = GetParticleEmitter(startPos);
	if (emitter == NULL)
	{
		return;
	}

	Matrix34 matrix = Matrix34::CreateTranslationMat(startPos);
	emitter->SetMatrix(matrix);

	ParticleTarget target;
	target.bPriority = true;
	target.bTarget = true;
	target.fRadius = 0.0f;
	target.vTarget = endPos;
	target.vVelocity = Vec3(ZERO);
	emitter->SetTarget(target);
}


// ============================================================================
//	Stop the particle emitter (if needed).
//
//	This function will not release all resources so that we can quickly
//	start emitting again.
//
void MastermindInstanceLinkedEffect::StopEmitter()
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
IParticleEmitter* MastermindInstanceLinkedEffect::GetParticleEmitter(const Vec3& startPos)
{
	if (m_ParticleEmitter != NULL)
	{
		return m_ParticleEmitter;
	}

	// Create a new particle emitter now.
	if (m_ParticleEffect.get() != NULL)
	{
		m_ParticleEmitter = m_ParticleEffect->Spawn(QuatTS(Quat(ZERO), startPos));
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
void MastermindInstanceLinkedEffect::ReleaseParticleEffect()
{
	m_ParticleEffect = NULL;
}


// ============================================================================
//	Release the particle emitter (if needed).
//
void MastermindInstanceLinkedEffect::ReleaseParticleEmitter()
{	
	if (m_ParticleEmitter != NULL)
	{
		gEnv->pParticleManager->DeleteEmitter(m_ParticleEmitter);
	}

	SAFE_RELEASE(m_ParticleEmitter);
}


#else // !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)


MastermindInstanceLinkedEffect::MastermindInstanceLinkedEffect() :
	m_LightningID(CLightningGameEffect::TIndex(-1))
	, m_EffectConfig(NULL)
	, m_RestartDelay(0.0f)
{
}


MastermindInstanceLinkedEffect::~MastermindInstanceLinkedEffect()
{
	ReleaseAll();
}


void MastermindInstanceLinkedEffect::SetLightningEffect(const MastermindModuleInstanceConfigLightningEffect* effectConfig)
{
	StopEmitter();
	assert(effectConfig != NULL);
	m_EffectConfig = effectConfig;
}


void MastermindInstanceLinkedEffect::Update()
{
	if (m_LightningID != -1)
	{
		const float remainingDelay = m_RestartDelay - gEnv->pTimer->GetFrameTime();
		if (remainingDelay <= 0.0f)
		{
			m_RestartDelay = 0.0f;
			StopEmitter(); // Note: the effect will be restarted when needed again
			               // (so this will be during the next call to BetweenPoints()).
		}
		else
		{
			m_RestartDelay = remainingDelay;
		}
	}
}


void MastermindInstanceLinkedEffect::ReleaseAll()
{
	StopEmitter();
}


// ============================================================================
//	Show the effect between 2 points (this will spawn the particle emitter if 
//	needed).
//
//	In:		The world-space start position of the effect.
//	In:		The world-space end position of the effect.
//
void MastermindInstanceLinkedEffect::BetweenPoints(const Vec3& startPos, const Vec3& endPos)
{
	IF_UNLIKELY(g_pGame == NULL)
	{
		return;
	}
	CLightningGameEffect* lightningGameEffect = g_pGame->GetLightningGameEffect();
	IF_UNLIKELY(lightningGameEffect == NULL)
	{
		return;
	}
	
	if (m_LightningID == -1)
	{
		assert(m_EffectConfig != NULL);
		m_LightningID = lightningGameEffect->TriggerSpark(
			m_EffectConfig->m_EffectName.c_str(),
			gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(m_EffectConfig->m_MaterialName),
			CLightningGameEffect::STarget(startPos), CLightningGameEffect::STarget(endPos));
		assert(m_EffectConfig->m_MinRestartDelay <= m_EffectConfig->m_MaxRestartDelay);
		m_RestartDelay = Random(m_EffectConfig->m_MinRestartDelay, m_EffectConfig->m_MaxRestartDelay);
	}
	else
	{
		lightningGameEffect->SetEmitter(m_LightningID, CLightningGameEffect::STarget(startPos));
		lightningGameEffect->SetReceiver(m_LightningID, CLightningGameEffect::STarget(endPos));
	}
}


void MastermindInstanceLinkedEffect::StopEmitter()
{
	if (m_LightningID == -1)
	{
		return;
	}

	IF_LIKELY(g_pGame != NULL)
	{
		CLightningGameEffect* lightningGameEffect = g_pGame->GetLightningGameEffect();
		IF_LIKELY(lightningGameEffect != NULL)
		{
			lightningGameEffect->RemoveSpark(m_LightningID);
		}
	}

	m_LightningID = -1;
}


#endif // !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)

} // namespace Mastermind