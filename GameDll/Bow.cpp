#include "StdAfx.h"
#include "Bow.h"
#include "Player.h"
#include "BowCharge.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDEventDispatcher.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/GameRulesObjective_Predator.h"

CBow::CBow()
	:	m_bDisplayChargeShotHintEnabled(gEnv->bMultiplayer)
	,	m_bUsingDefaultAccessory(true)
	,	m_switchAccessoryRequested(false)
	,	m_dogTagsHidden(true)
	, m_defaultAccessoryClass(NULL)
{
	IEntityClass* pDefaultAccessoryClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("StickArrowMode");
	if(pDefaultAccessoryClass != NULL)
	{
		m_defaultAccessory = pDefaultAccessoryClass->GetName();
		m_defaultAccessoryClass = pDefaultAccessoryClass;
	}
		
	CRY_ASSERT_MESSAGE(!gEnv->bMultiplayer || (m_defaultAccessory.length() > 0), "CBow::CBow() - No default accessory class found");

	m_chosenAccessory = gEnv->pEntitySystem->GetClassRegistry()->FindClass("ExplosiveArrowMode");
	CRY_ASSERT_MESSAGE(!gEnv->bMultiplayer || m_chosenAccessory, "CBow::CBow() - No default chosen accessory class found");
	m_defaultOverrideAccessory = m_chosenAccessory;
}



CBow::~CBow()
{
	DisplayChargedShotHint(false);
}



void CBow::Update(SEntityUpdateContext& ctx, int slot)
{
	Parent::Update(ctx, slot);

	if (slot != eIUS_General)
		return;

	CActor *pActor = GetOwnerActor();
	if(pActor && pActor->IsClient())
	{
		if(ShouldSwitchToDefaultArrowType())
		{
			if(!gEnv->bMultiplayer)
			{
				SetToDefaultFireModeIfNeeded(*pActor);
			}
			else
			{
				SwitchAccessory(m_defaultAccessory);
			}
		}
		UpdateChargeForceFeedback();
	}
}



void CBow::Select(bool select)
{
	Parent::Select(select);
	DisplayChargedShotHint(select);

	m_switchAccessoryRequested = false;

	if (select && !m_dogTagsHidden)
		UnHideDogTagsOnSelect();
}



void CBow::SetGPMMSpecialSelect()
{
	m_stats.first_selection = true;
	m_properties.specialSelect = true;
}





bool CBow::OnActionSpecial(EntityId actorId, const ActionId& actionId, int activationMode, float value)
{
	if (activationMode==eAAM_OnPress && CancelCharge())
		return false;
	else
		return Parent::OnActionSpecial(actorId, actionId, activationMode, value);
}



bool CBow::ShouldSwitchToDefaultArrowType() const
{
	const int currentFireMode = GetCurrentFireMode();
	CFireMode* pCurrentFireMode = static_cast<CFireMode*>(GetFireMode(currentFireMode));
	const bool outOfAmmo = GetInventoryAmmoCount(pCurrentFireMode->GetAmmoType()) <= 0;
	const int defaultFireMode = 0;

	bool result = outOfAmmo && ((currentFireMode != defaultFireMode) || (gEnv->bMultiplayer && !m_bUsingDefaultAccessory && !m_switchAccessoryRequested ) ) ;

	return result;
}



void CBow::UpdateChargeForceFeedback()
{
	CFireMode* pCurrentFireMode = GetCFireMode(GetCurrentFireMode());

	CBowCharge* pCharge = crygti_cast<CBowCharge*>(pCurrentFireMode);
	if (!pCharge)
		return;
	float charge = pCharge->GetChargeSequence();
	if (charge > 0.f)
		PlayAction(GetFragmentIds().hold, 0, false, eIPAF_Default, -1.f, 1.f, charge);
}



bool CBow::CancelCharge()
{
	CBowCharge* pBowCharge = crygti_cast<CBowCharge*>(GetCFireMode(GetCurrentFireMode()));
	if(pBowCharge && pBowCharge->IsCharging())
	{
		pBowCharge->CancelCharge();
		return true;
	}	

	return false;
}



