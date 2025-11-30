#include "StdAfx.h"

#include "IViewSystem.h"
#include "CryAction.h"
#include "IActorSystem.h"
#include "VehicleClient.h"
#include "IVehicleSystem.h"
#include "IWeapon.h"
#include "IActorSystem.h"
#include "Game.h"
#include "GameCVars.h"
#include "VehicleMovementBase.h"
#include "Utility/CryWatch.h"

#include "VehicleViewPinger.h"



const char* CVehicleViewPinger::m_name = "PingerThirdPerson";

CVehicleViewPinger::CVehicleViewPinger()
	: m_pSafePos(NULL)
	, m_directionBoneId(-1)
	, m_initialCamTransform(IDENTITY,ZERO)
	, m_blendInTime(0.f)
	, m_invTotalBlendInTime(0.f)
	, m_headLocalAng(ZERO)
	, m_headLocalAngTarget(ZERO)
	, m_headLocalAngRate(ZERO)
	, m_headLocalAngSmoothTime(0.04f)
	, m_offset(ZERO)
	, m_pulseOffsetRot(ZERO)
	, m_pulseOffset(ZERO)
	, m_pulseSpeed(0.f)
	, m_pulseTime(0.f)
	, m_pulseDuration(3.f)
	, m_pulsePitchLock(FLT_MAX)
	, m_pitchingOffset(ZERO)
	, m_pitchingAngleStart(0.f)
	, m_invPitchingAngleRange(0.f)
	, m_position(ZERO)
	, m_rotation(ZERO)
	, m_currentMovementRotation(IDENTITY)
	, m_pulse(0.f)
	, m_strafe(0.f)
	, m_tiltAngle(0.f)
	, m_tiltSpeed(1.f)
	, m_collRad(0.3f)
	, m_collMoveDist(0.3f)
	, m_collHit(1.f)
	, m_collHitRate(0.f)
	, m_collSmoothTime(0.f)
	, m_updatePulseRot(0)
	, m_pulseCamActive(0)
	, m_prevPulseCamActive(0)
{
	m_additionalRotation.SetIdentity();
}

CVehicleViewPinger::~CVehicleViewPinger()
{
	UpdatePulseCamActive(false);
}

bool CVehicleViewPinger::Init( IVehicleSeat* pSeat, const CVehicleParams& table )
{
	if (!CVehicleViewGameBase::Init(pSeat, table))
		return false;

	IDefaultSkeleton* pIDefaultSkeleton = NULL;
	if (ICharacterInstance* pCharacterInstance = m_pVehicle->GetEntity()->GetCharacter(0))  
	{
		pIDefaultSkeleton = &pCharacterInstance->GetIDefaultSkeleton();
		if(pIDefaultSkeleton)
		{
			if (CVehicleParams paramsTable = table.findChild(m_name))
			{
				// Bone.
				if(paramsTable.haveAttr("directionBone"))
				{
					const char* boneName = paramsTable.getAttr("directionBone");
					m_directionBoneId = pIDefaultSkeleton->GetJointIDByName(boneName);
				}

				// Bone Rotation
				if(paramsTable.haveAttr("rotation"))
				{
					Vec3 angles;
					paramsTable.getAttr("rotation", angles);
					angles *= gf_PI/180.0f;

					m_additionalRotation.SetRotationXYZ((Ang3)angles);
				}

				// Standard Offset
				paramsTable.getAttr("offset", m_offset);

				// Head Smoothing.
				paramsTable.getAttr("headSmoothingTime", m_headLocalAngSmoothTime);

				// Blend In
				if(paramsTable.getAttr("blendInTime", m_invTotalBlendInTime))
				{
					m_invTotalBlendInTime = m_invTotalBlendInTime>0.001f ? __fres(m_invTotalBlendInTime) : 0.f;
				}
				m_blendInTime = 0.f;

				// Pulse Vars
				if( paramsTable.getAttr("pulseOffset", m_pulseOffset) )
				{
					CRY_ASSERT(!m_pulseOffset.IsZero());
					Vec3 normalisedInv(-m_pulseOffset.GetNormalized());
					m_pulseOffsetRot.q = Quat::CreateRotationVDir(normalisedInv);
					m_pulseOffsetRot.t = m_pulseOffset;
				}
				paramsTable.getAttr("pulseSpeed", m_pulseSpeed);
				paramsTable.getAttr("pulseDuration", m_pulseDuration);
				if(paramsTable.getAttr("pulsePitchLock", m_pulsePitchLock))
				{
					m_pulsePitchLock = DEG2RAD(m_pulsePitchLock);
				}
				else
				{
					m_pulsePitchLock = FLT_MAX;
				}

				// Tilt Vars
				paramsTable.getAttr("tiltSpeed", m_tiltSpeed);
				paramsTable.getAttr("tiltAngle", m_tiltAngle);
				m_tiltAngle = DEG2RAD(m_tiltAngle);

				// Pitching Offset Vars
				paramsTable.getAttr("pitchingOffset", m_pitchingOffset);
				float start = 0.0f;
				paramsTable.getAttr("pitchingAngleStart",start);
				float end = 0.0f;
				paramsTable.getAttr("pitchingAngleEnd",end);
				m_pitchingAngleStart = DEG2RAD(start);
				const float range = DEG2RAD(end)-m_pitchingAngleStart;
				m_invPitchingAngleRange = (float)__fsel(-(range*range),0.0f,__fres(range));

				// Cam Collision Vars
				paramsTable.getAttr("collRad", m_collRad);
				m_collMoveDist = m_collRad;
				paramsTable.getAttr("collMoveDist", m_collMoveDist);
				paramsTable.getAttr("collSmoothTime", m_collSmoothTime);

				// Safe Pos
				if( const char* pSafeAttachName = paramsTable.getAttr("safeAttachment") )
				{
					m_pSafePos = pCharacterInstance->GetIAttachmentManager()->GetInterfaceByName(pSafeAttachName);
				}
			}
		}
	}

	return true;
}

