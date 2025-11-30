#include "StdAfx.h"

#include "HackingNodes.h"

#include "Nodes/G2FlowBaseNode.h"
#include "HackingManager.h"
#include "HUD/Objects/HUD_Hacking.h"
#include "HUD/HUDCVars.h"
#include "Player.h"

#include <IAISystem.h>

//////////////////////////////////////////////////////////////////////////
// Hacking:TimedHackingDisplay node.
// Shows hacking display based on time
//////////////////////////////////////////////////////////////////////////
CFlowNode_TimedHackingDisplay::~CFlowNode_TimedHackingDisplay()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
}

void CFlowNode_TimedHackingDisplay::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig in_ports[] = 
	{
		InputPortConfig_Void   ( "Start", _HELP("Starts the timed hacking display" )),
		InputPortConfig_Void   ( "Stop", _HELP("Stops the timed hacking display" )),
		InputPortConfig<bool>  ( "UseTimeFromEncryption", true, _HELP("True to have encryption property determine time")),
		InputPortConfig<float> ( "Time", -1.0f, _HELP("Length of the hacking display (Only used if UseTimeFromEncryption == false)")),
		InputPortConfig<string>( "ObjectMovieFile", _HELP("Object specific movie file")),
		InputPortConfig<string>( "AnimName", _HELP("Visual anim type accompanying movie (Empty = random)")),
		{0}
	};

	static const SOutputPortConfig out_ports[] =
	{
		OutputPortConfig_Void( "Started", _HELP("Triggers when starts showing.")),
		OutputPortConfig_Void( "Done", _HELP("Triggers when time is complete")),
		OutputPortConfig_Void( "HexagonMovieStart", _HELP("Triggers when hexagon movie starts playing")),
		{0}
	};

	config.nFlags |= EFLN_TARGET_ENTITY;
	config.pInputPorts = in_ports;
	config.pOutputPorts = out_ports;
	config.sDescription = _HELP("Shows hacking display based on time");
	config.SetCategory(EFLN_APPROVED);
}

