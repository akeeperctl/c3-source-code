#include "StdAfx.h"
#include "VehicleActionPingerHatch.h"

#include "HUD/HUDTypes.h"
#include "GameRules.h"
#include "Player.h"
#include "VehicleMovementWalker.h"
#include "ActionMultiCoopAnim.h"
#include "IAnimatedCharacter.h"
#include "StatsRecordingMgr.h"

#ifndef _RELEASE
#include "Utility/CryWatch.h"
#endif //_RELEASE

CVehicleActionPingerHatch::CVehicleActionPingerHatch()
	: m_pAnimatedCharacter(NULL)
	, m_pHatchAttachment(NULL)
	, m_pHatchCharacterInstance(NULL)
	, m_pHumanAnimDb(NULL)
	, m_pPingerAnimDb(NULL)
	, m_pCoopAnimAction(NULL)
	, m_hatchState(eHS_None)
	, m_victimId(0)
	, m_attackerId(0)
	, m_minHijackDistSqr(4.f)
	,	m_hatchRadius(1.f)
{
}

CVehicleActionPingerHatch::~CVehicleActionPingerHatch()
{
}

void CVehicleActionPingerHatch::Release()
{
	SetHatchStateAndIDs(eHS_Closed,0,0);
	m_pVehicle->UnregisterVehicleEventListener(this);
	FinishRipout();
	SAFE_RELEASE(m_pCoopAnimAction);
	delete this;
}

void CVehicleActionPingerHatch::Reset()
{
	SetHatchStateAndIDs(eHS_Closed,0,0);
}

int CVehicleActionPingerHatch::OnEvent( int eventType, SVehicleEventParams& eventParams )
{
	return 1;
}

void CVehicleActionPingerHatch::OnVehicleEvent( EVehicleEvent event, const SVehicleEventParams& params )
{
}

bool CVehicleActionPingerHatch::Init( IVehicle* pVehicle, const CVehicleParams& table )
{
	m_pVehicle = pVehicle;
	m_pAnimatedCharacter = static_cast<IAnimatedCharacter*>(pVehicle->GetGameObject()->QueryExtension("AnimatedCharacter"));
	CRY_ASSERT_MESSAGE(m_pAnimatedCharacter, "CVehicleActionPingerHatch::Init - Needs AnimatedCharacter extension but couldn't obtain it");

	if (m_pAnimatedCharacter)
	{
		m_pAnimatedCharacter->UpdateCharacterPtrs();
	}

	pVehicle->SetObjectUpdate(this, IVehicle::eVOU_AlwaysUpdate);
	pVehicle->RegisterVehicleEventListener(this, "PingerHatch");

	SetHatchStateAndIDs(eHS_Closed,0,0);

	if( table.getAttr("HatchActivationDist", m_minHijackDistSqr) )
	{
		m_minHijackDistSqr *= m_minHijackDistSqr;
	}
	table.getAttr("HatchRadius", m_hatchRadius);

	ICharacterInstance* pPingerCharacterInstance = pVehicle->GetEntity()->GetCharacter(0);
	CRY_ASSERT(pPingerCharacterInstance);

	if(pPingerCharacterInstance)
	{
		m_pHatchAttachment = pPingerCharacterInstance->GetIAttachmentManager()->GetInterfaceByName("mp_hatch");
		if( m_pHatchAttachment )
		{
			IAttachmentObject* pAttObj = m_pHatchAttachment->GetIAttachmentObject();
			CRY_ASSERT_MESSAGE(pAttObj,"Could not find an attachment objects for \"mp_hatch\" on pinger model.");
			if(pAttObj)
			{
				m_pHatchCharacterInstance = pAttObj->GetICharacterInstance();
			}
		}
	}

	m_pHumanAnimDb = gEnv->pGame->GetIGameFramework()->GetMannequinInterface().GetAnimationDatabaseManager().Load("Animations/Mannequin/ADB/humanSlaveAnims3P.adb");
	m_pPingerAnimDb = gEnv->pGame->GetIGameFramework()->GetMannequinInterface().GetAnimationDatabaseManager().Load("Animations/Mannequin/ADB/alienPingerSlaveAnims.adb");

	CRY_ASSERT_MESSAGE(m_pHatchAttachment, "CVehicleActionPingerHatch::Init - No mp_hatch attachment found, or object object");
	CRY_ASSERT(m_pHatchCharacterInstance);
	CRY_ASSERT_MESSAGE(m_pHumanAnimDb,"Cannot find animdb at: Animations/Mannequin/ADB/humanSlaveAnims3P.adb");
	CRY_ASSERT_MESSAGE(m_pPingerAnimDb,"Cannot find animdb at: Animations/Mannequin/ADB/alienPingerSlaveAnims.adb");

	return true;
}

