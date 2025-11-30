#pragma once

#ifndef ProceduralContextDroneBank_h
#define ProceduralContextDroneBank_h

#include <ICryMannequin.h>
#include <ICryAnimation.h>
#include <IAnimationPoseModifier.h>
#include <IAnimatedCharacter.h>

#include <CryExtension/CryCreateClassInstance.h>
#include <CryExtension/Impl/ClassWeaver.h>
#include <CryExtension/Impl/ICryFactoryRegistryImpl.h>
#include <CryExtension/Impl/RegFactoryNode.h>
#include <Mannequin/Serialization.h>

struct DroneBankParams
	: public IProceduralParams
{
	DroneBankParams()
		: peakBankAngleDegrees(0.0f)
	{
	}

	virtual void Serialize(Serialization::IArchive& ar)
	{
		ar(peakBankAngleDegrees, "peakBankAngleDegrees", "peakBankAngleDegrees");
	}

	float peakBankAngleDegrees;
};

class ProceduralContextDroneBank
	: public IProceduralContext
{
public:
	PROCEDURAL_CONTEXT( ProceduralContextDroneBank, "ProceduralContextDroneBank", 0x6FDF9E91FDED42D0, 0xA25FF877FC6FD136);

	// IProceduralContext
	virtual void Initialise( IEntity& entity, IActionController& actionController );
	virtual void Update( float timePassedSeconds );
	// ~IProceduralContext

	void SetParams( const DroneBankParams& params, float blendTime );
	void ResetToDefaultParams( float blendTime );

private:
	void SetBlendParams( const DroneBankParams& params, float blendTime );
	void ClearBlend();
	void UpdateBlend( float timePassedSeconds );

	ISkeletonAnim*      m_skeletonAnim;
	IDefaultSkeleton*   m_pIDefaultSkeleton;
	IAnimatedCharacter* m_animatedCharacter;

	IAnimationOperatorQueuePtr m_animationOperatorQueue;

	const DroneBankParams m_defaultParams;
	DroneBankParams       m_currentParams;

	bool             m_blending;
	DroneBankParams  m_initialBlendParams;
	DroneBankParams  m_targetBlendParams;
	float            m_targetBlendTime;
	float            m_currentBlendTime;

	float m_pitchAngle;
	float m_pitchAngleRate;
	float m_bankAngle;
	float m_bankAngleRate;
	float m_successfullyInitialized;
};

#endif //ProceduralContextDroneBank_h
