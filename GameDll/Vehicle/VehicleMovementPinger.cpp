#include "StdAfx.h"
#include "VehicleMovementPinger.h"
#include "Vehicle/VehicleActionPingerHatch.h"
#include "RecordingSystem.h"
#include <CryExtension/CryCreateClassInstance.h>
#include "Battlechatter.h"
#include "PlayerProgression.h"
#include "Utility/CryWatch.h"
#include <IGameVolumes.h>

#include "StatsRecordingMgr.h"
#include "ReplayPinger.h"

#include "PersistantStats.h"
#include "Audio/Announcer.h"
#include "VehicleClient.h"

static const float s_PingerAimRaycastDistance = 100.f; //Aiming at distances further than this amount can result in unwanted shooting direction
static const float s_PingerHeadMovementForReplayUpdate = 0.0005f; //If the head movement is less than this amount we don't bother telling the recording system
static const int s_PingerWeaponDirectionPoseModifierLayer = 3; //Needs to be larger than the head layer

CVehicleMovementPinger::CVehicleMovementPinger()
	: m_pHatch(NULL)
	, m_pLedgeAttachment(NULL)
	, m_ledgeEntityId(0)
	, m_lastReplayAimAng(ZERO)
	, m_weaponAng(0.f, 1.f, 0.f)
	, m_weaponJointId(-1)
	, m_headJointId(-1)
	, m_invTanWeaponBoneAngleLimit(1.f)
	, m_pingAttackDisableRipTime(0.f)
{
	CryCreateClassInstance("AnimationPoseModifier_OperatorQueue", m_poseModifier);
}

CVehicleMovementPinger::~CVehicleMovementPinger()
{

}

bool CVehicleMovementPinger::Init( IVehicle* pVehicle, const CVehicleParams& table )
{
	if(CVehicleMovementWalker::Init(pVehicle, table))
	{
		IEntity* pVehicleEntity = m_pVehicle->GetEntity();
		ICharacterInstance* pCharacterInstance = pVehicleEntity->GetCharacter(0);
		IDefaultSkeleton& rIDefaultSkeleton = pCharacterInstance->GetIDefaultSkeleton();

		const char* headBone = table.getAttr("headBone");
		const char* weaponBone = table.getAttr("weaponBone");

		m_headJointId = rIDefaultSkeleton.GetJointIDByName(headBone);
		m_weaponJointId = rIDefaultSkeleton.GetJointIDByName(weaponBone);

		if(table.getAttr("weaponMaxAngle",m_invTanWeaponBoneAngleLimit)) { m_invTanWeaponBoneAngleLimit = __fres(tan_tpl(DEG2RAD(m_invTanWeaponBoneAngleLimit))); }

		m_pLedgeAttachment = pCharacterInstance->GetIAttachmentManager()->GetInterfaceByName(table.getAttr("ledgeAttachment"));

		return true;
	}

	return false;
}

void CVehicleMovementPinger::PostInit()
{
	CVehicleMovementWalker::PostInit();

	CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();
	if (pRecordingSystem)
	{
		int count = m_pVehicle->GetWeaponCount();
		CRY_ASSERT_MESSAGE(count == 2, "If item count changes from 2, we need to update the recording system");
		
		if (count > 1)
		{
			pRecordingSystem->OnPingerSetup(m_pVehicle->GetEntityId(), m_pVehicle->GetWeaponId(0), m_pVehicle->GetWeaponId(1), m_weaponJointId, m_headJointId, m_maxSpeed);
		}
	}

	int numActions = m_pVehicle->GetActionCount();
	for(int i = 0; i < numActions; ++i)
	{
		if(m_pHatch=CAST_VEHICLEOBJECT(CVehicleActionPingerHatch, m_pVehicle->GetAction(i)))
		{
			break;
		}
	}
}

