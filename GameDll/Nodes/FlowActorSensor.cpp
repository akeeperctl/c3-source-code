#include "StdAfx.h"
#include "Game.h"

#include "Nodes/G2FlowBaseNode.h"
#include "Player.h"
#include "GameCVars.h"

#include "IPlayerEventListener.h"
#include "GameRulesModules/IGameRulesKillListener.h"

#include <IVehicleSystem.h>
#include <StringUtils.h>
#include <IVisionMap.h>
#include <VisionMapTypes.h>

#define GetPlayer GetPlayerSensor

CPlayer* GetPlayer(EntityId id)
{
	if (id == 0)
		return 0;
	CActor* pActor = static_cast<CActor*> (g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(id));
	if (pActor != 0 && pActor->GetActorClass() == CPlayer::GetActorClassType())
		return static_cast<CPlayer*> (pActor);
	return 0;
}

IVehicle* GetVehicle(EntityId id)
{
	if (id == 0)
		return 0;
	return g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(id);
}

class CFlowNode_ActorSensor : public CFlowBaseNode<eNCT_Instanced>, public IPlayerEventListener, public IVehicleEventListener, public IGameRulesKillListener
{
public:
	CFlowNode_ActorSensor( SActivationInfo * pActInfo ) : m_entityId(0), m_vehicleId(0)
	{
	}

