#include "StdAfx.h"
#include "Game.h"
#include "Player.h"
#include "NanoSuit_v2.h"
#include "Nodes/G2FlowBaseNode.h"

#include "PersistantStats.h"
#include "SPPerkDistribution.h"
#include "FrontEnd/ProfileOptions.h"

#include "EntityUtility/EntityEffectsCloak.h"

#define GetPlayer GetPlayerNodes

namespace
{
	CPlayer* GetPlayer(EntityId entityId)
	{ 
		//Benito: This function might be called when leaving the game, to make it safe, is checking g_pGame pointer
		IActorSystem* pActorSystem = g_pGame ? g_pGame->GetIGameFramework()->GetIActorSystem() : NULL;
		
		if (pActorSystem != NULL)
		{
			IActor* pIActor = pActorSystem->GetActor(entityId);
			if (pIActor)
			{
				CActor* pActor = static_cast<CActor*> (pIActor);
				if (pActor->IsPlayer())
				{
					return static_cast<CPlayer*> (pActor);
				}
			}
		}
		return 0;
	}
};

class CFlowNanoSuitNode : public CFlowBaseNode<eNCT_Instanced>, public CNanoSuit::INanoSuitListener
{
public:
	CFlowNanoSuitNode( SActivationInfo * pActInfo ) : m_entityId (0)
	{
	}

	~CFlowNanoSuitNode()
	{
		RemoveAsNanoSuitListener();
	}

	IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNanoSuitNode(pActInfo);
	}

	enum EInputPorts
	{
		EIP_Default = 0,
		EIP_Armor,
		EIP_Stealth,
		EIP_NodeEnabled,
	};

	enum EOutputPorts
	{
		EOP_Default = 0,
		EOP_Armor,
		EOP_Stealth,
		EOP_Normal,
		EOP_Disabled,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void  ("Default", _HELP("Trigger to select Default Mode")),
			InputPortConfig_Void  ("Armor", _HELP("Trigger to select Armor Mode")),
			InputPortConfig_Void  ("Stealth", _HELP("Trigger to select Stealth Mode")),
			InputPortConfig<bool> ("NodeEnabled", true, _HELP("Enables/disables this node (not the nanosuit)")),
			{0}
		};
		static const SOutputPortConfig outputs[] = {
			OutputPortConfig<bool> ("Default", _HELP("Triggered on Default Mode")),
			OutputPortConfig<bool> ("Armor", _HELP("Triggered on Armor Mode")),
			OutputPortConfig<bool> ("Stealth", _HELP("Triggered on Stealth Mode")),
			OutputPortConfig<bool> ("SuitNormal", _HELP("Outputs if nanosuit is in normal state")),
			OutputPortConfig<bool> ("SuitDisabled", _HELP("Outputs if nanosuit is disabled")),
			OutputPortConfig<bool> ("Passive", _HELP("Outputs if nanosuit mode is passive")),
			OutputPortConfig<bool> ("Active", _HELP("Outputs if nanosuit mode is active")),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("NanoSuit2 Node");
		config.SetCategory(EFLN_APPROVED);
	}

	void RemoveAsNanoSuitListener()
	{
		if (!GetISystem()->IsQuitting())
		{
			CPlayer* pPlayer = GetPlayer(m_entityId);
			if (pPlayer)
			{
				pPlayer->UnregisterPlayerSuitEventListener(this);
			}
		}
	}

	void AddAsNanoSuitListener()
	{
		CPlayer* pPlayer = GetPlayer(m_entityId);
		if (pPlayer != 0)
		{
			pPlayer->RegisterPlayerSuitEventListener(this);
		}
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Initialize:
			{
				m_actInfo = *pActInfo;
				CPlayer* pPlayer = GetPlayer(m_entityId);
				if (pPlayer != NULL && pPlayer->HasNanoSuit())
				{
					const SNanoSuitGameParameters& suitParams = pPlayer->GetActorSuitGameParameters();
					ModeChanged(suitParams.GetMode());
					EnergyChanged(suitParams.GetEnergy().Get(), suitParams.GetCurrentEnergyBar());
				}
			}
			break;
		case eFE_SetEntityId:
			{
				m_actInfo = *pActInfo;
				RemoveAsNanoSuitListener();
				m_entityId = pActInfo->pEntity ? pActInfo->pEntity->GetId() : 0;
				if (IsNodeEnabled())
					AddAsNanoSuitListener();
			}
			break;

		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_NodeEnabled))
				{
					if (IsNodeEnabled())
						AddAsNanoSuitListener();    // redundant removals or adds are not a problem
					else
						RemoveAsNanoSuitListener(); 
				}
			
				if (IsNodeEnabled())
				{
					CPlayer* pPlayer = GetPlayer(m_entityId);
					if (pPlayer == 0)
						return;

					CNanoSuit* pSuit = pPlayer->GetNanoSuit();
					if(!pSuit)
						return;

					if (IsPortActive(pActInfo, EIP_Armor))
						pSuit->ActivateMode(eNanoSuitMode_Armor);
					else if (IsPortActive(pActInfo, EIP_Stealth))
						pSuit->ActivateMode(eNanoSuitMode_Stealth);
					else if (IsPortActive(pActInfo, EIP_Default))
						pSuit->ActivateMode(eNanoSuitMode_Default);

					UpdateOutputSuitMode( pSuit->GetGameParams().GetMode() );
					UpdateOutputSuitState( pSuit->GetGameParams().GetState() );
				}
			}
			break;
		}
	}
	
	bool IsNodeEnabled()
	{
		return GetPortBool(&m_actInfo, EIP_NodeEnabled);
	}

	void OnSuitPowerActivated(const bool activated)
	{
		if (!IsNodeEnabled())
			return;
			
	}

	void ModeChanged(ENanoSuitMode mode)
	{
		if (!IsNodeEnabled())
			return;
			
		UpdateOutputSuitMode( mode );
	}

	void EnergyChanged(float energy, ENanoSuitEnergyBar energyBar)
	{
		//ActivateOutput(&m_actInfo, EOP_Energy, energy);
	}

	void OnSuitStateChanged(ENanoSuitState state)
	{
		if (!IsNodeEnabled())
			return;
		UpdateOutputSuitState( state );
	}

	void OnVisorSwitch(bool enable)
	{

	}

	void OnVisionModeChanged(CSuitVisorLayer::EVisionMode mode)
	{

	}
	//~INanoSuitListener

	void UpdateOutputSuitMode( ENanoSuitMode mode )
	{
		ActivateOutput( &m_actInfo, EOP_Default, mode==eNanoSuitMode_Default );
		ActivateOutput( &m_actInfo, EOP_Armor, mode==eNanoSuitMode_Armor );
		ActivateOutput( &m_actInfo, EOP_Stealth, mode==eNanoSuitMode_Stealth );

		//Force update of state ports as well
		CPlayer* pPlayer = GetPlayer(m_entityId);
		if (pPlayer != NULL && pPlayer->HasNanoSuit())
		{
			const SNanoSuitGameParameters& suitInfo = pPlayer->GetActorSuitGameParameters();
			ActivateOutput(&m_actInfo, EOP_Normal, suitInfo.IsStateNormal());
			ActivateOutput(&m_actInfo, EOP_Disabled, suitInfo.IsStateDisabled());
		}
	}	

	void UpdateOutputSuitState( ENanoSuitState state )
	{
		bool isDisabled = (state == eNanoSuitState_Disabled);
		bool isNormal = (state == eNanoSuitState_Normal);

		ActivateOutput(&m_actInfo, EOP_Normal, isNormal);
		ActivateOutput(&m_actInfo, EOP_Disabled, isDisabled);
	}
	

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	SActivationInfo m_actInfo;
	EntityId        m_entityId;
};