void CVehicleActionPingerHatch::StartRipOut(CPlayer& attacker, CPlayer& victim)
{
	if(m_pHatchCharacterInstance && !m_pCoopAnimAction && PlayerMannequin.fragments.pingerRipout.pTagDefinition)
	{
		if(IActionController* pActionController = attacker.GetAnimatedCharacter()->GetActionController())
		{
			if(IEntity* pPingerEntity = m_pVehicle->GetEntity())
			{
				if(ISkeletonPose* pHatchSkelPose = m_pHatchCharacterInstance->GetISkeletonPose())
				{
					UpdateHatchQuat();

					CActionMultiCoopAnimation::ParamFlags attackerParams
						= CActionMultiCoopAnimation::ePF_DisablePhysics
						| CActionMultiCoopAnimation::ePF_ApplyDeltas
						| CActionMultiCoopAnimation::ePF_AnimControlledCam
						| CActionMultiCoopAnimation::ePF_HolsterItem
						| CActionMultiCoopAnimation::ePF_AnimCtrldMovement
						| (victim.IsClient()?CActionMultiCoopAnimation::ePF_RenderNearest:0);

					TagState fragTags = TAG_STATE_EMPTY;
					PlayerMannequin.fragments.pingerRipout.pTagDefinition->Set(fragTags,PlayerMannequin.fragments.pingerRipout.fragmentTagIDs.targetFP,victim.IsClient());

					CPingerRipOutAction* pCoopAnimAction = new CPingerRipOutAction( m_hatchWorldTransform, PlayerMannequin.fragmentIDs.pingerRipout, fragTags, attacker, attackerParams, attacker.GetEntityId(), victim.GetEntityId() );

					CActionMultiCoopAnimation::ParamFlags victimParams
						= CActionMultiCoopAnimation::ePF_DisablePhysics
						| CActionMultiCoopAnimation::ePF_ApplyDeltas
						| CActionMultiCoopAnimation::ePF_AnimControlledCam
						| CActionMultiCoopAnimation::ePF_HolsterItem
						| CActionMultiCoopAnimation::ePF_AnimCtrldMovement
						| (attacker.IsClient()?CActionMultiCoopAnimation::ePF_RenderNearest:0);

					pCoopAnimAction->AddSlave( new CActionMultiCoopAnimation::SPlayerParticipant( victim, PlayerMannequin.tagIDs.slaveHuman, PlayerMannequin.contextIDs.SlaveChar, m_pHumanAnimDb, victimParams ) );

					CActionMultiCoopAnimation::ParamFlags pingerParams
						= ((attacker.IsClient()||victim.IsClient())?CActionMultiCoopAnimation::ePF_RenderNearest:0);
					pCoopAnimAction->AddSlave( new CActionMultiCoopAnimation::SParticipant( *m_pAnimatedCharacter, m_pHatchCharacterInstance, PlayerMannequin.tagIDs.slaveAlienPinger, PlayerMannequin.contextIDs.SlaveObject, m_pPingerAnimDb, pingerParams ) );

					m_pCoopAnimAction = pCoopAnimAction;
					m_pCoopAnimAction->AddRef();

					pActionController->Queue(*pCoopAnimAction);

					// Store the IDs and the State.
					EntityId attackerId = attacker.GetEntityId();
					EntityId victimId = victim.GetEntityId();
					SetHatchStateAndIDs(eHS_RipOpen,attackerId,victimId);

					if(gEnv->bServer)
					{
						// Invoke the RMI to trigger the ripout.
						attacker.GetGameObject()->InvokeRMIWithDependentObject(CPlayer::ClStartVehicleHijack(), CPlayer::StartVehicleHijackParams(m_pVehicle->GetEntityId(),victimId), eRMI_ToRemoteClients, attackerId);

						// Remove the Victim Driver.
						m_pVehicle->EvictAllPassengers();

						// Lock the seat.
						m_pVehicle->GetSeatById(1)->SetLocked(eVSLS_Locked);
					}

					// Position the Victim just abover the hatch.
					victim.GetEntity()->SetWorldTM(Matrix34(m_hatchWorldTransform));

					// Set the ActorStats for the Players.
					attacker.GetActorStats()->pingerRipState = SActorStats::ePRS_Attacker;
					victim.GetActorStats()->pingerRipState = SActorStats::ePRS_Victim;

					// Indestructible
					SVehicleEventParams params;
					params.bParam = true;
					m_pVehicle->BroadcastVehicleEvent(eVE_Indestructible, params);

					// Lock the Pinger's head rotation.
					params.bParam = true;
					params.fParam = 1000.f;	// Don't force the pitch to be a specific angle.
					m_pVehicle->BroadcastVehicleEvent(eVE_LockBoneRotation, params);

					// Track the Rip Out.
					CStatsRecordingMgr::TryTrackEvent( &attacker, eGSE_Pinger_Hijack, victim.GetEntityId() );

					return;
				}
			}
		}
	}

	// Failed.
	SetHatchStateAndIDs(eHS_Closed,0,0);
}