uint32 CBow::StartDeselection( bool fastDeselect )
{
	CancelCharge();
	return Parent::StartDeselection(fastDeselect);
}



bool CBow::UpdateAimAnims(SParams_WeaponFPAiming &aimAnimParams)
{
	bool result = Parent::UpdateAimAnims(aimAnimParams);

	CBowCharge* pCharge = crygti_cast<CBowCharge*>(GetCFireMode(GetCurrentFireMode()));
	if (pCharge)
	{
		const float minMovementFactor = 0.2f;
		float charge = pCharge->GetChargeSequence();
		aimAnimParams.movementFactor = SATURATE(-charge*(1.0f-minMovementFactor)+1.0f);
	}

	return result;
}



void CBow::DisplayChargedShotHint(const bool bShouldDisplay)
{
	if(m_bDisplayChargeShotHintEnabled)
	{
		if (GetOwnerId() == g_pGame->GetIGameFramework()->GetClientActorId())
		{
			const char* pInteraction = "@ui_interaction_bowcharge";
			if (bShouldDisplay)
			{
				IGameRulesRoundsModule*  pRoundsModule = g_pGame->GetGameRules()->GetRoundsModule();
				if (!pRoundsModule || pRoundsModule->IsInProgress())
				{
					SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, pInteraction, g_pGameCVars->g_nanoBowChargedShotHintDuration, false, "attack1_xi", "crysis2_common");
					m_bDisplayChargeShotHintEnabled = false;
				}
			}
			else
			{
				SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, pInteraction);
			}
		}
	}
}



void CBow::PickUp(EntityId picker, bool sound, bool select, bool keepHistory, const char* setup)
{
	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(picker));
 	if(gEnv->bMultiplayer && pActor->IsClient())
 	{
		HandleMPLocalBowSelection();
 	}

	Parent::PickUp(picker, sound, select, keepHistory, setup);
}

//This is horrible and bad and I am sorry. Please contact Rich S for the sad story as to why
//	this code has to be here and there isn't a nicer way of doing it.
void CBow::HandleMPLocalBowSelection()
{
	if(CGameRules * pGameRules = g_pGame->GetGameRules())
	{
		if(pGameRules->GetGameMode() == eGM_Gladiator)
		{
			if(CGameRulesObjective_Predator * pPredatorObjective = static_cast<CGameRulesObjective_Predator*>(pGameRules->GetObjectivesModule()))
			{
				if(pPredatorObjective->IsNextClientBowFirstAsHunter())
				{
					pPredatorObjective->FirstBowAsHunterSelected();
					SetGPMMSpecialSelect();
				}
			}
		}
	}	
}


void CBow::ChangeFireMode()
{
	if(!gEnv->bMultiplayer)
	{
		Parent::ChangeFireMode();
	}
	else
	{
		//We have a number of attachments with only one firemode each. When switching firemode we will swap the accessories between the
		//default one and the user-selected secondary one
		if(m_chosenAccessory)
		{
			if(m_bUsingDefaultAccessory)
			{
				SwitchAccessory(m_chosenAccessory->GetName());
			}
			else
			{
				SwitchAccessory(m_defaultAccessory);
			}
		}
	}
}

void CBow::SwitchAccessory( const ItemString& accessory )
{
	if(gEnv->bMultiplayer)
	{
		IEntityClass* pAccessoryClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(accessory.c_str());
		if(m_chosenAccessory == pAccessoryClass && !m_bUsingDefaultAccessory)
		{
			return;
		}

		CActor* pOwnerActor = GetOwnerActor();
		IInventory* pInventory(NULL);
		if(pOwnerActor && (pInventory = pOwnerActor->GetInventory()) && pInventory->GetAmmoCount(GetAmmoClassFromFiremodeClass(pAccessoryClass)) == 0)
		{
			//Handle being able to select the default accessory in the customize menu
			if(pAccessoryClass == m_defaultAccessoryClass)
			{
				AttachAccessory(m_chosenAccessory, true, true, true, false, false); //We will have just detached this accessory to try and attach the default one - reattach instantly
			}

			return;
		}
		
		if(accessory != m_defaultAccessory)
		{
			m_chosenAccessory = pAccessoryClass;
		}

		m_switchAccessoryRequested = true;
	}

	Parent::SwitchAccessory(accessory);
}

