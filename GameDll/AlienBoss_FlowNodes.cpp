#include "StdAfx.h"
#include "Nodes/G2FlowBaseNode.h"

#include "AlienBoss_Defs.h"
#include "AlienBoss.h"
#include "AlienBoss_DrillHead.h"

#include "Player.h"
#include "PlayerStateEvents.h"

#include <GameObjects/GameObject.h>

#include "AI/GameAIEnv.h"
#include "AI/MastermindModule/Module/MastermindModule.h"


namespace FlowNodeHelpers
{
	CAlienBoss* GetAlienBossFromEntity( IEntity* pEntity )
	{
		if (pEntity != NULL)
		{
			IGameObject* pGameObject = static_cast<CGameObject*>(pEntity->GetProxy(ENTITY_PROXY_USER));
			if (pGameObject != NULL)
			{
				return static_cast<CAlienBoss*>(pGameObject->QueryExtension( "AlienBoss" ));
			}
		}
		
		return NULL;
	}

	CPlayer* GetMasterMindFromEntity( IEntity* pEntity )
	{
		static IEntityClass* s_pMasterMindClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( "Mastermind" );
		if ((pEntity != NULL) && (pEntity->GetClass() == s_pMasterMindClass))
		{
			IGameObject* pGameObject = static_cast<CGameObject*>(pEntity->GetProxy(ENTITY_PROXY_USER));
			if (pGameObject != NULL)
			{
				return static_cast<CPlayer*>(pGameObject->QueryExtension( "Mastermind" ));
			}
		}

		return NULL;
	}

	Mastermind::MastermindModuleInstance* GetMastermindModuleInstanceForEntity( IEntity* pEntity )
	{
		IF_UNLIKELY(pEntity == NULL)
		{
			return NULL;
		}
		IF_UNLIKELY(gGameAIEnv.mastermindModule == NULL)
		{
			return NULL;
		}

		return gGameAIEnv.mastermindModule->GetRunningInstance( pEntity->GetId() );
	}

	CPlayer* GetLocalClient()
	{
		IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
		if ((pClientActor != NULL) && (pClientActor->GetActorClass() == CPlayer::GetActorClassType()))
		{
			return static_cast<CPlayer*>(pClientActor);
		}

		return NULL;
	}
}

class CFlowNode_AlienBossDrillHeadControl : public CFlowBaseNode<eNCT_Instanced>
{

public:
	CFlowNode_AlienBossDrillHeadControl( SActivationInfo * pActInfo )
		: m_pAlienBoss(NULL)
	{
	}

	virtual ~CFlowNode_AlienBossDrillHeadControl()
	{
	}

	virtual IFlowNodePtr Clone( SActivationInfo *pActInfo ) { return new CFlowNode_AlienBossDrillHeadControl(pActInfo); }