class CFlowNanoSuitGetNode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	CFlowNanoSuitGetNode( SActivationInfo * pActInfo )
	{
	}

	~CFlowNanoSuitGetNode()
	{
	}

	/*
	IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return this; // new CFlowNanoSuitNode(pActInfo);
	}
	*/

	enum EInputPorts
	{
		EIP_Trigger = 0,
	};

	enum EOutputPorts
	{
		EOP_Default = 0,
		EOP_Armor,
		EOP_Stealth,
		EOP_VisorOn,
		EOP_Normal,
		EOP_Disabled,
		EOP_Energy,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void  ("Trigger", _HELP("Trigger to get current NanoSuit values")),
			{0}
		};
		static const SOutputPortConfig outputs[] = {
			OutputPortConfig<bool> ("Default", _HELP("Triggered on Default Mode")),
			OutputPortConfig<bool> ("Armor", _HELP("Triggered on Armor Mode")),
			OutputPortConfig<bool> ("Stealth", _HELP("Triggered on Stealth Mode")),
			OutputPortConfig<bool> ("VisorOn", _HELP("Triggered on Visor Activated")),
			OutputPortConfig<bool> ("SuitNormal", _HELP("Outputs if nanosuit is in normal state")),
			OutputPortConfig<bool> ("SuitDisabled", _HELP("Outputs if nanosuit is disabled")),
			OutputPortConfig<float>("Energy", _HELP("Current Energy")),
			{0}
		};
		
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("NanoSuit2 Get Node");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
			case eFE_Activate:
			{
				if (!IsPortActive(pActInfo, EIP_Trigger))
					return;

				if (pActInfo->pEntity == 0)
					return;
				CPlayer* pPlayer = GetPlayer(pActInfo->pEntity->GetId());
				if (pPlayer == 0)
					return;
				
				const SNanoSuitGameParameters& suitInfo = pPlayer->GetActorSuitGameParameters();
				ActivateOutput( pActInfo, EOP_Default, suitInfo.GetMode() == eNanoSuitMode_Default );
				ActivateOutput( pActInfo, EOP_Armor, suitInfo.GetMode() == eNanoSuitMode_Armor );
				ActivateOutput( pActInfo, EOP_Stealth, suitInfo.GetMode() == eNanoSuitMode_Stealth );
				
				ActivateOutput( pActInfo, EOP_VisorOn, suitInfo.IsSuitFlagSet(eNanoSuitFlag_VisorOn) );
				
				ActivateOutput( pActInfo, EOP_Normal, suitInfo.IsStateNormal() );
				ActivateOutput( pActInfo, EOP_Disabled, suitInfo.IsStateDisabled() );
				
				ActivateOutput( pActInfo, EOP_Energy, suitInfo.GetEnergy().Get() );
				
				break;
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

class CFlowNanoSuitDisable : public CFlowBaseNode<eNCT_Singleton>
{
public:
	CFlowNanoSuitDisable( SActivationInfo * pActInfo )
	{
	}

	~CFlowNanoSuitDisable()
	{
	}

	enum EInputPorts
	{
		EIP_EnableTrigger = 0,
		EIP_DisableTrigger,
		EIP_Time,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void ("EnableSuit", _HELP("Trigger to enable the suit")),
			InputPortConfig_Void  ("DisableSuit", _HELP("Trigger to disable the suit")),
			InputPortConfig<float> ("DisabledTime", 0.0f, _HELP("Time that the suit will be disabled. (Set to 0 to use default value / Set to negative value to disable permanently the suit")),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("NanoSuit2 Enable/Disable");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		//case eFE_Initialize:
			//{
				//ActivateOutput(pActInfo, EIP_Time, 0.0f);
			//}
			//break;

		case eFE_Activate:
			{
				if (IsPortActive(pActInfo, EIP_DisableTrigger))
				{
					if (pActInfo->pEntity == 0)
						return;
					CPlayer* pPlayer = GetPlayer(pActInfo->pEntity->GetId());
					if (pPlayer == 0)
						return;

					SNanoSuitEvent suitEvent;
					suitEvent.event = eNanoSuitEvent_DISABLE_SUIT;
					suitEvent.fParam = GetPortFloat(pActInfo, EIP_Time);
					suitEvent.sParam = "Suit_Disabled";
					pPlayer->SendActorSuitEvent(suitEvent);
				}
				else if (IsPortActive(pActInfo, EIP_EnableTrigger))
				{
					if (pActInfo->pEntity == 0)
						return;
					CPlayer* pPlayer = GetPlayer(pActInfo->pEntity->GetId());
					if (pPlayer == 0)
						return;

					SNanoSuitEvent suitEvent;
					suitEvent.event = eNanoSuitEvent_REBOOT_SUIT;
					pPlayer->SendActorSuitEvent(suitEvent);
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNanoSuitSuperCharge : public CFlowBaseNode<eNCT_Singleton>
{
public:
	CFlowNanoSuitSuperCharge( SActivationInfo * pActInfo )
	{

	}

	virtual ~CFlowNanoSuitSuperCharge()
	{
	}

	enum EInputPorts
	{
		EIP_EnableTrigger = 0,
		EIP_DisableTrigger,
		EIP_TimeOut,
		EIP_AutoDisableUpdate,
	};

	enum EOutputPorts
	{
		eOP_Enabled = 0,
		eOP_Disabled,
		eOP_TimeLeft,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void ("Enable", _HELP("Trigger to enable suit supercharge")),
			InputPortConfig_Void  ("Disable", _HELP("Trigger to disable suit supercharge")),
			InputPortConfig<float>("Timeout", 0.0f, _HELP("Time supercharge will be activated (set to 0 for persistant effects)")),
			InputPortConfig<bool>("RequiresAutoDisableUpdate", false, _HELP("Check this option if you to get TimeLeft/Disabled output to be updated every frame")),
			{0}
		};

		static const SOutputPortConfig outputs[] = {
			OutputPortConfig_Void("Enabled", _HELP("Ouput triggers when supercharge is enabled")),
			OutputPortConfig_Void("Disabled", _HELP("Ouput triggers when supercharge is disabled")),
			OutputPortConfig<float>("TimeLeft", _HELP("Time left for supercharge to auto deactivate")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("NanoSuit2 Enable/Disable");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				const EntityId nodeEntityId = pActInfo->pEntity ? pActInfo->pEntity->GetId() : 0;
				CPlayer* pPlayer = GetPlayer(nodeEntityId);
				if (pPlayer == NULL)
					return;

				SNanoSuitEvent suitEvent;
				suitEvent.event = eNanoSuitEvent_SUPERCHARGE;

				if (IsPortActive(pActInfo, EIP_DisableTrigger))
				{
					suitEvent.bParam = false;
					pPlayer->SendActorSuitEvent(suitEvent);

					ActivateOutput( pActInfo, eOP_Disabled, true);
				}
				else if (IsPortActive(pActInfo, EIP_EnableTrigger))
				{
					suitEvent.bParam = true;
					suitEvent.fParam = GetPortFloat(pActInfo, EIP_TimeOut);
					pPlayer->SendActorSuitEvent(suitEvent);

					ActivateOutput(pActInfo, eOP_Enabled, true);

					if (GetPortBool(pActInfo, EIP_AutoDisableUpdate))
					{
						pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, true );
					}
				}
			}
			break;

		case eFE_Update:
			{
				bool continueUpdating = true;
				float surperchargeTime = 0.0f;
				const EntityId nodeEntityId = pActInfo->pEntity ? pActInfo->pEntity->GetId() : 0;
				CPlayer* pPlayer = GetPlayer(nodeEntityId);
				if (pPlayer != NULL)
				{
					continueUpdating = pPlayer->IsPerkActive(ePerk_TeamSuitBoost);
					surperchargeTime = pPlayer->GetPerkData<float>(EPD_SuperChargeTime);
				}
				else
				{
					//Disable auto-update, something is wrong anyways
					continueUpdating = false;
				}

				ActivateOutput( pActInfo, eOP_TimeLeft, surperchargeTime );

				if (continueUpdating == false)
				{
					ActivateOutput( pActInfo, eOP_Disabled, true );
					pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, false );
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNanoSuitFilterMode : public CFlowBaseNode<eNCT_Singleton>
{
public:
	CFlowNanoSuitFilterMode( SActivationInfo * pActInfo )
	{
	}

	~CFlowNanoSuitFilterMode()
	{
	}

	enum EInputPorts
	{
		eIP_NanosuitMode = 0,
		eIP_Allow,
		eIP_Forbid
	};


	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		// the ports need to be in the same order than ENanoSuitMode  (NanosuitDefs.h)
		static const SInputPortConfig inputs[] = {
			InputPortConfig<int>  ("NanosuitMode", 0, _HELP("Nanosuit mode"), 0, _UICONFIG("enum_int:Default=0,Armor=1,Stealth=2")),
			InputPortConfig_Void  ("Allow", _HELP("Allow the especified nanosuit mode")),
			InputPortConfig_Void  ("Forbid", _HELP("Forbid the especified nanosuit mode")),
			{0}
		};
		static const SOutputPortConfig outputs[] = {
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("Allow/forbid the use of an especific nanosuit mode.");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				if (!pActInfo->pEntity)
					return;
				CPlayer* pPlayer = GetPlayer(pActInfo->pEntity->GetId());
				if (!pPlayer)
					return;
				CNanoSuit* pSuit = pPlayer->GetNanoSuit();
				if(!pSuit)
					return;

				if (IsPortActive(pActInfo, eIP_Allow))
					pSuit->AllowMode( ENanoSuitMode(GetPortInt( pActInfo, eIP_NanosuitMode )), true );

				if (IsPortActive(pActInfo, eIP_Forbid))
					pSuit->AllowMode( ENanoSuitMode(GetPortInt( pActInfo, eIP_NanosuitMode )), false );
			}
			break;
		}
	}


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
class CFlowNanoSuitFilterVisionModes : public CFlowBaseNode<eNCT_Singleton>
{
	enum EInputPorts
	{
		eIP_NanosuitVisionMode = 0,
		eIP_Allow,
		eIP_Forbid
	};

	enum EVisionModes
	{
		eVM_Visor = 0,
		eVM_NanoVision = 1,
	};

public:

	CFlowNanoSuitFilterVisionModes( SActivationInfo * pActInfo )
	{
	}

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig<int>  ("VisionMode", 0, _HELP("Nanosuit mode"), 0, _UICONFIG("enum_int:Visor=0,NanoVision=1")),
			InputPortConfig_Void  ("Allow", _HELP("Allow the especified vision mode")),
			InputPortConfig_Void  ("Forbid", _HELP("Forbid the especified vision mode")),
			{0}
		};
		static const SOutputPortConfig outputs[] = {
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("Allow/forbid the use of an especific vision mode.");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				const EntityId entityId = pActInfo->pEntity ? pActInfo->pEntity->GetId() : 0;
				CPlayer* pPlayer = GetPlayer(entityId);
				CNanoSuit* pSuit = pPlayer ? pPlayer->GetNanoSuit() : NULL;
				if(pSuit)
				{
					bool allow = true;
					bool somethingChanged = false;

					const EVisionModes visionMode = EVisionModes( GetPortInt(pActInfo, eIP_NanosuitVisionMode) );

					if (IsPortActive(pActInfo, eIP_Allow))
					{
						allow = true;
						somethingChanged = true;
					}
					else if (IsPortActive(pActInfo, eIP_Forbid))
					{
						allow = false;
						somethingChanged = true;
					}

					if (somethingChanged)
					{
						switch(visionMode)
						{
						case eVM_Visor:
							pSuit->AllowVisor(allow);
							break;

						case eVM_NanoVision:
							pSuit->AllowNanoVision(allow);
							break;
						}
					}
				}
			}
			break;
		}
	}


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CFlowNanoSuitPerk : public CFlowBaseNode<eNCT_Singleton>
{
	enum EInputPorts
	{
		eIP_Enable = 0,
		eIP_Disable,
		eIP_Perk,
		eIP_PerkType
	};

public:
	CFlowNanoSuitPerk( SActivationInfo * pActInfo )
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "Enable", _HELP("Connect event here to enable perk" )),
			InputPortConfig_Void( "Disable", _HELP("Connect event here to disable perk" )),
			InputPortConfig<string>( "Perk", _HELP("Perk to enable/disable" ), _HELP("Perk"), _UICONFIG("enum_global_ref:perk%s:PerkType")),
			InputPortConfig<string>( "PerkType", "", _HELP("Select from which perks to choose"), 0, _UICONFIG("enum_string:All=,AnyMode=_anyMode,Tactical=_tacticalMode,Power=_powerMode,Armor=_armorMode,Stealth=_stealthMode")),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			{0}
		};

		config.sDescription = _HELP("Enable/Disable perks for player");
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			bool isEnablePort = IsPortActive(pActInfo, eIP_Enable);
			bool isDisablePort = IsPortActive(pActInfo, eIP_Disable);

			if (isDisablePort || isEnablePort)
			{
				EntityId playerId = pActInfo->pEntity ? pActInfo->pEntity->GetId() : 0;

				CPlayer* pPlayer = GetPlayer(playerId);

				CPerkManager* pPerkInstance = CPerkManager::GetInstance();
				CRY_ASSERT(pPerkInstance);
				if (pPerkInstance != NULL && pPlayer != NULL)
				{
					EPerks perkId = pPerkInstance->FindPerkNumberByName(GetPortString(pActInfo, eIP_Perk).c_str());
					if (perkId != ePerk_Null)
					{
						pPlayer->SetPerkActive(perkId, isEnablePort ? true : false);
					}
				}
			}	
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CFlowNanoSuitModulesSP : public CFlowBaseNode<eNCT_Singleton>
{
	enum EInputPorts
	{
		eIP_Enable = 0,
		eIP_Disable,
		eIP_Module,
	};

public:
	CFlowNanoSuitModulesSP( SActivationInfo * pActInfo )
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "Enable", _HELP("Enables module" )),
			InputPortConfig_Void( "Disable", _HELP("Disables module" )),
			InputPortConfig<string>( "Module", _HELP("Module to enable/disable" ), _HELP("Module"), _UICONFIG("enum_global:perkModulesSP")),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			{0}
		};

		config.sDescription = _HELP("Enable/Disable perk SP modules for player");
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_DEBUG);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			const bool isEnablePort = IsPortActive(pActInfo, eIP_Enable);
			const bool isDisablePort = IsPortActive(pActInfo, eIP_Disable);

			if (isDisablePort || isEnablePort)
			{
				CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
				if (pPerkDistribution)
				{
					const char* moduleName = GetPortString(pActInfo, eIP_Module).c_str();
					const uint32 moduleId = pPerkDistribution->GetModuleIdByName( moduleName );
					
					//If not purchased yet, make sure it is
					if (pPerkDistribution->IsModuleAvailable(moduleId) == false)
					{
						if (g_pGame->GetPersistantStats())
						{
							g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_NanosuitUpgradePoints, 1);
						}

						pPerkDistribution->UpdateUnlocks();
						pPerkDistribution->BuyModule( moduleName );
					}

					//Enable/Disable as required
					const bool currentlyEnabled = pPerkDistribution->IsModuleEnabled(moduleId);
					const bool toggle = ((currentlyEnabled == false) && (isEnablePort == true)) || ((currentlyEnabled == true) && (isDisablePort == true));
					if (toggle)
					{
						pPerkDistribution->ToggleModule( moduleName );
					}
				}
			}	
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CFlowResetPerkProgress : public CFlowBaseNode<eNCT_Singleton>
{
	enum 
	{
		INP_RESET = 0,
		INP_UPGRADEPOINTS,
		INP_DELETELOADOUTS
	};


public:
	CFlowResetPerkProgress( SActivationInfo * pActInfo )
	{
	}

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void   ("Reset", _HELP("Triggers the reset")),
			InputPortConfig<int>( "GiveNanosuitUpgradePoints", 0, _HELP("Give nanosuit upgrade points to the player after reset") ),
			InputPortConfig<bool>( "DeleteLoadouts", true, _HELP("Delete perk menu loadouts") ),
			{0}
		};
		static const SOutputPortConfig outputs[] = {
			{0}
		};
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("Resets perk progress, used for showfloor demos");
		config.SetCategory(EFLN_DEBUG);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				if(IsPortActive(pActInfo, INP_RESET))
				{
					const int upgradePoints = GetPortInt(pActInfo, INP_UPGRADEPOINTS);
					const bool deleteLadouts = GetPortBool(pActInfo, INP_DELETELOADOUTS);
					if(CSPPerkDistribution* pSPPerkDistribution = CSPPerkDistribution::GetInstance())
					{
						pSPPerkDistribution->LockAll();

						g_pGame->GetPersistantStats()->SetClientStat(EIPS_NanosuitUpgradePoints, upgradePoints);
						pSPPerkDistribution->UpdateUnlocks();
					}

					CProfileOptions* pOptions = g_pGame->GetProfileOptions();
					if(pOptions && deleteLadouts)
					{
						pOptions->SetOptionValue("PerkLoadouts", ",,,;,,,;,,,;");
					}
				}
			}
			break;
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CFlowNanoSuitModulesDisable : public CFlowBaseNode<eNCT_Singleton>
{
	enum EInputPorts
	{
		eIP_DisableAll = 0,
	};

public:
	CFlowNanoSuitModulesDisable( SActivationInfo * pActInfo )
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "DisableAll", _HELP("Disable all modules" )),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			{0}
		};

		config.sDescription = _HELP("Disable all modules. Meant to be used by specific levels like Tutorial");
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			if (IsPortActive(pActInfo, eIP_DisableAll))
			{
				CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
				if (pPerkDistribution)
				{
					const uint32 moduleCount = pPerkDistribution->GetNumModules();
					
					for(uint32 i = 0; i < moduleCount; ++i)
					{
						//Disable as required
						if (pPerkDistribution->IsModuleEnabled(i))
						{
							pPerkDistribution->ToggleModule( i );
						}
					}
				}
			}	
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