void CVehicleActionPingerHatch::FinishRipout()
{
	if(m_pCoopAnimAction)
	{
		const IAction::EStatus status = m_pCoopAnimAction->GetStatus();
		if(status==IAction::Installed || status==IAction::Pending)
		{
			m_pCoopAnimAction->ForceFinish();
		}
		
		SAFE_RELEASE(m_pCoopAnimAction);

		if(gEnv->bServer)
		{
			// Unlock the seat and make the Attacker enter the Vehicle.
			IVehicleSeat* pSeat = m_pVehicle->GetSeatById(1);
			pSeat->SetLocked(eVSLS_Unlocked);
			if(m_attackerId)
			{
				pSeat->Enter(m_attackerId, false);
			}
		}

		// Clear the state and IDs locally.
		SetHatchStateAndIDs(eHS_Closed,0,0);

		// Not Indestructible
		SVehicleEventParams params;
		params.bParam = false;
		m_pVehicle->BroadcastVehicleEvent(eVE_Indestructible, params);

		// Unlock the Pinger's head rotation.
		params.bParam = false;
		params.fParam = 1000.f;	// Don't force the pitch to be a specific angle.
		m_pVehicle->BroadcastVehicleEvent(eVE_LockBoneRotation, params);
	}
}

// SERVER ONLY - StartRipOut triggers RMI to initiate Client rip out.
void CVehicleActionPingerHatch::SvVehicleHijack(CPlayer& player)
{
	if(m_hatchState == eHS_Closed)
	{
		// Make sure the Ids are reset.
		SetHatchStateAndIDs(m_hatchState,0,0);

		// Get the victim.
		if(CPlayer* pVictim = static_cast<CPlayer*>(m_pVehicle->GetDriver()))
		{
			StartRipOut(player,*pVictim);
		}
	}
}

void CVehicleActionPingerHatch::Update(const float deltaTime)
{
#ifndef _RELEASE
	if(g_pGameCVars->v_walkerInfo&0x2)
	{
		CryWatch("[%s] anim[%p] state[%s] attID[%d] vicID[%d] seat[%d]",
						m_pVehicle->GetEntity()->GetName(),
						m_pCoopAnimAction,
						m_hatchState==eHS_Closed?"Closed":m_hatchState==eHS_RipOpen?"RipOpen":"None",
						m_attackerId,
						m_victimId,
						m_pVehicle->GetSeatById(1)->GetLockedStatus() );
	}
#endif //_RELEASE

	if(m_pCoopAnimAction)
	{
		const IAction::EStatus status = m_pCoopAnimAction->GetStatus();
		if(status==IAction::Finished || status==IAction::None)
		{
			FinishRipout();
		}
		else if(status==IAction::Installed)
		{
			UpdateHatchQuat();
			m_pCoopAnimAction->UpdateSceneRoot(m_hatchWorldTransform);
		}
	}
}

void CVehicleActionPingerHatch::UpdateHatchQuat()
{
	if(m_pHatchAttachment)
	{
		m_hatchWorldTransform = QuatT(m_pVehicle->GetEntity()->GetWorldTM()) * m_pHatchAttachment->GetAttModelRelative();
	}
}