EInteractionType CVehicleMovementPinger::GetInteractionType( EntityId interactorId )
{
	// Don't show ripout prompt if the Pinger is in the middle of a Ripout (m_stopForCameraView!=0) or Ping Attack (m_pingAttackDisableRipTime>0).
	if(!m_pVehicle->IsDestroyed() && m_pHatch && m_stopForCameraView==0 && m_pingAttackDisableRipTime<=0.f)
	{
		return m_pHatch->GetInteractionType(interactorId);
	}

	return eInteraction_None;
}

//This function should only ever be called on the server
void CVehicleMovementPinger::SvVehicleHijack( CPlayer& player )
{
	// Don't allow ripouts if the Pinger is in the middle of a Ripout (m_stopForCameraView!=0) or Ping Attack (m_pingAttackDisableRipTime>0).
	if(m_pHatch && m_stopForCameraView==0 && m_pingAttackDisableRipTime<=0.f)
	{
		m_pHatch->SvVehicleHijack(player);
	}
}

void CVehicleMovementPinger::ClStartHijack( CPlayer& player, EntityId victimId )
{
	if(m_pHatch)
	{
		m_pHatch->ClStartRipOut(player, victimId);
	}
}


void CVehicleMovementPinger::Serialize( TSerialize ser, EEntityAspects aspects )
{
	CVehicleMovementWalker::Serialize(ser, aspects);

	if (ser.GetSerializationTarget() == eST_Network)
	{
		if((aspects&CVehicleMovementWalker::ASPECT_PINGER_WEAPON_CLIENT)!=0)
		{
			ser.Value("m_weaponAng", m_weaponAng, 'pHAn');
		}
	}
}

void CVehicleMovementPinger::PrePhysicsUpdate()
{
	CVehicleMovementWalker::PrePhysicsUpdate();

	const float frameTime = gEnv->pTimer->GetFrameTime();
	m_pingAttackDisableRipTime = max(m_pingAttackDisableRipTime-frameTime, 0.f);

	UpdateWeaponOrientation();

	CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();
	if (pRecordingSystem)
	{
		IEntity* pVehicleEntity = m_pVehicle->GetEntity();
		const QuatT& quat = pVehicleEntity->GetCharacter(0)->GetISkeletonPose()->GetAbsJointByID(m_headJointId);
		Vec3 ang( Ang3(quat.q) );
		if( !(ang-m_lastReplayAimAng).IsZeroFast(s_PingerHeadMovementForReplayUpdate) )
		{
			EntityId vehicleId = pVehicleEntity->GetId();
			AimIKInfo aiki(true, ang);
			pRecordingSystem->SetPlayerAimIK(vehicleId, aiki);
			m_lastReplayAimAng = ang;

			pRecordingSystem->SetWalkerWeaponDir(vehicleId, m_weaponAng);
		}
	}
}

bool CVehicleMovementPinger::StartDriving(EntityId driverId)
{
	if (CVehicleMovementWalker::StartDriving(driverId))
	{
		if (CGameRules* pGameRules = g_pGame->GetGameRules()) 
		{
			CBattlechatter* pBattlechatter = pGameRules->GetBattlechatter();
			if (pBattlechatter)
			{
				pBattlechatter->PlayerHasEnteredAPinger(driverId, m_pVehicle->GetEntity());
			}
	
			CAnnouncer::GetInstance()->Announce(driverId, "PingerActivated", CAnnouncer::eAC_inGame);
		}
		return true;
	}

	return false;
}

Vec3 CVehicleMovementPinger::GetLookDirection() const
{
	IEntity* pVehicleEntity = m_pVehicle->GetEntity();
	const QuatT& quat = pVehicleEntity->GetRotation() * pVehicleEntity->GetCharacter(0)->GetISkeletonPose()->GetAbsJointByID(m_headJointId);
	Vec3 direction = quat.q.GetColumn1();
	direction.z = 0.0f;
	direction.Normalize();
	return direction;
}