void CFlowNode_TimedHackingDisplay::ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
{
	if (event == eFE_Activate)
	{
		if (IsPortActive(pActInfo, EIP_Start))
		{
			IEntity* pEntity = pActInfo->pEntity;
			if(!pEntity)
				return;

			// This node is temporary replacement for CFlowNode_GameHackingDisplay to avoid invalid flownodes, if want to use alien type, use that
			CHackingManager* pHackingManager = g_pGame->GetHackingManager();
			CRY_ASSERT(pHackingManager);
			pHackingManager->SetCurrentHackingType(false);

			SHUDEvent gameHackingEvent(eHUDEvent_OnGameHacking);
			gameHackingEvent.AddData(SHUDEventData((int)eHGE_Start));
			gameHackingEvent.AddData(SHUDEventData((int)pEntity->GetId()));
			gameHackingEvent.AddData(SHUDEventData("WaveDDR"));
			gameHackingEvent.AddData(SHUDEventData(""));
			CHUDEventDispatcher::CallEvent(gameHackingEvent);

			// Output gets fired in Update
			m_actInfo = *pActInfo;
			SetActive(true);
		}
		else if (IsPortActive(pActInfo, EIP_Stop))
		{
			SetActive(false);

			SHUDEvent gameHackingEvent(eHUDEvent_OnGameHacking);
			gameHackingEvent.AddData(SHUDEventData((int)eHGE_Stop));
			CHUDEventDispatcher::CallEvent(gameHackingEvent);
		}

		/* Hack to play minigame to avoid designers having to change to the correct flownode right now
		if (IsPortActive(pActInfo, EIP_Start))
		{
			IEntity* pEntity = pActInfo->pEntity;
			if(!pEntity)
				return;

			const bool bUseTimeFromEncryption = GetPortBool(pActInfo, EIP_UseTimeFromEncryption);
			float fTime = 0.0f;
			if (bUseTimeFromEncryption)
			{
				const CHackingManager* pHackingManager = g_pGame->GetHackingManager();
				CRY_ASSERT(pHackingManager != NULL);
				const CHackingManager::SHackingData* pHackingData = pHackingManager->GetEntityHackingData(pEntity->GetId());
				CRY_ASSERT(pHackingData != NULL);
				if (pHackingData)
				{
					fTime = pHackingManager->GetHackTimeFromEncryptionLevel(pHackingData->m_encryptionLevel);
				}
			}
			else
			{
				fTime = GetPortFloat(pActInfo, EIP_Time);
			}

			// Apply time reduction from hacking perk
			CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars();
			CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
			if (pPlayer)
			{
				if (pPlayer->IsPerkActive(ePerk_SensorPackage))
				{
					CBasePerk* pPerk = pPlayer->GetPerkInstance(ePerk_SensorPackage);
					if (pPerk)
					{
						if (!gEnv->bMultiplayer && pPerk->IsTier(CBasePerk::eTierSPMaximum)) // Tier lvl can only be checked in SP
						{
							fTime -= pHUDCvars->hud_HackingPerkMaximumTimeReduction;
						}
						else
						{
							fTime -= pHUDCvars->hud_HackingPerkTimeReduction;
						}
					}
				}
			}

			const string& objectMovieFile = GetPortString(pActInfo, EIP_ObjectMovieFile);
			const string& animName = GetPortString(pActInfo, EIP_AnimName);

			SHUDEvent timedHackingEvent(eHUDEvent_OnTimedHacking);
			timedHackingEvent.AddData(SHUDEventData((int)CHackingManager::eETimedHackingEventType_Activate));
			timedHackingEvent.AddData(SHUDEventData((int)pEntity->GetId()));
			timedHackingEvent.AddData(SHUDEventData(fTime));
			timedHackingEvent.AddData(SHUDEventData(objectMovieFile.c_str()));
			timedHackingEvent.AddData(SHUDEventData(animName));
			CHUDEventDispatcher::CallEvent(timedHackingEvent);

			// Output gets fired in Update
			m_actInfo = *pActInfo;
			m_fDuration = fTime;
			SetActive(true);
		}
		else if (IsPortActive(pActInfo, EIP_Stop))
		{
			SetActive(false);
		}
		*/
	}
	else if (event == eFE_Update)
	{
		if (!m_bActive)
		{
			if (m_bNeedsCleanup)
			{
				m_bNeedsCleanup = false;
				CHUDEventDispatcher::RemoveHUDEventListener(this);
				IFlowGraph* pGraph = m_actInfo.pGraph;
				if (pGraph)
				{
					pGraph->SetRegularlyUpdated(m_actInfo.myID, false);
				}
			}

			return;
		}

		Update();
	}
}

void CFlowNode_TimedHackingDisplay::Update()
{
	if (!m_bNeedsCleanup)
		return;

	m_bNeedsCleanup = false;
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	IFlowGraph* pGraph = m_actInfo.pGraph;
	if (pGraph)
	{
		pGraph->SetRegularlyUpdated(m_actInfo.myID, false);
	}

	/* Hack to play minigame to avoid designers having to change to the correct flownode right now
	const float curTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();
	if ((curTime - m_fStartedTime) >= m_fDuration)
	{
		SetActive(false);
		ActivateOutput(&m_actInfo, EOP_Done, true);
	}
	*/
}

void CFlowNode_TimedHackingDisplay::OnHUDEvent(const SHUDEvent& event)
{
	if (!IsActive())
		return;

	switch(event.eventType)
	{
	case eHUDEvent_OnGameHacking:
		{
			const HackingGameEvent hackingGameEventType = (HackingGameEvent)event.GetData(0).GetInt();

			if (hackingGameEventType == eHGE_Won)
			{
				ActivateOutput(&m_actInfo, EOP_Done, true);
				SetActive(false);
			}
			else if (hackingGameEventType == eHGE_Lost)
			{
				SetActive(false);
			}
		}
		break;
	/* Hack to play minigame to avoid designers having to change to the correct flownode right now
	case eHUDEvent_OnTimedHacking:
		{
			const CHackingManager::ETimedHackingEventType eventType = static_cast<CHackingManager::ETimedHackingEventType>(event.GetData(0).GetInt());
			if (eventType == CHackingManager::eETimedHackingEventType_Deactivate) // Terminated prematurely
			{
				SetActive(false);
			}
			else if (eventType == CHackingManager::eETimedHackingEventType_OnHexagonMovieStart)
			{
				ActivateOutput(&m_actInfo, EOP_HexagonMovieStart, true);
			}
		}
		break;
		*/
	}
}

