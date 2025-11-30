#include "StdAfx.h"
#include "PingerPulse.h"
#include "VehicleClient.h"
#include "Player.h"
#include "VehicleSystem/Vehicle.h"
#include "VehicleSystem/VehicleSeat.h"
#include "HologramManager.h"

#include "StatsRecordingMgr.h"

static const int sMaxEntitiesToConsider = MAX_PLAYER_LIMIT + MAX_HOLOGRAMS;
static const int sPingCounterMax  = 8;

CVehiclePingerPulse::CVehiclePingerPulse() : m_pVehicle(NULL)
																					 , m_pSeat(NULL) 
																					 , m_cooldownTime(0.f)
																					 , m_invCooldownTime(0.f)
																					 , m_currentCooldownTime(0.f)
																					 , m_blastRadius(0.f)
																					 , m_killRadiusSquared(0.f)
																					 , m_tagTime(0.f)
																					 , m_blastDelay(0.f)
																					 , m_timeUntilBlast(0.f)
																					 , m_pingCount(0)
																					 , m_pActionController(NULL)
																					 , m_pingFragTagID(TAG_ID_INVALID)
																					 , m_blastHeight(0.f)
																					 , m_drainBar(-2)
																					 , m_pBlastEffect(NULL)
																					 , m_Damage(0.f)
																					 , m_pIEntityAudioProxy(NULL)
																					 , m_pulseHitType(0)
{
}

CVehiclePingerPulse::~CVehiclePingerPulse()
{

}

void CVehiclePingerPulse::Reset()
{
	m_currentCooldownTime = 0.f;
	m_timeUntilBlast = 0.f;
}

void CVehiclePingerPulse::Release()
{
	SAFE_RELEASE(m_pBlastEffect);
	delete this;
}

bool CVehiclePingerPulse::Init(IVehicle* pVehicle, IVehicleSeat* pSeat, const CVehicleParams& table)
{
	m_pVehicle = pVehicle;
	m_pSeat = pSeat;

	m_pActionController = m_pVehicle->GetAnimationComponent().GetActionController();
	CRY_ASSERT_MESSAGE(m_pActionController, "There is no ActionController for the PingerPulse class.");
	if(!m_pActionController)
		return false;

	m_pingFragTagID = m_pActionController->GetContext().controllerDef.m_fragmentIDs.Find("BigPing");
	CRY_ASSERT_MESSAGE(m_pingFragTagID!=TAG_ID_INVALID,"Could not find Fragment Tag, BigPing.");

	if( CGameRules* pGameRules = g_pGame->GetGameRules() )
	{
		m_pulseHitType = pGameRules->GetHitTypeId("pingerPing");
	}

	pVehicle->SetObjectUpdate(this, IVehicle::eVOU_AlwaysUpdate);

	table.getAttr("CooldownTime", m_cooldownTime);
	m_invCooldownTime = m_cooldownTime>0.f ? __fres(m_cooldownTime) : 0.f;
	table.getAttr("BlastRadius", m_blastRadius);

	table.getAttr("KillRadius", m_killRadiusSquared);
	m_killRadiusSquared *= m_killRadiusSquared;

	table.getAttr("BlastHeight", m_blastHeight);

	table.getAttr("Damage", m_Damage);


	if( table.haveAttr("TagTime") )
	{
		table.getAttr("TagTime", m_tagTime);
	}

	if( table.haveAttr("BlastDelay") )
	{
		table.getAttr("BlastDelay", m_blastDelay);
	}

	if( table.haveAttr("DrainBar") )
	{
		table.getAttr("DrainBar", m_drainBar);
	}

	if( table.haveAttr("BlastEffect") )
	{
		const char* effectName;
		table.getAttr("BlastEffect", &effectName);
		m_pBlastEffect = gEnv->pParticleManager->FindEffect(effectName, "CVehiclePingerPulse::Init");
		if (m_pBlastEffect)
		{
			m_pBlastEffect->AddRef();
		}
	}

	if( table.haveAttr("BlastSound") )
	{
		m_pIEntityAudioProxy = static_cast<IEntityAudioProxy*>(pVehicle->GetEntity()->GetProxy(ENTITY_PROXY_AUDIO));

		m_blastSound = table.getAttr("BlastSound");
	}

	const char* szPulseAttachmentName = NULL;
	if(table.getAttr("pulseAttachment",&szPulseAttachmentName))
	{
		ICharacterInstance* pPingerCharacterInstance = pVehicle->GetEntity()->GetCharacter(0);
		if(pPingerCharacterInstance)
		{
			m_pPulseAttachment = pPingerCharacterInstance->GetIAttachmentManager()->GetInterfaceByName(szPulseAttachmentName);
		}
	}

	return true;
}