#define MODE_TRANSITION_TIME 0.7f

class CFlowNanoSuitMaterialControl : public CFlowBaseNode<eNCT_Instanced>
{
	enum EMaterialModes
	{
		eMM_Default = 0,
		eMM_Armor,
		eMM_Stealth,
		eMM_Power,
		eMM_MaxModes
	};

public:
	CFlowNanoSuitMaterialControl( SActivationInfo * pActInfo )
		: m_currentMode(eMM_Default)
		, m_transitionTime(MODE_TRANSITION_TIME)
	{
		m_layerEffect[eMM_Default].Set(0.0f, 0.0f, 0.0f);
		m_layerEffect[eMM_Armor].Set(0.0f, 1.0f, 0.0f);
		m_layerEffect[eMM_Stealth].Set(0.0f, 0.0f, 0.0f);
		m_layerEffect[eMM_Power].Set(1.0f, 0.0f, 0.0f);
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "Default", _HELP("Enable default material mode" )),
			InputPortConfig_Void( "Armor", _HELP("Enables armor material mode" )),
			InputPortConfig_Void( "Stealth", _HELP("Enables stealth material mode" )),
			InputPortConfig_Void( "Power", _HELP("Enables power material mode")),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			{0}
		};

		config.sDescription = _HELP("Nanosuit material mode control");
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			bool requiresUpdate = false;
			if (IsPortActive(pActInfo, eMM_Default))
			{
				requiresUpdate = StartModeTransition(pActInfo->pEntity, eMM_Default);
			}
			else if (IsPortActive(pActInfo, eMM_Armor))
			{
				requiresUpdate = StartModeTransition(pActInfo->pEntity, eMM_Armor);
			}
			else if (IsPortActive(pActInfo, eMM_Stealth))
			{
				requiresUpdate = StartModeTransition(pActInfo->pEntity, eMM_Stealth);
			}
			else if (IsPortActive(pActInfo, eMM_Power))
			{
				requiresUpdate = StartModeTransition(pActInfo->pEntity, eMM_Power);
			}

			pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, requiresUpdate);
		}
		else if (event == eFE_Update)
		{
			if (!UpdateModeTransition(pActInfo->pEntity, gEnv->pTimer->GetFrameTime()))
			{
				pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, false);
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	virtual IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNanoSuitMaterialControl(pActInfo);
	}