void CBow::DoSwitchAccessory( const ItemString& accessory, bool initialLoadoutSetup )
{
	m_switchAccessoryRequested = false;

	Parent::DoSwitchAccessory( accessory );
}

const SAccessoryParams* CBow::GetSecondaryFiremodeAccessory() const
{
	if(gEnv->bMultiplayer)
	{
		return FindAccessory(m_chosenAccessory);
	}

	return NULL;
}

const SAccessoryParams* CBow::GetDefaultOverrideAccessory() const
{
	if(gEnv->bMultiplayer)
	{
		return FindAccessory(m_defaultOverrideAccessory);
	}

	return NULL;
}


IEntityClass* CBow::GetAmmoClassFromFiremodeClass( IEntityClass* pFireModeEntityClass ) const
{
	const SParentFireModeParams* pParentParams = NULL;
	const CFireMode* pFireMode = GetCFireMode(m_firemode);
	if(pFireMode && (pParentParams = pFireMode->GetParentShared()))
	{
		const SParentFireModeParams::TAccessoryFireModeParamsVector& paramsVector = pParentParams->accessoryChangedParams;
		const int numAccessoryParams = paramsVector.size();
		for(int i = 0; i < numAccessoryParams; ++i)
		{
			if(paramsVector[i].pAccessories[0] == pFireModeEntityClass)
			{
				return paramsVector[i].pAlteredParams->fireparams.ammo_type_class;
			}
		}
	}

	return NULL;
}

IEntityClass* CBow::GetDefaultOverrideAmmo() const
{
	if(gEnv->bMultiplayer)
	{
		return GetAmmoClassFromFiremodeClass(m_defaultOverrideAccessory);
	}

	return NULL;
}


const SAccessoryParams* CBow::FindAccessory( IEntityClass* pAccessorryClass ) const
{
	const TAccessoryParamsVector& accessories = GetAccessoriesParamsVector();
	TAccessoryParamsVector::const_iterator iter = accessories.begin();
	TAccessoryParamsVector::const_iterator end = accessories.end();
	while(iter != end)
	{
		if(iter->pAccessoryClass == pAccessorryClass)
		{
			return &*iter;
		}
		++iter;
	}

	return NULL;
}


void CBow::AttachAccessory( const ItemString& name, bool attach, bool noanim, bool force, bool firstTimeAttached, bool initialLoadoutSetup )
{
	CWeapon::AttachAccessory(name, attach, noanim, force, firstTimeAttached, initialLoadoutSetup);
}