void CVehiclePingerPulse::OnAction( const TVehicleActionId actionId, int activationMode, float value )
{
	if(actionId == eVAI_Attack3) //The horn of death and destruction!
	{
		if(m_currentCooldownTime <= 0.f)
		{
			m_pingCount = (m_pingCount + 1)&(sPingCounterMax - 1);
			m_pSeat->ChangedNetworkState(CVehicle::ASPECT_SEAT_ACTION);
			PreparePing();
		}
	}
}

void CVehiclePingerPulse::Serialize( TSerialize ser, EEntityAspects aspects )
{
	if(ser.GetSerializationTarget() == eST_Network && aspects & CVehicle::ASPECT_SEAT_ACTION)
	{
		int previousPingCount = m_pingCount;
		ser.Value("m_PingCount", m_pingCount, 'ui3');

		if(previousPingCount != m_pingCount)
		{
			PreparePing();
		}
	}
}

void CVehiclePingerPulse::Update( const float deltaTime )
{
	if(m_timeUntilBlast)
	{
		m_timeUntilBlast -= deltaTime;
		if(m_timeUntilBlast <= 0.f)
		{
			m_timeUntilBlast = 0.f;
			ActivatePing();
		}
	}
	else if(m_currentCooldownTime)
	{
		m_currentCooldownTime = max(m_currentCooldownTime - deltaTime, 0.f);
	}
}

//Start any pre-fire animation/effects/etc
void CVehiclePingerPulse::PreparePing()
{
	if(m_pingFragTagID!=TAG_ID_INVALID)
	{
		m_pActionController->Queue(*new TAction<SAnimationContext>(3, m_pingFragTagID));
	}
	m_timeUntilBlast = m_blastDelay;
	m_currentCooldownTime = m_blastDelay + m_cooldownTime;
	if(!m_timeUntilBlast)
	{
		ActivatePing();
	}

	// Notify vehicle of Pinger Pulse activation.
	SVehicleEventParams	params;
	params.fParam = m_timeUntilBlast;
	m_pVehicle->BroadcastVehicleEvent((EVehicleEvent)((int)eVE_PingerPulseBegin), params);
}

