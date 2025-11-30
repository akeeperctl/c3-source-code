
#include "StdAfx.h"
#include "HUD_VehiclePingerMP.h"

#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDEventWrapper.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "IWeapon.h"
#include "IVehicleSystem.h"
#include "VehicleSystem/VehicleSeat.h"
#include "Vehicle/PingerPulse.h"
#include "IItemSystem.h"
#include "GameRules.h"
#include "Game.h"


IMPLEMENT_TYPE(CHUD_VehiclePingerMP);

CHUD_VehiclePingerMP::CHUD_VehiclePingerMP()
	:	m_root(NULL)
	, m_healthDisplay(NULL)
	, m_hurricaneHeatDisplay(NULL)
	, m_plasmaRechargeDisplay(NULL)
	, m_pulseRechargeDisplay(NULL)
	,	m_hurricaneIcon(NULL)
	,	m_plasmaIcon(NULL)
	,	m_pulseIcon(NULL)
	, m_health(0)
	, m_hurricaneHeat(0.f)
	, m_hurricaneIsFiring(false)
	, m_plasmaRecharge(0.f)
	, m_pulseRecharge(0.f)
	, m_vehicleId(0)
	, m_hurricaneId(0)
	, m_plasmaId(0)
	, m_pPulse(NULL)
	, m_dirty(eDF_None)
	, m_bVisible(false)
	, m_hurricaneIconPulseTimer(0.f)
	, m_interactionPromptTime(0.f)
	, m_interactionPromptShown(eIPS_None)
	, m_controlScheme(eControlScheme_NotSpecified)
{
	m_pingerIds.reserve(2);
}

CHUD_VehiclePingerMP::~CHUD_VehiclePingerMP()
{
	PingerIdList::const_iterator iter = m_pingerIds.begin();
	PingerIdList::const_iterator end = m_pingerIds.end();
	IEntitySystem* pEntitySystem = gEnv->pEntitySystem;
	while(iter != end)
	{
		pEntitySystem->RemoveEntityEventListener(*iter, ENTITY_EVENT_HIDE, this);
		pEntitySystem->RemoveEntityEventListener(*iter, ENTITY_EVENT_UNHIDE, this);
		pEntitySystem->RemoveEntityEventListener(*iter, ENTITY_EVENT_DONE, this);

		++iter;
	}
}

void CHUD_VehiclePingerMP::Init() 
{
	IHUDAsset* pAsset = GetAsset("pinger_hud");
	if(pAsset)
	{
		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD", m_root);

		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.weapon1", m_hurricaneIcon);
		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.weapon2", m_plasmaIcon);
		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.weapon3", m_pulseIcon);

		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.bar1", m_hurricaneHeatDisplay);
		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.bar2", m_plasmaRechargeDisplay);
		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.bar3", m_pulseRechargeDisplay);

		HUD_FLASHVAROBJ_REG(pAsset, "Root_PingerHUD.Energy_Bar.energyBarFill", m_healthDisplay);

		m_button1.SetAsset(pAsset, "Root_PingerHUD.btn1");
		m_button2.SetAsset(pAsset, "Root_PingerHUD.btn2");
		m_button3.SetAsset(pAsset, "Root_PingerHUD.btn3");

		if (TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd())
		{
			ChangeControlScheme(pFlashFrontEnd->GetCurControlScheme());
		}
		

		if(m_root)
		{
			m_root->SetVisible(m_bVisible);
		}
	}
}

void CHUD_VehiclePingerMP::PreDelete() 
{
	HUD_FLASHOBJ_SAFERELEASE(m_root);
	HUD_FLASHOBJ_SAFERELEASE(m_healthDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_hurricaneIcon);
	HUD_FLASHOBJ_SAFERELEASE(m_plasmaIcon);
	HUD_FLASHOBJ_SAFERELEASE(m_pulseIcon);
	HUD_FLASHOBJ_SAFERELEASE(m_hurricaneHeatDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_plasmaRechargeDisplay);
	HUD_FLASHOBJ_SAFERELEASE(m_pulseRechargeDisplay);
}