private:

	bool StartModeTransition(IEntity* pEntity, const EMaterialModes mode)
	{
		bool needsUpdate = false;

		if (mode != m_currentMode)
		{
			needsUpdate = true;

			if(mode == eMM_Stealth)
			{
				EntityEffects::Cloak::CloakEntity( pEntity, true, true, 1.0f, false, 0, false);
			}
			else if (m_currentMode == eMM_Stealth)
			{
				EntityEffects::Cloak::CloakEntity( pEntity, false, true, 1.0f, false, 0, false);
			}

			m_transitionTime = 0.0f;
			m_currentMode = mode;
		}

		return needsUpdate;
	}

	bool UpdateModeTransition(IEntity* pEntity, const float frameTime)
	{
		if (m_transitionTime < MODE_TRANSITION_TIME)
		{
			const float transitionMult = cos_tpl((m_transitionTime/MODE_TRANSITION_TIME) * ((float)g_PI * 0.5f));

			SetLayerEffectParameters(pEntity, m_layerEffect[m_currentMode], transitionMult);

			m_transitionTime += frameTime;

			return true;
		}
		else
		{
			m_transitionTime = MODE_TRANSITION_TIME;

			SetLayerEffectParameters(pEntity, m_layerEffect[m_currentMode], 0.0f);

			return false;
		}
	}

	void SetLayerEffectParameters(IEntity* pEntity, const Vec3& layerConfig, float transitionWeight)
	{
		if (pEntity)
		{
			IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
			if (pRenderProxy)
			{
				const Vec4  layerParams( layerConfig, transitionWeight);
				pRenderProxy->SetEffectLayerParams(layerParams);
			}
		}
	}

	Vec3				m_layerEffect[eMM_MaxModes];
	float				m_transitionTime;
	EMaterialModes		m_currentMode;
};