void CBow::AttachAccessory( IEntityClass* pClass, bool attach, bool noanim, bool force = false, bool firstTimeAttached, bool initialLoadoutSetup )
{
	if(!gEnv->bMultiplayer)
	{
		CWeapon::AttachAccessory(pClass, attach, noanim, force, firstTimeAttached, initialLoadoutSetup);
	}
	else
	{
		const SAccessoryParams* pAccessoryParams = gEnv->bMultiplayer ? GetAccessoryParams(pClass) : NULL;
		const bool isAmmoAccessory = pAccessoryParams && stricmp(pAccessoryParams->category.c_str(), "ammo") == 0;

		//First time an ammo accessory is attached we store that as your chosen and default accessory (This happens when first getting your loadout)
		if(isAmmoAccessory && initialLoadoutSetup && m_attachedAccessoryHistory == 0 && strcmpi(pClass->GetName(), m_defaultAccessory.c_str()) != 0)
		{
			m_chosenAccessory = pClass;
			m_defaultOverrideAccessory = pClass;
		}

		const bool isDefaultAccessory = strcmpi(pClass->GetName(), m_defaultAccessory.c_str()) == 0;

		if(!isAmmoAccessory || !initialLoadoutSetup || isDefaultAccessory)
		{
			CWeapon::AttachAccessory(pClass, attach, noanim, force, firstTimeAttached, initialLoadoutSetup);
			CActor * pOwner = this->GetOwnerActor();
			if (pOwner)
			{
				if (pOwner->IsClient())
				{
					SHUDEventWrapper::FireModeChanged(this, GetCurrentFireMode(), true);
				}
			}
		}
		else if(gEnv->bServer && isAmmoAccessory && initialLoadoutSetup && !isDefaultAccessory)
		{
			CPlayer* pOwnerPlayer = GetOwnerPlayer();
			if(pOwnerPlayer && !pOwnerPlayer->IsClient())
			{
				uint16 networkClassId = ~uint16(0);
				IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();
				if(pGameFramework && pGameFramework->GetNetworkSafeClassId(networkClassId, pClass->GetName()))
				{
					GetGameObject()->InvokeRMIWithDependentObject(ClSetDefaultOverrideAccessory(), SOverrideAccessoryParams(networkClassId), eRMI_ToClientChannel, GetEntityId(), pOwnerPlayer->GetGameObject()->GetChannelId());
				}
			}
		}

		if(attach && isAmmoAccessory)
		{
			if(!initialLoadoutSetup && !isDefaultAccessory)
			{
				m_chosenAccessory = pClass;
				m_bUsingDefaultAccessory = false;
			}
			else
			{
				m_bUsingDefaultAccessory = true;
			}
		}
	}
}

void CBow::SetOwnerId( EntityId ownerId )
{
	// If we were displaying any charge shot 'hint' text, remove it
	DisplayChargedShotHint(false);

	// Run standard logic
	Parent::SetOwnerId(ownerId);
}

//------------------------------------------------------------------------
IMPLEMENT_RMI(CBow, SvRequestStartCharging)
{
	CRY_ASSERT(gEnv->bServer);

	CHECK_OWNER_REQUEST();
	
	bool ok=true;
	CActor *pActor=GetActorByNetChannel(pNetChannel);
	if (!pActor || pActor->IsDead())
		ok=false;

	if (ok)
	{
		CFireMode* pCurrentFireMode = GetCFireMode(GetCurrentFireMode());
		CBowCharge* pCharge = crygti_cast<CBowCharge*>(pCurrentFireMode);
		if (!pCharge)
			return true;

		pCharge->NetSetState(CBowCharge::EState_Charging);
		
		CHANGED_NETWORK_STATE(this, ASPECT_CHARGING);
	}

	return true;
}

//------------------------------------------------------------------------
IMPLEMENT_RMI(CBow, SvRequestCancelCharging)
{	
	CRY_ASSERT(gEnv->bServer);

	CHECK_OWNER_REQUEST();
	
	bool ok=true;
	CActor *pActor=GetActorByNetChannel(pNetChannel);
	if (!pActor || pActor->IsDead())
		ok=false;

	if (ok)
	{
		CFireMode* pCurrentFireMode = GetCFireMode(GetCurrentFireMode());
		CBowCharge* pCharge = crygti_cast<CBowCharge*>(pCurrentFireMode);
		if (!pCharge)
			return true;

		pCharge->NetSetState(CBowCharge::EState_Uncharging);
		
		CHANGED_NETWORK_STATE(this, ASPECT_CHARGING);
	}

	return true;
}

//------------------------------------------------------------------------
IMPLEMENT_RMI(CBow, ClSetDefaultOverrideAccessory)
{
	const int nameSize = 32;
	char className[nameSize];
	IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();
	if(pGameFramework && pGameFramework->GetNetworkSafeClassName(className, nameSize, params.overrideAccessoryClassId))
	{
		IEntityClass* pDefaultClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(className);
		if(pDefaultClass)
		{
			m_chosenAccessory = pDefaultClass;
			m_defaultOverrideAccessory = pDefaultClass;
		}
	}

	return true;
}

