#include "StdAfx.h"
#include "BowCharge.h"
#include "Actor.h"
#include "Player.h"
#include "BowArrow.h"
#include "WeaponSystem.h"
#include "Utility/Hermite.h"
#include "ItemAnimation.h"
#include "RecordingSystem.h"
#include "Bow.h"

#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDEventWrapper.h"


#define BOW_CHARGECANCEL_HINT_DELAY 3.0f

CRY_IMPLEMENT_GTI(CBowCharge, CSingle);


namespace
{
	float GetAudioChargeValue(const SBowParams& bowParams, float charge)
	{
		float result = 0.0f;
		if (charge < bowParams.minChargePercent)
			result = charge / bowParams.minChargePercent;
		else
			result =
				((charge - bowParams.minChargePercent) /
				(1.0f - bowParams.minChargePercent)) + 1.0f;
		return result;
	}



	float GetAudioFireIntensityValue(const SBowParams& bowParams, float charge)
	{
		return
			((charge - bowParams.minChargePercent) /
			(1.0f - bowParams.minChargePercent));
	}


}



class CActionBowPrime : public TFiremodeAction<CBowCharge>
{
public:

	DEFINE_ACTION("BowPrime");

	typedef TAction<SAnimationContext> BaseClass;

	CActionBowPrime(int priority, FragmentID fragmentID, CBowCharge* pFiremode);

	virtual EStatus Update(float timePassed);
	virtual EPriorityComparison ComparePriority(const IAction &actionCurrent) const;

	virtual void Install();
	virtual void Exit();

private:
	void SetParameters();
};




CActionBowPrime::CActionBowPrime(int priority, FragmentID fragmentID, CBowCharge* pFiremode)
	: TFiremodeAction<CBowCharge>(priority, fragmentID, pFiremode)
{
}



IAction::EStatus CActionBowPrime::Update(float timePassed)
{
	if (!m_pFireMode || !m_pFireMode->IsCharging())
	{
		m_eStatus = Finished;
	}
	else
	{
		SetParameters();

		if (GetRootScope().IsDifferent(m_fragmentID, m_fragTags))
		{
			SetFragment(m_fragmentID, m_fragTags);
		}
	}

	return BaseClass::Update(timePassed);
}



EPriorityComparison CActionBowPrime::ComparePriority(const IAction &actionCurrent) const
{
	return Higher;
}



void CActionBowPrime::SetParameters()
{
	const SBowParams& bowParams = m_pFireMode->GetShared()->bowParams;
	EntityId ownerId = m_pFireMode->GetWeapon()->GetOwnerId();
	float zoomTransition = m_pFireMode->GetWeapon()->GetZoomTransition();
	float prime = m_pFireMode->GetChargeFinal();
	float soundLevel = GetAudioChargeValue(bowParams, prime);

	SetParam(CItem::sActionParamCRCs.bowChargeLevel, prime);
	SetParam(CItem::sActionParamCRCs.bowChargeSound, soundLevel);
	SetParam(CItem::sActionParamCRCs.bowStrength, bowParams.stringStrength);
	SetParam(CItem::sActionParamCRCs.zoomTransition, zoomTransition);

	if (CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem())
	{
		pRecordingSystem->OnMannequinSetParamFloat(ownerId, CItem::sActionParamCRCs.bowChargeLevel, prime);
		pRecordingSystem->OnMannequinSetParamFloat(ownerId, CItem::sActionParamCRCs.bowChargeSound, soundLevel);
		pRecordingSystem->OnMannequinSetParamFloat(ownerId, CItem::sActionParamCRCs.bowStrength, bowParams.stringStrength);
		pRecordingSystem->OnMannequinSetParamFloat(ownerId, CItem::sActionParamCRCs.zoomTransition, zoomTransition);
	}
}

void CActionBowPrime::Install()
{
	BaseClass::Install();

	SAnimationContext& context = GetContext();
	context.state.Set(PlayerMannequin.tagIDs.BowPrime, true);
}