//////////////////////////////////////////////////////////////////////////
class CFlowNode_NanoSuitNanoVision : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Check = 0,
		EIP_Enable,
		EIP_Disable,
		EIP_SuitVoiceEnabled
	};

	enum OUTPUTS
	{
		EOP_Enabled = 0,
		EOP_Disabled,
	};

public:
	CFlowNode_NanoSuitNanoVision( SActivationInfo * pActInfo )
	{
	}

	~CFlowNode_NanoSuitNanoVision()
	{
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "Check",  _HELP("When activated, triggers enabled/disabled output depending on the current nanovision state"  )),
			InputPortConfig_Void( "Enable", _HELP("Activate NanoVision" )),
			InputPortConfig_Void( "Disable", _HELP("Deactivate NanoVision" )),
			InputPortConfig<bool>( "SuitVoiceEnabled", true, _HELP("Play suit voice when enabling a nano vision")),
			{0}
		};
		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig_Void ( "Enabled",  _HELP("Triggered when NanoVision is activated, or when 'Check' input is trigered and nanovision was ON" )),
			OutputPortConfig_Void ( "Disabled",  _HELP("Triggered when NanoVision is deactivated, or when 'Check' input is trigered and nanovision was OFF" )),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("HUD NanoVision");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Activate:
			{
				IActor* pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
				if (pActor != NULL && CPlayer::GetActorClassType() == pActor->GetActorClass())
				{
					CPlayer *pPlayer = static_cast<CPlayer*>(pActor);
					CNanoSuit* pNanoSuit = pPlayer->GetNanoSuit();
					if (pNanoSuit != NULL)
					{
						if (IsPortActive(pActInfo, EIP_Check))
						{
							if (pNanoSuit->GetCurrentVisionMode()==CSuitVisorLayer::eVisionMode_NanoVision)
								ActivateOutput(pActInfo, EOP_Enabled, true);
							else
								ActivateOutput(pActInfo, EOP_Disabled, true);
						}
						else
							if (IsPortActive(pActInfo, EIP_Enable))
							{
								pNanoSuit->ActivateVisionMode( CSuitVisorLayer::eVisionMode_NanoVision, GetPortBool( pActInfo, EIP_SuitVoiceEnabled ) );
								ActivateOutput(pActInfo, EOP_Enabled, true);
							}
							else
								if (IsPortActive(pActInfo, EIP_Disable))
								{
									pNanoSuit->DisableVisionMode();
									ActivateOutput(pActInfo, EOP_Disabled, true);
								}
					}
				}
				break;
			}
		}
	}
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CFlowNode_NanoSuitCloakParams : public CFlowBaseNode<eNCT_Instanced>
{
	enum EInputPorts
	{
		eIP_CloakHighlightStrength = 0
	};

public:
	CFlowNode_NanoSuitCloakParams( SActivationInfo * pActInfo )
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig<float>( "HighlightStrength", 0.0f, _HELP("Cloak highlight strength" )),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			{0}
		};

		config.sDescription = _HELP("Cloak params");
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			IEntity* pEntity = pActInfo->pEntity;
			if(pEntity)
			{
				IGame* pGame = gEnv->pGame;
				if(pGame)
				{
					IGameFramework* pGameFramework = pGame->GetIGameFramework();
					if(pGameFramework)
					{
						IActorSystem* pActorSystem = pGameFramework->GetIActorSystem();
						if(pActorSystem)
						{
							IActor* pActor = pActorSystem->GetActor(pEntity->GetId());
							if(pActor)
							{
								const bool bIsPlayer = pActor->IsPlayer();
								if(bIsPlayer)
								{
									CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
									CNanoSuit* pNanoSuit = pPlayer->GetNanoSuit();
									if(pNanoSuit)
									{
										const float highlightStrength = GetPortFloat(pActInfo, eIP_CloakHighlightStrength);
										pNanoSuit->SetCloakHighlightStrength(highlightStrength,CNanoSuit::eCHO_FlowGraph);
									}
								}
							}
						}
					}
				}
			}
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	IFlowNodePtr Clone( SActivationInfo * pActInfo )
	{
		return new CFlowNode_NanoSuitCloakParams(pActInfo);
	}
};

