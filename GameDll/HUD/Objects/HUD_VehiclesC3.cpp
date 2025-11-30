#include "StdAfx.h"
#include "HUD_VehiclesC3.h"

#include "HUD/HUD.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDEventWrapper.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "IVehicleSystem.h"

#define RELATIVE_FLASH_ASSET_HEIGHT (970.0f / 80.0f)

IMPLEMENT_TYPE(CHUD_VehiclesC3);

static IEntityClass* s_buggyClass = NULL;

#define HINT_SHOWTIME 7.0f

CHUD_VehiclesC3::CHUD_VehiclesC3()
: m_vehicleAsset(NULL)
, m_pitchDisplay(NULL)
, m_rollDisplay(NULL)
, m_speedDisplay(NULL)
, m_dirty(eDF_None)
, m_vehicleId(0)
, m_curControlScheme(eControlScheme_NotSpecified)
, m_maxspeed(0.0f)
, m_relspeed(0)
, m_health(0)
, m_pitch(0.0f)
, m_roll(0.0f)
, m_showRollPitch(false)
, m_hintDisplaying(false)
{
	s_buggyClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("AssaultBuggy");
}



CHUD_VehiclesC3::~CHUD_VehiclesC3()
{
}



void CHUD_VehiclesC3::Init() 
{
	IHUDAsset* pAsset = GetAsset("vehicle_hud");
	if(pAsset->IsLoaded())
	{
		m_vehicleAsset = pAsset;
		HUD_FLASHVAROBJ_REG(pAsset, "Root.Pitch", m_pitchDisplay);
		HUD_FLASHVAROBJ_REG(pAsset, "Root.Roll", m_rollDisplay);
		HUD_FLASHVAROBJ_REG(pAsset, "Root.Speed", m_speedDisplay);
	}
}



void CHUD_VehiclesC3::PreDelete() 
{
	HUD_FLASHOBJ_SAFERELEASE(m_pitchDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_rollDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_speedDisplay);
}



void CHUD_VehiclesC3::Update(float frameTime) 
{
	if(!m_vehicleId)
		return;

	if (m_vehicleAsset)
	{
		UpdateVehicleStats();

		if((m_dirty&eDF_Pitch) != 0)
		{
			if(m_showRollPitch)
			{
				SFlashDisplayInfo info;
				info.SetY(m_pitch * RELATIVE_FLASH_ASSET_HEIGHT);
				m_pitchDisplay->SetDisplayInfo(info);
				m_rollDisplay->SetDisplayInfo(info);
			}
		}

		if((m_dirty&eDF_Roll) != 0)
		{
			if(m_showRollPitch)
			{
				SFlashDisplayInfo info;
				const float alpha = 100.0f - (fabs(m_roll) - 45.0f) * 2.0f;
				info.SetAlpha(alpha);
				info.SetRotation(-m_roll);
				m_rollDisplay->SetDisplayInfo(info);
			}
		}

		if((m_dirty&eDF_Speed) != 0)
		{
			CryFixedStringT<4> speed;
			speed.Format("%2.1f", (m_maxspeed * (float)m_relspeed) * 0.01f);
			m_speedDisplay->SetText(speed.c_str());
		}

		m_dirty = eDF_None;

		m_vehicleAsset->Update(frameTime);
	}
}



void CHUD_VehiclesC3::Draw() 
{
	if(!m_vehicleId)
		return;

	if(m_vehicleAsset)
	{
		m_vehicleAsset->Draw();
	}
}



void CHUD_VehiclesC3::OnHUDEvent(const SHUDEvent& event) 
{
	switch( event.eventType )
	{
	case eHUDEvent_OnViewUpdate:
		{
			if(m_showRollPitch)
			{
				const CCamera *pCamera = static_cast<const CCamera *>(event.GetData(0).GetPtr());
				if(pCamera)
				{
					const Ang3 angles = pCamera->GetAngles();
					const float pitch = RAD2DEG(angles.y);
					if(m_pitch != pitch)
					{
						m_pitch = pitch;
						m_dirty |= eDF_Pitch;
					}

					const float roll = RAD2DEG(angles.z);
					if(m_roll != roll)
					{
						m_roll = roll;
						m_dirty |= eDF_Roll;
					}
				}
			}
		}
		break;
	case eHUDEvent_OnControlSchemeSwitch:
		{
			EControlScheme controlScheme = (EControlScheme)event.GetData(0).GetInt();
			OnControlSchemeChanged(controlScheme);
		}
		break;
	case eHUDEvent_OnVehiclePlayerEnter:
		{
			IHUDAsset* pAsset = GetAsset("vehicle_hud");
			if (pAsset && !pAsset->IsLoaded())
			{
				pAsset->LoadOnDemand();
				Init();
				const EntityId vehicle = (EntityId)event.GetData(0).GetInt();
				if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(vehicle))
				{
					const bool showRollPitch = pEntity->GetClass()!=s_buggyClass;

					if(m_rollDisplay)
					{
						m_rollDisplay->SetVisible(showRollPitch);
					}

					if(m_pitchDisplay)
					{
						m_pitchDisplay->SetVisible(showRollPitch);
					}

					m_showRollPitch = showRollPitch;
				}
				m_vehicleId = vehicle;
				m_dirty |= eDF_All;
			}
			CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
			if(pFrontEnd)
			{
				OnControlSchemeChanged(pFrontEnd->GetCurControlScheme());
			}
		}
		break;
	case eHUDEvent_OnVehiclePlayerLeave:
		{
			m_vehicleId = 0;
			m_dirty |= eDF_All;

			IHUDAsset* pAsset = GetAsset("vehicle_hud");
			if (pAsset && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
			{
				PreDelete();
				pAsset->UnloadOnDemand();
			}
			CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
			if(pFrontEnd)
			{
				OnControlSchemeChanged(pFrontEnd->GetCurControlScheme());
			}
		}
		break;
	}
}



