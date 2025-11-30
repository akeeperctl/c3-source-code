/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2005.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements a standard helicopter movements

-------------------------------------------------------------------------
History:
- 04:04:2005: Created by Mathieu Pinard

*************************************************************************/
#include "StdAfx.h"
#include "Game.h"
#include "GameCVars.h"

#include "IMovementController.h"
#include "IVehicleSystem.h"
#include "VehicleMovementAlienGunship.h"
#include "VehicleActionLandingGears.h"
#include "ICryAnimation.h"
#include "GameUtils.h"

#include "IRenderAuxGeom.h"

#include "AlienGunshipManager.h"
#include "GameRules.h"
#include "PersistantStats.h"

//#pragma optimize("", off)
//#pragma inline_depth(0)

//------------------------------------------------------------------------
CVehicleMovementAlienGunship::CVehicleMovementAlienGunship() : CVehicleMovementHelicopterCrysis2()
{
	m_lastSoundParamRollUpdate = -1.f;
	m_LeftEngineThrottle	= 0;
	m_RightEngineThrottle	= 0;
	m_LeftEngineRotation	= 0;
	m_RightEngineRotation	= 0;
	m_HoverAnim				    = 0;
	m_LeftWingAnim			  = 0;
	m_RightWingAnim			  = 0;
	m_Rockets				      = 0;
	m_ExplosionSlot			  = -1;
	m_LEngineSlot         = -1;
	m_REngineSlot         = -1;
	m_intoRocketStateId = -1;
	m_actionRollSmooth = 0.f;
	m_actionRollSmoothRate = 0.f;
	m_engineBaseSmooth = 0.f;
	m_engineBaseSmoothRate = 0.f;

}


CVehicleMovementAlienGunship::~CVehicleMovementAlienGunship()
{

}

bool CVehicleMovementAlienGunship::Init(IVehicle* pVehicle, const CVehicleParams& table)
{
	bool ret = Base::Init(pVehicle, table);

	m_LeftEngineThrottle	= m_pVehicle->GetAnimation("enginel");
	m_RightEngineThrottle	= m_pVehicle->GetAnimation("enginer");
	m_LeftEngineRotation	= m_pVehicle->GetAnimation("LeftEngine");
	m_RightEngineRotation	= m_pVehicle->GetAnimation("RightEngine");
	m_HoverAnim				= m_pVehicle->GetAnimation("Hover");

	m_LeftWingAnim			= m_pVehicle->GetAnimation("LeftWing");
	m_RightWingAnim			= m_pVehicle->GetAnimation("RightWing");

	m_Rockets				= m_pVehicle->GetAnimation("rockets");
	m_intoRocketStateId = m_Rockets->GetStateId("intoShoot");

	IVehiclePart *lengine = m_pVehicle->GetPart("l_wing");
	IVehiclePart *rengine = m_pVehicle->GetPart("r_wing");

	m_LEngineSlot = lengine->GetIndex();
	m_REngineSlot = rengine->GetIndex();

	m_pVehicle->GetGameObject()->DontSyncPhysics();

	return ret;
}

void CVehicleMovementAlienGunship::PostInit()
{
	Base::PostInit();

	m_LeftWingAnim->StartAnimation();
	m_LeftWingAnim->ToggleManualUpdate(true);

	m_RightWingAnim->StartAnimation();
	m_RightWingAnim->ToggleManualUpdate(true);


	// stop the engines for now
	if (m_LeftEngineThrottle)
	{
		m_LeftEngineThrottle->StopAnimation();
	}

	if (m_RightEngineThrottle)
	{
		m_RightEngineThrottle->StopAnimation();
	}
}