	~CFlowNode_ActorSensor()
	{
		UnRegisterActor();
	}

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_ActorSensor(pActInfo);
	}

	void Serialize(SActivationInfo* pActivationInfo, TSerialize ser)
	{
		if (ser.IsReading())
		{
			UnRegisterActor();
		}
		ser.Value("m_entityId", m_entityId);
		ser.Value("m_vehicleId", m_vehicleId);
		if (ser.IsReading())
		{
			if (m_entityId != 0)
			{
				RegisterActor();
			}
			if (m_vehicleId != 0)
			{
				IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_vehicleId);
				if (pVehicle)
				{
					pVehicle->RegisterVehicleEventListener(this, "CFlowNode_ActorSensor");
				}
				else
					m_vehicleId = 0;
			}
		}
	}

	enum OUTS
	{
		EOP_ENTER = 0,
		EOP_EXIT,
		EOP_SEAT,
		EOP_ITEMPICKEDUP,
		EOP_ITEMDROPPED,
		EOP_ITEMUSED,
		EOP_NPCGRABBED,
		EOP_NPCTHROWN,
		EOP_OBJECTGRABBED,
		EOP_OBJECTTHROWN,
		EOP_STANCECHANGED,
		EOP_SPECIALMOVE,
		EOP_ONDEATH,
	};

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "Enable", _HELP("Trigger to enable")),
			InputPortConfig_Void( "Disable", _HELP("Trigger to enable")),
			{0}
		};
		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig<EntityId> ( "EnterVehicle", _HELP("Triggered when entering a vehicle")),
			OutputPortConfig<EntityId> ( "ExitVehicle", _HELP("Triggered when exiting a vehicle")),
			OutputPortConfig<int>      ( "SeatChange", _HELP("Triggered when seat has changed")),
			OutputPortConfig<EntityId> ( "ItemPickedUp", _HELP("Triggered when an item is picked up")),
			OutputPortConfig<EntityId> ( "ItemDropped", _HELP("Triggered when an item is dropped")),
			OutputPortConfig<EntityId> ( "ItemUsed", _HELP("Triggered when an item is used")),
			OutputPortConfig<EntityId> ( "NPCGrabbed", _HELP("Triggered when an NPC is grabbed")),
			OutputPortConfig<EntityId> ( "NPCThrown", _HELP("Triggered when an NPC is thrown")),
			OutputPortConfig<EntityId> ( "ObjectGrabbed", _HELP("Triggered when an object is grabbed")),
			OutputPortConfig<EntityId> ( "ObjectThrown", _HELP("Triggered when an object is thrown")),
			OutputPortConfig<int>      ( "StanceChanged", _HELP("Triggered when Stance changed. 0=Stand,1=Crouch,2=Prone,3=Relaxed,4=Stealth,5=Swim,6=ZeroG")),
			OutputPortConfig<int>      ( "SpecialMove", _HELP("Triggered On SpecialMove. 0=Jump,1=SpeedSprint,2=StrengthJump")),
			OutputPortConfig<int>      ( "OnDeath", _HELP("Triggered when Actor dies. Outputs killer's entityId")),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Tracks the attached Entity and its Vehicle-related actions");
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
		case eFE_Initialize:
			m_actInfo = *pActInfo;
			break;
		case eFE_SetEntityId:
			UnRegisterActor();
			m_entityId = pActInfo->pEntity != 0 ? pActInfo->pEntity->GetId() : 0;				
			RegisterActor();
			break;
		case eFE_Activate:
			if (IsPortActive(pActInfo, 1))
				UnRegisterActor();

			if (IsPortActive(pActInfo, 0))
			{
				UnRegisterActor();
				m_entityId = pActInfo->pEntity != 0 ? pActInfo->pEntity->GetId() : 0;
				RegisterActor();
			}
			break;
		}
		
	}

	
	void RegisterActor()
	{
		if (m_entityId == 0)
			return;
		CPlayer* pPlayer = GetPlayer(m_entityId);
		if (pPlayer != 0)
		{
			pPlayer->RegisterPlayerEventListener(this);
			if (g_pGame && g_pGame->GetGameRules())
				g_pGame->GetGameRules()->RegisterKillListener( this );
			return;
		}
		m_entityId = 0;
	}

	void UnRegisterActor()
	{
		if (m_entityId == 0)
			return;

		CPlayer* pPlayer = GetPlayer(m_entityId);
		if (pPlayer != 0)
			pPlayer->UnregisterPlayerEventListener(this);
		m_entityId = 0;
		if (g_pGame && g_pGame->GetGameRules())
			g_pGame->GetGameRules()->UnRegisterKillListener( this );

		IVehicle* pVehicle = GetVehicle(m_vehicleId);
		if (pVehicle != 0)
			pVehicle->UnregisterVehicleEventListener(this);
		m_vehicleId = 0;
	}

	// IPlayerEventListener
	virtual void OnEnterVehicle(IActor *pActor,const char *strVehicleClassName,const char *strSeatName,bool bThirdPerson)
	{
		if (pActor->GetEntityId() != m_entityId)
			return;
		CPlayer* pPlayer = static_cast<CPlayer*> (pActor);
		if(m_vehicleId)
		{
			if(IVehicle *pVehicle = GetVehicle(m_vehicleId))
				pVehicle->UnregisterVehicleEventListener(this);
		}
		IVehicle* pVehicle = pPlayer->GetLinkedVehicle();
		if (pVehicle == 0)
			return;
		pVehicle->RegisterVehicleEventListener(this, "CFlowNode_ActorSensor");
		m_vehicleId = pVehicle->GetEntityId();
		ActivateOutput(&m_actInfo, EOP_ENTER, m_vehicleId);
		IVehicleSeat* pSeat = pVehicle->GetSeatForPassenger(m_entityId);
		if (pSeat)
			ActivateOutput(&m_actInfo, EOP_SEAT, pSeat->GetSeatId());
	}

	virtual void OnExitVehicle(IActor *pActor)
	{
		if (pActor->GetEntityId() != m_entityId)
			return;
		CPlayer* pPlayer = static_cast<CPlayer*> (pActor);

		IVehicle* pVehicle = GetVehicle(m_vehicleId);
		if (pVehicle == 0)
		{
			m_vehicleId = 0;
			return;
		}
		ActivateOutput(&m_actInfo, EOP_EXIT, m_vehicleId);
		pVehicle->UnregisterVehicleEventListener(this);
		m_vehicleId = 0;
	}

	virtual void OnToggleThirdPerson(IActor *pActor,bool bThirdPerson)
	{

	}

	virtual void OnItemDropped(IActor* pActor, EntityId itemId)
	{
		ActivateOutput(&m_actInfo, EOP_ITEMDROPPED, itemId);
	}
	virtual void OnItemUsed(IActor* pActor, EntityId itemId)
	{
		ActivateOutput(&m_actInfo, EOP_ITEMUSED, itemId);
	}
	virtual void OnItemPickedUp(IActor* pActor, EntityId itemId)
	{
		ActivateOutput(&m_actInfo, EOP_ITEMPICKEDUP, itemId);
	}
	virtual void OnStanceChanged(IActor* pActor, EStance stance)
	{
		ActivateOutput(&m_actInfo, EOP_STANCECHANGED, static_cast<int> (stance));
	}
	virtual void OnSpecialMove(IActor* pActor, ESpecialMove move)
	{
		ActivateOutput(&m_actInfo, EOP_SPECIALMOVE, static_cast<int> (move));
	}
	virtual void OnDeath(IActor* pActor, bool bIsGod)
	{
	}
	virtual void OnObjectGrabbed(IActor* pActor, bool bIsGrab, EntityId objectId, bool bIsNPC, bool bIsTwoHanded)
	{
		if (bIsGrab)
			ActivateOutput(&m_actInfo, bIsNPC ? EOP_NPCGRABBED : EOP_OBJECTGRABBED, objectId);
		else
			ActivateOutput(&m_actInfo, bIsNPC ? EOP_NPCTHROWN : EOP_OBJECTTHROWN, objectId);
	}
	// ~IPlayerEventListener

	// IVehicleEventListener
	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params)
	{
		if (event == eVE_VehicleDeleted)
		{
			m_vehicleId = 0;
		}
		else if (event == eVE_PassengerChangeSeat)
		{
			if (params.entityId == m_entityId)
			{
				ActivateOutput(&m_actInfo, EOP_SEAT, params.iParam); // seat id
			}
		}
	}
	// ~IVehicleEventListener

	// TODO: we use this instead of just OnDeath() because when that is called, pPlayer->m_stats.recentKiller still does not have the right value.
	// if that is fixed, we can remove all the GameRulesKillListener code from this node and just use OnDeath() instead. It would be slightly more efficient too.
	// IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo &hitInfo)
	{
		if (hitInfo.targetId==m_entityId)
			ActivateOutput( &m_actInfo, EOP_ONDEATH, hitInfo.shooterId );		
	}
	virtual void OnEntityKilled(const HitInfo &hitInfo) {};
	// ~IGameRulesKillListener



	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

