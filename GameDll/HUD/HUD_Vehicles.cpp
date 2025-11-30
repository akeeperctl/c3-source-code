#include "StdAfx.h"
#include "HUD_Vehicles.h"

#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"

#include "IVehicleSystem.h"
#include "StringUtils.h"
#include "Player.h"


CHUD_Vehicles::CHUD_Vehicles()
: m_vehicleHUD(NULL)
, m_vehicleId(0)
, m_root(NULL)
, m_object(NULL)
, m_localActorId(0)
, m_forceShow(0)
, m_relspeed(0)
, m_maxspeed(15.0f)
, m_health(0)
, m_dirty(eDF_None)
{	
	REGISTER_CVAR2("hud_forceShowVehicleHUD", &m_forceShow, m_forceShow, 0, "Draws the names of the active states etc. on screen");
}

CHUD_Vehicles::~CHUD_Vehicles()
{
	gEnv->pConsole->UnregisterVariable("hud_forceShowVehicleHUD", true);

	g_pGame->GetIGameFramework()->GetIVehicleSystem()->UnregisterVehicleUsageEventListener( m_localActorId, this );

	if(m_vehicleId)
	{
		OnEndUse(m_localActorId, g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId));
	}
}

void CHUD_Vehicles::Init() 
{
	m_vehicleHUD = GetAsset("Vehicles");
	HUD_FLASHVAROBJ_REG(m_vehicleHUD, "_root", m_root);
	HUD_FLASHVAROBJ_REG(m_vehicleHUD, "Root", m_object);
}

void CHUD_Vehicles::PreDelete() 
{
	HUD_FLASHOBJ_SAFERELEASE(m_root);
	HUD_FLASHOBJ_SAFERELEASE(m_object);
}

void CHUD_Vehicles::Update(float frameTime) 
{
	if(!m_vehicleId)
		return;

	UpdateVehicleStats();

	if(m_dirty & eDF_Speed)
	{
		IFlashVariableObject* component = NULL;
		if(m_object->GetMember("SpeedBar", component) && component)
		{
			component->GotoAndStop(m_relspeed);
			HUD_FLASHOBJ_SAFERELEASE(component);
		}
		const int absspeed = int_round((float)m_relspeed * 0.01f * m_maxspeed);
		m_root->SetMember("Speed", absspeed);
	}

	if(m_dirty & eDF_Health)
	{
		IFlashVariableObject* component = NULL;
		if(m_object->GetMember("HealthBar", component) && component)
		{
			component->GotoAndStop(m_health);
			HUD_FLASHOBJ_SAFERELEASE(component);
		}
		m_root->SetMember("Health", m_health);
	}

	if(m_dirty & eDF_ComponentDamage)
	{
		TComponentDamages::iterator it = m_components.begin();
		TComponentDamages::iterator end = m_components.end();

		IFlashVariableObject* vehicle = NULL;
		if(m_object->GetMember("vehicle", vehicle) && vehicle)
		{
			for(; it!=end; ++it)
			{
				IFlashVariableObject* component = NULL;
				if(!vehicle->GetMember(it->first.c_str(), component))
					continue;

				if(!component)
					continue;

				component->GotoAndStop(it->second);

				HUD_FLASHOBJ_SAFERELEASE(component);
			}
		}

		HUD_FLASHOBJ_SAFERELEASE(vehicle);
	}

	m_vehicleHUD->Update(frameTime);
}

void CHUD_Vehicles::Draw() 
{
	assert(m_vehicleHUD);
	if(m_vehicleId || m_forceShow)
	{
		m_vehicleHUD->Draw();
	}
}

void CHUD_Vehicles::OnHUDEvent(const SHUDEvent& hudVehEvent) 
{

	assert(m_vehicleHUD);
	switch( hudVehEvent.eventType )
	{
	case eHUDEvent_OnGameLoad:
		OnEndUse(m_localActorId, g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId));
		break;
	case eHUDEvent_OnInitLocalPlayer:
		{
			IActor* pPlayer = g_pGame->GetIGameFramework()->GetClientActor();
			const EntityId localActorId = pPlayer->GetEntityId();
			if (m_localActorId && localActorId != m_localActorId)
			{
				g_pGame->GetIGameFramework()->GetIVehicleSystem()->UnregisterVehicleUsageEventListener( m_localActorId, this );
			}
			m_localActorId = localActorId;
			g_pGame->GetIGameFramework()->GetIVehicleSystem()->RegisterVehicleUsageEventListener( m_localActorId, this );

			if (pPlayer)
			{
				if (IVehicle* pLinkedVehicle = pPlayer->GetLinkedVehicle())
				{
					OnStartUse(localActorId, pLinkedVehicle);
				}
			}
		}
		break;
	}
}