//We need to find out where the player would expect the weapon to hit when looking from the camera through the crosshair.
//From there we can orientate the pinger's weapon bone so that it shoots at that location
void CVehicleMovementPinger::UpdateWeaponOrientation()
{
	IActor* pDriver = m_pVehicle->GetDriver();
	if(pDriver)
	{
		//Weapon orientation
		IEntity* pVehicleEntity = m_pVehicle->GetEntity();
		ICharacterInstance* pCharacterInstance = pVehicleEntity->GetCharacter(0);
		ISkeletonPose* pSkelPose = pCharacterInstance->GetISkeletonPose();
		const QuatT entLoc(pVehicleEntity->GetWorldTM());
		const QuatT weaponQuatT(entLoc * pSkelPose->GetAbsJointByID(m_weaponJointId));

		Ang3 weaponAngles;

		if(pDriver->IsClient())
		{
			Vec3 desiredAimPos;
			IPhysicalEntity* pSkipEntities[12];
			int nSkip = m_pVehicle->GetSkipEntities(&pSkipEntities[0], 12);

			const CCamera& camera = gEnv->pRenderer->GetCamera();
			const Vec3 dir = camera.GetViewdir();
			Vec3 pos = camera.GetPosition();

			// Move the start point forward along the cam line to be the first point thats less than x degrees from the cam line from the muzzle pos.
			const Vec3 weaponOffset(weaponQuatT.t-pos);
			const float camT = (dir.Dot(weaponOffset)*__fres(dir.Dot(dir)));
			const float lengthForward = (((pos+(dir*camT))-weaponQuatT.t).GetLength()*m_invTanWeaponBoneAngleLimit);
			pos += (dir*(camT+lengthForward));

			static ray_hit hit;	
			if (gEnv->pPhysicalWorld->RayWorldIntersection(pos, dir*s_PingerAimRaycastDistance, ent_all,
				rwi_stop_at_pierceable|rwi_ignore_back_faces, &hit, 1, pSkipEntities, nSkip))
			{
				desiredAimPos = hit.pt;
			}
			else
			{
				desiredAimPos = pos + dir * s_PingerAimRaycastDistance;
			}

			const Vec3 forwardDir = (desiredAimPos - weaponQuatT.t).GetNormalized();
			Vec3 upDir = Vec3(0.f, 0.f, 1.f);
			const Vec3 sideDir = forwardDir.Cross(upDir).GetNormalized();
			upDir = sideDir.Cross(forwardDir).GetNormalized();

			Matrix34 matrix;
			matrix.SetFromVectors(sideDir, forwardDir, upDir, Vec3(ZERO));
			weaponAngles.SetAnglesXYZ(matrix);
			m_weaponAng = Vec3(weaponAngles);
			CHANGED_NETWORK_STATE(m_pVehicle,  CVehicleMovementWalker::ASPECT_PINGER_WEAPON_CLIENT);
		}
		else
		{
			weaponAngles = Ang3(m_weaponAng);
		}

		Quat weaponRotation;
		weaponRotation.SetRotationXYZ(weaponAngles);

#ifndef _RELEASE
		if((g_pGameCVars->v_walkerInfo&0x4)!=0)
		{
			static const ColorB blue(0x00,0x00,0xff,0xff);
			gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( weaponQuatT.t, blue, weaponQuatT.t+(weaponRotation.GetColumn1()*20.f), blue);
		}
#endif //_RELEASE

		weaponRotation = entLoc.q.GetInverted() * weaponRotation;

		IAnimationPoseModifierPtr modPtr = m_poseModifier;
		pCharacterInstance->GetISkeletonAnim()->PushPoseModifier(s_PingerWeaponDirectionPoseModifierLayer, modPtr, "PingerWeaponBone");
		m_poseModifier->PushOrientation(m_weaponJointId, IAnimationOperatorQueue::eOp_Override, weaponRotation);
	}
}