void CHUD_VehiclePingerMP::Update(float frameTime) 
{
	if(!m_vehicleId)
		return;

	if (m_interactionPromptShown != eIPS_None)
	{
		m_interactionPromptTime += frameTime;
		if (m_interactionPromptTime >= INTERACTION_PROMPT_MAX_TIME)
		{
			NextInteractionPrompt();
		}
	}

	UpdateVehicleStats();
	UpdateHurricaneStats(frameTime);
	UpdatePlasmaStats();
	UpdatePulseStats();

	if(m_root)
	{
		// Health
		if(((m_dirty&eDF_Health)!=0))
		{
			m_healthDisplay->GotoAndStop(m_health);
		}

		// Hurricane
		if(((m_dirty&eDF_Hurricane)!=0))
		{
			m_hurricaneHeatDisplay->GotoAndStop((int)(m_hurricaneHeat*100.f));
		}

		if(((m_dirty&eDF_HurricaneFiring)!=0))
		{
			if(!m_hurricaneIsFiring)
			{
				m_hurricaneIcon->GotoAndStop("off");
			}
		}

		if(m_hurricaneIconPulseTimer >= 0.25f)
		{
			m_hurricaneIcon->GotoAndPlay("on");
			m_hurricaneIconPulseTimer = 0.f;
		}

		// Plasma
		if(((m_dirty&eDF_Plasma)!=0))
		{
			m_plasmaRechargeDisplay->GotoAndStop((int)(m_plasmaRecharge*100.f));
			if(m_plasmaRecharge <= 0.f)
			{
				m_plasmaIcon->GotoAndStop("off");
			}
		}

		if(((m_dirty&eDF_PlasmaFiring)!=0))
		{
			m_plasmaIcon->GotoAndPlay("on");
		}

		// Pulse
		if(((m_dirty&eDF_Pulse)!=0))
		{
			m_pulseRechargeDisplay->GotoAndStop((int)(m_pulseRecharge*100.0f));
			if(m_pulseRecharge <= 0.f)
			{
				m_pulseIcon->GotoAndStop("off");
			}
		}

		if(((m_dirty&eDF_PulseFiring)!=0))
		{
			m_pulseIcon->GotoAndPlay("on");
		}

		m_dirty = eDF_None;
	}
}