void CHUD_VehiclesC3::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	const EControlScheme prevControlScheme = m_curControlScheme;
	m_curControlScheme = controlScheme;

	if(m_vehicleId==0)
	{
		if (m_hintDisplaying)
		{
			SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_console", 0.0f);
			SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_console_nw", 0.0f);
			SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_pc", 0.0f);
			SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_pc_nw", 0.0f);
			m_hintDisplaying = false;
		}

		m_curControlScheme = eControlScheme_NotSpecified;
		return;
	}

	if (prevControlScheme != controlScheme)
	{
		const bool canShoot = CanVehicleShoot();
		const bool canDrive = CanVehicleDrive();
		switch (controlScheme)
		{
		case eControlScheme_Keyboard:
		case eControlScheme_KeyboardMouse:
			{
				if ( !( (prevControlScheme == eControlScheme_Keyboard && controlScheme == eControlScheme_KeyboardMouse) ||
							  (prevControlScheme == eControlScheme_KeyboardMouse && controlScheme == eControlScheme_Keyboard) ) ) // Don't want to reappear if switching between keyboard + mouse
				{
					if(canShoot && canDrive)
					{
						SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_pc", HINT_SHOWTIME, false);
					}
					else if(canDrive)
					{
						SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_pc_nw", HINT_SHOWTIME, false);
					}

					m_hintDisplaying = true;
				}
			}
			break;
		case eControlScheme_PS3Controller:
		case eControlScheme_XBoxController:
			{
				if(canShoot && canDrive)
				{
					SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_console", HINT_SHOWTIME, false);
				}
				else if(canDrive)
				{
					SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, "@ui_hint_boatcontrols_console_nw", HINT_SHOWTIME, false);
				}

				m_hintDisplaying = true;
			}
			break;
		}
	}
}

bool CHUD_VehiclesC3::CanVehicleShoot()
{
	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
	IVehicleSystem* pVehicleSystem = pGameFramework->GetIVehicleSystem();
	CRY_ASSERT(pVehicleSystem);
	IVehicle* pVehicle = pVehicleSystem->GetVehicle(m_vehicleId);
	if (pVehicle)
	{
		IVehicleSeat* pSeat = pVehicle->GetSeatForPassenger(pGameFramework->GetClientActorId());
		if (pSeat)
		{
			const char* szActionMap = pSeat->GetActionMap();
			if (szActionMap != NULL && szActionMap[0])
			{
				if(strcmp(szActionMap, "vehicle_gunner") == 0)
				{
					return true;
				}
				else
				{
					const EntityId weaponId = pVehicle->GetWeaponId(0);
					return weaponId != 0;
				}
			}
		}
	}

	return false;
}

bool CHUD_VehiclesC3::CanVehicleDrive()
{
	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
	IVehicleSystem* pVehicleSystem = pGameFramework->GetIVehicleSystem();
	CRY_ASSERT(pVehicleSystem);
	IVehicle* pVehicle = pVehicleSystem->GetVehicle(m_vehicleId);
	if (pVehicle)
	{
		IVehicleSeat* pSeat = pVehicle->GetSeatForPassenger(pGameFramework->GetClientActorId());
		if (pSeat)
		{
			const char* szActionMap = pSeat->GetActionMap();
			if (szActionMap != NULL && szActionMap[0] && strcmp(szActionMap, "vehicle_driver") == 0)
			{
				return true;
			}
		}
	}

	return false;
}

/*
void CHUD_VehiclesC3::OnStartUse( const EntityId playerId, IVehicle* pVehicle )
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
	m_dirty |= eDF_All;
}



void CHUD_VehiclesC3::OnEndUse( const EntityId playerId, IVehicle* pVehicle )
{
	if(!m_vehicleId)
		return;

	if(pVehicle)
	{
		assert(m_vehicleId == pVehicle->GetEntityId());
		pVehicle->UnregisterVehicleEventListener(static_cast<IVehicleEventListener*>(this));
	}
	
	m_vehicleId = 0;
	m_dirty |= eDF_All;
}



void CHUD_VehiclesC3::OnVehicleEvent(EVehicleEvent eventId, const SVehicleEventParams& params)
{
assert( m_vehicleId );
assert( m_localActorId );

if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId))
{
switch( eventId )
{
case eVE_Damaged:
{
}
break;
case eVE_Hit:
{
}
break;
case eVE_PassengerEnter:
{
}
break;
case eVE_PassengerExit:
{
}
break;
case eVE_PassengerChangeSeat:
{
}
break;
case eVE_SeatFreed:
{
}
break;
}
}
}
*/



void CHUD_VehiclesC3::UpdateVehicleStats()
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
		m_vehicleId = 0;
	}
}