protected:
	EntityId m_entityId;
	EntityId m_vehicleId;
	SActivationInfo m_actInfo;
};

class CFlowNode_DifficultyLevel : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_Trigger = 0,
	};

	enum OUTPUTS
	{
		EOP_Easy = 0,
		EOP_Medium,
		EOP_Hard,
		EOP_Delta,
    EOP_SuperSoldier,
    EOP_LAST,
	};

public:
	CFlowNode_DifficultyLevel( SActivationInfo * pActInfo ) { }

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void  ( "Trigger", _HELP("Trigger to get difficulty level." )),
			{0}
		};
		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig_Void  ( "Easy", _HELP("Easy") ),
			OutputPortConfig_Void  ( "Normal", _HELP("Normal") ),
			OutputPortConfig_Void  ( "Hard", _HELP("Hard") ),
			OutputPortConfig_Void  ( "Delta", _HELP("SuperSoldier") ),
      OutputPortConfig_Void  ( "PostHumanWarrior", _HELP("PostHumanWarrior") ),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Get difficulty level.");
		config.SetCategory(EFLN_APPROVED);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		if(eFE_Activate == event && IsPortActive(pActInfo, EIP_Trigger))
		{
			const int level = g_pGameCVars->g_difficultyLevel - 1; // [0] or 1-4
			if (!(level < EOP_Easy) && level < EOP_LAST)
			{
				ActivateOutput(pActInfo, level, true);
			}
		}
	}
};