void CVehicleMovementPinger::AttachLedgesToHead()
{
	if(m_pLedgeAttachment && !m_ledgeEntityId)
	{
		if(IEntity* pVehicleEntity = m_pVehicle->GetEntity())
		{
			if(IEntityClass* pLedgeObjectClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("LedgeObject"))
			{
				const int count = pVehicleEntity->GetChildCount();
				for(int i=0; i<count; i++)
				{
					if(IEntity* pLedgeEntity = pVehicleEntity->GetChild(i))
					{
						if(pLedgeEntity->GetClass()==pLedgeObjectClass)
						{
							CEntityAttachment* pEntityAttachment = new CEntityAttachment();
							pLedgeEntity->DetachThis();
							pEntityAttachment->SetEntityId(pLedgeEntity->GetId());
							m_pLedgeAttachment->AddBinding(pEntityAttachment);
							m_ledgeEntityId = pLedgeEntity->GetId();
							break;
						}
					}
				}
			}
		}
	}
}

void CVehicleMovementPinger::ProcessEvent( SEntityEvent& event )
{
	CVehicleMovementWalker::ProcessEvent(event);

	if(event.event == ENTITY_EVENT_LEVEL_LOADED)
	{
		AttachLedgesToHead();
	}
}

void CVehicleMovementPinger::OnVehicleEvent( EVehicleEvent event, const SVehicleEventParams& params )
{
	switch( event )
	{
	case eVE_PassengerEnter:
		{
			//record to telemetry
			EntityId playerId = params.entityId;
			if( IActorSystem* pActorSystem = gEnv->pGame->GetIGameFramework()->GetIActorSystem() )
			{
				if( IActor* pActor = pActorSystem->GetActor( playerId ) )
				{
					CStatsRecordingMgr::TryTrackEvent( pActor, eGSE_Pinger_Use, true );

					if( g_pGame->GetClientActorId() == playerId )
					{
						if( CPersistantStats* pStats = g_pGame->GetPersistantStats() )
						{
							pStats->TrackInPinger( true );
						}
					}
				}
			}
		}
		break;
	case eVE_PassengerExit:
		{
			//record to telemetry
			EntityId playerId = params.entityId;
			if( IActorSystem* pActorSystem = gEnv->pGame->GetIGameFramework()->GetIActorSystem() )
			{
				if( IActor* pActor = pActorSystem->GetActor( playerId ) )
				{
					CStatsRecordingMgr::TryTrackEvent( pActor, eGSE_Pinger_Use, false );

					if( g_pGame->GetClientActorId() == playerId )
					{
						if( CPersistantStats* pStats = g_pGame->GetPersistantStats() )
						{
							pStats->TrackInPinger( false );
						}
					}
				}
			}

		}
		break;

	case eVE_Repair:
	case eVE_Damaged:
		{
			//record to telemetry
			if( IActor* pDriver = m_pVehicle->GetDriver() )
			{
				CStatsRecordingMgr::TryTrackEvent( pDriver, eGSE_Pinger_HealthChanged, params.fParam );
			}
		}
		break;

	case eVE_Destroyed:
		{
			if(params.entityId == g_pGame->GetIGameFramework()->GetClientActorId())
			{
				if(IActor* pDriver=m_pVehicle->GetDriver())
				{
					if(CGameRules *pGameRules = g_pGame->GetGameRules())
					{
						if(!pGameRules->IsTeamGame() || (pGameRules->GetTeam(params.entityId)!=pGameRules->GetTeam(pDriver->GetEntityId())))
						{
							CPlayerProgression::GetInstance()->Event(EPP_DestroyEnemyPinger);
						}
					}
				}
			}
		}
		break;
	
	case eVE_PingerPulseBegin:
		{
			m_pingAttackDisableRipTime = params.fParam + 2.f;
		}
		break;

	}

	CVehicleMovementWalker::OnVehicleEvent( event, params );
}

void CVehicleMovementPinger::OnEvent( EVehicleMovementEvent event, const SVehicleMovementEventParams& params )
{
	if( event == eVME_StoodOnChange )
	{
		//TODO: try to work out if we're on the head rather than feet
		if( IActor* pActor = (IActor*)( params.sParam )  )
		{
			CStatsRecordingMgr::TryTrackEvent( pActor, eGSE_Pinger_StandOn, params.bValue );
		}
	}

	CVehicleMovementWalker::OnEvent( event, params );
}

DEFINE_VEHICLEOBJECT(CVehicleMovementPinger);