//////////////////////////////////////////////////////////////////////////

REGISTER_FLOW_NODE("NanoSuit:NanoSuit", CFlowNanoSuitNode);
REGISTER_FLOW_NODE("NanoSuit:Disable", CFlowNanoSuitDisable);
REGISTER_FLOW_NODE("NanoSuit:SuperCharge", CFlowNanoSuitSuperCharge);
REGISTER_FLOW_NODE("NanoSuit:NanoSuitGet", CFlowNanoSuitGetNode);
REGISTER_FLOW_NODE("NanoSuit:FilterMode", CFlowNanoSuitFilterMode);
REGISTER_FLOW_NODE("NanoSuit:FilterVisionMode", CFlowNanoSuitFilterVisionModes);
REGISTER_FLOW_NODE("NanoSuit:Perks", CFlowNanoSuitPerk);
REGISTER_FLOW_NODE("Debug:PerkModulesSP", CFlowNanoSuitModulesSP );
REGISTER_FLOW_NODE("NanoSuit:PerkModulesDisableSP", CFlowNanoSuitModulesDisable );
REGISTER_FLOW_NODE("NanoSuit:ResetPerks", CFlowResetPerkProgress );
REGISTER_FLOW_NODE("NanoSuit:MaterialControl", CFlowNanoSuitMaterialControl);
REGISTER_FLOW_NODE("NanoSuit:NanoVision", CFlowNode_NanoSuitNanoVision);
REGISTER_FLOW_NODE("NanoSuit:CloakParams", CFlowNode_NanoSuitCloakParams);

#undef GetPlayer