// THIS FLOWNODE IS A SINGLETON, although it has member variables!
// THIS IS INTENDED!!!!
class CFlowNode_OverrideFOV : public CFlowBaseNode<eNCT_Singleton>
{
	enum INPUTS
	{
		EIP_SetFOV = 0,
		EIP_GetFOV,
		EIP_ResetFOV
	};

	enum OUTPUTS
	{
		EOP_CurFOV = 0,
		EOP_ResetDone,
	};

public:
	CFlowNode_OverrideFOV( SActivationInfo * pActInfo ) { m_storedFOV = 0.0f; }

	~CFlowNode_OverrideFOV()
	{
		if (m_storedFOV > 0.0f)
		{
			ICVar* pCVar = (gEnv && gEnv->pConsole) ? gEnv->pConsole->GetCVar("cl_fov") : 0;
			if (pCVar)
				pCVar->Set(m_storedFOV);
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig<float> ( "SetFOV", _HELP("Trigger to override Camera's FieldOfView." )),
			InputPortConfig_Void   ( "GetFOV", _HELP("Trigger to get current Camera's FieldOfView." )),
			InputPortConfig_Void   ( "ResetFOV", _HELP("Trigger to reset FieldOfView to default value." )),
			{0}
		};
		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig<float>  ( "CurFOV", _HELP("Current FieldOfView") ),
			OutputPortConfig_Void    ( "ResetDone", _HELP("Triggered after Reset") ),
			{0}
		};
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.sDescription = _HELP("Override Camera's FieldOfView. Cutscene ONLY!");
		config.SetCategory(EFLN_ADVANCED);
	}

	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	void Serialize(SActivationInfo* pActInfo, TSerialize ser)
	{
		ICVar* pCVar = gEnv->pConsole->GetCVar("cl_fov");

		if (ser.IsWriting())
		{
			float curFOV = 0.0f;

			// in case we're currently active, store current value as well
			if (m_storedFOV > 0.0f && pCVar != NULL)
				curFOV = pCVar->GetFVal();

			ser.Value("m_storedFOV", m_storedFOV);
			ser.Value("curFOV", curFOV);
		}
		else
		{
			float storedFOV = 0.0f;
			float curFOV = 0.0f;
			ser.Value("m_storedFOV", storedFOV);
			ser.Value("curFOV", curFOV);

			// if we're currently active, restore first
			if(m_storedFOV > 0.0f)
			{
				if (pCVar)
					pCVar->Set(m_storedFOV);
				m_storedFOV = 0.0f;
			}

			m_storedFOV = storedFOV;
			if (m_storedFOV > 0.0f && curFOV > 0.0f && pCVar)
				pCVar->Set(curFOV);
		}
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		ICVar* pCVar = gEnv->pConsole->GetCVar("cl_fov");
		if (pCVar == 0)
			return;

		switch (event)
		{
		case eFE_Initialize:
			if (m_storedFOV > 0.0f)
			{
				pCVar->Set(m_storedFOV);
				m_storedFOV = 0.0f;
			}
			break;

		case eFE_Activate:
			// get fov
			if (IsPortActive(pActInfo, EIP_GetFOV))
				ActivateOutput(pActInfo, EOP_CurFOV, pCVar->GetFVal());

			// set fov (store backup if not already done)
			if (IsPortActive(pActInfo, EIP_SetFOV))
			{
				if (m_storedFOV <= 0.0f)
					m_storedFOV = pCVar->GetFVal();
				pCVar->Set(GetPortFloat(pActInfo, EIP_SetFOV));
			}
			if (IsPortActive(pActInfo, EIP_ResetFOV))
			{
				if (m_storedFOV > 0.0f)
				{
					pCVar->Set(m_storedFOV);
					m_storedFOV = 0.0f;
				}
			}
			break;
		}
	}

	float m_storedFOV;
};


//////////////////////////////////////////////////////////////////////////

class CFlowNode_ActorVisualDetector : public CFlowBaseNode<eNCT_Instanced>, public IEntityEventListener
{
public:
	CFlowNode_ActorVisualDetector( SActivationInfo * pActInfo ) 
	: m_enabled( false )
	, m_entitiesOnView( 0 )
	, m_observerEntityId( 0 )
	{
		m_actInfo = *pActInfo;
	}

