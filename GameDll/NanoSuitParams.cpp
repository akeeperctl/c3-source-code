/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description:  Contains parameterization for the suit
-------------------------------------------------------------------------
History:
- 6-11-2008: Benito G.R.

*************************************************************************/

#include "StdAfx.h"
#include "NanoSuitParams.h"
#include "NanoSuit_v2.h"
#include "Player.h"
#include "GameRules.h"
#include "ActorManager.h"

#include "GameXmlParamReader.h"

CNanoSuitParams::SActionSound& CNanoSuitParams::SSoundChoice::GetBestSoundChoice( const CPlayer& ownerPlayer )
{
	const size_t perkSoundsCount = perkSounds.size();
	for (size_t i = 0; i < perkSoundsCount; ++i)
	{
		if (ownerPlayer.IsPerkActive( perkSounds[i].first ))
			return perkSounds[i].second;
	}

	return defaultSound;
}

void CNanoSuitParams::SSoundChoice::StopSoundsForSlot( const EntityId ownerId, const bool fpSoundsSlot )
{
	const int slotIdx = fpSoundsSlot ? 0 : 1;

	if (defaultSound.audioSignals[slotIdx].IsPlaying( ownerId ))
		defaultSound.audioSignals[slotIdx].Stop( ownerId );

	for (size_t i = 0; i < perkSounds.size(); ++i)
	{
		if (perkSounds[i].second.audioSignals[slotIdx].IsPlaying(ownerId))
			perkSounds[i].second.audioSignals[slotIdx].Stop( ownerId );
	}
}