void CFlowNode_TimedHackingDisplay::SetActive(const bool bActive)
{
	if (m_bActive == bActive)
		return;

	m_bActive = bActive;

	if (bActive)
	{
		m_fStartedTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();
		m_actInfo.pGraph->SetRegularlyUpdated(m_actInfo.myID, true);
		CHUDEventDispatcher::AddHUDEventListener(this, "OnGameHacking");
	}
	else
	{
		m_bNeedsCleanup = true; // Can't remove hud listener here since could be called from OnHudEvent
	}
}

//////////////////////////////////////////////////////////////////////////
// Hacking:GameHackingDisplay node.
// Shows hacking display based on a game
//////////////////////////////////////////////////////////////////////////
CFlowNode_GameHackingDisplay::~CFlowNode_GameHackingDisplay()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
}

void CFlowNode_GameHackingDisplay::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig in_ports[] = 
	{
		InputPortConfig<string>("GameId", "WaveDDR", _HELP("Game id"), "", _UICONFIG("enum_string:WaveDDR=WaveDDR,WaveHacking=WaveHacking")),
		InputPortConfig<string>( "DifficultyKey", "", _HELP("Difficulty key")),
		InputPortConfig_Void   ( "Start", _HELP("Starts the game hacking display" )),
		InputPortConfig_Void   ( "Stop", _HELP("Stops the game hacking display" )),
		InputPortConfig<bool>  ( "IsAlien", false, _HELP("Sets if use alien style or not" )),
		{0}
	};

	static const SOutputPortConfig out_ports[] =
	{
		OutputPortConfig_Void( "Started", _HELP("Triggers when starts showing.")),
		OutputPortConfig_Void( "Won", _HELP("Triggers when game is won")),
		OutputPortConfig_Void( "Lost", _HELP("Triggers when game is lost")),
		{0}
	};

	config.nFlags |= EFLN_TARGET_ENTITY;
	config.pInputPorts = in_ports;
	config.pOutputPorts = out_ports;
	config.sDescription = _HELP("Shows hacking display based on game");
	config.SetCategory(EFLN_APPROVED);
}

void CFlowNode_GameHackingDisplay::ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
{
	if (event == eFE_Activate)
	{
		if (IsPortActive(pActInfo, EIP_Start))
		{
			IEntity* pEntity = pActInfo->pEntity;
			if(!pEntity)
				return;

			const string& gameName = GetPortString(pActInfo, EIP_GameId);
			const string& difficultyKey = GetPortString(pActInfo, EIP_DifficultyKey);
			const bool bIsAlien = GetPortBool(pActInfo, EIP_IsAlien);
			CHackingManager* pHackingManager = g_pGame->GetHackingManager();
			CRY_ASSERT(pHackingManager);
			pHackingManager->SetCurrentHackingType(bIsAlien);

			SHUDEvent gameHackingEvent(eHUDEvent_OnGameHacking);
			gameHackingEvent.AddData(SHUDEventData((int)eHGE_Start));
			gameHackingEvent.AddData(SHUDEventData((int)pEntity->GetId()));
			gameHackingEvent.AddData(SHUDEventData(gameName.c_str()));
			gameHackingEvent.AddData(SHUDEventData(difficultyKey.c_str()));
			CHUDEventDispatcher::CallEvent(gameHackingEvent);

			// Output gets fired in Update
			m_actInfo = *pActInfo;
			SetActive(true);
		}
		else if (IsPortActive(pActInfo, EIP_Stop))
		{
			SetActive(false);

			SHUDEvent gameHackingEvent(eHUDEvent_OnGameHacking);
			gameHackingEvent.AddData(SHUDEventData((int)eHGE_Stop));
			CHUDEventDispatcher::CallEvent(gameHackingEvent);
		}
	}
	else if (event == eFE_Update)
	{
		Update();
	}
}

void CFlowNode_GameHackingDisplay::Update()
{
	if (!m_bNeedsCleanup)
		return;

	m_bNeedsCleanup = false;
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	IFlowGraph* pGraph = m_actInfo.pGraph;
	if (pGraph)
	{
		pGraph->SetRegularlyUpdated(m_actInfo.myID, false);
	}
}