	~CFlowNode_ActorVisualDetector() 
	{
		Disable();
	}

	enum EInPorts
	{
		INP_ENABLE = 0,
		INP_DISABLE,
		INP_OBSERVER_FOV,
		INP_SIGHT_RANGE,
		INP_ENTITY_TO_LOOK_FOR,
	};

	enum EOutPorts
	{
		OUT_SEEN_ENTITY,
		OUT_NOT_SEEN,
	};

	void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	IFlowNodePtr Clone(SActivationInfo* pActInfo)
	{
		return new CFlowNode_ActorVisualDetector(pActInfo);
	}

	void Serialize( SActivationInfo * pActInfo, TSerialize ser )
	{
		ser.Value( "enabled", m_enabled ); // no need to call Disable() first when reading, because eFE_Initialize is always triggered before reading.

		if (ser.IsReading())
		{
			m_actInfo = *pActInfo;
			if (m_enabled)
				Enable();
		}
	}

	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_config[] = 
		{
			InputPortConfig_Void( "enable", _HELP("Trigger to enable the visual detection") ),
			InputPortConfig_Void( "disable", _HELP("Trigger to disable the visual detection") ),
			InputPortConfig<float>( "observerFOV", 20.f, _HELP("Field of View, In degrees") ),
			InputPortConfig<float>( "sightRange", 50.f, _HELP("Max sight range") ),
			InputPortConfig<EntityId>( "entityToLookFor", 0, _HELP("If not specified, it looks for any actor") ),
			{0}
		};
		static const SOutputPortConfig out_config[] = 
		{
			OutputPortConfig<EntityId>( "seenEntity", _HELP("Id of the entity that has been detected.") ),
			OutputPortConfig<SFlowSystemVoid>( "notSeen", _HELP("Triggered when no entity is visible anymore.") ),
			{0}
		};
		config.nFlags |= EFLN_TARGET_ENTITY;
		config.pInputPorts = in_config;
		config.pOutputPorts = out_config;
		config.SetCategory(EFLN_APPROVED);
		config.sDescription = _HELP("Sets a visibility detector for actors\nThe Node's entity is only used to provide position and orientation, it can be any entity type.");
	}

	///...................................................................
	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		switch (event)
		{
			case eFE_Initialize:
				m_actInfo = *pActInfo;
				Disable();
				break;

			case eFE_Activate:
			{
				if (IsPortActive( &m_actInfo, INP_ENABLE ))
				{
					Enable();
				}
				if (IsPortActive( &m_actInfo, INP_DISABLE ))
				{
					Disable();
				}
			}
			break;
		}
	}

	///...................................................................
	void Enable()
	{
		Disable();
		IEntity* pObserverEntity = m_actInfo.pEntity;
		if (!pObserverEntity)
			return;

		m_observerEntityId = pObserverEntity->GetId();
		stack_string visionIdName = pObserverEntity->GetName();
		visionIdName += ".Vision";
		IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
		m_visionId = pVisionMap->CreateVisionID( visionIdName );

		ObserverParams observerParams;
		observerParams.factionsToObserveMask = ~0u;
		observerParams.entityId = m_observerEntityId;

		const float fovCos = cosf( DEG2RAD( GetPortFloat( &m_actInfo, INP_OBSERVER_FOV ) ) );
		observerParams.fovCos = fovCos;
		observerParams.callback = functor( *this, &CFlowNode_ActorVisualDetector::CallBackViewChanged );

		observerParams.typeMask = Player;
		EntityId entityToLookFor = GetPortEntityId( &m_actInfo, INP_ENTITY_TO_LOOK_FOR );
		if (entityToLookFor!=gEnv->pGame->GetIGameFramework()->GetClientActor()->GetEntityId())
			observerParams.typeMask |= AliveAgent | General;

		observerParams.skipList[ 0 ] = pObserverEntity->GetPhysics();
		observerParams.skipListSize = pObserverEntity->GetPhysics() ? 1 : 0;

		{
			IEntity* pEntityParent = pObserverEntity->GetParent();
			while (pEntityParent && observerParams.skipListSize<ObserverParams::MaxSkipListSize)
			{
				IPhysicalEntity* pPhysics = pEntityParent->GetPhysics();
				if (pPhysics)
				{
					observerParams.skipList[ observerParams.skipListSize ] = pPhysics;
					observerParams.skipListSize++;
				}
				pEntityParent = pEntityParent->GetParent();
			}
		}

		observerParams.eyePosition = pObserverEntity->GetWorldPos();
		observerParams.eyeDirection = pObserverEntity->GetForwardDir().GetNormalized();
		observerParams.sightRange = GetPortFloat( &m_actInfo, INP_SIGHT_RANGE );

		m_entitiesOnView = 0;
		m_enabled = true;
		pVisionMap->RegisterObserver( m_visionId, observerParams );
		gEnv->pEntitySystem->AddEntityEventListener( m_observerEntityId, ENTITY_EVENT_XFORM, this );
	}


	///...................................................................
	void Disable()
	{
		if (m_enabled)
		{
			m_enabled = false;

			if (gEnv->pAISystem)
				gEnv->pAISystem->GetVisionMap()->UnregisterObserver( m_visionId );

			if (gEnv->pEntitySystem)
				gEnv->pEntitySystem->RemoveEntityEventListener( m_observerEntityId, ENTITY_EVENT_XFORM, this );

			m_visionId = VisionID();
		}
	}


	///.......callback from the VisionMap............................................................
	void CallBackViewChanged( const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible )
	{
		if (!m_enabled)
			return;

		EntityId entityToLookFor = GetPortEntityId( &m_actInfo, INP_ENTITY_TO_LOOK_FOR );
		if ( entityToLookFor==0 || entityToLookFor==observableParams.entityId )
		{
			if ( visible )
			{
				ActivateOutput( &m_actInfo, OUT_SEEN_ENTITY, observableParams.entityId );
				m_entitiesOnView++;
			}
			else
			{
				m_entitiesOnView--;
				if (entityToLookFor!=0 || m_entitiesOnView==0)  // the first check should not be needed...but i dont trust the visionmap!
					ActivateOutput( &m_actInfo, OUT_NOT_SEEN, true );
			}
		}
	}

	//////////////////////////////////////////////////////////////////////////
	// IEntityEventListener
	virtual void OnEntityEvent( IEntity *pEntity, SEntityEvent &event )
	{
		if (m_enabled && event.event==ENTITY_EVENT_XFORM)
		{
			if (m_observerEntityId == pEntity->GetId())
			{
				ObserverParams observerParams;
				observerParams.eyePosition = pEntity->GetWorldPos();
				observerParams.eyeDirection = pEntity->GetForwardDir().GetNormalized();
				gEnv->pAISystem->GetVisionMap()->ObserverChanged( m_visionId, observerParams, eChangedPosition | eChangedOrientation );
			}
		}
	}


	private:
		bool			m_enabled;
		uint32		m_entitiesOnView;
		VisionID	m_visionId;
		EntityId  m_observerEntityId;
		SActivationInfo m_actInfo;
};