void CVehicleViewPinger::OnAction( const TVehicleActionId actionId, int activationMode, float value )
{
	CVehicleViewGameBase::OnAction(actionId, activationMode, value);

	bool hold = (activationMode&eAAM_OnHold)!=0;

	static float cvar_HornShakeTime = 1.f;

	switch(actionId)
	{
	case eVAI_StrafeRight:
		m_strafe.action += value;
		break;
	case eVAI_StrafeLeft:
		m_strafe.action -= value;
		break;
	}
}

void CVehicleViewPinger::OnVehicleEvent( EVehicleEvent event, const SVehicleEventParams& params )
{
	CVehicleViewGameBase::OnVehicleEvent(event,params);

	switch(event)
	{
	case eVE_PingerPulseBegin:
		{
			m_pulseTime = params.fParam + m_pulseDuration;
			m_updatePulseRot = 1;
		}
		break;
	case eVE_VehicleMovementRotation:
		{
			const Quat currentRotation( params.fParam, params.vParam );
			m_currentMovementRotation = currentRotation;
		}
		break;
	}
}


void CVehicleViewPinger::UpdateView( SViewParams &viewParams, EntityId playerId )
{
	viewParams.position = m_position;
	viewParams.rotation = m_rotation;

	IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(playerId);
	if(pActor && pActor->IsClient())
	{
		pActor->SetViewInVehicle(viewParams.rotation);
	}
}

void CVehicleViewPinger::OnStartUsing( EntityId passengerId )
{
	CVehicleViewGameBase::OnStartUsing(passengerId);
	m_pVehicle->RegisterVehicleEventListener(this,"PingerView");
	m_initialCamTransform = QuatT(gEnv->pRenderer->GetCamera().GetMatrix());
	if(m_invTotalBlendInTime>FLT_EPSILON)
	{
		m_blendInTime = __fres(m_invTotalBlendInTime);
	}

	if (ICharacterInstance* pCharacterInstance = m_pVehicle->GetEntity()->GetCharacter(0))  
	{
		if(ISkeletonPose * pSkeletonPose = pCharacterInstance->GetISkeletonPose())
		{
			const QuatT& rJointWorld = pSkeletonPose->GetAbsJointByID(m_directionBoneId);
			m_headLocalAng = m_headLocalAngTarget = Ang3(rJointWorld.q*m_additionalRotation);
			m_headLocalAngRate.Set(0.f,0.f,0.f);
		}
	}
}

void CVehicleViewPinger::OnStopUsing()
{
	CVehicleViewGameBase::OnStopUsing();
	m_pVehicle->UnregisterVehicleEventListener(this);

	// Disable the special camera timers and actions
	m_pulseTime = 0.f;
	m_pulse.actual=m_pulse.action=m_pulse.target=0.f;
	m_strafe.actual=m_strafe.action=m_strafe.target=0.f;
	UpdatePulseCamActive(false);
}