void CHUD_Vehicles::OnStartUse( const EntityId playerId, IVehicle* pVehicle )
{
	// OnStartUse is called again when the player changes seat. In that case don't register listener again.

	EntityId vehicleId = pVehicle->GetEntityId();

	if(m_vehicleId != vehicleId)
	{
		assert(!m_vehicleId);
		pVehicle->RegisterVehicleEventListener(static_cast<IVehicleEventListener*>(this), "player_hud");
		m_vehicleId = vehicleId;
	}

	CryLog("HUD: Player is now using a vehicle of class '%s'", pVehicle->GetEntity()->GetClass()->GetName());

	const int count = pVehicle->GetComponentCount();
	for(int i=0; i<count; ++i)
	{
		IVehicleComponent* pComponent = pVehicle->GetComponent(i);
		if(!pComponent)
			continue;

		const char* name = pComponent->GetComponentName();
		if(!strstr(name, "wheel"))
			continue;

		m_components.insert(std::make_pair(TComponentName(name), int_round(100.0f * pComponent->GetDamageRatio())));
		m_dirty |= eDF_All;
	}
}

void CHUD_Vehicles::OnEndUse( const EntityId playerId, IVehicle* pVehicle )
{
	if(!m_vehicleId)
		return;

	if(pVehicle)
	{
		assert(m_vehicleId == pVehicle->GetEntityId());
		pVehicle->UnregisterVehicleEventListener(static_cast<IVehicleEventListener*>(this));
	}
	
	m_vehicleId = 0;
	m_components.clear();
}