	enum EInputPorts
	{
		eIP_DrillHeadID = 0,
		eIP_Firemode,
		eIP_Fire,
		eIP_FiringTime,
		eIP_FiringShots,
		eIP_Accuracy,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig<int>( "DrillHead", 0, _HELP("Controlled Drill Head"), _HELP("DrillHead"), 
			_UICONFIG("enum_string:LeftDrillHead=0,RightDrillHead=1,UpperDrillHead=2") ),
			InputPortConfig<int>( "Firemode", 0, _HELP("Selected fire mode"), _HELP("Firemode"), 
			_UICONFIG("enum_string:MachineGun=0,LightningBolt=1,Plasma=2") ),
			InputPortConfig_Void ("Fire", _HELP("Start firing the weapon")),
			InputPortConfig<float> ("FiringTime", 3.0f, _HELP("Fire time for rapid fire mode")),
			InputPortConfig<int> ("FireShots", 1, _HELP("Number of shots to fire for charge fire mode")),
			InputPortConfig<float> ("Accuracy", 1.0f, _HELP("Weapon accuracy, ranges from 0 to 1")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Controls alien boss drill head");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_SetEntityId:
			{
				m_pAlienBoss = FlowNodeHelpers::GetAlienBossFromEntity( pActInfo->pEntity );
			}
			break;

		case eFE_Activate:
			{
				if (m_pAlienBoss != NULL)
				{
					if (IsPortActive( pActInfo, eIP_Fire ))
					{
						Fire( pActInfo );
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

private:

	void Fire( SActivationInfo* pActInfo )
	{
		const EAlienBossDrillHead drillHeadID = static_cast<EAlienBossDrillHead>(GetPortInt( pActInfo, eIP_DrillHeadID ));
		if( (drillHeadID >= 0) && (drillHeadID < eDrillHead_Count) )
		{
			SAlienBossFireCommand fireCommand;
			fireCommand.m_fireMode = GetPortInt( pActInfo, eIP_Firemode );
			fireCommand.m_fireTime      = GetPortFloat( pActInfo, eIP_FiringTime );
			fireCommand.m_numberOfShots = GetPortInt( pActInfo, eIP_FiringShots );
			fireCommand.m_accuracy      = GetPortFloat( pActInfo, eIP_Accuracy );

			SAlienBossStateEventDrillHeadFire alienBossDrillHeadFireEvent( drillHeadID, &fireCommand );
			m_pAlienBoss->StateMachineHandleEventBehavior( alienBossDrillHeadFireEvent );
		}
	}

	CAlienBoss*	m_pAlienBoss;
};


class CFlowNode_AlienBossDrillHeadStatus : public CFlowBaseNode<eNCT_Instanced>
{

public:
	CFlowNode_AlienBossDrillHeadStatus( SActivationInfo * pActInfo )
		: m_pAlienBoss(NULL)
	{
	}

	virtual ~CFlowNode_AlienBossDrillHeadStatus()
	{
	}

	virtual IFlowNodePtr Clone( SActivationInfo *pActInfo ) { return new CFlowNode_AlienBossDrillHeadStatus(pActInfo); }

	enum EInputPorts
	{
		eIP_GetStatus = 0,
		eIP_DrillHeadID,
	};

	enum EOuputPorts
	{
		eOP_ReadyToFire = 0,
		eOP_Firing,
		eOP_CoolingDown,
		eOP_Damaged
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void ("GetStatus", _HELP("Request refresh the status outputs")),
			InputPortConfig<int>( "DrillHead", 0, _HELP("Drill Head"), _HELP("DrillHead"), 
			_UICONFIG("enum_string:LeftDrillHead=0,RightDrillHead=1,UpperDrillHead=2") ),
			{0}
		};

		static const SOutputPortConfig outputs[] = {
			OutputPortConfig_Void ("ReadyToFire", _HELP("Activates if weapon is idling and ready to fire")),
			OutputPortConfig_Void ("Firing", _HELP("Activates if weapon is firing")),
			OutputPortConfig_Void ("CoolingDown", _HELP("Activates if weapon is cooling down")),
			OutputPortConfig_Void ("Damaged", _HELP("Activates if weapon is damaged")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("Check drill head status");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_SetEntityId:
			{
				m_pAlienBoss = FlowNodeHelpers::GetAlienBossFromEntity( pActInfo->pEntity );
			}
			break;

		case eFE_Activate:
			{
				if (m_pAlienBoss != NULL)
				{
					if (IsPortActive( pActInfo, eIP_GetStatus ))
					{
						const EAlienBossDrillHead drillHeadID = static_cast<EAlienBossDrillHead>(GetPortInt( pActInfo, eIP_DrillHeadID ));
						if( (drillHeadID >= 0) && (drillHeadID < eDrillHead_Count) )
						{
							const EAlienBossDrillHeadMannequinState state = m_pAlienBoss->GetDrillHead( drillHeadID ).GetMannequinState();
							const bool drillHeadDamaged = m_pAlienBoss->GetDrillHead( drillHeadID ).IsDamaged();
							const bool drillHeadCoolingDown = m_pAlienBoss->GetDrillHead( drillHeadID ).IsCoolingDown();
							const bool inCombat = m_pAlienBoss->IsFlagSet( CAlienBoss::eFlag_InCombat );

							if (state == eDrillHeadState_Fire)
							{
								ActivateOutput( pActInfo, eOP_Firing, true );
							}
							else if (inCombat)
							{
								ActivateOutput( pActInfo, eOP_ReadyToFire, true );
							}
							
							if (drillHeadDamaged)
							{
								ActivateOutput( pActInfo, eOP_Damaged, true );
							}
							else if (drillHeadCoolingDown)
							{
								ActivateOutput( pActInfo, eOP_CoolingDown, true );
							}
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

	CAlienBoss*	m_pAlienBoss;

};

class CFlowNode_AlienBossActions : public CFlowBaseNode<eNCT_Instanced>
{

public:
	CFlowNode_AlienBossActions( SActivationInfo * pActInfo )
		: m_pAlienBoss(NULL)
	{
	}

	virtual ~CFlowNode_AlienBossActions()
	{
	}

	virtual IFlowNodePtr Clone( SActivationInfo *pActInfo ) { return new CFlowNode_AlienBossActions(pActInfo); }

	enum EInputPorts
	{
		eIP_Enable = 0,
		eIP_Disable,
		eIP_StartCombat,
		eIP_Ping,
		eIP_Taunt,
		eIP_StompAttack,
		eIP_StompAttackOuterRing,
		eIP_SweepAttack,
		eIP_ReturnToCombat,
		eIP_CoolDownStart,
		eIP_CoolDownStop,
		eIP_DebugQuickStart,
		eIP_EnablePlayerHandsDischargeEnergyLink,    // Energy-beam effect between player's hands and SystemX during MindGame battle when the player discharges energy.
		eIP_DisablePlayerHandsDischargeEnergyLink,
		eIP_EnablePlayerHandsSappingEnergyLink,      // Energy-beam effect between player's hands and SystemX during MindGame battle when the player saps energy from System-X.
		eIP_DisablePlayerHandsSappingEnergyLink,
		eIP_EnablePlayerTractorBeamLink,             // Tractor-beam effect between player and and SystemX during the MindGame battle.
		eIP_DisablePlayerTractorBeamLink
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void ("Enable", _HELP("Enable and go to pre-combat state, waiting for the player")),
			InputPortConfig_Void ("Disable", _HELP("Hide and disable")),
			InputPortConfig_Void ("StartCombat", _HELP("Go to combat state if waiting for the player")),
			InputPortConfig_Void ("Ping", _HELP("Do a ping")),
			InputPortConfig_Void ("Taunt", _HELP("Taunt player")),
			InputPortConfig_Void ("StompAttack", _HELP("Melee stomp attack")),
			InputPortConfig_Void ("StompAttackOuterRing", _HELP("Melee stomp attack for the outer ring area")),
			InputPortConfig_Void ("SweepAttack", _HELP("Melee sweep attack")),
			InputPortConfig_Void ("ReturnToCombat", _HELP("Go to combat state after being defeated during the button mash sequence")),
			InputPortConfig_Void ("CoolDownStart", _HELP("Start cooldown mechanic")),
			InputPortConfig_Void ("CoolDownStop", _HELP("Stop cooldown mechanic")),
			InputPortConfig<bool>("DebugQuickStart", false, _HELP("Skips intial intro sequence for faster debugging, only works on the editor")),			
			InputPortConfig_Void ("EnablePlayerHandEnergyLink", _HELP("MindGame fight: Enable energy beam from player's hand to System-X (discharge energy).")),
			InputPortConfig_Void ("DisablePlayerHandEnergyLink", _HELP("MindGame fight: Disable energy beam from player's hand to System-X (discharge energy).")),
			InputPortConfig_Void ("EnablePlayerHandsSappingEnergyLink", _HELP("MindGame fight: Enable energy beam from player's hand to System-X (sapping energy).")),
			InputPortConfig_Void ("DisablePlayerHandsSappingEnergyLink", _HELP("MindGame fight: Disable energy beam from player's hand to System-X (sapping energy).")),
			InputPortConfig_Void ("EnablePlayerTractorBeamLink", _HELP("MindGame fight: Enable tractor beam between player and System-X.")),
			InputPortConfig_Void ("DisablePlayerTractorBeamLink", _HELP("MindGame fight: Disable tractor beam between player and System-X.")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Controls high level alien boss actions");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_SetEntityId:
			{
				m_pAlienBoss = FlowNodeHelpers::GetAlienBossFromEntity( pActInfo->pEntity );
			}
			break;

		case eFE_Activate:
			{
				if (m_pAlienBoss != NULL)
				{
					if (IsPortActive( pActInfo, eIP_Enable))
					{
						SStateEvent alienBossEvent( STATE_EVENT_ALIENBOSS_ENABLE );
						m_pAlienBoss->StateMachineHandleEventBehavior( alienBossEvent );
					}
					else if (IsPortActive( pActInfo, eIP_Disable))
					{
						SStateEvent alienBossEvent( STATE_EVENT_ALIENBOSS_DISABLE );
						m_pAlienBoss->StateMachineHandleEventBehavior( alienBossEvent );
					}
					else if(IsPortActive( pActInfo, eIP_StartCombat ))
					{
						SAlienBossStateEventIntroSequence introSequenceEvent( GetPortBool( pActInfo, eIP_DebugQuickStart ) );
						m_pAlienBoss->StateMachineHandleEventBehavior( introSequenceEvent );
					}
					else if(IsPortActive( pActInfo, eIP_ReturnToCombat ))
					{
						SStateEvent alienBossEvent( STATE_EVENT_ALIENBOSS_RETURN_TO_COMBAT );
						m_pAlienBoss->StateMachineHandleEventBehavior( alienBossEvent );
					}

					if (IsPortActive( pActInfo, eIP_Ping ))
					{
						SStateEvent alienBossEvent( STATE_EVENT_ALIENBOSS_PING );
						m_pAlienBoss->StateMachineHandleEventBehavior( alienBossEvent );
					}
					else if(IsPortActive( pActInfo, eIP_Taunt))
					{
						SStateEvent alienBossEvent( STATE_EVENT_ALIENBOSS_TAUNT );
						m_pAlienBoss->StateMachineHandleEventBehavior( alienBossEvent );
					}
					else if(IsPortActive( pActInfo, eIP_StompAttack))
					{
						SAlienBossStateEventStomp stompEvent( false );
						m_pAlienBoss->StateMachineHandleEventBehavior( stompEvent );
					}
					else if(IsPortActive( pActInfo, eIP_StompAttackOuterRing ))
					{
						SAlienBossStateEventStomp stompEvent( true );
						m_pAlienBoss->StateMachineHandleEventBehavior( stompEvent );
					}
					else if(IsPortActive( pActInfo, eIP_SweepAttack ))
					{
						SStateEvent alienBossEvent( STATE_EVENT_ALIENBOSS_SWEEP );
						m_pAlienBoss->StateMachineHandleEventBehavior( alienBossEvent );
					}

					if(IsPortActive( pActInfo, eIP_CoolDownStart ))
					{
						SAlienBossStateEventCoolDown coolDownEvent(true);
						m_pAlienBoss->StateMachineHandleEventBehavior( coolDownEvent );
					}
					else if(IsPortActive( pActInfo, eIP_CoolDownStop ))
					{
						SAlienBossStateEventCoolDown coolDownEvent(false);
						m_pAlienBoss->StateMachineHandleEventBehavior( coolDownEvent );
					}

					if(IsPortActive( pActInfo, eIP_EnablePlayerHandsDischargeEnergyLink ))
					{
						m_pAlienBoss->EnablePlayerHandsDischargeEnergyLinkEffect(true);
					}
					else if(IsPortActive( pActInfo, eIP_DisablePlayerHandsDischargeEnergyLink ))
					{
						m_pAlienBoss->EnablePlayerHandsDischargeEnergyLinkEffect(false);
					}
					if(IsPortActive( pActInfo, eIP_EnablePlayerHandsSappingEnergyLink ))
					{
						m_pAlienBoss->EnablePlayerHandsSappingEnergyLinkEffect(true);
					}
					else if(IsPortActive( pActInfo, eIP_DisablePlayerHandsSappingEnergyLink ))
					{
						m_pAlienBoss->EnablePlayerHandsSappingEnergyLinkEffect(false);
					}
					if(IsPortActive( pActInfo, eIP_EnablePlayerTractorBeamLink ))
					{
						m_pAlienBoss->EnablePlayerTractorBeamLinkEffect(true);
					}
					else if(IsPortActive( pActInfo, eIP_DisablePlayerTractorBeamLink ))
					{
						m_pAlienBoss->EnablePlayerTractorBeamLinkEffect(false);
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

private:
	CAlienBoss*	m_pAlienBoss;

};

//////////////////////////////////////////////////////////////////////////

class CFlowNode_AlienBossLights : public CFlowBaseNode<eNCT_Instanced>
{

public:
	CFlowNode_AlienBossLights( SActivationInfo * pActInfo )
		: m_pAlienBoss(NULL)
	{
	}

	virtual ~CFlowNode_AlienBossLights()
	{
	}

	virtual IFlowNodePtr Clone( SActivationInfo *pActInfo ) { return new CFlowNode_AlienBossLights(pActInfo); }

	enum EInputPorts
	{
		eIP_Enable = 0,
		eIP_Disable,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void ("Enable", _HELP("Enable eye lights")),
			InputPortConfig_Void ("Disable", _HELP("Disable eye lights")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = 0;
		config.sDescription = _HELP("Controls alien boss eye lights status");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_SetEntityId:
			{
				m_pAlienBoss = FlowNodeHelpers::GetAlienBossFromEntity( pActInfo->pEntity );
			}
			break;

		case eFE_Activate:
			{
				if(m_pAlienBoss != NULL)
				{
					if(IsPortActive( pActInfo, eIP_Enable ))
					{
						m_pAlienBoss->GetMaterialControl().EnableSecondaryLights( m_pAlienBoss->GetCharacterInstance(), true );
					}
					else if(IsPortActive( pActInfo, eIP_Disable ))
					{
						m_pAlienBoss->GetMaterialControl().EnableSecondaryLights( m_pAlienBoss->GetCharacterInstance(), false );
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

private:

	CAlienBoss* m_pAlienBoss;
};

//////////////////////////////////////////////////////////////////////////

class CFlowNode_ButtonMashingSequence : public CFlowBaseNode<eNCT_Singleton>
{
	struct SButtonMashingStatus
	{
		SButtonMashingStatus()
			: progessStatus(0.0f)
			, waiting(false)
			, started(false)
			, active(false)
			, success(false)
		{

		}

		float progessStatus;
		bool  waiting;
		bool  active;
		bool  started;
		bool	success;
	};

public:

	CFlowNode_ButtonMashingSequence( SActivationInfo * pActInfo )
	{
	}

	virtual ~CFlowNode_ButtonMashingSequence()
	{
	}

	enum EInputPorts
	{
		eIP_Start = 0,
		eIP_TargetLocation,
		eIP_BeamTime,
		eIP_LookAtLocation,
		eIP_StrugglingDistance,
		eIP_StrugglingSpeed
	};

	enum EOutputPorts
	{
		eOP_BeamingDone,
		eOP_ProgressStatus,
		eOP_Succeeded,
		eOP_Failed,
	};

	virtual void GetConfiguration(SFlowNodeConfig& config)
	{
		static const SInputPortConfig inputs[] = {
			InputPortConfig_Void ("Start", _HELP("Start beaming sequence")),
			InputPortConfig<EntityId> ("TargetLocation", 0, _HELP("Player will be moved and orientated to the position of this entity after being elevated")),
			InputPortConfig<float> ("BeamingTime", 1.0f, _HELP("Player will be beam in this amount of time")),
			InputPortConfig<EntityId> ("LookAtLocation", 0, _HELP("Player will be orientated to the position of this entity after being elevated.")),
			InputPortConfig<float> ("StrugglingDistance", 6.0f, _HELP("The maximum distance that the player can push himself away from the target while struggling.")),
			InputPortConfig<float> ("StrugglingSpeed", 3.5f, _HELP("The speed with which the player will move while struggling to get away from the target.")),
			{0}
		};

		static const SOutputPortConfig outputs[] = {
			OutputPortConfig_Void  ("BeamingDone", _HELP("Activates when the player is beamed into position")),
			OutputPortConfig<float>("ProgressStatus", _HELP("Outputs status of the button mash sequence in range 0-1")), 
			OutputPortConfig_Void("Succeeded", _HELP("Activates if the player wins the button mash sequence")),
			OutputPortConfig_Void("Failed", _HELP("Activates if the player loses the button mash sequence")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = inputs;
		config.pOutputPorts = outputs;
		config.sDescription = _HELP("Controls player button mashing sequence. Only works with MasterMind and SystemX entity");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			if (IsPortActive( pActInfo, eIP_Start ))
			{
				StartSequence( pActInfo );
			}
		}
		else if(event == eFE_Update)
		{
			UpdateStatus( pActInfo );
		}
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	//////////////////////////////////////////////////////////////////////////
	/// Button mashing callbacks
	static void OnSequenceStart( const float& initialStatus )
	{
		s_buttonMashingStatus.active = true;
		s_buttonMashingStatus.started = true;

		s_buttonMashingStatus.success = false;
		s_buttonMashingStatus.waiting = false;
		
		s_buttonMashingStatus.progessStatus = initialStatus;
	}

	static void OnSequenceUpdate( const float& progressStatus )
	{
		s_buttonMashingStatus.progessStatus = progressStatus;
		s_buttonMashingStatus.started = false;
	}

	static void OnSequenceEnd( const bool& success )
	{
		s_buttonMashingStatus.active = false;
		s_buttonMashingStatus.started = false;
		s_buttonMashingStatus.waiting = false;
		s_buttonMashingStatus.success = success;
	}

private:

	void StartSequence( SActivationInfo* pActInfo )
	{
		CPlayer*    pLocalClient = FlowNodeHelpers::GetLocalClient();
		CAlienBoss* pAlienBoss   = FlowNodeHelpers::GetAlienBossFromEntity( pActInfo->pEntity );
		Mastermind::MastermindModuleInstance* pMastermindModuleInstance = FlowNodeHelpers::GetMastermindModuleInstanceForEntity( pActInfo->pEntity );		

		if((pLocalClient != NULL) && ((pAlienBoss != NULL) || (pMastermindModuleInstance != NULL)))
		{
			if ((s_buttonMashingStatus.waiting == false) && (s_buttonMashingStatus.active == false))
			{
				SStateEventButtonMashingSequence::Params params;
				params.lookAtTargetId = GetLookAtTargetEntityId(pActInfo, pAlienBoss);
				params.targetLocationId = GetPortEntityId( pActInfo, eIP_TargetLocation );
				params.beamingTime    = max(GetPortFloat( pActInfo, eIP_BeamTime ), 0.5f);
				params.strugglingMovementDistance = max(GetPortFloat( pActInfo, eIP_StrugglingDistance ), 0.0f);
				params.strugglingMovementSpeed = max(GetPortFloat( pActInfo, eIP_StrugglingSpeed ), 0.0f);

				SStateEventButtonMashingSequence::CallBacks callbacks;
				callbacks.onSequenceStart = functor(&CFlowNode_ButtonMashingSequence::OnSequenceStart);
				callbacks.onSequenceUpdate = functor(&CFlowNode_ButtonMashingSequence::OnSequenceUpdate);
				callbacks.onSequenceEnd = functor(&CFlowNode_ButtonMashingSequence::OnSequenceEnd);

				const SStateEventButtonMashingSequence::Type sequenceType = (pAlienBoss != NULL) ? SStateEventButtonMashingSequence::SystemX : SStateEventButtonMashingSequence::MasterMind;
				const SStateEventButtonMashingSequence buttonMashEventPlayer( sequenceType, params, callbacks );
				pLocalClient->StateMachineHandleEventMovement( buttonMashEventPlayer );

				if (pAlienBoss != NULL)
				{
					const SStateEvent buttonMashEventBoss( STATE_EVENT_ALIENBOSS_PLAYERFIGHT_PREPARE );
					pAlienBoss->StateMachineHandleEventBehavior( buttonMashEventBoss );
				}
				else if (pMastermindModuleInstance != NULL)
				{
					pMastermindModuleInstance->ButtonMashingPrepare();
				}
			
				pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, true );

				s_buttonMashingStatus.waiting = true;
			}
			else
			{
				GameWarning("ButtonMashSequence - Start aborted, it is already running. Status - %s", s_buttonMashingStatus.waiting ? "Waiting" : "Running");
				
				// Call OnSequenceEnd to clean up incorrect state
				if(s_buttonMashingStatus.waiting)
				{
					OnSequenceEnd( false );
				}
			}
		}
		else
		{
			GameWarning("ButtonMashSequence - Start aborted, is the correct entity (SystemX or Mastermind) assigned to the node?");
		}
	}

	void UpdateStatus( SActivationInfo* pActInfo )
	{
		if (s_buttonMashingStatus.waiting)
			return;

		CAlienBoss* pAlienBoss   = FlowNodeHelpers::GetAlienBossFromEntity( pActInfo->pEntity );
		Mastermind::MastermindModuleInstance* pMastermindModuleInstance = FlowNodeHelpers::GetMastermindModuleInstanceForEntity( pActInfo->pEntity );

		if(s_buttonMashingStatus.active)
		{
			if (s_buttonMashingStatus.started)
			{
				ActivateOutput( pActInfo, eOP_BeamingDone, true );

				if(pAlienBoss != NULL)
				{
					const SStateEvent fightStarts( STATE_EVENT_ALIENBOSS_PLAYERFIGHT_STARTS );
					pAlienBoss->StateMachineHandleEventBehavior( fightStarts );
				}
				else if(pMastermindModuleInstance != NULL)
				{
					pMastermindModuleInstance->ButtonMashingBegin();
				}
			}

			ActivateOutput( pActInfo, eOP_ProgressStatus, s_buttonMashingStatus.progessStatus );

			if(pAlienBoss != NULL)
			{
				const SAlienBossStateEventPlayerFightUpdate fightProgress( s_buttonMashingStatus.progessStatus );
				pAlienBoss->StateMachineHandleEventBehavior( fightProgress );
			}
			else if(pMastermindModuleInstance != NULL)
			{
				pMastermindModuleInstance->ButtonMashingProgress(s_buttonMashingStatus.progessStatus);
			}

		}
		else
		{
			if(s_buttonMashingStatus.success)
			{
				ActivateOutput( pActInfo, eOP_Succeeded, true );
			}
			else
			{
				ActivateOutput( pActInfo, eOP_Failed, true );
			}

			if(pAlienBoss != NULL)
			{
				const SStateEvent fightEnds( s_buttonMashingStatus.success ? STATE_EVENT_ALIENBOSS_PLAYERFIGHT_SUCCEEDED : STATE_EVENT_ALIENBOSS_PLAYERFIGHT_FAILED );
				pAlienBoss->StateMachineHandleEventBehavior( fightEnds );
			}
			else if(pMastermindModuleInstance != NULL)
			{
				pMastermindModuleInstance->ButtonMashingEnd(s_buttonMashingStatus.success );
			}
			
			pActInfo->pGraph->SetRegularlyUpdated( pActInfo->myID, false );
		}
	}


	EntityId GetLookAtTargetEntityId(SActivationInfo* pActInfo, const CAlienBoss* pAlienBoss) const
	{
		EntityId entityID;

		// (Backwards compatibility).
		if (pAlienBoss != NULL)
		{
			entityID = pAlienBoss->GetPlayerReferenceLookAtId();
			if (entityID != (EntityId)0)
			{
				return entityID;
			}
		}

		return GetPortEntityId(pActInfo, eIP_LookAtLocation);
	}


	//////////////////////////////////////////////////////////////////////////
	// Button mashing data
	static SButtonMashingStatus s_buttonMashingStatus;
};

CFlowNode_ButtonMashingSequence::SButtonMashingStatus CFlowNode_ButtonMashingSequence::s_buttonMashingStatus;

//////////////////////////////////////////////////////////////////////////

REGISTER_FLOW_NODE("Crysis3:AlienBossDrillHeadControl", CFlowNode_AlienBossDrillHeadControl);
REGISTER_FLOW_NODE("Crysis3:AlienBossDrillHeadStatus", CFlowNode_AlienBossDrillHeadStatus);
REGISTER_FLOW_NODE("Crysis3:AlienBossActions", CFlowNode_AlienBossActions);
REGISTER_FLOW_NODE("Crysis3:AlienBossLights", CFlowNode_AlienBossLights);
REGISTER_FLOW_NODE("Crysis3:ButtonMashingSequence", CFlowNode_ButtonMashingSequence);