//Fire the actual attack
void CVehiclePingerPulse::ActivatePing()
{
	const QuatT blastTransform = m_pPulseAttachment ? (QuatT(m_pVehicle->GetEntity()->GetWorldTM())*m_pPulseAttachment->GetAttModelRelative()) : QuatT(m_pVehicle->GetEntity()->GetWorldTM());
	const Vec3 blastOrigin(blastTransform.t);

	if(m_pBlastEffect)
	{
		m_pBlastEffect->Spawn(true, QuatTS(blastTransform.q,blastTransform.t,1.f));
	}

	/*if(m_pIEntityAudioProxy)
	{
		m_pIEntityAudioProxy->PlaySound(m_blastSound.c_str(), Vec3(ZERO), blastTransform.q.GetColumn1(), FLAG_SOUND_3D, 0, eSoundSemantic_Vehicle);
	}*/

	//Find who is in the blast radius first
	IPhysicalEntity *pEnts[sMaxEntitiesToConsider];
	IPhysicalEntity **ppEnts = pEnts;
	int numEntities = 0;
	const Vec3 boxMin(blastOrigin-Vec3(m_blastRadius,m_blastRadius,m_blastHeight));
	const Vec3 boxMax(blastOrigin+Vec3(m_blastRadius,m_blastRadius,m_blastHeight));

#ifndef _RELEASE
	IPersistantDebug* pDebug = (g_pGameCVars->v_walkerInfo&0x8) ? gEnv->pGame->GetIGameFramework()->GetIPersistantDebug() : NULL;
	if(pDebug)
	{
		pDebug->Begin("PingerPulse", false);
		pDebug->AddAABB(boxMin, boxMax, ColorF(1.f,1.f,1.f,1.f), 10.f);
		pDebug->AddCylinder( (boxMin+boxMax)*0.5f, Vec3(0.f,0.f,1.f), sqrt_fast_tpl(m_killRadiusSquared), boxMax.z-boxMin.z, ColorF(1.f,0.5f,0.f,1.f), 10.f );
	}
#endif //_RELEASE
#if ( !defined(PS3) && !defined(XENON) )
	//PC - Everyone does the physics box check
	numEntities = gEnv->pPhysicalWorld->GetEntitiesInBox(boxMin, boxMax, ppEnts, ent_living, sMaxEntitiesToConsider);
#else
	//Console - server does box check, clients check only themselves
	if(gEnv->bServer)
	{
		numEntities = gEnv->pPhysicalWorld->GetEntitiesInBox(boxMin, boxMax, ppEnts, ent_living, sMaxEntitiesToConsider);
	}
	else
	{
		//Check only our local player - numEntities will be 0 or 1
		if(IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor())
		{
			IEntity* pPlayerEntity = pActor->GetEntity();
			if(IPhysicalEntity* pPlayerPhysics = pPlayerEntity->GetPhysics())
			{
				const AABB bounds(boxMin, boxMax);
				if(bounds.IsContainPoint(pPlayerEntity->GetWorldPos()))
				{
					numEntities = 1;
					pEnts[0] = pPlayerPhysics;
				}
			}
			else
			{
				CryLogAlways("Player didn't have any physics during a Pinger Pulse range check.");
			}
		}
	}
#endif

	IActorSystem* pActorSystem = gEnv->pGame->GetIGameFramework()->GetIActorSystem();

	CGameRules* pGameRules = g_pGame->GetGameRules();
	IActor* pDriver = m_pVehicle->GetDriver();
	EntityId driverId = pDriver ? pDriver->GetEntityId() : 0;
	bool isTeamGame = pGameRules->IsTeamGame();
	int driversTeam = isTeamGame ? pGameRules->GetTeam(driverId) : 0;

	//For each player find check whether they're also in the kill radius
	for(int i = 0; i < numEntities; ++i)
	{
		IEntity * pEntity = (IEntity*) pEnts[i]->GetForeignData(PHYS_FOREIGN_ID_ENTITY);
		if( pEntity && (!isTeamGame || driversTeam != pGameRules->GetTeam(pEntity->GetId())) ) //Skip people on the same team
		{
			EntityId playerId = pEntity->GetId();
			IActor* pActor = pActorSystem->GetActor(playerId);
			if(pActor && pActor->IsPlayer())
			{
				CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
				const Vec3 playerPos = pEntity->GetWorldPos();

				float distanceFromBlastSquared = blastOrigin.GetSquaredDistance2D(playerPos);
				if(distanceFromBlastSquared <= m_killRadiusSquared)
				{
					//Let the server do the killing
					if(gEnv->bServer)
					{
						HitInfo pingHit;

						pingHit.damage = m_Damage;
						pingHit.shooterId = driverId;
						pingHit.targetId = playerId;
						pingHit.pos = playerPos;
						pingHit.dir = (playerPos - blastOrigin).GetNormalized();
						pingHit.explosion = true;
						pingHit.material = 0;
						pingHit.type = m_pulseHitType;

						pGameRules->ServerHit(pingHit);
					}
				}
				else
				{
					if(pPlayer->GetNanoSuit() && m_drainBar >= -1)
					{
						//Drain suit energy from selected bar(s) (-1 = all, otherwise see ENanoSuitEnergyBar)
						SNanoSuitEvent suitEvent;
						suitEvent.event = eNanoSuitEvent_ENERGY_DRAIN;
						suitEvent.fParam = pPlayer->GetNanoSuit()->GetGameParams().GetEnergy().GetMaxEnergy();
						suitEvent.nParam = m_drainBar;
						pPlayer->SendActorSuitEvent(suitEvent);
					}

					//Show on radar (Handle on server as clients would end up sending a request to the server anyway)
					if(gEnv->bServer && driverId && m_tagTime > 0.f)
					{
						pGameRules->RequestTagEntity(driverId, playerId, m_tagTime, CGameRules::eRTR_Tagging);
					}
				}
#ifndef _RELEASE
				if(pDebug)
				{
					pDebug->AddLine(playerPos, playerPos+Vec3(0.f,0.f,3.f), distanceFromBlastSquared<=m_killRadiusSquared ? ColorF(1.f,0.f,0.f,1.f) : ColorF(0.f,1.f,0.f,1.f), 10.f);
				}
#endif //_RELEASE
			}
		}
	}

	if( pDriver )
	{
		//log pulse activation on the driver's telemetry track
		CStatsRecordingMgr::TryTrackEvent( pDriver, eGSE_Pinger_UsePulse );
	}
}

void CVehiclePingerPulse::GetMemoryUsage(ICrySizer * s) const
{
	s->Add(*this);
	s->AddObject(m_blastSound);
}

DEFINE_VEHICLEOBJECT(CVehiclePingerPulse);