void CFlowNode_GameHackingDisplay::OnHUDEvent(const SHUDEvent& event)
{
	if (!IsActive())
		return;

	switch(event.eventType)
	{
	case eHUDEvent_OnGameHacking:
		{
			const HackingGameEvent hackingGameEventType = (HackingGameEvent)event.GetData(0).GetInt();

			if (hackingGameEventType == eHGE_Won)
			{
				ActivateOutput(&m_actInfo, EOP_Won, true);
				SetActive(false);
			}
			else if (hackingGameEventType == eHGE_Lost)
			{
				ActivateOutput(&m_actInfo, EOP_Lost, true);
				SetActive(false);
			}
		}
		break;
	}
}

void CFlowNode_GameHackingDisplay::SetActive(const bool bActive)
{
	if (m_bActive == bActive)
		return;

	m_bActive = bActive;

	if (bActive)
	{
		m_actInfo.pGraph->SetRegularlyUpdated(m_actInfo.myID, true);
		CHUDEventDispatcher::AddHUDEventListener(this, "OnGameHacking");
	}
	else
	{
		m_bNeedsCleanup = true; // Can't remove hud listener here since could be called from OnHudEvent
	}
}

//////////////////////////////////////////////////////////////////////////
// Hacking:SetHackable node.
// Sets whether object should be hackable or not
//////////////////////////////////////////////////////////////////////////
class CFlowNode_SetHackable : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_SetHackable = 0,
		EIP_SetUnhackable,
	};

	enum OUTPUTS
	{
		EOP_Done = 0,
	};

public:
	CFlowNode_SetHackable( SActivationInfo * pActInfo )
	{
	}

	~CFlowNode_SetHackable()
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
			InputPortConfig_Void("SetHackable", _HELP("Make object hackable.")),
			InputPortConfig_Void("SetUnhackable", _HELP("Make object unhackable.")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void("Done", _HELP("Hackable state has been set.")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Sets whether object should be hackable or not.");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event != eFE_Activate)
			return;

		IEntity* pEntity = pActInfo->pEntity;

		if (!pEntity)
		{
			gEnv->pLog->LogError("The SetHackable flow node needs an entity to operate on.");
			return;
		}

		if (IsPortActive(pActInfo, EIP_SetHackable))
		{
			SetHackable(*pEntity, true, pActInfo);
		}
		else if (IsPortActive(pActInfo, EIP_SetUnhackable))
		{
			SetHackable(*pEntity, false, pActInfo);
		}
	}

	void SetHackable(const IEntity& entity, const bool hackable, SActivationInfo* pActInfo)
	{
		CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		pHackingManager->SetHackable(entity.GetId(), hackable);
		ActivateOutput(pActInfo, EOP_Done, true);
	}
};

//////////////////////////////////////////////////////////////////////////
// Hacking:ControlHacking node.
// This node is used to control a specific hacking instance
//////////////////////////////////////////////////////////////////////////
CFlowNode_ControlHacking::~CFlowNode_ControlHacking()
{
	UnregisterListener();
}

void CFlowNode_ControlHacking::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig in_ports[] = 
	{
		InputPortConfig_Void	 ( "Start", _HELP("Enters the start path" )),
		InputPortConfig_Void	 ( "Succeed", _HELP("Enters the succeed path" )),
		InputPortConfig_Void	 ( "SucceedWait", _HELP("Enters the succeed wait path (Optional from Succeed instead of EndSuccess)" )),
		InputPortConfig_Void   ( "SucceedWaitComplete", _HELP("Enters the succeed wait complete path (After SucceedWait which connects to EndSuccess)" )),
		InputPortConfig_Void   ( "Abort", _HELP("Enters the abort path" )),
		InputPortConfig_Void   ( "EndSuccess", _HELP("Ends in success" )),
		InputPortConfig_Void   ( "EndFailure", _HELP("Ends in failure" )),
		{0}
	};

	static const SOutputPortConfig out_ports[] =
	{
		OutputPortConfig_Void   ( "Started", _HELP("Entered the start path" )),
		OutputPortConfig_Void   ( "Succeeded", _HELP("Entered the succeed path" )),
		OutputPortConfig_Void		( "SucceedWait", _HELP("Enters the succeed wait path (Optional from Succeed instead of EndSuccess)" )),
		OutputPortConfig_Void		( "SucceedWaitComplete", _HELP("Enters the succeed wait complete path (After SucceedWait which connects to EndSuccess)" )),
		OutputPortConfig_Void   ( "Aborted", _HELP("Entered the abort path" )),
		OutputPortConfig_Void   ( "EndedSuccess", _HELP("Ends in success" )),
		OutputPortConfig_Void   ( "EndedFailure", _HELP("Ends in failure" )),
		{0}
	};

	config.nFlags |= EFLN_TARGET_ENTITY;
	config.pInputPorts = in_ports;
	config.pOutputPorts = out_ports;
	config.sDescription = _HELP("Node is used to control a specific custom action instance");
	config.SetCategory(EFLN_APPROVED);
}