void CHUD_VehiclePingerMP::OnHUDEvent(const SHUDEvent& event) 
{
	switch( event.eventType )
	{
	case eHUDEvent_OnVehiclePlayerEnter:
		{
			EntityId vehicleId = (EntityId)event.GetData(0).GetInt();

			if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(vehicleId))
			{
				if(IVehicleMovement* pMovement = pVehicle->GetMovement())
				{
					if( pMovement->GetMovementType()==IVehicleMovement::eVMT_Walker )
					{
						m_vehicleId = vehicleId;
						m_hurricaneId = pVehicle->GetWeaponId(0);
						m_plasmaId = pVehicle->GetWeaponId(1);

						// Find Pulse.
						m_pPulse = NULL;
						const int seatCount = pVehicle->GetSeatCount();
						for( TVehicleSeatId i=1; i<=seatCount && !m_pPulse; i++ )
						{
							if (CVehicleSeat* pSeat = static_cast<CVehicleSeat*>(pVehicle->GetSeatById(i)))
							{
								const TVehicleSeatActionVector& seatActions = pSeat->GetSeatActions();
								for (TVehicleSeatActionVector::const_iterator it = seatActions.begin(); it != seatActions.end(); ++it)
								{
									if (m_pPulse = CAST_VEHICLEOBJECT(CVehiclePingerPulse, it->pSeatAction))
										break;
								}
							}
						}

						if(m_root)
						{
							m_root->SetVisible(true);
							m_bVisible = true;
						}

						NextInteractionPrompt();

#if defined(XENON) || defined(PS3)
						SetPadButtons();
#endif

						SHUDEvent postEvent(eHUDEvent_OnChangeHUDStyle);
						postEvent.AddData(SHUDEventData((int)eHUDStyle_Alien));
						postEvent.AddData(true); //Hide normal ammo HUD
						CHUDEventDispatcher::CallEvent(postEvent);
					}
				}
			}

			m_dirty |= eDF_All;
		}
		break;
	case eHUDEvent_OnVehiclePlayerLeave:
		{
			m_vehicleId = 0;
			m_hurricaneId = 0;
			m_plasmaId = 0;
			m_pPulse = NULL;
			m_dirty |= eDF_All;
			if(m_root)
			{
				m_root->SetVisible(false);
				m_bVisible = false;
			}

			HideInteractionPrompt();

			SHUDEvent postEvent(eHUDEvent_OnChangeHUDStyle);
			postEvent.AddData(SHUDEventData((int)eHUDStyle_Normal));
			CHUDEventDispatcher::CallEvent(postEvent);
		}
		break;
	case eHUDEvent_OnRegisterPinger:
		{
			EntityId pingerId = (EntityId)event.GetData(0).GetInt();
			m_pingerIds.push_back(pingerId);

			IEntitySystem* pEntitySystem = gEnv->pEntitySystem;
			pEntitySystem->AddEntityEventListener(pingerId, ENTITY_EVENT_HIDE, this);
			pEntitySystem->AddEntityEventListener(pingerId, ENTITY_EVENT_UNHIDE, this);
			pEntitySystem->AddEntityEventListener(pingerId, ENTITY_EVENT_DONE, this);

			IEntity* pEntity(NULL);
			if(g_pGame->GetClientActorId() && (pEntity = pEntitySystem->GetEntity(pingerId)) && !pEntity->IsHidden())
			{
				SHUDEvent hudEvent(eHUDEvent_AddEntity);
				hudEvent.AddData((int)pingerId);
				CHUDEventDispatcher::CallEvent(hudEvent);
			}
		}
		break;
	case eHUDEvent_OnInitLocalPlayer:
		{
			PingerIdList::const_iterator iter = m_pingerIds.begin();
			PingerIdList::const_iterator end = m_pingerIds.end();
			while(iter != end)
			{
				IEntity* pEntity = gEnv->pEntitySystem->GetEntity(*iter);
				if(pEntity && !pEntity->IsHidden())
				{
					SHUDEvent hudEvent(eHUDEvent_AddEntity);
					hudEvent.AddData((int)*iter);
					CHUDEventDispatcher::CallEvent(hudEvent);
				}

				++iter;
			}
		}
		break;
	case eHUDEvent_OnKillCamPostStopPlay:
		{
			IVehicleIteratorPtr pVehicleIterator = g_pGame->GetIGameFramework()->GetIVehicleSystem()->CreateVehicleIterator();
			while(IVehicle *pVehicle = pVehicleIterator->Next())
			{
				if(IVehicleMovement* pMovement = pVehicle->GetMovement())
				{
					if(pMovement->GetMovementType()==IVehicleMovement::eVMT_Walker && pMovement->IsMovementProcessingEnabled())
					{
						IActor* pDriver = pVehicle->GetDriver();
						SHUDEventWrapper::OnPlayerLinkedToVehicle(pDriver?pDriver->GetEntityId():0, pVehicle->GetEntityId(), true);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnControlSchemeSwitch:
		{
			EControlScheme controlScheme = (EControlScheme)event.GetData(0).GetInt();
			if(controlScheme != m_controlScheme)
			{
				ChangeControlScheme(controlScheme);
			}
		}
		break;
	}
}

void CHUD_VehiclePingerMP::StateActivated( const bool active )
{
	CHUDObject::StateActivated(active);

	if(active && m_root && !m_bVisible)
	{
		m_root->SetVisible(false);
	}
}

void CHUD_VehiclePingerMP::UpdateVehicleStats()
{
	if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId))
	{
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

void CHUD_VehiclePingerMP::UpdateHurricaneStats(float frameTime)
{
	if(IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_hurricaneId))
	{
		if(IWeapon* pHurricane = pItem->GetIWeapon())
		{
			if( IFireMode* pFireMode = pHurricane->GetFireMode(pHurricane->GetCurrentFireMode()))
			{
				if( pFireMode->CanOverheat() )
				{
					const float heat = pFireMode->GetHeat();
					if(m_hurricaneHeat != heat)
					{
						m_hurricaneHeat = heat;
						m_dirty |= eDF_Hurricane;
					}
				}
				bool isFiring = pFireMode->IsFiring();
				if(m_hurricaneIsFiring != isFiring)
				{
					m_hurricaneIsFiring = isFiring;
					m_dirty |= eDF_HurricaneFiring;
					m_hurricaneIconPulseTimer = isFiring ? 0.25f - pFireMode->GetSpinUpTime() : 0;
				}
				else if(isFiring)
				{
					m_hurricaneIconPulseTimer += frameTime;
				}
			}
		}
	}

}

void CHUD_VehiclePingerMP::UpdatePlasmaStats()
{
	if(IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_plasmaId))
	{
		if(IWeapon* pPlasma = pItem->GetIWeapon())
		{
			if( IFireMode* pFireMode = pPlasma->GetFireMode(pPlasma->GetCurrentFireMode()))
			{
				const float nextShotTime = pFireMode->GetNextShotTime();
				const float fireRate = pFireMode->GetFireRate();
				const float nextShotProgress = (nextShotTime * fireRate) / 60.f;
				if(m_plasmaRecharge != nextShotProgress)
				{
					if(nextShotProgress > m_plasmaRecharge)
					{
						m_dirty |= eDF_PlasmaFiring;
					}

					m_plasmaRecharge = nextShotProgress;
					m_dirty |= eDF_Plasma;
				}
			}
		}
	}
}

void CHUD_VehiclePingerMP::UpdatePulseStats()
{
	if( m_pPulse )
	{
		float recharge = m_pPulse->GetRecharge();
		if(m_pulseRecharge!=recharge)
		{
			if(recharge > m_pulseRecharge)
			{
				m_dirty |= eDF_PulseFiring;
			}

			m_pulseRecharge=recharge;
			m_dirty |= eDF_Pulse;
		}
	}
}

void CHUD_VehiclePingerMP::OnEntityEvent( IEntity *pEntity,SEntityEvent &event )
{
	if(event.event == ENTITY_EVENT_HIDE)
	{
		SHUDEvent hudEvent(eHUDEvent_RemoveEntity);
		hudEvent.AddData((int)pEntity->GetId());
		CHUDEventDispatcher::CallEvent(hudEvent);
	}
	else if(event.event == ENTITY_EVENT_UNHIDE)
	{
		SHUDEvent hudEvent(eHUDEvent_AddEntity);
		hudEvent.AddData((int)pEntity->GetId());
		CHUDEventDispatcher::CallEvent(hudEvent);
	}
	else if(event.event == ENTITY_EVENT_DONE)
	{
		EntityId pingerId = pEntity->GetId();
		PingerIdList::iterator result = std::find(m_pingerIds.begin(), m_pingerIds.end(), pingerId);
		if(result != m_pingerIds.begin())
		{
			m_pingerIds.erase(result);
		}

		IEntitySystem* pEntitySystem = gEnv->pEntitySystem;
		pEntitySystem->RemoveEntityEventListener(pingerId, ENTITY_EVENT_HIDE, this);
		pEntitySystem->RemoveEntityEventListener(pingerId, ENTITY_EVENT_UNHIDE, this);
		pEntitySystem->RemoveEntityEventListener(pingerId, ENTITY_EVENT_DONE, this);
	}
}

void CHUD_VehiclePingerMP::SetPadButtons()
{
	m_button1.SetActionButton("xi_v_attack1", "walker_driver");
	m_button2.SetActionButton("xi_v_attack2", "walker_driver");
	m_button3.SetActionButton("xi_v_attack3", "walker_driver");
}

void CHUD_VehiclePingerMP::NextInteractionPrompt()
{
	if (m_interactionPromptShown < eIPS_Max)
	{
		m_interactionPromptShown = (EInteractionPromptShown)(m_interactionPromptShown + 1);

		switch (m_interactionPromptShown)
		{
		case eIPS_Pulse:
			{
				SHUDEventWrapper::InteractionRequest(true, "@ui_prompt_pinger_pulse", "xi_v_attack3", "walker_driver", INTERACTION_PROMPT_MAX_TIME);
			}
			break;
		case eIPS_Hurricane:
			{
				SHUDEventWrapper::InteractionRequest(true, "@ui_prompt_pinger_hurricane", "xi_v_attack1", "walker_driver", INTERACTION_PROMPT_MAX_TIME);
			}
			break;
		case eIPS_Plasma:
			{
				SHUDEventWrapper::InteractionRequest(true, "@ui_prompt_pinger_plasma", "xi_v_attack2", "walker_driver", INTERACTION_PROMPT_MAX_TIME);
			}
			break;
		}

		m_interactionPromptTime = 0.f;
	}
	else
	{
		m_interactionPromptShown = eIPS_None;
	}
}

void CHUD_VehiclePingerMP::HideInteractionPrompt()
{
	switch (m_interactionPromptShown)
	{
	case eIPS_Pulse:
		{
			SHUDEventWrapper::InteractionRequest(false, "@ui_prompt_pinger_pulse", "xi_v_attack3", "walker_driver", INTERACTION_PROMPT_MAX_TIME);
		}
		break;
	case eIPS_Hurricane:
		{
			SHUDEventWrapper::InteractionRequest(false, "@ui_prompt_pinger_hurricane", "xi_v_attack1", "walker_driver", INTERACTION_PROMPT_MAX_TIME);
		}
		break;
	case eIPS_Plasma:
		{
			SHUDEventWrapper::InteractionRequest(false, "@ui_prompt_pinger_plasma", "xi_v_attack2", "walker_driver", INTERACTION_PROMPT_MAX_TIME);
		}
		break;
	}

	m_interactionPromptShown = eIPS_None;
	m_interactionPromptTime = 0.f;
}

void CHUD_VehiclePingerMP::ChangeControlScheme(EControlScheme controlScheme)
{
	m_controlScheme = controlScheme;

	bool bVisible = (controlScheme != eControlScheme_Keyboard) && (controlScheme != eControlScheme_KeyboardMouse);

	m_button1.SetVisible(bVisible);
	m_button2.SetVisible(bVisible);
	m_button3.SetVisible(bVisible);

	if (bVisible)
	{
		SetPadButtons();
	}
}