bool CBow::OutOfAmmoTypes() const
{
	if(!gEnv->bMultiplayer || !m_bUsingDefaultAccessory)
	{
		return Parent::OutOfAmmoTypes();
	}
	return true;
}

bool CBow::NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags )
{
	Parent::NetSerialize(ser, aspect, profile, flags);

	if (aspect == ASPECT_CHARGING)
	{
		CFireMode* pCurrentFireMode = GetCFireMode(GetCurrentFireMode());
		CBowCharge* pCharge = crygti_cast<CBowCharge*>(pCurrentFireMode);

		uint8	state=0;
		if (pCharge)
		{
			state = static_cast<uint8>(pCharge->NetGetState());
		}
		CRY_ASSERT_MESSAGE(state <= 3, "state is out of range for current netserialise compression policy");

		ser.Value("chargeState", state, 'ui2'); // 0 - 3

		if (ser.IsReading())
		{
			CActor *ownerActor = GetOwnerActor();
			if (pCharge && ownerActor && !ownerActor->IsClient())
			{
				// local player will have already correctly triggered all the anims for the bow, no need to react to any serialise from the server
				pCharge->NetSetState(static_cast<CBowCharge::State>(state));
			}
		}
	}

	return true;
}

NetworkAspectType CBow::GetNetSerializeAspects()
{
	return Parent::GetNetSerializeAspects() | ASPECT_CHARGING;
}

void CBow::NetShoot(const Vec3 &hit, int predictionHandle, int fireModeId)
{
	Parent::NetShoot(hit, predictionHandle, fireModeId);

	if (gEnv->bServer)
	{
		// server being told about someone else firing

		CFireMode* pCurrentFireMode = GetCFireMode(GetCurrentFireMode());
		CBowCharge* pCharge = crygti_cast<CBowCharge*>(pCurrentFireMode);
		if (!pCharge)
			return;

		CRY_ASSERT(!GetOwnerActor()->IsClient());

		pCharge->NetSetState(CBowCharge::EState_Idle);	// transitioning into Idle will fire
		CHANGED_NETWORK_STATE(this, ASPECT_CHARGING);
	}
}

void CBow::RequestShoot(IEntityClass* pAmmoType, const Vec3 &pos, const Vec3 &dir, const Vec3 &vel, const Vec3 &hit, float extra, int predictionHandle, bool forceExtended)
{
	Parent::RequestShoot(pAmmoType, pos, dir, vel, hit, extra, predictionHandle, forceExtended);

	if (gEnv->bServer)
	{
#ifndef _RELEASE
		CFireMode* pCurrentFireMode = GetCFireMode(GetCurrentFireMode());
		CBowCharge* pCharge = crygti_cast<CBowCharge*>(pCurrentFireMode);
		if (!pCharge)
			return;
		
		CRY_ASSERT(pCharge->NetGetState() == CBowCharge::EState_Idle); // we should already have updated our state to idle at this point!
#endif

		// server firing himself - don't need to actually update the bowcharge, normal firing will have done this
		// do need to tell clients tho
		CHANGED_NETWORK_STATE(this, ASPECT_CHARGING);
	}
}



void CBow::UnHideDogTags()
{
	m_dogTagsHidden = false;
	if (IsSelected())
		UnHideDogTagsOnSelect();
}



void CBow::UnHideDogTagsOnSelect()
{
	const int numBones = 4;
	const char dogTagBones[numBones][16] =
	{
		"dogtag_holder",
		"dogtag_01",
		"dogtag_02",
		"dogtag_03",
	};

	ICharacterInstance* pCharacter = GetEntity()->GetCharacter(0);
	if (pCharacter)
	{
		for (int i = 0; i < numBones; ++i)
		{
			IAttachmentManager* pAttachmentManager = pCharacter->GetIAttachmentManager();
			IAttachment* pAttachment = pAttachmentManager->GetInterfaceByName(dogTagBones[i]);
			if (pAttachment)
				pAttachment->HideAttachment(0);
		}
	}
}