void CActionBowPrime::Exit()
{
	SAnimationContext& context = GetContext();
	context.state.Set(PlayerMannequin.tagIDs.BowPrime, false);

	BaseClass::Exit();
}





CBowCharge::CBowCharge()
	:	m_state(EState_Idle)
	,	m_charge(0.0f)
	, m_chargeFinal(0.f)
	,	m_damageMult(1.0f)
	,	m_projectileSpeedMult(1.0f)
	,	m_holdingFire(false)
	, m_chargeCancelHintTimer(0.0f)
	, m_chargeCancelHintShowing(false)
	,	m_canStickActors(false)
{
	if(gEnv->bMultiplayer)
	{
		gEnv->pEntitySystem->AddEntityEventListener(g_pGame->GetGameRules()->GetEntityId(), ENTITY_EVENT_DONE, this);
	}
}


CBowCharge::~CBowCharge()
{
	CGameRules* pGameRules(NULL);
	if(gEnv->bMultiplayer && gEnv->pEntitySystem && (pGameRules = g_pGame->GetGameRules()))
	{
		gEnv->pEntitySystem->RemoveEntityEventListener(pGameRules->GetEntityId(), ENTITY_EVENT_DONE, this);
	}
}


void CBowCharge::Update(float frameTime, uint32 frameId)
{
	Parent::Update(frameTime, frameId);

	CActor *ownerActor = m_pWeapon->GetOwnerActor();
	bool isClient = ownerActor ? ownerActor->IsClient() : false;

	const SBowParams& bowParams = m_fireParams->bowParams;

	float previousCharge = m_charge;

	if (m_state == EState_Charging || m_state == EState_MinCharging)
		m_charge += frameTime * (1.0f / bowParams.chargeTime);
	m_charge = SATURATE(m_charge);
	m_chargeFinal = sqrt_fast_tpl(m_charge);

	if (isClient)
	{
		if(previousCharge != m_charge)
		{
			SHUDEvent hudEvent(eHUDEvent_OnBowChargeValueChanged);
			hudEvent.AddData(m_chargeFinal);
			CHUDEventDispatcher::CallEvent(hudEvent);
		}

		float t = (m_charge - bowParams.minChargePercent) / (1.0f - bowParams.minChargePercent);
		m_damageMult = LERP(bowParams.minChargeDamage, bowParams.maxChargeDamage, t);
		m_projectileSpeedMult = LERP(bowParams.minChargeSpeed, bowParams.maxChargeSpeed, t);

		if (m_state == EState_MinCharging && m_charge >= bowParams.minChargePercent)
			ShootArrow();

		if (!m_holdingFire && m_charge == 0.0f)
			m_state = EState_Idle;

		if(m_chargeCancelHintTimer > 0.0f)
		{
			const float chargeCancelHintTimer = m_chargeCancelHintTimer - frameTime;
			if(chargeCancelHintTimer <= 0.0f)
			{
				SHUDEventWrapper::InteractionRequest(true, "@ui_prompt_cancelBowCharge", "zoom_toggle", "player", -1.0f);
				m_chargeCancelHintShowing = true;
			}
			m_chargeCancelHintTimer = chargeCancelHintTimer;
		}

		if (m_state == EState_Charging && bowParams.stringStrength == 2.0f)
		{
			float timeCharged = m_charge * bowParams.chargeTime;
			m_canStickActors = timeCharged >= bowParams.pinChargeTime;
		}
	}

	m_pWeapon->RequireUpdate(eIUS_FireMode);
}



bool CBowCharge::CanFire(bool considerAmmo /* = true */) const
{
	if (m_state != EState_Idle)
		return false;
	return Parent::CanFire(considerAmmo);
}