void CFlowNode_ControlHacking::ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
{
	if (event == eFE_Activate)
	{
		IEntity* pEntity = pActInfo->pEntity;
		if(!pEntity)
			return;

		if (IsPortActive(pActInfo, EIP_Start))
		{
			// Commented out until support triggering graphs which aren't set on the entity properties
			//const string& customGraphName = GetPortString(pActInfo, EIP_Start);

			CHackingManager* pHackingManager = g_pGame->GetHackingManager();
			if (pHackingManager)
			{
				pHackingManager->StartHack(pEntity->GetId(), ""); //customGraphName.c_str());
			}

			// Output port is activated from event
		}
		else if (IsPortActive(pActInfo, EIP_Succeed))
		{
			// Commented out until support triggering graphs which aren't set on the entity properties
			//const string& customGraphName = GetPortString(pActInfo, EIP_Succeed);

			CHackingManager* pHackingManager = g_pGame->GetHackingManager();
			if (pHackingManager)
			{
				pHackingManager->SucceedHack(pEntity->GetId(), ""); //customGraphName.c_str());
			}

			// Output port is activated from event
		}
		else if (IsPortActive(pActInfo, EIP_SucceedWait))
		{
			ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
			CRY_ASSERT(pCustomActionManager != NULL);
			ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
			if (!pCustomAction)
			{
				return;
			}

			pCustomAction->SucceedWaitAction();

			// Output port is activated from event
		}
		else if (IsPortActive(pActInfo, EIP_SucceedWaitComplete))
		{
			ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
			CRY_ASSERT(pCustomActionManager != NULL);
			ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
			if (!pCustomAction)
			{
				return;
			}

			pCustomAction->SucceedWaitCompleteAction();

			// Output port is activated from event
		}
		else if (IsPortActive(pActInfo, EIP_Abort))
		{
			CHackingManager* pHackingManager = g_pGame->GetHackingManager();
			if (pHackingManager)
			{
				pHackingManager->AbortHack(pEntity->GetId());
			}

			// Output port is activated from event
		}
		else if (IsPortActive(pActInfo, EIP_EndSuccess))
		{
			ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
			CRY_ASSERT(pCustomActionManager != NULL);
			ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
			if (!pCustomAction)
			{
				return;
			}

			pCustomAction->EndActionSuccess();

			// Output port is activated from event
		}
		else if (IsPortActive(pActInfo, EIP_EndFailure))
		{
			ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
			CRY_ASSERT(pCustomActionManager != NULL);
			ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
			if (!pCustomAction)
			{
				return;
			}

			pCustomAction->EndActionFailure();

			// Output port is activated from event
		}
	}
	else if (event == eFE_SetEntityId)
	{
		m_actInfo = *pActInfo;

		RegisterListener();
	}
}