//////////////////////////////////////////////////////////////////////////

class CFlowNode_PlayerOnPickUpAmmo : public CFlowBaseNode<eNCT_Instanced>, public IPlayerEventListener
{
	enum
	{
		INP_ENABLE = 0,
		INP_DISABLE,
		INP_AMMOTYPE
	};
	enum
	{
		OUT_PICKEDUP = 0
	};

public:
	CFlowNode_PlayerOnPickUpAmmo( SActivationInfo * pActInfo ) 
	: m_actInfo(*pActInfo)
	, m_enabled(false)
	{
	}

	~CFlowNode_PlayerOnPickUpAmmo()
	{
		Disable();
	}

	IFlowNodePtr Clone(SActivationInfo *pActInfo)
	{
		return new CFlowNode_PlayerOnPickUpAmmo(pActInfo);
	}


	void Serialize(SActivationInfo* pActivationInfo, TSerialize ser)
	{
		ser.Value("enabled", m_enabled);
		if (ser.IsReading() && m_enabled)
		{
			Enable();
		}
	}


	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "enable", _HELP("Trigger to enable the node") ),
			InputPortConfig_Void( "disable", _HELP("Trigger to disable the node") ),
			InputPortConfig<string>( "Ammo", _HELP("The node will only react to this type of ammo. Empty = any ammo. (only actual pickable ammos such as arrows will work with this node, however)" ), _HELP("Ammo"), _UICONFIG("enum_global:ammos")),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig_AnyType("picked", _HELP("triggered when the specified type of ammo is pickedup" )),
			{0}
		};

		config.sDescription = _HELP("triggers when the especified ammo is picked up by the local player (picking up is NOT just taking from ammoboxes or similar.) ");
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		m_actInfo = *pActInfo;
		switch (event)
		{
			case eFE_Initialize:
				Disable();
				break;

			case eFE_Activate:
			{
				if (IsPortActive( &m_actInfo, INP_ENABLE ))
				{
					Enable();
				}
				if (IsPortActive( &m_actInfo, INP_DISABLE ))
				{
					Disable();
				}
				break;
			}
		}
	}


	void Enable()
	{
		CPlayer* pPlayer = GetLocalPlayer();
		if (pPlayer)
		{
			pPlayer->RegisterPlayerEventListener( this );
			m_enabled = true;
		}
	}


	void Disable()
	{
		CPlayer* pPlayer = GetLocalPlayer();
		if (pPlayer)
		{
			pPlayer->UnregisterPlayerEventListener( this );
			m_enabled = false;
		}
	}

	CPlayer* GetLocalPlayer()
	{
		CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (pLocalActor && pLocalActor->IsPlayer() )  
			return static_cast<CPlayer*>(pLocalActor);
		else
			return NULL;
	}


	// IPlayerEventListener
	void OnPickedUpPickableAmmo(IActor* pActor, IEntityClass* pAmmoType, int count)
	{
		if (m_enabled)
		{
			const string& ammoClassName = GetPortString( &m_actInfo, INP_AMMOTYPE );
			if (ammoClassName.empty() || ammoClassName==pAmmoType->GetName())
			{
				ActivateOutput( &m_actInfo, OUT_PICKEDUP, true);
			}
		}
	}
	// IPlayerEventListener


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}
	SActivationInfo m_actInfo;
	bool						m_enabled;
};