void CBowCharge::StartFire()
{
	CRY_ASSERT(m_pWeapon->GetOwnerActor() ? m_pWeapon->GetOwnerActor()->IsClient() : true);

	if (!CanFire(true))
	{
		int ammoCount = m_pWeapon->GetInventoryAmmoCount(m_fireParams->fireparams.ammo_type_class);
		if (ammoCount<=0)
			m_pWeapon->OnFireWhenOutOfAmmo();
	}
	else
	{
		SetupBowPrimeAction();
		m_holdingFire = true;
		m_state = EState_Charging;
		m_chargeCancelHintTimer = BOW_CHARGECANCEL_HINT_DELAY;

		if (gEnv->bServer)
		{
			CHANGED_NETWORK_STATE(m_pWeapon, CBow::ASPECT_CHARGING);
		}
		else
		{
			// requires our parent weapon to be the bow!! no GTI on weapons to ensure this
			m_pWeapon->GetGameObject()->InvokeRMI(CBow::SvRequestStartCharging(), CBow::DefaultParams(), eRMI_ToServer);
		}
	}
}



void CBowCharge::StopFire()
{
	m_holdingFire = false;
	if(m_chargeCancelHintShowing)
	{
		SHUDEventWrapper::ClearInteractionRequest();
		m_chargeCancelHintShowing = false;
	}
	m_chargeCancelHintTimer = 0.0f;

	const SBowParams& bowParams = m_fireParams->bowParams;

	if (m_state == EState_Charging)
	{
		if (m_chargeFinal >= bowParams.minChargePercent)
			ShootArrow();
		else
			m_state = EState_MinCharging;
	}

	if (m_state == EState_Uncharging)
		m_state = EState_Idle;
}



void CBowCharge::Activate(bool activate)
{
	Parent::Activate(activate);
	if (activate)
	{
		m_pWeapon->RequireUpdate(eIUS_FireMode);
	}
}


void CBowCharge::OnShoot(EntityId shooterId, EntityId ammoId, IEntityClass* pAmmoType, const Vec3 &pos, const Vec3 &dir, const Vec3 &vel)
{
	Parent::OnShoot(shooterId, ammoId, pAmmoType, pos, dir, vel);

	CProjectile* pProjectile = g_pGame->GetWeaponSystem()->GetProjectile(ammoId);
	CBowArrow* pArrow = crygti_cast<CBowArrow*>(pProjectile);
	if (pArrow)
		pArrow->SetCanStickActors(m_canStickActors);
}



void CBowCharge::PlayShootAction(int ammoCount)
{
	const SBowParams& bowParams = m_fireParams->bowParams;
	float audioFireIntensity = GetAudioFireIntensityValue(bowParams, m_chargeFinal);
	float zoomTransition = GetWeapon()->GetZoomTransition();

	TagState tagState = TAG_STATE_EMPTY;
	const CTagDefinition* pTagDefinition = NULL;
	int fragmentID = GetWeapon()->GetFragmentID("fire", &pTagDefinition);

	if (pTagDefinition)
	{
		if(m_chargeFinal >= 1.f)
		{
			pTagDefinition->Set(tagState, pTagDefinition->Find(CItem::sFragmentTagCRCs.ammo_fullycharged), true);
		}
		else if(m_chargeFinal >= g_pGameCVars->g_nanoBowPartiallyChargedSoundThreshold)
		{
			pTagDefinition->Set(tagState, pTagDefinition->Find(CItem::sFragmentTagCRCs.ammo_partiallycharged), true);
		}
	}

	CItemAction* pAction = new CItemAction(PP_PlayerAction, fragmentID, tagState);
	pAction->SetParam(CItem::sActionParamCRCs.bowFireIntensity, audioFireIntensity);
	pAction->SetParam(CItem::sActionParamCRCs.bowStrength, bowParams.stringStrength);
	pAction->SetParam(CItem::sActionParamCRCs.zoomTransition, zoomTransition);

	GetWeapon()->PlayFragment(pAction);
}



