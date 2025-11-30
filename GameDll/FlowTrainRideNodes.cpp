#include "StdAfx.h"

#include <IFlowSystem.h>
#include "Nodes/G2FlowBaseNode.h"

#include "Player.h"
#include "PlayerStateEvents.h"



class CFlowNode_TrainSequence
	: public CFlowBaseNode< eNCT_Singleton >
{
	enum INPUTS
	{
		eInputPort_Enable,
		eInputPort_Disable,
		eInputPort_TargetEntityId,
		eInputPort_TeleportToTargetOnEnable,
	};

public:
	CFlowNode_TrainSequence( SActivationInfo* pActInfo )
		: m_targetEntityId( 0 )
	{
	}


	~CFlowNode_TrainSequence()
	{
	}


	virtual void GetMemoryUsage( ICrySizer* s ) const
	{
		s->Add( *this );
	}


	virtual void GetConfiguration( SFlowNodeConfig& config )
	{
		static const SInputPortConfig inPorts[] = 
		{
			InputPortConfig_Void( "Enable" ),
			InputPortConfig_Void( "Disable" ),
			InputPortConfig< EntityId >( "TargetEntity" ),
			InputPortConfig< bool >( "TeleportToTargetOnEnable", true ),
			{ 0 }
		};

		static const SOutputPortConfig outPorts[] = 
		{
			{ 0 }
		};

		config.pInputPorts = inPorts;
		config.pOutputPorts = outPorts;
		config.sDescription = _HELP( "" );
		config.SetCategory( EFLN_APPROVED );
	}


	virtual void ProcessEvent( EFlowEvent event, SActivationInfo* pActInfo )
	{
		switch( event )
		{
		case eFE_Activate:
			if ( IsPortActive( pActInfo, eInputPort_Enable ) )
			{
				Enable( pActInfo );
			}
			else if ( IsPortActive( pActInfo, eInputPort_Disable ) )
			{
				Disable( pActInfo );
			}
			break;
		}
	}

	void Enable( SActivationInfo* pActInfo )
	{
		m_targetEntityId = GetPortEntityId( pActInfo, eInputPort_TargetEntityId );
		if ( GetPortBool( pActInfo, eInputPort_TeleportToTargetOnEnable ) )
		{
			TeleportPlayer();
		}

		CPlayer* pPlayer = GetLocalPlayer();
		IF_UNLIKELY ( ! pPlayer )
		{
			return;
		}

		const SStateEventTrainRideSequence stateEventTrainSequence( true );
		pPlayer->StateMachineHandleEventMovement( stateEventTrainSequence );
	}


	void Disable( SActivationInfo* pActInfo )
	{
		m_targetEntityId = 0;

		CPlayer* pPlayer = GetLocalPlayer();
		IF_UNLIKELY ( ! pPlayer )
		{
			return;
		}

		const SStateEventTrainRideSequence stateEventTrainSequence( false );
		pPlayer->StateMachineHandleEventMovement( stateEventTrainSequence );
	}


	void TeleportPlayer()
	{
		CPlayer* pPlayer = GetLocalPlayer();
		IF_UNLIKELY ( ! pPlayer )
		{
			return;
		}

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity( m_targetEntityId );
		IF_UNLIKELY ( ! pEntity )
		{
			return;
		}

		// Make sure to un-hide the player to activate physics before teleporting
		pPlayer->GetEntity()->Hide(false);

		const Quat entityWorldRotation = pEntity->GetWorldRotation();
		const Vec3 entityWorldPosition = pEntity->GetWorldPos();

		IEntity* pPlayerEntity = pPlayer->GetEntity();
		CRY_ASSERT( pPlayerEntity );

		pPlayerEntity->SetPos( entityWorldPosition );
		pPlayer->SetViewRotation( entityWorldRotation );
	}


	CPlayer* GetLocalPlayer() const
	{
		CActor* pLocalActor = static_cast< CActor* >( g_pGame->GetIGameFramework()->GetClientActor() );
		return ( pLocalActor && pLocalActor->IsPlayer() ) ? static_cast< CPlayer* >( pLocalActor ) : NULL;
	}

	EntityId m_targetEntityId;
};


REGISTER_FLOW_NODE( "Crysis3:TrainSequence", CFlowNode_TrainSequence );