//////////////////////////////////////////////////////////////////////////

class CFlowNode_ActorOnDeath : public CFlowBaseNode<eNCT_Instanced>, public IGameRulesKillListener
{
	enum
	{
		INP_ENABLE = 0,
		INP_DISABLE,
		INP_AMMOTYPE
	};
	enum
	{
		OUT_VICTIM = 0,
		OUT_KILLER
	};

public:
	CFlowNode_ActorOnDeath( SActivationInfo * pActInfo ) 
		: m_actInfo(*pActInfo)
		, m_enabled(false)
		, m_ammoClassId(0)
	{
		m_pendingDeaths.reserve( 5 );
	}

	~CFlowNode_ActorOnDeath()
	{
		Disable();
	}

	IFlowNodePtr Clone(SActivationInfo *pActInfo)
	{
		return new CFlowNode_ActorOnDeath(pActInfo);
	}


	void Serialize(SActivationInfo* pActivationInfo, TSerialize ser)
	{
		ser.Value("enabled", m_enabled);
		ser.Value("pendingDeaths", m_pendingDeaths);
		if (ser.IsReading() && m_enabled)
		{
			Enable();
		}
	}


	void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig in_ports[] = 
		{
			InputPortConfig_Void( "enable", _HELP("Trigger to enable the node") ),
			InputPortConfig_Void( "disable", _HELP("Trigger to disable the node") ),
			InputPortConfig<string>( "Ammo", _HELP("The node will only react when an actor is killed with this type of ammo. Empty = any ammo." ), _HELP("Ammo"), _UICONFIG("enum_global:ammos")),
			{0}
		};