void CBowCharge::CancelCharge()
{
	CRY_ASSERT(m_pWeapon->GetOwnerActor() ? m_pWeapon->GetOwnerActor()->IsClient() || gEnv->bServer : true);

	m_state = EState_Uncharging;
	m_charge = 0.0f;

	SHUDEvent hudEvent(eHUDEvent_OnBowChargeValueChanged);
	hudEvent.AddData(0.0f);
	CHUDEventDispatcher::CallEvent(hudEvent);

	m_pWeapon->PlayAction(GetFragmentIds().unprime);

	if (gEnv->bServer)
	{
		CHANGED_NETWORK_STATE(m_pWeapon, CBow::ASPECT_CHARGING);
	}
	else
	{
		// requires our parent weapon to be the bow!! no GTI on weapons to ensure this
		m_pWeapon->GetGameObject()->InvokeRMI(CBow::SvRequestCancelCharging(), CBow::DefaultParams(), eRMI_ToServer);
	}
}



bool CBowCharge::IsFiring() const
{
	if (IsCharging())
		return true;
	return Parent::IsFiring();
}



float CBowCharge::GetChargeSequence() const
{
	return m_chargeFinal;
}


void CBowCharge::NetSetState(State inState)
{
	CRY_ASSERT(m_pWeapon->GetOwnerActor() ? !m_pWeapon->GetOwnerActor()->IsClient() : true);

	if (inState != m_state)
	{
		switch(inState)
		{
			case EState_Idle:
				m_charge=0.f;
				m_chargeFinal=0.0f;
				PlayShootAction(0); // ammoCount param unused
				break;
			case EState_Charging:
				SetupBowPrimeAction();
				break;
			case EState_MinCharging:
				if (m_state != EState_Charging)
				{
					SetupBowPrimeAction(); // incase the server tap fires and sets both Charging and MinCharging before the NetSerialise() gets sent
				}
				break;
			case EState_Uncharging:
				m_charge = 0.0f;
				m_pWeapon->PlayAction(GetFragmentIds().unprime);
				break;
		}

		m_state = inState;
	}
}


void CBowCharge::ShootArrow()
{
	CActor *pOwnerActor = m_pWeapon->GetOwnerActor();
	if (!pOwnerActor || !pOwnerActor->IsClient())
	{
		return;
	}

	SHUDEvent hudEvent(eHUDEvent_OnBowFired);
	CHUDEventDispatcher::CallEvent(hudEvent);

	m_state = EState_Idle;

	SetProjectileSpeedScale(m_projectileSpeedMult);
	Shoot(true, true);

	m_charge = 0.0f;
	m_chargeFinal = 0.0f;
	m_canStickActors = false;
}

#ifdef SERVER_CHECKS
float CBowCharge::GetDamageAmountAtXMeters(float x)
{
	float fDamage = (float)(m_fireParams->fireparams.damage * m_fireParams->bowParams.maxChargeDamage);

	return fDamage;
}
#endif

int CBowCharge::GetDamage() const
{
	if (m_fireParams->bowParams.impactDamage)
		return int(float(m_fireParams->fireparams.damage) * m_damageMult);
	else
		return m_fireParams->fireparams.damage;
}



void CBowCharge::SetupBowPrimeAction()
{
	CActor* pOwnerActor = GetWeapon()->GetOwnerActor();
	IActionController *pActionController = pOwnerActor ? pOwnerActor->GetAnimatedCharacter()->GetActionController() : NULL;
	if(pActionController)
	{
		const SControllerDef &contDef = pActionController->GetContext().controllerDef;

		FragmentID fragID = contDef.m_fragmentIDs.Find("prime");
		if (fragID != FRAGMENT_ID_INVALID)
		{
			IAction* pAction = new CActionBowPrime(PP_PlayerAction, fragID, this);
			GetWeapon()->PlayFragment(pAction);
		}
	}
}

void CBowCharge::OnEntityEvent( IEntity *pEntity,SEntityEvent &event )
{
	if(event.event == ENTITY_EVENT_DONE) //We're shutting down. When the input events get flushed we do not want to be trying to shoot.
	{
		m_state = EState_Idle;
		m_chargeFinal = 0.f;
	}
}