void CFlowNode_ControlHacking::OnCustomActionEvent( ECustomActionEvent event, ICustomAction& customAction )
{
	IEntity* pEntity = customAction.GetObjectEntity();
	if (!pEntity)
		return;

	if (pEntity != m_actInfo.pEntity) // Events are received for all entities
		return;

	switch (event)
	{
		case CAE_Started:
			{
				ActivateOutput(&m_actInfo, EOP_Started, true);
			}
			break;
		case CAE_Succeeded:
			{
				ActivateOutput(&m_actInfo, EOP_Succeeded, true);
			}
			break;
		case CAE_SucceededWait:
			{
				ActivateOutput(&m_actInfo, EOP_SucceededWait, true);
			}
			break;
		case CAE_SucceededWaitComplete:
			{
				ActivateOutput(&m_actInfo, EOP_SucceededWaitComplete, true);
			}
			break;
		case CAE_Aborted:
			{
				ActivateOutput(&m_actInfo, EOP_Aborted, true);
			}
			break;
		case CAE_EndedSuccess:
			{
				ActivateOutput(&m_actInfo, EOP_EndedSuccess, true);
			}
			break;
		case CAE_EndedFailure:
			{
				ActivateOutput(&m_actInfo, EOP_EndedFailure, true);
			}
			break;
	}
}

void CFlowNode_ControlHacking::RegisterListener()
{
	if (g_pGame)
	{
		CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		if (pHackingManager)
		{
			pHackingManager->RegisterListener(this, "Hacking:ControlHacking");
		}
	}
}