		static const SOutputPortConfig out_ports[] = 
		{
			OutputPortConfig<EntityId>("victim", _HELP("entityID of the killed actor" )),
			OutputPortConfig<EntityId>("killer", _HELP("entityID of the killer actor" )),
			{0}
		};

		config.sDescription = _HELP("triggers when an actor dies.");
		config.pInputPorts = in_ports;
		config.pOutputPorts = out_ports;
		config.SetCategory(EFLN_APPROVED);
	}

	void ProcessEvent( EFlowEvent event, SActivationInfo *pActInfo )
	{
		m_actInfo = *pActInfo;
		switch (event)
		{
		case eFE_Initialize:
			Disable();
			break;

		case eFE_Activate:
			{
				if (IsPortActive( pActInfo, INP_ENABLE ))
				{
					Enable();
				}
				if (IsPortActive( pActInfo, INP_DISABLE ))
				{
					Disable();
				}
				break;
			}

		case eFE_Update:
			{
				uint32 size = m_pendingDeaths.size();
				if (size>0)
				{
					const TDeathInfo &info = m_pendingDeaths.back();
					ActivateOutput( pActInfo, OUT_VICTIM, info.victimId );
					ActivateOutput( pActInfo, OUT_KILLER, info.killerId );
					m_pendingDeaths.pop_back();
					size--;
				}
				if (size==0)
					m_actInfo.pGraph->SetRegularlyUpdated( pActInfo->myID, false );
			}
		}
	}


	void Enable()
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			const string& ammo = GetPortString( &m_actInfo, INP_AMMOTYPE );
			bool isValidClass = g_pGame->GetIGameFramework()->GetNetworkSafeClassId( m_ammoClassId, ammo.c_str() );
			if (!isValidClass)
				m_ammoClassId = 0;

			pGameRules->RegisterKillListener( this );
			m_enabled = true;
			m_pendingDeaths.clear();
		}
	}


	void Disable()
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			pGameRules->UnRegisterKillListener( this );
		}
		m_enabled = false;
		m_pendingDeaths.clear();
	}

	// IGameRulesKillListener
	void OnEntityKilledEarly(const HitInfo &hitInfo)
	{
	}
	void OnEntityKilled(const HitInfo &hitInfo)
	{
		if (m_ammoClassId!=0 && m_ammoClassId!=hitInfo.projectileClassId)
			return;

		TDeathInfo info;
		info.killerId = hitInfo.shooterId;
		info.victimId = hitInfo.targetId;
		m_pendingDeaths.push_back( info );
		m_actInfo.pGraph->SetRegularlyUpdated( m_actInfo.myID, true );
	}
	// ~IGameRulesKillListener


	virtual void GetMemoryUsage(ICrySizer * s) const
	{
		s->Add(*this);
	}

	struct TDeathInfo
	{
		void Serialize( TSerialize ser )
		{
			ser.Value("victimId", victimId);
			ser.Value("killerId", killerId);
		}

		EntityId victimId;
		EntityId killerId;
	};


	SActivationInfo					m_actInfo;
	std::vector<TDeathInfo>	m_pendingDeaths;	
	uint16									m_ammoClassId;
	bool										m_enabled;
};



REGISTER_FLOW_NODE("Game:ActorSensor",	CFlowNode_ActorSensor);
REGISTER_FLOW_NODE("Game:DifficultyLevel",	CFlowNode_DifficultyLevel);
REGISTER_FLOW_NODE("Camera:OverrideFOV",	CFlowNode_OverrideFOV);
REGISTER_FLOW_NODE("Actor:VisualDetector", CFlowNode_ActorVisualDetector );
REGISTER_FLOW_NODE("Actor:PlayerOnPickUpAmmo",	CFlowNode_PlayerOnPickUpAmmo);
REGISTER_FLOW_NODE("Actor:OnDeath",	CFlowNode_ActorOnDeath);

#undef GetPlayer