void CHUD_Vehicles::OnVehicleEvent(EVehicleEvent eventId, const SVehicleEventParams& params)
{
	assert( m_vehicleId );
	assert( m_localActorId );

	if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId))
	{
		switch( eventId )
		{
			// Most frequently called events first to reduce branches.
		case eVE_Damaged:
			{
				UpdateDamages(pVehicle);
			}
			break;
		case eVE_Hit:
			return;
		case eVE_PassengerEnter :
			{
				const EntityId playerId = params.entityId;
				const TVehicleSeatId seatId = params.iParam;

				char* whosSeatRunsSeatWhosSeatRunsSeatThatsWho = "Teammate";
				if( playerId == m_localActorId )
				{
					// current player is getting into vehicle.
					const char* className = pVehicle->GetEntity()->GetClass()->GetName();
					const int classId = CryStringUtils::CalculateHash(className);
					m_object->GotoAndStop(className);
					whosSeatRunsSeatWhosSeatRunsSeatThatsWho = "Playerpos";

					// iterate over all seats setting their state.
					const int seatsCount = pVehicle->GetSeatCount();
					for( int i=0; i<seatsCount; i++ )
					{
						if( seatId == i )
							continue;

						IVehicleSeat* pSeat = pVehicle->GetSeatById( i );
						if( pSeat == NULL )
							continue;

						EntityId passengerId = pSeat->GetPassenger();
						const char* seatName = pSeat->GetSeatName();
						if( passengerId )
						{
							m_vehicleHUD->Invoke( string().Format("Root.vehicle.%s.gotoAndStop", seatName).c_str(), "Teammate" );
						}
						else
						{
							m_vehicleHUD->Invoke( string().Format("Root.vehicle.%s.gotoAndStop", seatName).c_str(), "empty" );
						}
					}
				}

				// a player (local or other) is getting into vehicle,
				// mark seat occupied.
				// may be redundant, see eVE_PassengerChangeSeat.
				IVehicleSeat* pSeat = pVehicle->GetSeatById( seatId );
				const char* seatName = pSeat->GetSeatName();
				m_vehicleHUD->Invoke( string().Format("Root.vehicle.%s.gotoAndStop", seatName).c_str(), whosSeatRunsSeatWhosSeatRunsSeatThatsWho );

				CryLog( "HUD: Vehicles eVE_PassengerEnter : %s, setting to %s", seatName, whosSeatRunsSeatWhosSeatRunsSeatThatsWho );

				break;
			}
		case eVE_PassengerExit:
			{
				// May be redundant, see eVE_SeatFreed;
				const EntityId playerId = params.entityId;
				const TVehicleSeatId seatId = params.iParam;
				if( playerId == m_localActorId ) // Player is getting out of vehicle, no need to reset states
				{
					break;
				}

				// a player (other) is getting out of vehicle,
				// mark seat empty.
				IVehicleSeat* pSeat = pVehicle->GetSeatById( seatId );
				const char* seatName = pSeat->GetSeatName();
				m_vehicleHUD->Invoke( string().Format("Root.vehicle.%s.gotoAndStop", seatName).c_str(), "Empty" );

				CryLog( "HUD: Vehicles eVE_PassengerExit : %s ", seatName );

				break;
			}
		case eVE_PassengerChangeSeat:
			{
				// An Actor enters a new seat.
				const EntityId playerId = params.entityId;
				const TVehicleSeatId newSeatId = params.iParam;
				IVehicleSeat* pSeat = pVehicle->GetSeatById( newSeatId );
				const char* seatName = pSeat->GetSeatName();
				char* seatStateFrame = "Playerpos";
				if( playerId != m_localActorId ) 
				{
					seatStateFrame = "Teammate";
				}
				m_vehicleHUD->Invoke( string().Format("Root.vehicle.%s.gotoAndStop", seatName).c_str(), seatStateFrame );

				CryLog( "HUD: Vehicles eVE_PassengerChangeSeat : %s ", seatName );

				break;
			}
		case eVE_SeatFreed: // and Roy.
			{
				// An Actor exits a seat.
				const EntityId playerId = params.entityId;
				const TVehicleSeatId oldSeatId = params.iParam;
				IVehicleSeat* pSeat = pVehicle->GetSeatById( oldSeatId );
				const char* seatName = pSeat->GetSeatName();
				const char* seatStateFrame = "Empty";
				m_vehicleHUD->Invoke( string().Format("Root.vehicle.%s.gotoAndStop", seatName).c_str(), seatStateFrame );

				CryLog( "HUD: Vehicles eVE_SeatFreed : %s ", seatName );
				break;
			}
		}
	}
}



void CHUD_Vehicles::UpdateVehicleStats()
{
	float maxspeed = 20.0f;

	if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId))
	{
		if(IVehicleMovement* pMovement = pVehicle->GetMovement())
		{
			SMovementState state;
			pMovement->GetMovementState(state);
			maxspeed = state.maxSpeed;
		}

		if(m_maxspeed != maxspeed)
		{
			m_maxspeed = maxspeed;
			m_dirty |= eDF_Speed;
		}

		if(maxspeed != 0.0f)
		{
			const int relspeed = int_round(100.0f* (pVehicle->GetStatus().speed / maxspeed));
			if(m_relspeed != relspeed)
			{
				m_relspeed = relspeed;
				m_dirty |= eDF_Speed;
			}
		}

		const int health = int_round(100.0f * (1.0f - pVehicle->GetDamageRatio(false)));
		if(m_health != health)
		{
			m_health = health;
			m_dirty |= eDF_Health;
		}
	}
	else
	{
		OnEndUse(m_localActorId, NULL);
	}
}



void CHUD_Vehicles::UpdateDamages(IVehicle* pVehicle)
{
	TComponentDamages::iterator it = m_components.begin();
	TComponentDamages::iterator end = m_components.end();

	for(; it!=end; ++it)
	{
		IVehicleComponent* pComponent = pVehicle->GetComponent(it->first.c_str());
		if(!pComponent)
			continue;

		const int damage = int_round(100.0f * pComponent->GetDamageRatio());
		if(it->second != damage)
		{
			it->second = damage;
			m_dirty |= eDF_ComponentDamage;
		}
	}
}