void CFlowNode_ControlHacking::UnregisterListener()
{
	if (g_pGame)
	{
		CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		if (pHackingManager)
		{
			pHackingManager->UnregisterListener(this);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
// Hacking:ActionEnd node.
// This node is the end point for all the paths in the Custom Action
//
// Note: This is an exact duplication from CustomAction:End, but put here
//			 so can put all hacking related functionality together for designers
//////////////////////////////////////////////////////////////////////////
class CFlowNode_HackingActionEnd : public CFlowBaseNode<eNCT_Singleton>
{
public:
	CFlowNode_HackingActionEnd( SActivationInfo * pActInfo )
	{
	}
	virtual void GetConfiguration( SFlowNodeConfig &config )
	{
		static const SInputPortConfig in_config[] =
		{
			InputPortConfig_Void( "Succeed", _HELP("Start path ends here and succeed path begins") ),
			InputPortConfig_Void( "SucceedWait", _HELP("Optional path that can be triggered after Succeed") ),
			InputPortConfig_Void( "SucceedWaitComplete", _HELP("Triggered when SucceedWait state is complete") ),
			InputPortConfig_Void( "Abort", _HELP("Abort path begins") ),
			InputPortConfig_Void( "EndSuccess", _HELP("Action ends in success") ),
			InputPortConfig_Void( "EndFailure", _HELP("Action ends in failure") ),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_config;
		config.pOutputPorts = NULL;
		config.sDescription = _HELP( "This node is the end point for all the paths in the Custom Action" );
		config.SetCategory(EFLN_APPROVED);
	}
	virtual void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if ( event != eFE_Activate )
			return;

		ICustomAction* pCustomAction = pActInfo->pGraph->GetCustomAction();
		if (!pCustomAction) // Not inside a custom graph, must be an instance hack, get associated entity
		{
			IEntity* pEntity = pActInfo->pEntity;
			if(!pEntity)
			{
				CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CFlowNode_HackingActionEnd::ProcessEvent: Instance hack must have assigned entity");
				return;
			}

			ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
			if (pCustomActionManager)
			{
				pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
				if (!pCustomAction)
				{
					CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CFlowNode_HackingActionEnd::ProcessEvent: Can't find custom action for entity");
					return;
				}
			}
		}

		if ( IsPortActive(pActInfo, 0) )
			pCustomAction->SucceedAction();
		if ( IsPortActive(pActInfo, 1) )
			pCustomAction->SucceedWaitAction();
		if ( IsPortActive(pActInfo, 2) )
			pCustomAction->SucceedWaitCompleteAction();
		else if ( IsPortActive(pActInfo, 3) )
			pCustomAction->AbortAction();
		else if ( IsPortActive(pActInfo, 4) )
			pCustomAction->EndActionSuccess();
		else if ( IsPortActive(pActInfo, 5) )
			pCustomAction->EndActionFailure();
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
};

//////////////////////////////////////////////////////////////////////////
// Hacking:SucceedCompleteDelay node.
// Serializable way to insert a delay before succeed is complete (Can be used for cooldown timer)
//////////////////////////////////////////////////////////////////////////
class CFlowNode_HackingSucceedCompleteDelay : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Start = 0,
		EIP_Delay,
		EIP_DelayType,
	};

	enum OUTPUTS
	{
		EOP_DelayStart = 0,
	};

public:

	CFlowNode_HackingSucceedCompleteDelay( SActivationInfo * pActInfo )
	{
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Start", _HELP("Starts the delay")),
			InputPortConfig<float>("Delay", 30.0f, _HELP("Duration of delay")),
			InputPortConfig<string>("DelayType", "LongerDelayIsGoodForPlayer", _HELP("Type of delay"), "", _UICONFIG("enum_string:LongerDelayIsGoodForPlayer=LongerDelayIsGoodForPlayer, LongerDelayIsBadForPlayer=LongerDelayIsBadForPlayer")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "DelayStart", _HELP("Triggers when delay started")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Creates serializable safe succeed complete delay");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if (event == eFE_Activate)
		{
			if (IsPortActive(pActInfo, EIP_Start))
			{
				IEntity* pEntity = pActInfo->pEntity;
				if(pEntity)
				{
					float fDelay = GetPortFloat(pActInfo, EIP_Delay);
					const char* szDelayType = GetPortString(pActInfo, EIP_DelayType);
					EHackingSucceedDelayType delayType;
					if (szDelayType != NULL && (strcmp(szDelayType, "LongerDelayIsBadForPlayer") == 0))
					{
						delayType = eHackingSucceedDelayType_LongerDelayIsBadForPlayer;
					}
					else
					{
						delayType = eHackingSucceedDelayType_LongerDelayIsGoodForPlayer;
					}

					SHUDEvent hudEvent(eHUDEvent_OnHackingSucceedCompleteDelay);
					hudEvent.AddData(SHUDEventData((int)delayType));
					hudEvent.AddData(SHUDEventData((int)pEntity->GetId()));
					hudEvent.AddData(SHUDEventData(fDelay));
					CHUDEventDispatcher::CallEvent(hudEvent);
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
// Hacking:CreateDistraction node.
// Creates a distraction at entity location
//////////////////////////////////////////////////////////////////////////
class CFlowNode_HackingCreateDistraction : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Activate = 0,
		EIP_DistractionRadius,
	};

	enum OUTPUTS
	{
		EOP_Done = 0,
	};

public:

	CFlowNode_HackingCreateDistraction( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void("Activate", _HELP("Creates the distraction")),
			InputPortConfig<float>("DistractionRadius", 30.0f, _HELP("Radius of distraction from entity pos")),
			{0}
		};

		static const SOutputPortConfig out_ports[] =
		{
			OutputPortConfig_Void( "Done", _HELP("Triggers when set")),
			{0}
		};

		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Creates distraction");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent flowEvent, SActivationInfo *pActInfo )
	{
		switch(flowEvent)
		{
		case eFE_Activate:
			{
				IEntity* pEntity = pActInfo->pEntity;
				if(!pEntity)
					return;

				if (IsPortActive(pActInfo, EIP_Activate))
				{
					const float fRadius = GetPortFloat(pActInfo, EIP_DistractionRadius);
					SAIStimulus stim(AISTIM_SOUND, AISOUND_GENERIC, gEnv->pGame->GetIGameFramework()->GetClientActorId(), 0, pEntity->GetWorldPos(), ZERO, fRadius);
					gEnv->pAISystem->RegisterStimulus(stim);

					ActivateOutput(pActInfo, EOP_Done, true);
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

REGISTER_FLOW_NODE( "Hacking:TimedHackingDisplay",	CFlowNode_TimedHackingDisplay );
REGISTER_FLOW_NODE( "Hacking:GameHackingDisplay",	CFlowNode_GameHackingDisplay );
REGISTER_FLOW_NODE( "Hacking:SetHackable",	CFlowNode_SetHackable );
REGISTER_FLOW_NODE( "Hacking:ControlHacking", CFlowNode_ControlHacking );
REGISTER_FLOW_NODE( "Hacking:ActionEnd", CFlowNode_HackingActionEnd );
REGISTER_FLOW_NODE( "Hacking:SucceedCompleteDelay", CFlowNode_HackingSucceedCompleteDelay );
REGISTER_FLOW_NODE( "Hacking:CreateDistraction", CFlowNode_HackingCreateDistraction );