void CVehicleViewPinger::Update( const float frameTime )
{
	CVehicleViewGameBase::Update(frameTime);

	// Handle Pinger Pulse.
	m_pulseTime = (float)__fsel(m_pulseTime-frameTime,m_pulseTime-frameTime,0.f);
	m_pulse.action = (float)__fsel(-m_pulseTime,0.f,1.f);
	UpdatePulseCamActive(m_pulseTime>0.0f);

	m_pulse.Update( m_pulseSpeed, frameTime );
	m_strafe.Update( m_tiltSpeed, frameTime );

	//////////////////////////////////////////////////////////////////////////
	// Determine some scalars.

	const float pulseScalar = m_pulse.actual;
	const float nonPulseScalar = (1.f-m_pulse.actual);
	const float standardScalar = nonPulseScalar;


	//////////////////////////////////////////////////////////////////////////
	// Calculate the new camera position / rotation.

	IEntity* pVehicleEntity = m_pVehicle->GetEntity();
	IAnimatedCharacter* pAnimatedCharacter = static_cast<IAnimatedCharacter*>(m_pVehicle->GetGameObject()->QueryExtension("AnimatedCharacter"));
	const Vec3 worldTranslation(pAnimatedCharacter?pAnimatedCharacter->GetAnimLocation().t:pVehicleEntity->GetWorldTM().GetTranslation());
	const Quat worldRot(pAnimatedCharacter?pAnimatedCharacter->GetAnimLocation().q:Quat(pVehicleEntity->GetWorldTM())*m_currentMovementRotation.GetInverted());
	m_currentMovementRotation.SetIdentity();

	Quat headRot(IDENTITY);
	Vec3 headOffsetSafe(ZERO);
	Vec3 headoffsetIdeal(ZERO);

	Vec3 safeAttachPos(ZERO);
	if(m_pSafePos)
	{
		safeAttachPos = (worldRot*m_pSafePos->GetAttModelRelative()).t;
	}

	if (ICharacterInstance* pCharacterInstance = pVehicleEntity->GetCharacter(0))  
	{
		ISkeletonPose * pSkeletonPose = pCharacterInstance->GetISkeletonPose();
		if(pSkeletonPose)
		{
			const QuatT& rJointWorld = pSkeletonPose->GetAbsJointByID(m_directionBoneId);
			headRot = (rJointWorld.q*m_additionalRotation);
			m_headLocalAngTarget = Ang3(headRot);
			m_headLocalAng.z += (float)__fsel((m_headLocalAngTarget.z-m_headLocalAng.z)-gf_PI,gf_PI2,0.f);
			m_headLocalAng.z -= (float)__fsel((m_headLocalAng.z-m_headLocalAngTarget.z)-gf_PI,gf_PI2,0.f);
			SmoothCD<Ang3>(m_headLocalAng, m_headLocalAngRate, frameTime, m_headLocalAngTarget, m_headLocalAngSmoothTime);
			headRot.SetRotationXYZ(m_headLocalAng);

			if( m_updatePulseRot )
			{
				// Update on pulse to lock relative to the current head direction.
				m_updatePulseRot = 0;
				const Vec3 pulseHeadOffset(m_pulseOffset.GetRotated(Vec3(0.f,0.f,1.f),headRot.GetRotZ()));
				m_pulseOffsetRot.t = worldRot * (rJointWorld.t + pulseHeadOffset );
				m_pulseOffsetRot.q = Quat::CreateRotationVDir(-pulseHeadOffset.GetNormalized());
			}

			const Quat worldHeadRot(worldRot*headRot);
			const Ang3 worldHeadAngles( Ang3::GetAnglesXYZ(worldHeadRot) );
			const float pitchingScale = clamp_tpl( ((worldHeadAngles.x-m_pitchingAngleStart)*m_invPitchingAngleRange), 0.f, 1.f );

			headOffsetSafe = worldRot * ((rJointWorld.t*nonPulseScalar) + (headRot*( standardScalar*m_offset ))  );
			headoffsetIdeal = (worldHeadRot*(standardScalar*(pitchingScale*m_pitchingOffset)));

			if(m_pSafePos)
			{
				headoffsetIdeal = (headoffsetIdeal+headOffsetSafe)-safeAttachPos;
				headOffsetSafe = safeAttachPos;
			}
		}
	}

	// Generate the Strafe Rotation.
	const Quat strafeRot(Quat::CreateRotationY(m_strafe.actual*standardScalar*m_tiltAngle));

	// Generate the Pulse rotation and positions.
	const Vec3 pulseOffsetSafe(m_pSafePos?pulseScalar*safeAttachPos:pulseScalar*Vec3(0.f,0.f,8.0f));
	const Vec3 pulseOffsetIdeal((pulseScalar*m_pulseOffsetRot.t)-pulseOffsetSafe);

	// Check for Physics collisions between the safe and ideal positions.
	const Vec3 start(worldTranslation + headOffsetSafe + pulseOffsetSafe);
	const Vec3 offset(headoffsetIdeal + pulseOffsetIdeal);
	const float physicsCheck = PhysicsTestWorld( start, offset, *m_pVehicle );
	SmoothCD( m_collHit, m_collHitRate, frameTime, physicsCheck, m_collSmoothTime );

	// Store the results.
	m_position = start + ( m_collHit * offset );
	m_rotation = worldRot * strafeRot * Quat::CreateNlerp(headRot,m_pulseOffsetRot.q,pulseScalar);

	if(m_blendInTime>0.f)
	{
		m_blendInTime -= frameTime;
		const float blendFactor = SmoothBlendValue(1.f-(m_blendInTime*m_invTotalBlendInTime));
		const float limit = PhysicsTestPinger(m_position,m_initialCamTransform.t-m_position,*m_pVehicle);
		if(limit<1.f)
		{
			// If we will clip the Pinger on the Transition, just snap to the first non viable and update the initial pos and rot.
			m_initialCamTransform.t = LERP(m_position,m_initialCamTransform.t,limit);
			m_initialCamTransform.q = Quat::CreateSlerp(m_rotation,m_initialCamTransform.q,limit);
		}
		m_position = LERP(m_initialCamTransform.t,m_position,blendFactor);
		m_rotation = Quat::CreateSlerp(m_initialCamTransform.q,m_rotation,blendFactor);
	}
}