EInteractionType CVehicleActionPingerHatch::GetInteractionType(EntityId interactorId)
{
	//Needs to be a player at the right height for ripping the hatch open
	IActor* pRipper = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(interactorId);
	if(m_hatchState == eHS_Closed && pRipper && pRipper->IsPlayer())
	{
		bool canRip = true;
		IActor* pDriver = m_pVehicle->GetDriver();
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if(pGameRules && pGameRules->IsTeamGame() && pDriver)
		{
			canRip = pGameRules->GetTeam(interactorId) != pGameRules->GetTeam(pDriver->GetEntityId());
		}

		if(canRip)
		{
			if(const CActor* pRipperImpl=static_cast<CActor*>(pRipper))
			{
				if(pRipperImpl->GetActorPhysics().groundColliderId == m_pVehicle->GetEntityId() )
				{
					UpdateHatchQuat();
					const Matrix34& playerMat = pRipper->GetEntity()->GetWorldTM();
					const Vec3 hatchPos(m_hatchWorldTransform.t);
					const float distSqr = (playerMat.GetTranslation()-hatchPos).GetLengthSquared();
					if(distSqr<m_minHijackDistSqr)
					{
						const CCamera& camera = gEnv->pRenderer->GetCamera();
						const Vec3 camPos(camera.GetPosition());
						const Vec3 camDir(camera.GetViewdir().GetNormalized());

						Lineseg line(camPos,camPos+(camDir*10.0f));
						Sphere hatch(hatchPos, m_hatchRadius);
						Vec3 intPoint;
						if( Intersect::Lineseg_SphereFirst(line,hatch,intPoint) )
						{
							return pDriver ? eInteraction_HijackVehicle : eInteraction_Use;
						}
					}
				}
				else if(!pDriver)
				{
					// Not on the Pinger, but we might still be able to get in.
					//todo - Add larger radius entry check for regular use.
				}
			}
		}
	}

	return eInteraction_None;
}

void CVehicleActionPingerHatch::SetHatchStateAndIDs( const EHatchState newState, EntityId attackerId, EntityId victimId )
{
	m_hatchState=newState;
	SetEntityId(m_attackerId, attackerId);
	SetEntityId(m_victimId, victimId);
}

/*static*/ void CVehicleActionPingerHatch::SetEntityId(EntityId& currentId, EntityId newId)
{
	if(currentId!=newId)
	{
		if(CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(currentId)))
		{
			if(SActorStats* pStats = pActor->GetActorStats())
			{
				pStats->pingerRipState = SActorStats::ePRS_None;
			}
		}
		currentId = newId;
	}
}

void CVehicleActionPingerHatch::ClStartRipOut( CPlayer& attacker, EntityId victimId )
{
	IActorSystem* pActorSys = g_pGame->GetIGameFramework()->GetIActorSystem();
	IActor* pVictim = pActorSys->GetActor(victimId);
	if(	pVictim && pVictim->IsPlayer() )
	{
		StartRipOut(attacker,*static_cast<CPlayer*>(pVictim));
	}
}

DEFINE_VEHICLEOBJECT(CVehicleActionPingerHatch);

//////////////////////////////////////////////////////////////////////////

void CPingerRipOutAction::OnActionEvent( const uint32 eventCRC )
{
	CActionMultiCoopAnimation::OnActionEvent(eventCRC);

	static uint32 killEventCRC = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase("RipOutKill");
	const EntityId localClientId = g_pGame->GetIGameFramework()->GetClientActorId();
	if(eventCRC==killEventCRC && localClientId==m_victimId)
	{
		if(CActor* pVictimActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_victimId)))
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();
			IEntity* pVictim = pVictimActor->GetEntity();
			const Vec3 victimPos(pVictim->GetWorldPos());
			const Vec3 victimVel(0.f,0.f,1.f);

			// Process the hit.
			HitInfo hit;
			hit.targetId = m_victimId;
			hit.shooterId = m_killerId;
			hit.weaponId = m_killerId;
			hit.damage = 10000.f;
			hit.type = CGameRules::EHitType::PingerRipOut;
			hit.pos = victimPos;
			hit.dir = victimVel;
			hit.normal = -hit.dir;
			hit.forceLocalKill = true; 
			hit.remote = false;

			if(gEnv->bServer)
			{
				pGameRules->ServerHit(hit);
			}
			else
			{
				pGameRules->ClientHit(hit);
			}
		}
	}
}