void CVehicleMovementAlienGunship::Reset()
{
	Base::Reset();

	StartExhaust();
	UpdateEngine(0.0f);

	SEntitySlotInfo slotInfo;
	if (m_pEntity->GetSlotInfo(m_ExplosionSlot, slotInfo) && slotInfo.pParticleEmitter)
	{
		slotInfo.pParticleEmitter->Activate(false);
	}
	FreeEmitterSlot(m_ExplosionSlot);

	IVehiclePart *lengine = m_pVehicle->GetPart("l_wing");
	IVehiclePart *rengine = m_pVehicle->GetPart("r_wing");

	m_LEngineSlot = lengine->GetIndex();
	m_REngineSlot = rengine->GetIndex();

	m_actionRollSmooth = 0.f;
	m_actionRollSmoothRate = 0.f;

	m_engineBaseSmooth = 0.f;
	m_engineBaseSmoothRate = 0.f;

	if (m_HoverAnim)
	{
		m_HoverAnim->StartAnimation();
		m_HoverAnim->SetSpeed(1.0f);
	}
}

void CVehicleMovementAlienGunship::SetAnimTime(IVehicleAnimation *animation, float time)
{
	if (animation)
	{
		if (!(animation->GetAnimTime() < 1.0f - FLT_EPSILON))
		{
			animation->StartAnimation();
			animation->ToggleManualUpdate(true);
		}

		animation->SetTime(time, true);
	}
}

void CVehicleMovementAlienGunship::CalcTM(IVehicleHelper *helper, Matrix34 &vehicleTM)
{
	vehicleTM = helper->GetLocalTM();
	IVehiclePart* pParent = helper->GetParentPart();
	while (pParent)
	{
		vehicleTM = pParent->GetLocalTM(true, true) * vehicleTM;
		pParent = pParent->GetParent();
	}

};

void CVehicleMovementAlienGunship::UpdateEngine(const float deltaTime)
{
	float speed = m_isEngineDisabled ? 0.0f : m_CurrentSpeed;

	if (m_LeftEngineThrottle)
	{
		m_LeftEngineThrottle->StopAnimation();
		//commented out for now.
		//if (!(m_LeftEngineThrottle->GetAnimTime() < 1.0f - FLT_EPSILON))
		//{
		//	m_LeftEngineThrottle->StartAnimation();
		//}

		//m_LeftEngineThrottle->SetSpeed(speed / m_maxSpeed + 0.1f);
	}

	if (m_RightEngineThrottle)
	{
		m_RightEngineThrottle->StopAnimation();
		//commented out for now.
		//if (!(m_RightEngineThrottle->GetAnimTime() < 1.0f - FLT_EPSILON))
		//{
		//	m_RightEngineThrottle->StartAnimation();
		//}
		//m_RightEngineThrottle->SetSpeed(speed / m_maxSpeed + 0.1f);
	}

	for (std::vector<SExhaustStatus>::iterator it = m_paStats.exhaustStats.begin(); it != m_paStats.exhaustStats.end(); ++it)
	{ 
		SEntitySlotInfo slotInfo;
		if (m_pEntity->GetSlotInfo(it->runSlot, slotInfo) && slotInfo.pParticleEmitter)
		{ 
			Matrix34 vehicleTM;
			CalcTM(it->pHelper, vehicleTM);
			m_pEntity->SetSlotLocalTM(it->runSlot, vehicleTM);

			SpawnParams params;
			slotInfo.pParticleEmitter->GetSpawnParams(params);

			params.fStrength = 1.0f - (speed / m_maxSpeed);
			slotInfo.pParticleEmitter->SetSpawnParams(params);
		}

		if (m_boost && m_pEntity->GetSlotInfo(it->boostSlot, slotInfo) && slotInfo.pParticleEmitter)
		{ 
			Matrix34 vehicleTM;
			CalcTM(it->pHelper, vehicleTM);
			m_pEntity->SetSlotLocalTM(it->boostSlot, vehicleTM);
		}
	}
}