void CNanoSuitParams::SSoundChoice::StopAllSounds( const EntityId ownerId )
{
	StopSoundsForSlot( ownerId, true );
	StopSoundsForSlot( ownerId, false );
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CNanoSuitParams::CNanoSuitParams()
: m_dataLoaded(false)
, m_bCanUnload(true)
, m_cloakHighlightExplosionDuration(0.0f)
, m_cloakHighlightExplosionFadeSpeed(0.0f)
{
}

//////////////////////////////////////////////////////////////////////////
CNanoSuitParams::~CNanoSuitParams()
{
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::InvalidateData()
{
	m_dataLoaded = false;

	m_actionCameraShakePresets.clear();
	m_actionCostPresets.clear();
	m_actionScreenFXPresets.clear();
	m_actionsMap.clear();
	m_specialStatesMap.clear();

	stl::free_container(m_defaultGameParams.m_propsBase.projectileEnergyCostPerHit);

	for (int i = 0; i < eNanoSuitMode_Last; ++i)
	{
		stl::free_container(m_modePropertyMods[i].projectileEnergyCostPerHit);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::NotifyDataChanged()
{
	for (TSuitOwners::iterator it = m_nanoSuitOwners.begin(); it != m_nanoSuitOwners.end(); ++it)
	{
		(*it)->OnSuitDataChanged();
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::LoadXMLData( const char* file )
{
	if(m_dataLoaded)
		return;

	XmlNodeRef rootNode = gEnv->pSystem->LoadXmlFromFile(file);

	if (!rootNode || strcmpi(rootNode->getTag(), "NanoSuit"))
	{
		GameWarning("Could not load nanosuit data. Invalid XML file '%s'! ", file);
		return;
	}

	CGameXmlParamReader xmlParamReader(rootNode);

	ReadSuitVoiceParams(xmlParamReader.FindFilteredChild("SuitVoice"));

	ReadNanoSuitEnergyParams(xmlParamReader.FindFilteredChild("Energy"));
	ReadNanoSuitGameParams(xmlParamReader.FindFilteredChild("GameParameters"));

	ReadSuitActions(xmlParamReader.FindFilteredChild("SuitActions"));
	ReadSuitStates(xmlParamReader.FindFilteredChild("SuitStates"));

	ReadModeParams(eNanoSuitMode_Default, xmlParamReader.FindFilteredChild("DefaultParams"));
	ReadModeParams(eNanoSuitMode_Armor, xmlParamReader.FindFilteredChild("ArmorParams"));
	ReadModeParams(eNanoSuitMode_Stealth, xmlParamReader.FindFilteredChild("StealthParams"));

	ReadCloakParams(xmlParamReader.FindFilteredChild("CloakParams"));
	ReadSuitDisruptorParams(xmlParamReader.FindFilteredChild("SuitDisruptorParams"));
	
	m_dataLoaded = true;

	NotifyDataChanged();
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadSuitVoiceParams(const XmlNodeRef& params)
{
	if(params)
	{
		CGameXmlParamReader reader(params);

		reader.ReadParamValue<uint32>("maxRepetitions", m_suitVoiceParams.maxRepetitions);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadNanoSuitEnergyParams( const XmlNodeRef& params )
{
	if(params)
	{
		CGameXmlParamReader reader(params);

		SNanoSuitEnergyParams baseParams;
		reader.ReadParamValue<float>("maximumEnergy", baseParams.maximumEnergy);
		reader.ReadParamValue<float>("minEnergyRecharge", baseParams.minEnergyRecharge);
		reader.ReadParamValue<float>("regenerationRate", baseParams.regenerationRate);
		reader.ReadParamValue<float>("regenerationDelay", baseParams.regenerationDelay);
		reader.ReadParamValue<float>("disableTime", baseParams.disableTime);
		reader.ReadParamValue<float>("ironsightStabilizationRate", baseParams.ironsightStabilizationRate);
		reader.ReadParamValue<float>("nanoVisionRate", baseParams.nanoVisionRate);
		reader.ReadParamValue<float>("collectEnergyAmount", baseParams.collectEnergyAmount);

		const char* stringValue = reader.ReadParamValue("energyBarAudio");
		if (stringValue && stringValue[0])
		{
			m_energyBarAudio.SetSignal(stringValue);
		}

		for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
		{
			m_defaultGameParams.GetSpecificEnergy((ENanoSuitEnergyBar) i).SetBaseParameters(baseParams);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadNanoSuitGameParams( const XmlNodeRef& params )
{
	if(params)
	{
		CGameXmlParamReader reader(params);

		SNanoSuitProperties properties;
		reader.ReadParamValue<float>("speedScale", properties.speedScale);
		reader.ReadParamValue<float>("sprintSpeedScale", properties.sprintSpeedScale);
		reader.ReadParamValue<float>("strafeSpeedScale", properties.strafeSpeedScale);
		reader.ReadParamValue<float>("crouchSpeedScale", properties.crouchSpeedScale);
		reader.ReadParamValue<float>("superJumpScale", properties.superJumpScale);
		reader.ReadParamValue<float>("meleeStrengthScale", properties.meleeStrengthScale);
		reader.ReadParamValue<float>("meleeStrengthVehicleScale", properties.meleeStrengthVehicleScale);
		reader.ReadParamValue<float>("meleeDamageScale", properties.meleeDamageScale);
		reader.ReadParamValue<float>("throwStrengthScale", properties.throwStrengthScale);
		reader.ReadParamValue<float>("noiseSupression", properties.noiseSupression);
		reader.ReadParamValue<float>("damageAbsorption", properties.damageAbsorptionBase);
		reader.ReadParamValue<float>("damageAbsorptionMelee", properties.damageAbsorptionMelee);
		reader.ReadParamValue<float>("camouflage", properties.camouflage);
		reader.ReadParamValue<float>("aiClassThreat", properties.aiClassThreat);
		reader.ReadParamValue<float>("stealthPenaltyTimeout", properties.stealthPenaltyTimeout);

		ReadCostPerHitParams(reader.FindFilteredChild("EnergyCostPerHit"), properties, "value");

		m_defaultGameParams.SetBaseGameParameters(properties);
		m_defaultGameParams.m_state = eNanoSuitState_Normal;
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadCostPerHitParams(const XmlNodeRef& params, SNanoSuitProperties& properties, const char* valueString)
{
	if (params)
	{
		CGameXmlParamReader reader(params);

		const int numChildren = reader.GetUnfilteredChildCount();

		properties.projectileEnergyCostPerHit.reserve(numChildren);

		for (int i = 0; i < numChildren; i++)
		{
			XmlNodeRef childNode = reader.GetFilteredChildAt(i);

			if (childNode)
			{
				uint16 classId = (~uint16(0));

				if(g_pGame->GetIGameFramework()->GetNetworkSafeClassId(classId, childNode->getAttr("name")))
				{
					float absorption = 0.f;
					childNode->getAttr(valueString, absorption);
					properties.projectileEnergyCostPerHit.push_back(SNanoSuitProperties::SProjectileEnergyCostPerHit(classId, absorption));
				}
			}
		}

		std::sort(properties.projectileEnergyCostPerHit.begin(), properties.projectileEnergyCostPerHit.end());
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadSuitActions( const XmlNodeRef& params )
{
	if(params)
	{
		CGameXmlParamReader reader(params);

		const int childCount = reader.GetUnfilteredChildCount();
		for(int i=0; i < childCount; i++)
		{
			XmlNodeRef childNode = reader.GetFilteredChildAt(i);
			if (childNode == NULL)
				continue;

			const char* entryName = childNode->getTag();
			const char* name = childNode->getAttr("name");
			if (name == NULL)
				continue;

			if (strcmp(entryName, "action") == 0)
			{
				SNanoSuitAction action;
				ReadAction(childNode, action);
				m_actionsMap.insert(TNanoSuitActions::value_type(name,action));
			}
			else if (strcmp(entryName, "energyPreset") == 0)
			{
				SActionCost preset;
				ReadActionCost(childNode, &preset);
				m_actionCostPresets.insert(TActionCostPresets::value_type(name, preset));
			}
			else if (strcmp(entryName, "screenFxPreset") == 0)
			{
				SActionScreenFX preset;
				ReadActionScreenFx(childNode, &preset);
				m_actionScreenFXPresets.insert(TActionScreenFXPresets::value_type(name, preset));
			}
			else if (strcmp(entryName, "cameraShakePreset") == 0)
			{
				SActionCameraShake preset;
				ReadActionCameraShake(childNode, &preset);
				m_actionCameraShakePresets.insert(TActionCameraShakePresets::value_type(name, preset));
			}
			else
			{
				gEnv->pLog->LogWarning("Unknown param type in xml file nanosuit.xml");
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadAction( const XmlNodeRef& params, SNanoSuitAction& action )
{
	CRY_ASSERT(params != NULL);

	CGameXmlParamReader reader(params);

	XmlNodeRef energyNode = reader.FindFilteredChild("energy");
	if(energyNode)
	{
		ReadActionCost(energyNode, &action.cost);
	}

	XmlNodeRef soundNode = reader.FindFilteredChild("sound");
	if(soundNode)
	{
		ReadSoundChoice(soundNode, &action.soundChoice.defaultSound);
		ReadPerkSoundChoices(soundNode, &action.soundChoice);
	}

	XmlNodeRef forceFeedbackNode = reader.FindFilteredChild("forceFeedback");
	if(forceFeedbackNode)
	{
		ReadActionFFeedback(forceFeedbackNode, &action.fFeedback);
	}

	XmlNodeRef screenFXNode = reader.FindFilteredChild("screenFX");
	if(screenFXNode)
	{
		ReadActionScreenFx(screenFXNode, &action.screenFX);
	}

	XmlNodeRef cameraShakeNode = reader.FindFilteredChild("cameraShake");
	if (cameraShakeNode)
	{
		ReadActionCameraShake(cameraShakeNode, &action.cameraShake);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadSuitStates( const XmlNodeRef& params )
{
	if(params)
	{
		CGameXmlParamReader reader(params);

		const int numOfChilds = reader.GetUnfilteredChildCount();

		for(int i=0; i < numOfChilds; i++)
		{
			XmlNodeRef childNode = reader.GetFilteredChildAt(i);
			if (childNode)
			{
				if(const char* name = childNode->getAttr("name"))
				{			
					SNanoSuitSpecialState state;

					ReadState(childNode, state);

					m_specialStatesMap.insert(TNanoSuitSpecialStates::value_type(name,state));		
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadState( const XmlNodeRef& params, SNanoSuitSpecialState& state )
{
	CRY_ASSERT(params != NULL);

	params->getAttr("time", state.fTime);

	int temp = 0;
	params->getAttr("allowRestart", temp);
	state.bAllowRestart = (temp != 0);

	CGameXmlParamReader reader(params);

	XmlNodeRef onEnterNode = reader.FindFilteredChild("actionOnEnter");
	if(onEnterNode)
	{
		state.onEnterAction.Set(onEnterNode->getAttr("name"));		
	}

	XmlNodeRef onLeaveNode = reader.FindFilteredChild("actionOnLeave");
	if(onLeaveNode)
	{
		state.onLeaveAction.Set(onLeaveNode->getAttr("name"));
	}

	XmlNodeRef readabilityNode = reader.FindFilteredChild("Readability");
	if(readabilityNode)
	{
		CGameXmlParamReader readabilityReader(readabilityNode);

		XmlNodeRef soundLoopNode = readabilityReader.FindFilteredChild("soundLoop");
		if(soundLoopNode)
		{
			ReadSoundChoice( soundLoopNode, &state.readability.soundChoice.defaultSound );
			ReadPerkSoundChoices( soundLoopNode, &state.readability.soundChoice );
		}

		XmlNodeRef forceFeedbackNode = readabilityReader.FindFilteredChild("forceFeedback");
		if(forceFeedbackNode)
		{
			IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
			CRY_ASSERT(pForceFeedback);

			const char* ffName = forceFeedbackNode->getAttr("effectName");
			if (ffName)
			{
				state.readability.ffeedBack.fxId = pForceFeedback->GetEffectIdByName(ffName);
				forceFeedbackNode->getAttr("delay", state.readability.ffeedBack.delay);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
template<class T>
static inline bool GetActionPreset(const std::map<CryHashStringId, T>& presets, const XmlNodeRef& params, T* pAction)
{
	CRY_ASSERT(params != NULL);

	const char* preset = params->getAttr("preset");
	if ((preset == NULL) || !preset[0])
		return false;

	typename std::map<CryHashStringId, T>::const_iterator it = presets.find(preset);
	if (it == presets.end())
	{
		gEnv->pLog->LogWarning("preset not found while loading nanosuit.xml: '%s'", preset);
		return false;
	}
	*pAction = it->second;
	return true;
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadActionCost( const XmlNodeRef& params, SActionCost* pCost )
{
	CRY_ASSERT(params != NULL);

	if (!GetActionPreset(m_actionCostPresets, params, pCost))
	{
		params->getAttr("cost", pCost->energyCost);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadSoundChoice(const XmlNodeRef& params, SActionSound* pActionSound)
{
	CRY_ASSERT(params != NULL);
	CRY_ASSERT(pActionSound != NULL);

	const char* szSignalFP = params->getAttr("firstperson");
	if (szSignalFP && szSignalFP[0])
	{
		pActionSound->audioSignals[0].SetSignal(szSignalFP);
	}

	const char* szSignalTP = params->getAttr("thirdperson");
	if (szSignalTP && szSignalTP[0])
	{
		pActionSound->audioSignals[1].SetSignal(szSignalTP);
	}

	ReadPerkTier("perkMuteSuitSoundTier", params, pActionSound->perkMuteSuitSoundTier);

	params->getAttr("setTeamParam", pActionSound->setTeamParam);
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadPerkSoundChoices( const XmlNodeRef& params, SSoundChoice* pSoundChoice )
{
	CRY_ASSERT(params != NULL);
	CRY_ASSERT(pSoundChoice != NULL);

	CGameXmlParamReader reader( params );

	const int totalChildCount = reader.GetUnfilteredChildCount();
	const int filteredChildCount = reader.GetFilteredChildCount();

	if (filteredChildCount > 0)
	{
		pSoundChoice->perkSounds.reserve( filteredChildCount );

		for(int i = 0; i < totalChildCount; ++i)
		{
			const XmlNodeRef& perkSoundNode = reader.GetFilteredChildAt(i);
			if (perkSoundNode == NULL)
				continue;

			const char* perkName = perkSoundNode->getAttr("perk");
			if ((perkName == NULL) || !perkName[0])
				continue;
			
			EPerks perkId = CPerkManager::GetInstance()->FindPerkNumberByName( perkName );
			if (perkId != ePerk_Null)
			{
				pSoundChoice->perkSounds.push_back( TPerkSound( perkId, SActionSound() ) );

				ReadSoundChoice( perkSoundNode, &pSoundChoice->perkSounds.back().second );
			}
		}
	}

}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadActionFFeedback( const XmlNodeRef& params, SActionFFeedback* pFfeedback )
{
	CRY_ASSERT(params != NULL);

	IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
	assert(pForceFeedback);

	const char* ffName = params->getAttr("effectName");
	if (ffName)
	{
		pFfeedback->fxId = pForceFeedback->GetEffectIdByName(ffName);
		params->getAttr("delay", pFfeedback->delay);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadActionScreenFx( const XmlNodeRef& params, SActionScreenFX* pScreenFx )
{
	CRY_ASSERT(params != NULL);

	if (!GetActionPreset(m_actionScreenFXPresets, params, pScreenFx))
	{
		const char* libraryName = params->getAttr("library");
		const char* effectName	= params->getAttr("effect");

		if (libraryName && effectName)
		{		
			IMaterialEffects* pMaterialEffects = g_pGame->GetIGameFramework()->GetIMaterialEffects();
			CRY_ASSERT(pMaterialEffects);
			pScreenFx->fxId = pMaterialEffects->GetEffectIdByName(libraryName, effectName);
			params->getAttr("blendOutTime", pScreenFx->blendOutTime);
		}

	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadActionCameraShake( const XmlNodeRef& params, SActionCameraShake* pCameraShake )
{
	if (!GetActionPreset(m_actionCameraShakePresets, params, pCameraShake))
	{
		params->getAttr("shift", pCameraShake->shift);
		params->getAttr("rotate", pCameraShake->rotate);
		params->getAttr("time", pCameraShake->time);
		params->getAttr("frequency", pCameraShake->frequency);
		int viewAngleAttenuation = 1;
		int randomDirection = 0;
		params->getAttr("viewAngleAttenuation", viewAngleAttenuation);
		params->getAttr("randomDirection", randomDirection);
		pCameraShake->viewAngleAttenuation = (viewAngleAttenuation != 0);
		pCameraShake->randomDirection = (randomDirection != 0);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadModeParams( ENanoSuitMode mode, const XmlNodeRef& params )
{
	if (params)
	{
		CGameXmlParamReader reader(params);

		ReadModeEnergyMod(reader.FindFilteredChild("EnergyMod"), m_modeEnergyMods[mode]);
		ReadModeGameParamsMod(reader.FindFilteredChild("GameParametersMod"), m_modePropertyMods[mode]);

		if (mode == eNanoSuitMode_Armor)
		{
			ReadArmorModeParams(reader.FindFilteredChild("ModeParams"));
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadModeEnergyMod( const XmlNodeRef& params, SNanoSuitEnergyParams& energyMod )
{
	if(params)
	{
		CGameXmlParamReader reader(params);

		reader.ReadParamValue<float>("consumptionRateMin", energyMod.consumptionRateMin);
		reader.ReadParamValue<float>("consumptionRateMax", energyMod.consumptionRateMax);
		reader.ReadParamValue<float>("maxSpeedReferenceForConsumption", energyMod.maxSpeedReferenceForConsumption);
		reader.ReadParamValue<float>("speedToConsumptionRateCurve", energyMod.speedToConsumptionRateCurve);
		reader.ReadParamValue<float>("regenerationDelay", energyMod.regenerationDelay);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadModeGameParamsMod( const XmlNodeRef& params, SNanoSuitProperties& propertiesMod )
{
	if (params)
	{
		CGameXmlParamReader reader(params);

		reader.ReadParamAttributeValue<float>("speedScale", "add", propertiesMod.speedScale, 0.0f);
		reader.ReadParamAttributeValue<float>("sprintSpeedScale", "add", propertiesMod.sprintSpeedScale, 0.0f);
		reader.ReadParamAttributeValue<float>("strafeSpeedScale", "add", propertiesMod.strafeSpeedScale, 0.0f);
		reader.ReadParamAttributeValue<float>("crouchSpeedScale", "add", propertiesMod.crouchSpeedScale, 0.0f);
		reader.ReadParamAttributeValue<float>("rotationSpeedScale", "add", propertiesMod.rotationSpeedScale, 0.0f);
		reader.ReadParamAttributeValue<float>("superJumpScale", "add", propertiesMod.superJumpScale, 0.0f);
		reader.ReadParamAttributeValue<float>("meleeStrengthScale", "add", propertiesMod.meleeStrengthScale, 0.0f);
		reader.ReadParamAttributeValue<float>("meleeStrengthVehicleScale", "add", propertiesMod.meleeStrengthVehicleScale, 0.0f);
		reader.ReadParamAttributeValue<float>("meleeDamageScale", "add", propertiesMod.meleeDamageScale, 0.0f);
		reader.ReadParamAttributeValue<float>("throwStrengthScale", "add", propertiesMod.throwStrengthScale, 0.0f);
		reader.ReadParamAttributeValue<float>("noiseSupression", "add", propertiesMod.noiseSupression, 0.0f);
		reader.ReadParamAttributeValue<float>("camouflage", "add", propertiesMod.camouflage, 0.0f);
		reader.ReadParamAttributeValue<float>("damageAbsorption", "add", propertiesMod.damageAbsorptionBase, 0.0f);
		reader.ReadParamAttributeValue<float>("damageAbsorptionMelee", "add", propertiesMod.damageAbsorptionMelee, 0.0f);
		reader.ReadParamAttributeValue<float>("hitReactionAbsorption", "add", propertiesMod.hitReactionAbsorption, 0.0f);
		reader.ReadParamAttributeValue<float>("aiClassThreat", "add", propertiesMod.aiClassThreat, 0.0f);

		ReadCostPerHitParams(reader.FindFilteredChild("EnergyCostPerHit"), propertiesMod, "add");
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::AddNanoSuit(CNanoSuit* pNanoSuit) 
{ 
	// Load data for 1st nano suit if not already loaded
	if(IsDataLoaded() == false)
	{
		CNanoSuit::ReloadSuitData(pNanoSuit->GetNanosuitType());
	}

	m_nanoSuitOwners.insert(pNanoSuit); 
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::RemoveNanoSuit(CNanoSuit* pNanoSuit) 
{
	if(m_nanoSuitOwners.size() == 1 && m_bCanUnload)
	{
		// Between games the nano suit params should be reloaded to allow 
		// changing between SP and MP
		InvalidateData();
	}

	m_nanoSuitOwners.erase(pNanoSuit); 
}

//////////////////////////////////////////////////////////////////////////
static void OnChangeCloakRefractionScale(ICVar* cvar)
{
	IMaterial* defaultLayersMaterial = gEnv->p3DEngine->GetMaterialManager()->GetDefaultLayersMaterial();
	if(defaultLayersMaterial)
	{
		const IMaterialLayer* layer = NULL;
		int layerCount = defaultLayersMaterial->GetLayerCount();

		UParamVal	refractionParam;
		refractionParam.m_Float = cvar->GetFVal();

		for(int l=0; l<layerCount; l++)
		{
			layer = defaultLayersMaterial->GetLayer(l);

			if(layer)
			{
				const SShaderItem& currShaderItem = layer->GetShaderItem();      
				IShader* shader = currShaderItem.m_pShader;

				if(shader)
				{
					if(SShaderParam::SetParam("RefrBumpScale", &(currShaderItem.m_pShaderResources->GetParameters()), refractionParam))
					{
						currShaderItem.m_pShaderResources->UpdateConstants(shader);
					}
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
static void OnChangeCloakBlendSpeedScale(ICVar* cvar)
{
	float newCloakBlendSpeedScale = cvar->GetFVal();

	CActorManager* pActorManager = CActorManager::GetActorManager();
	if(pActorManager)
	{
		pActorManager->PrepareForIteration();
		const int numActors	= pActorManager->GetNumActorsIncludingLocalPlayer();

		for(int i=0; i<numActors; i++)
		{
			SActorData actorData;
			pActorManager->GetNthActorData(i,actorData);
			
			CActor *pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorData.entityId));
			if(pActor)
			{
				IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pActor->GetEntity()->GetProxy(ENTITY_PROXY_RENDER));
				pRenderProxy->SetCloakBlendTimeScale(pActor->GetCloakBlendSpeedScale());
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::SetCVarCallbackAndValue(const char* cvarName, ConsoleVarFunc pChangeFuncCallback, const XmlNodeRef& params)
{
	// Set cvar callback
	ICVar* pCVar = gEnv->pConsole->GetCVar(cvarName);
	if(pCVar)
	{
		pCVar->SetOnChangeCallback(pChangeFuncCallback);
	}

	CGameXmlParamReader reader(params);

	// Read and set refraction scale
	XmlNodeRef cvarParamNode = reader.FindFilteredChild(cvarName);
	if(cvarParamNode)
	{
		if(pCVar)
		{
			float cvarValue = 0.0f;
			const bool readParam = cvarParamNode->getAttr("value", cvarValue);
			if(readParam)
			{
				pCVar->Set(cvarValue);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadCloakParams(const XmlNodeRef& params)
{
	if (params == NULL)
		return;

	CGameXmlParamReader reader(params);

	XmlNodeRef cvarsParamsNode = reader.FindFilteredChild("cvars");

	if(int childCount = cvarsParamsNode->getChildCount()) //If true we have per-platform specific ones
	{
		bool bConsole = false;
		for(int i = 0; i < childCount; ++i)
		{
			if(XmlNodeRef childNode = cvarsParamsNode->getChild(i))
			{
#if !defined(PS3) && !defined(XENON)
				if(childNode->getAttr("console", bConsole) && !bConsole)
#else
				if(childNode->getAttr("console", bConsole) && bConsole)
#endif
				{
					SetCloakParams(childNode);
				}
			}
		}
	}
	else
	{
		SetCloakParams(cvarsParamsNode);
	}

	if(gEnv->bMultiplayer)
	{
		XmlNodeRef levelOverridesNode = reader.FindFilteredChild("LevelOverrides");
		if(levelOverridesNode)
		{
			const char* pLevelName = gEnv->pGame->GetIGameFramework()->GetLevelName();
			const char* pTruncatedLevelName = "";
			if(pLevelName != NULL && (pTruncatedLevelName = strstr(pLevelName, "/")))
			{
				pLevelName = pTruncatedLevelName+1;
			}

			XmlNodeRef levelNode = levelOverridesNode->findChild(pLevelName);
			if(levelNode)
			{
				levelNode->getAttr("r_cloakFadeLightScale", m_renderCloakParams.fCloakFadeLightScale);
				levelNode->getAttr("r_CloakLightScale", m_renderCloakParams.fCloakLightScale);
				m_renderCloakParams.fCloakMinLightValue = m_renderCloakParams.fCloakFadeLightScale; //Always want these two the same
			}
		}
	}

	// Read cvars with func callbacks and values
	XmlNodeRef cvarsCallbacksNode = reader.FindFilteredChild("cvarsWithSpecialCallbacks");
	if(cvarsCallbacksNode)
	{
		SetCVarCallbackAndValue("g_cloakRefractionScale", OnChangeCloakRefractionScale, cvarsCallbacksNode);
		SetCVarCallbackAndValue("g_cloakBlendSpeedScale", OnChangeCloakBlendSpeedScale, cvarsCallbacksNode);
	}

  // force re-upload when we come through here. Maybe the cvar is already the correct value,
  // but it hasn't been uploaded to the shader yet.
  {
	  ICVar* pCVar = gEnv->pConsole->GetCVar("g_cloakRefractionScale");
    if(pCVar)
    {
      OnChangeCloakRefractionScale(pCVar);
    }
  }

	XmlNodeRef cloakHighlightsParamsNode = reader.FindFilteredChild("highlights");
	if(cloakHighlightsParamsNode)
	{
		cloakHighlightsParamsNode->getAttr("explosionDuration", m_cloakHighlightExplosionDuration);
		cloakHighlightsParamsNode->getAttr("explosionFadeSpeed", m_cloakHighlightExplosionFadeSpeed);
	}
}

void CNanoSuitParams::SetCloakParams(const XmlNodeRef& cloakParams)
{
	SRendererCloakParams& params = m_renderCloakParams;

	cloakParams->getAttr("r_CloakLightScale", params.fCloakLightScale);
	cloakParams->getAttr("r_cloakTransitionLightScale", params.fCloakTransitionLightScale);
	cloakParams->getAttr("r_cloakFadeByDist", params.cloakFadeByDist);
	cloakParams->getAttr("r_cloakFadeLightScale", params.fCloakFadeLightScale);
	cloakParams->getAttr("r_cloakFadeMinDistSq", params.fCloakFadeMinDistSq);
	cloakParams->getAttr("r_cloakFadeMaxDistSq", params.fCloakFadeMaxDistSq);
	cloakParams->getAttr("r_cloakFadeMinValue", params.fCloakFadeMinValue);
	cloakParams->getAttr("r_cloakRefractionFadeByDist", params.cloakRefractionFadeByDist);
	cloakParams->getAttr("r_cloakRefractionFadeMinDistSq", params.fCloakRefractionFadeMinDistSq);
	cloakParams->getAttr("r_cloakRefractionFadeMaxDistSq", params.fCloakRefractionFadeMaxDistSq);
	cloakParams->getAttr("r_cloakRefractionFadeMinValue", params.fCloakRefractionFadeMinValue);
	cloakParams->getAttr("r_cloakMinLightValue", params.fCloakMinLightValue);
	cloakParams->getAttr("r_cloakHeatScale", params.fCloakHeatScale);
	cloakParams->getAttr("r_cloakRenderInThermalVision", params.cloakRenderInThermalVision);
	cloakParams->getAttr("r_cloakMinAmbientOutdoors", params.fCloakMinAmbientOutdoors);
	cloakParams->getAttr("r_cloakMinAmbientIndoors", params.fCloakMinAmbientIndoors);
	cloakParams->getAttr("r_cloakSparksAlpha", params.fCloakSparksAlpha);
	cloakParams->getAttr("r_cloakInterferenceSparksAlpha", params.fCloakInterferenceSparksAlpha);
	cloakParams->getAttr("r_cloakHighlightStrength", params.fCloakHighlightStrength);
	cloakParams->getAttr("r_ThermalVisionViewDistance", params.fThermalVisionViewDistance);
	cloakParams->getAttr("r_ArmourPulseSpeedMultiplier", params.fArmourPulseSpeedMultiplier);
	cloakParams->getAttr("r_MaxSuitPulseSpeedMultiplier", params.fMaxSuitPulseSpeedMultiplier);
}


//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadSuitDisruptorParams( const XmlNodeRef& params )
{
	if (params)
	{
		CGameXmlParamReader reader(params);

		XmlNodeRef soundNode = reader.FindFilteredChild("soundLoop");
		if (soundNode)
		{
			const char *pLoopName = soundNode->getAttr("name");
			if (pLoopName && pLoopName[0])
			{
				m_suitDisruptorParams.disruptorLoop.SetSignal(pLoopName);
			}

			XmlNodeRef soundEndNode = reader.FindFilteredChild("soundEnd");
			if (soundEndNode)
			{
				const char *pEndName = soundEndNode->getAttr("name");
				if (pEndName && pEndName[0])
				{
					m_suitDisruptorParams.disruptorStop.SetSignal(pEndName);
				}
			}
		}

	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadArmorModeParams( const XmlNodeRef& params )
{
	if (params)
	{
		CGameXmlParamReader reader(params);

		reader.ReadParamValue<float>("energyCostPerHitPoint", m_armorParams.energyCostPerHitPoint);
		reader.ReadParamValue<float>("minEnergyCostPerHit", m_armorParams.minEnergyCostPerHit);
		reader.ReadParamValue<float>("maxEnergyCostPerHit", m_armorParams.maxEnergyCostPerHit);
	}
}

//////////////////////////////////////////////////////////////////////////
void CNanoSuitParams::ReadPerkTier(const char* attrName, const XmlNodeRef& params, CBasePerk::EPerkTier& tier)
{
	CRY_ASSERT(params != NULL);

	int tierIndex = 0;
	if(params->getAttr(attrName, tierIndex))
	{
		if(tierIndex > CBasePerk::eTierInvalid && tierIndex < CBasePerk::eTierMax)
		{
			tier = (CBasePerk::EPerkTier) tierIndex;
			return;
		}
		else
		{
			GameWarning("Invalid tier for attribute '%s' - setting to default", attrName);
		}
	}

	tier = CBasePerk::eTierInvalid;
}