void CBow::FullSerialize( TSerialize ser )
{
	Parent::FullSerialize( ser );

	ser.BeginGroup("Bow");
		ser.Value("dogTagsHidden", m_dogTagsHidden);
	ser.EndGroup();
}


void CBow::PostSerialize()
{
	Parent::PostSerialize();
	if (IsSelected() && !m_dogTagsHidden)
		UnHideDogTagsOnSelect();
}


bool CBow::IsCurrentFireModeFromAccessory() const
{
	if(gEnv->bMultiplayer)
	{
		//This function decides whether to change firemode or select the next weapon. For the bow this depends whether your chosen and default accessories have ammo or not.
		CActor* pOwnerActor = GetOwnerActor();
		IInventory* pInventory(NULL);
		if(pOwnerActor && (pInventory = pOwnerActor->GetInventory()))
		{
			return pInventory->GetAmmoCount(GetAmmoClassFromFiremodeClass(m_defaultAccessoryClass)) > 0 || pInventory->GetAmmoCount(GetAmmoClassFromFiremodeClass(m_chosenAccessory)) > 0;
		}
	}

	return Parent::IsCurrentFireModeFromAccessory();
}


#include "Nodes/G2FlowBaseNode.h"
#include "GameRules.h"


class CFlowNode_BowNode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	CFlowNode_BowNode(SActivationInfo * pActInfo)
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "SpecialSelect", _HELP("Long bow selection" )),
			InputPortConfig_Void( "ShowDogTags", _HELP("Show bow's dog tags" )),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			{0}
		};

		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}


	void ProcessEvent(EFlowEvent event, SActivationInfo *pActInfo)
	{
		const char* item = "NanoBow";

		if (event == eFE_Activate && IsPortActive(pActInfo,0))
			AddAndSelectBow(item);
		else if (event == eFE_Activate && IsPortActive(pActInfo,1))
			UnHideDogTags(item);
		else if (event == eFE_PrecacheResources)
			PreCacheResources(item);
	}


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
	}

private:

	void AddAndSelectBow(const char* bowClass)
	{
		IGameFramework* pGF = gEnv->pGame->GetIGameFramework();

		CPlayer* pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (!pLocalPlayer)
			return;

		pGF->GetIItemSystem()->GiveItem(pLocalPlayer, bowClass, false, false, false);

		IEntityClass* pBowClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(bowClass);
		EntityId bowEntityId = pLocalPlayer->GetInventory()->GetItemByClass(pBowClass);
		CBow* pBow = static_cast<CBow*>(pGF->GetIItemSystem()->GetItem(bowEntityId));
		if (!pBow)
			return;

		pBow->Prepare1pAnimationDbas();
		pBow->SetGPMMSpecialSelect();
		pLocalPlayer->ScheduleItemSwitch(bowEntityId, false);
	}


	void PreCacheResources(const char* bowClass)
	{
		IGameFramework* pGF = gEnv->pGame->GetIGameFramework();
		IGameRules* pGameRules = pGF->GetIGameRulesSystem()->GetCurrentGameRules();

		CRY_ASSERT_MESSAGE(pGameRules != NULL, "No game rules active, can not precache resources");
		if (pGameRules)
		{
			pGameRules->PrecacheLevelResource(bowClass, eGameResourceType_Item);
		}
	}

	void UnHideDogTags(const char* bowClass)
	{
		IGameFramework* pGF = gEnv->pGame->GetIGameFramework();
		CPlayer* pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (!pLocalPlayer)
			return;
		IEntityClass* pBowClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(bowClass);
		EntityId bowEntityId = pLocalPlayer->GetInventory()->GetItemByClass(pBowClass);
		CBow* pBow = static_cast<CBow*>(pGF->GetIItemSystem()->GetItem(bowEntityId));
		if (!pBow)
			return;

		pBow->UnHideDogTags();
	}
};


REGISTER_FLOW_NODE("Crysis3:Bow",	CFlowNode_BowNode);