void CVehicleMovementAlienGunship::Boost(bool enable)
{
	if (m_boost != enable)
	{
		
		// NB: m_pPaParams *can* be null here (amphibious apc has two VehicleMovement objects and one isn't
		//	initialised fully the first time we get here)
		if(m_pPaParams)
		{
			const char* boostEffect = m_pPaParams->GetExhaustParams()->GetBoostEffect();  
			if (IParticleEffect* pBoostEffect = gEnv->pParticleManager->FindEffect(boostEffect))
			{
				SEntitySlotInfo slotInfo;
				for (std::vector<SExhaustStatus>::iterator it=m_paStats.exhaustStats.begin(), end=m_paStats.exhaustStats.end(); it!=end; ++it)
				{ 
					if (enable)
					{
						it->boostSlot = m_pEntity->LoadParticleEmitter(it->boostSlot, pBoostEffect);

						if (m_pEntity->GetSlotInfo(it->boostSlot, slotInfo) && slotInfo.pParticleEmitter)
						{         
							Matrix34 tm;

							IVehicleHelper *helper = m_pVehicle->GetHelper("pivot_pos");
							helper->GetVehicleTM(tm);
							m_pEntity->SetSlotLocalTM(it->boostSlot, tm);
						}      
					}
					else
					{        
						if (m_pEntity->GetSlotInfo(it->boostSlot, slotInfo) && slotInfo.pParticleEmitter)
							slotInfo.pParticleEmitter->Activate(false);

						FreeEmitterSlot(it->boostSlot);
					}  
				}
			}
		}

		/*if (enable)
			PlaySound(eSID_Boost, 2.f, m_enginePos);*/

		m_boost = enable;  
	}
}

float CVehicleMovementAlienGunship::GetAdditionalSlopePitch(const Vec3 &desiredMoveDir) const
{
	return desiredMoveDir.z * gf_PI * 0.5f;
}


void CVehicleMovementAlienGunship::Update(float deltaTime)
{

	if (!(m_HoverAnim->GetAnimTime() < 1.0f - FLT_EPSILON))
	{
		m_HoverAnim->StartAnimation();
	}

	m_HoverAnim->SetSpeed(1.0f - (m_CurrentSpeed / m_maxSpeed));

	SmoothCD(m_actionRollSmooth, m_actionRollSmoothRate, deltaTime, m_actionRoll, 0.25f);

	float leftWing = 0.5f - m_actionRollSmooth;
	float rightWing = 0.5f + m_actionRollSmooth;
	Limit(leftWing, 0.0f, 1.0f);
	Limit(rightWing, 0.0f, 1.0f);

	float rollDelta = m_actionRoll - m_lastSoundParamRollUpdate;

	if(fabsf(rollDelta) > 0.05f)
	{
		SetSoundParam(eSID_Run, "turbineL", leftWing);
		SetSoundParam(eSID_Run, "turbineR", rightWing);

		m_lastSoundParamRollUpdate = m_actionRoll;
	}

	bool rocketsPlaying = m_Rockets->GetState() == m_intoRocketStateId || m_Rockets->GetAnimTime() < (1.0f - FLT_EPSILON);

	if (!rocketsPlaying)
	{
		SetAnimTime(m_LeftWingAnim, leftWing);
		SetAnimTime(m_RightWingAnim, rightWing);
	}
	else
	{
		float leftAnimTime = m_LeftWingAnim->GetAnimTime();
		float rightAnimTime = m_RightWingAnim->GetAnimTime();

		if (leftAnimTime < (1.0f - FLT_EPSILON) || rightAnimTime < (1.0f - FLT_EPSILON))
		{
			m_Rockets->ToggleManualUpdate(true);
			SetAnimTime(m_LeftWingAnim, min(leftAnimTime + deltaTime, 1.f));
			SetAnimTime(m_RightWingAnim, min(rightAnimTime + deltaTime, 1.f));
		}
		else
		{
			m_Rockets->ToggleManualUpdate(false);
		}
	}


	float upDown = m_pEntity->GetForwardDir().z;
	float speedFactor = m_CurrentSpeed / m_maxSpeed;
	float engineBase = 0.5f - 0.5f * (upDown + (1.0f - fabsf(upDown)) * speedFactor);

	SmoothCD(m_engineBaseSmooth, m_engineBaseSmoothRate, deltaTime, engineBase, 0.25f);

	float leftRot = m_engineBaseSmooth * min(leftWing * 2.0f, 1.0f);
	SetAnimTime(m_LeftEngineRotation, leftRot);
	
	float rightRot = m_engineBaseSmooth * min(rightWing * 2.0f, 1.0f);
	SetAnimTime(m_RightEngineRotation, rightRot);

	Base::Update(deltaTime);
}

