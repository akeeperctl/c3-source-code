#include "StdAfx.h"
#include "ProceduralContextDroneHover.h"

CRYREGISTER_CLASS( ProceduralContextDroneHover );

ProceduralContextDroneHover::ProceduralContextDroneHover()
	: m_skeletonAnim(NULL)
	, m_skeletonPose(NULL)
	, m_accumulatedTime(0.0f)
	, m_blending(false)
	, m_targetBlendTime(0.0f)
	, m_currentBlendTime(0.0f)
	, m_smoothedEntityVerticalPosition(0.0f)
	, m_entityVerticalSpeed(0.0f)
{
}

ProceduralContextDroneHover::~ProceduralContextDroneHover()
{
}

void ProceduralContextDroneHover::Initialise( IEntity& entity, IActionController& actionController )
{
	IProceduralContext::Initialise( entity, actionController );

	assert(m_entity);
	IF_UNLIKELY(m_entity == NULL)
	{
		return;
	}

	ICharacterInstance* characterInstance = m_entity->GetCharacter( 0 );
	assert(characterInstance);
	IF_UNLIKELY(characterInstance == NULL)
	{
		return;
	}

	ISkeletonAnim* skeletonAnim = characterInstance->GetISkeletonAnim();
	assert(skeletonAnim);
	IF_UNLIKELY(skeletonAnim == NULL)
	{
		return;
	}

	IDefaultSkeleton* skeletonPose = &characterInstance->GetIDefaultSkeleton();

	CryCreateClassInstance("AnimationPoseModifier_OperatorQueue", m_animationOperatorQueue);

	m_skeletonAnim = skeletonAnim;
	m_skeletonPose = skeletonPose;

	m_currentParams = m_defaultParams;

	m_phase = Random(gf_PI2);
	m_accumulatedTime = 0.0f;
	ClearBlend();

	m_smoothedEntityVerticalPosition = entity.GetWorldPos().z;
	m_entityVerticalSpeed = 0.0f;
}

void ProceduralContextDroneHover::Update( float timePassedSeconds )
{
	assert(m_skeletonPose);
	IF_UNLIKELY(!m_skeletonPose)
	{
		return;
	}

	if(m_blending)
	{
		UpdateBlend(timePassedSeconds);
	}

	uint32 layer = 5;
	int16 jointID = m_skeletonPose->GetJointIDByName("root");
	IF_UNLIKELY(jointID < 0)
	{
		layer = 1;
		jointID = m_skeletonPose->GetJointIDByName("Root_Pinger");
		IF_UNLIKELY(jointID < 0)
		{
			return;
		}
	}

	m_accumulatedTime += timePassedSeconds;

	const float targetEntityVerticalPosition = m_entity->GetWorldPos().z;
	SmoothCD(m_smoothedEntityVerticalPosition, m_entityVerticalSpeed, timePassedSeconds, targetEntityVerticalPosition, max( timePassedSeconds*2.0f, m_currentParams.verticalVelocitySmoothTime ) );

	const float angularFrequency = gf_PI2 / 4.0f;
	const float hoverHeightOffset = m_currentParams.amplitude * sin(angularFrequency * m_accumulatedTime + m_phase);

	m_animationOperatorQueue->Clear();
	m_animationOperatorQueue->PushPosition(jointID, IAnimationOperatorQueue::eOp_OverrideRelative, Vec3(0.0f, 0.0f, m_smoothedEntityVerticalPosition - targetEntityVerticalPosition));
	m_animationOperatorQueue->PushPosition(jointID, IAnimationOperatorQueue::eOp_Additive, Vec3(0.0f, 0.0f, hoverHeightOffset));

	
	m_skeletonAnim->PushPoseModifier(layer, cryinterface_cast<IAnimationPoseModifier>(m_animationOperatorQueue), "DroneHover");
}

void ProceduralContextDroneHover::SetParams( const DroneHoverParams& params, float blendTime )
{
	if(blendTime > 0.0f)
	{
		SetBlendParams(params, blendTime);
	}
	else
	{
		m_currentParams = params;
		ClearBlend();
	}
}

void ProceduralContextDroneHover::ResetToDefaultParams( float blendTime )
{
	SetParams(m_defaultParams, blendTime);
}

void ProceduralContextDroneHover::SetBlendParams( const DroneHoverParams& params, float blendTime )
{
	m_blending = true;
	m_targetBlendTime = blendTime;
	m_currentBlendTime = 0.0f;
	m_initialBlendParams = m_currentParams;
	m_targetBlendParams = params;
}

void ProceduralContextDroneHover::ClearBlend()
{
	m_blending = false;
	m_targetBlendTime = 0.0f;
	m_currentBlendTime = 0.0f;
}

void ProceduralContextDroneHover::UpdateBlend( float timePassedSeconds )
{
	m_currentBlendTime += timePassedSeconds;

	if(m_currentBlendTime >= m_targetBlendTime)
	{
		m_currentParams = m_targetBlendParams;
		ClearBlend();
	}
	else
	{
		assert(m_targetBlendTime > 0.0f);
		const float alpha = m_currentBlendTime / m_targetBlendTime;
		m_currentParams.amplitude = LERP(m_initialBlendParams.amplitude, m_targetBlendParams.amplitude, alpha);
		m_currentParams.verticalVelocitySmoothTime = LERP(m_initialBlendParams.verticalVelocitySmoothTime, m_targetBlendParams.verticalVelocitySmoothTime, alpha);
	}
}
