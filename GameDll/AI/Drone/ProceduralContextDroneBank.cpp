#include "StdAfx.h"
#include "ProceduralContextDroneBank.h"

#include "Actor.h"

CRYREGISTER_CLASS( ProceduralContextDroneBank );

ProceduralContextDroneBank::ProceduralContextDroneBank()
	: m_skeletonAnim(NULL)
	, m_pIDefaultSkeleton(NULL)
	, m_blending(false)
	, m_targetBlendTime(0.0f)
	, m_currentBlendTime(0.0f)
	, m_pitchAngle(0.0f)
	, m_pitchAngleRate(0.0f)
	, m_bankAngle(0.0f)
	, m_bankAngleRate(0.0f)
{}

ProceduralContextDroneBank::~ProceduralContextDroneBank()
{
}

void ProceduralContextDroneBank::Initialise( IEntity& entity, IActionController& actionController )
{
	IProceduralContext::Initialise( entity, actionController );

	m_successfullyInitialized = false;

	assert(m_entity);
	IF_UNLIKELY(m_entity == NULL)
	{
		return;
	}

	CActor* actor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entity->GetId()));
	IF_UNLIKELY(actor == NULL)
	{
		return;
	}

	IAnimatedCharacter* animatedCharacter = actor->GetAnimatedCharacter();
	assert(animatedCharacter);
	IF_UNLIKELY(animatedCharacter == NULL)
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

	IDefaultSkeleton& rIDefaultSkeleton = characterInstance->GetIDefaultSkeleton();

	CryCreateClassInstance("AnimationPoseModifier_OperatorQueue", m_animationOperatorQueue);

	m_animatedCharacter = animatedCharacter;
	m_skeletonAnim = skeletonAnim;
	m_pIDefaultSkeleton = &rIDefaultSkeleton;

	m_currentParams = m_defaultParams;
	m_pitchAngle = 0.0f;
	m_pitchAngleRate = 0.0f;
	m_bankAngle = 0.0f;
	m_bankAngleRate = 0.0f;

	m_successfullyInitialized = true;

	ClearBlend();
}

void ProceduralContextDroneBank::Update( float timePassedSeconds )
{
	IF_UNLIKELY(!m_successfullyInitialized)
	{
		return;
	}

	assert(m_pIDefaultSkeleton);

	if(m_blending)
	{
		UpdateBlend(timePassedSeconds);
	}

	const int16 jointID = m_pIDefaultSkeleton->GetJointIDByName("hull_joint");

	const float angularSpeedZ = m_animatedCharacter->GetAngularSpeedHorizontal();

	const Vec2 acceleration2D = m_animatedCharacter->GetEntityAccelerationHorizontal();
	const Vec2 localAcceleration2D = Vec2(m_animatedCharacter->GetAnimLocation().q.GetInverted() * Vec3(acceleration2D));

	const Vec2 velocity2D = m_animatedCharacter->GetEntityVelocityHorizontal();
	const Vec2 localVelocity2D = Vec2(m_animatedCharacter->GetAnimLocation().q.GetInverted() * Vec3(velocity2D));

	#ifdef NDEBUG
	#define TWEAKABLE const
	#else
	#define TWEAKABLE static
	#endif

	TWEAKABLE float gravity = 9.81f; // the higher the gravity, the smaller the banking&pitching angles

	TWEAKABLE float pitchSmoothTime = 0.3f; // bigger = more smoothing, more 'lag time'; units: s
	TWEAKABLE float dragAccelerationYPerSpeedY = 0.4f; // bigger = more pitch when moving forward/backward; units: 1/s
	TWEAKABLE float accelerationMultiplierY = 0.3f; // bigger = more pitch when accelerating forward/backward; units: 1

	TWEAKABLE float bankSmoothTime = 0.3f; // bigger = more smoothing, more 'lag time'; units: s
	TWEAKABLE float dragAccelerationXPerSpeedX = 0.7f; // bigger = more banking when moving sideways; units: 1/s
	TWEAKABLE float accelerationMultiplierX = 1.0f; // bigger = more pitch when accelerating sideways; units: 1

	TWEAKABLE float dragAccelerationXPerAngularSpeedZ = 2.0f; // bigger = more banking when rotating; units: m*rad/s

	const float angleMultiplier = clamp_tpl(m_currentParams.peakBankAngleDegrees / 90.0f, 0.0f, 1.0f);

	const float dragAccelerationY = dragAccelerationYPerSpeedY * localVelocity2D.y;
	const float targetPitchAngle = angleMultiplier * atan2( accelerationMultiplierY * localAcceleration2D.y + dragAccelerationY, gravity );
	SmoothCD(m_pitchAngle, m_pitchAngleRate, timePassedSeconds, targetPitchAngle, pitchSmoothTime);

	const float dragAccelerationX = dragAccelerationXPerSpeedX * localVelocity2D.x - dragAccelerationXPerAngularSpeedZ * angularSpeedZ;
	const float targetBankAngle = angleMultiplier * atan2( accelerationMultiplierX * localAcceleration2D.x + dragAccelerationX, gravity );
	SmoothCD(m_bankAngle, m_bankAngleRate, timePassedSeconds, targetBankAngle, bankSmoothTime);

	m_animationOperatorQueue->Clear();
	m_animationOperatorQueue->PushOrientation(jointID, IAnimationOperatorQueue::eOp_Additive, Quat::CreateRotationX(-m_pitchAngle) * Quat::CreateRotationY(m_bankAngle));

	const uint32 layer = 6;
	m_skeletonAnim->PushPoseModifier(layer, cryinterface_cast<IAnimationPoseModifier>(m_animationOperatorQueue), "DroneBank");
}

void ProceduralContextDroneBank::SetParams( const DroneBankParams& params, float blendTime )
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

void ProceduralContextDroneBank::ResetToDefaultParams( float blendTime )
{
	SetParams(m_defaultParams, blendTime);
}

void ProceduralContextDroneBank::SetBlendParams( const DroneBankParams& params, float blendTime )
{
	m_blending = true;
	m_targetBlendTime = blendTime;
	m_currentBlendTime = 0.0f;
	m_initialBlendParams = m_currentParams;
	m_targetBlendParams = params;
}

void ProceduralContextDroneBank::ClearBlend()
{
	m_blending = false;
	m_targetBlendTime = 0.0f;
	m_currentBlendTime = 0.0f;
}

void ProceduralContextDroneBank::UpdateBlend( float timePassedSeconds )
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
		m_currentParams.peakBankAngleDegrees = 
			LERP(m_initialBlendParams.peakBankAngleDegrees, m_targetBlendParams.peakBankAngleDegrees, alpha);
	}
}