void CVehicleMovementAlienGunship::DisableAI()
{
	if (m_pVehicle)
	{
		if (IEntity *entity = m_pVehicle->GetEntity())
		{
			if (IAIObject *aiobject = entity->GetAI())
			{
				aiobject->Event(AIEVENT_DISABLE, NULL);
			}
		}
	}
}

void CVehicleMovementAlienGunship::OnEvent(EVehicleMovementEvent event, const SVehicleMovementEventParams& params)
{

	switch (event)
	{
	case eVME_PartDetached:
		{
			if (params.iValue == m_LEngineSlot)
			{
				m_LEngineSlot = -1;

				m_steeringDamage.x += 0.25f;
				m_steeringDamage.y -= 0.3f;

				m_EnginePerformance *= 0.5f + cry_frand() * 0.25f;
			}
			else if (params.iValue == m_REngineSlot)
			{
				m_REngineSlot = -1;

				m_steeringDamage.x -= 0.50f;
				m_steeringDamage.y -= 0.3f;

				m_EnginePerformance *= 0.5f + cry_frand() * 0.25f;
			}

			if (m_REngineSlot == -1 && m_LEngineSlot == -1)
			{
				m_isEngineDisabled	= true;
				m_isEnginePowered	= false;

				pe_action_impulse impulse;
				impulse.angImpulse = Vec3(0.1f, 100.f, 0.0f);
				GetPhysics()->Action(&impulse);

				pe_simulation_params simParams;
				simParams.dampingFreefall = 0.01f;
				simParams.gravity = Vec3(0.0f, 0.0f, -9.8f);
				GetPhysics()->SetParams(&simParams);

				if(const SDamageEffect *pDamageEffect = m_pVehicle->GetParticleParams()->GetDamageEffect("both_engines"))
				{
					if(IParticleEffect *pExplosion = gEnv->pParticleManager->FindEffect(pDamageEffect->effectName.c_str()))
					{
						m_ExplosionSlot = m_pEntity->LoadParticleEmitter(m_ExplosionSlot, pExplosion);

						Matrix34	tm;

						pDamageEffect->pHelper->GetVehicleTM(tm, true);

						m_pEntity->SetSlotLocalTM(m_ExplosionSlot, tm);
					}
				}

				DisableAI();
			}
		}
		break;

	case eVME_GroundCollision:
		if (m_isEngineDisabled)
		{
			DisableAI();
			m_pVehicle->Destroy();
		}
		else
		{
			Base::OnEvent(event, params);
		}
		break;

	case eVME_Collision:
		if (m_isEngineDisabled && params.fValue > 100.0f)
		{
			DisableAI();
			m_pVehicle->Destroy();
		}
		else
		{
			Base::OnEvent(event, params);
		}
		break;

	default:
		Base::OnEvent(event, params);
		break;
	}
}

void CVehicleMovementAlienGunship::OnVehicleEvent( EVehicleEvent event, const SVehicleEventParams& params )
{
	if(event == eVE_Damaged)
	{
		//track stat of damage done to vehicle by local player

		if( gEnv->bMultiplayer && params.entityId == g_pGame->GetClientActorId() )
		{
			CPersistantStats* pStats = CPersistantStats::GetInstance();

			pStats->IncrementClientStats( EFPS_DamageToFlyers, params.fParam );
		}
	}

	Base::OnVehicleEvent(event, params);
}