float CVehicleViewPinger::PhysicsTestWorld( const Vec3& start, const Vec3& offset, IVehicle& pinger ) const
{
	const float offsetLength2 = offset.GetLengthSquared();
	if( offsetLength2 < 0.001f )
		return 0.f;

	// Build a Physics skip list.
	PhysSkipList skipList;
	IPhysicalEntity* pSkipEntities[10];
	int nSkip = pinger.GetSkipEntities(pSkipEntities, 10);
	for( int i=0; i<nSkip; i++ )
	{
		stl::push_back_unique(skipList, pSkipEntities[i]);
	}

	// Set up the Sphere.
	primitives::sphere sphere;
	sphere.center = start;
	sphere.r = m_collRad;	// More than near clip plane.

	// Do hit test.	
	geom_contact* pContact = NULL;
	const int entTypes = ent_static|ent_terrain|ent_rigid|ent_sleeping_rigid;
	const int geomFlags = (geom_colltype_player<<rwi_colltype_bit) | rwi_stop_at_pierceable;
	const float hitDist = gEnv->pPhysicalWorld->PrimitiveWorldIntersection( sphere.type, &sphere, offset, entTypes, &pContact, 0, geomFlags, 0, 0, 0, !skipList.empty()?&skipList[0]:NULL, skipList.size() );
	return (float)__fsel(-hitDist,1.f,clamp_tpl((hitDist+m_collRad-m_collMoveDist)*isqrt_fast_tpl(offsetLength2),0.f,1.f));
}

float CVehicleViewPinger::PhysicsTestPinger( const Vec3& start, const Vec3& offset, IVehicle& pinger ) const
{
	const float offsetLength2 = offset.GetLengthSquared();
	if( offsetLength2 < 0.001f )
		return 1.f;

	// Get all the Pinger body phys.
	if(ICharacterInstance* pCharacter = pinger.GetEntity()->GetCharacter(0))
	{
		if(IPhysicalEntity* pPingerBodyPhys = pCharacter->GetISkeletonPose()->GetCharacterPhysics())
		{
			ray_hit hit;
			primitives::sphere sphere;
			sphere.center = start;
			sphere.r = m_collRad;
			if(gEnv->pPhysicalWorld->CollideEntityWithPrimitive(pPingerBodyPhys, sphere.type, &sphere, offset, &hit))
			{
				if(hit.pCollider)
				{
					const float invOffsetLength = isqrt_fast_tpl(offsetLength2);
					const float tofi = (hit.pt-start).GetLength()*invOffsetLength;
					return clamp_tpl(tofi,0.f,1.f);
				}
			}
		}
	}

	return 1.f;
}

void CVehicleViewPinger::UpdatePulseCamActive( const bool active )
{
	if( m_pulseCamActive != active )
	{
		// Lock movement.
		SVehicleEventParams params;
		params.bParam = active;
		params.fParam = m_pulsePitchLock;
		m_pVehicle->BroadcastVehicleEvent(eVE_LockBoneRotation, params);

		// Disable Weapons during Camera shift.
		IItemSystem* pItemSys = g_pGame->GetIGameFramework()->GetIItemSystem();
		const int weaponCount = m_pVehicle->GetWeaponCount();
		for(int i=0; i<weaponCount; ++i)
		{
			IItem* pItem = pItemSys->GetItem(m_pVehicle->GetWeaponId(i));
			if(pItem && pItem->GetOwnerId() == gEnv->pGame->GetIGameFramework()->GetClientActorId())
			{
				pItem->SetBusy(active);
			}
		}

		m_pulseCamActive = active;
	}
}

void CVehicleViewPinger::OffsetPosition(const Vec3 &delta)
{
#ifdef SEG_WORLD
	m_position += delta;
#endif
}


DEFINE_VEHICLEOBJECT(CVehicleViewPinger);
