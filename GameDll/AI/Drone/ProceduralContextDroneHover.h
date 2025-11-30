#pragma once

#ifndef ProceduralContextDroneHover_h
#define ProceduralContextDroneHover_h

#include <ICryMannequin.h>
#include <ICryAnimation.h>
#include <IAnimationPoseModifier.h>

#include <CryExtension/CryCreateClassInstance.h>
#include <CryExtension/Impl/ClassWeaver.h>
#include <CryExtension/Impl/ICryFactoryRegistryImpl.h>
#include <CryExtension/Impl/RegFactoryNode.h>
#include <Mannequin/Serialization.h>

struct DroneHoverParams
	: public IProceduralParams
{
	DroneHoverParams()
		: amplitude(0.0f)
		, verticalVelocitySmoothTime(0.0f)
	{
	}

	virtual void Serialize(Serialization::IArchive& ar)
	{
		ar(amplitude, "amplitude", "amplitude");
		ar(verticalVelocitySmoothTime, "verticalVelocitySmoothTime", "verticalVelocitySmoothTime");
	}

	float amplitude;
	float verticalVelocitySmoothTime;
};

class ProceduralContextDroneHover
	: public IProceduralContext
{
public:
	PROCEDURAL_CONTEXT( ProceduralContextDroneHover, "ProceduralContextDroneHover", 0x5CB39F96AA09439D, 0xBBC6C68B6A16AEA9);

	// IProceduralContext
	virtual void Initialise( IEntity& entity, IActionController& actionController );
	virtual void Update( float timePassedSeconds );
	// ~IProceduralContext

	void SetParams( const DroneHoverParams& params, float blendTime );
	void ResetToDefaultParams( float blendTime );

private:
	void SetBlendParams( const DroneHoverParams& params, float blendTime );
	void ClearBlend();
	void UpdateBlend( float timePassedSeconds );

	ISkeletonAnim*   m_skeletonAnim;
	IDefaultSkeleton*   m_skeletonPose;

	IAnimationOperatorQueuePtr m_animationOperatorQueue;

	const DroneHoverParams m_defaultParams;
	DroneHoverParams m_currentParams;
	float            m_accumulatedTime;

	float						 m_smoothedEntityVerticalPosition;
	float						 m_entityVerticalSpeed;

	bool             m_blending;
	DroneHoverParams m_initialBlendParams;
	DroneHoverParams m_targetBlendParams;
	float            m_targetBlendTime;
	float            m_currentBlendTime;
	float            m_phase;
};

#endif //ProceduralContextDroneHover_h
