#include "StdAfx.h"
#include "BehaviorTreeNodes_Game.h"
#include "BehaviorTree/IBehaviorTree.h"
#include "BehaviorTree/Action.h"
#include "XMLAttrReader.h"
#include "Actor.h"
#include "IGameFramework.h"
#include "IAgent.h"
#include "IAIActor.h"
#include "../Agent.h"
#include "Weapon.h"
#include "IAIObject.h"

#ifdef _DEBUG
#define INCLUDE_HEAVYSHOOTMORTAR_DEBUG_CODE
#endif

//#pragma optimize("", off)
//#pragma inline_depth(0)

namespace BehaviorTree
{

	class HeavyShootMortar : public Action
	{
	private:
		// TargetType dictionary ------------------------------------------
		enum ETargetType
		{
			Target,
			RefPoint,
			Unknown,
		};

		enum EFireMode
		{
			Charge = 0,
			BurstMortar,
			FireModeLast,
		};

		struct Dictionaries
		{
			CXMLAttrReader<ETargetType> target;
			CXMLAttrReader<EFireMode>   fireMode;

			Dictionaries()
			{
				target.Reserve(2);
				target.Add("Target", Target);
				target.Add("RefPoint", RefPoint);

				fireMode.Reserve(2);
				fireMode.Add("Charge", Charge);
				fireMode.Add("BurstMortar", BurstMortar);
			}
		};
		static Dictionaries s_dictionaries;
		// ----------------------------------------------------------------

	public:
		struct RuntimeData : public IWeaponEventListener
		{
			bool        shootingFinished;
			bool        shouldSignalAttemptShootingMortar;
			bool        canUseMortar;
			EntityId    weaponListenerId;
			EntityId    heavyEntityIdToReset;
			CTimeValue  startTime;
			EFireMode   fireMode;

			RuntimeData()
				: shootingFinished(false)
				, shouldSignalAttemptShootingMortar(true)
				, canUseMortar(true)
				, weaponListenerId(0)
				, heavyEntityIdToReset(0)
				, startTime(0.0f)
				, fireMode(Charge)
			{
			}

			~RuntimeData()
			{
				if(weaponListenerId)
				{
					RemoveWeaponListenerFromWeaponId(weaponListenerId);
					weaponListenerId = 0;
				}
			}

			void RemoveWeaponListenerFromWeaponId( EntityId weaponId )
			{
				IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem( weaponId );
				if (IWeapon* pWeapon = pItem ? pItem->GetIWeapon() : NULL)
				{
					RemoveWeaponListener(pWeapon);
				}
			}

			void AddWeaponListener(const EntityId weaponId)
			{
				IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem( weaponId );
				if (IWeapon* pWeapon = pItem ? pItem->GetIWeapon() : NULL)
				{
					if (weaponListenerId != 0)
					{
						RemoveWeaponListener(GetWeaponFromId(weaponListenerId));
						weaponListenerId = weaponId;
					}

					pWeapon->AddEventListener(this, "HeavyShootMortar");				
				}
			}

			void RemoveWeaponListener( IWeapon* pWeapon )
			{
				if (pWeapon)
				{
					pWeapon->RemoveEventListener(this);
					weaponListenerId = 0;
					weaponListenerId;
				}
			}

			//------------------  IWeaponEventListener
			virtual void OnShoot(IWeapon *pWeapon, EntityId shooterId, EntityId ammoId, IEntityClass* pAmmoType,
				const Vec3 &pos, const Vec3 &dir, const Vec3 &vel)
			{
				if(fireMode == Charge)
					shootingFinished = true;
			}
			virtual void OnStartFire(IWeapon *pWeapon, EntityId shooterId) {}
			virtual void OnFireModeChanged(IWeapon *pWeapon, int currentFireMode) {}
			virtual void OnStopFire(IWeapon *pWeapon, EntityId shooterId) {}
			virtual void OnStartReload(IWeapon *pWeapon, EntityId shooterId, IEntityClass* pAmmoType) {}
			virtual void OnEndReload(IWeapon *pWeapon, EntityId shooterId, IEntityClass* pAmmoType) {}
			virtual void OnSetAmmoCount(IWeapon *pWeapon, EntityId shooterId) {}
			virtual void OnOutOfAmmo(IWeapon *pWeapon, IEntityClass* pAmmoType) {}
			virtual void OnReadyToFire(IWeapon *pWeapon) {}
			virtual void OnPickedUp(IWeapon *pWeapon, EntityId actorId, bool destroyed){}
			virtual void OnDropped(IWeapon *pWeapon, EntityId actorId) {}
			virtual void OnMelee(IWeapon* pWeapon, EntityId shooterId) {}
			virtual void OnStartTargetting(IWeapon *pWeapon) {}
			virtual void OnStopTargetting(IWeapon *pWeapon) {}
			virtual void OnSelected(IWeapon *pWeapon, bool selected)
			{
				if (!selected)
					RemoveWeaponListener(pWeapon);
			}
			virtual void OnEndBurst(IWeapon *pWeapon, EntityId shooterId)
			{
				if(fireMode == BurstMortar)
					shootingFinished = true;
			}
			//------------------  ~IWeaponEventListener

		private:
			IWeapon* GetWeaponFromId( EntityId entityId )
			{
				IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem( entityId );

				return pItem ? pItem->GetIWeapon() : NULL;
			}
		};

		HeavyShootMortar() 
			: m_timeout(.0f)
			, m_aimingTimeBeforeShooting(1.0f)
			, m_minAllowedDistanceFromTarget(10.0f)
			, m_target(Target)
			, m_fireMode(Charge)
		{}

		virtual ~HeavyShootMortar()
		{

		}

		virtual LoadResult LoadFromXml(const XmlNodeRef& xml, const LoadContext& context) OVERRIDE
		{
			s_dictionaries.target.Get(xml, "to", m_target, false);

			s_dictionaries.fireMode.Get(xml, "firemode", m_fireMode, false);

			m_timeout = 5.0f;
			xml->getAttr("timeout", m_timeout);	

			m_aimingTimeBeforeShooting = 1.0f;
			xml->getAttr("aimingTimeBeforeShooting", m_aimingTimeBeforeShooting);

			m_minAllowedDistanceFromTarget = 10.0f;
			xml->getAttr("minAllowedDistanceFromTarget", m_minAllowedDistanceFromTarget);
			
			assert(m_aimingTimeBeforeShooting < m_timeout);
			if(m_aimingTimeBeforeShooting >= m_timeout)
			{
				ErrorReporter(*this, context).LogError("aimingTimeBeforeShooting cannot be smaller than the global timeout.");
				return LoadFailure;
			}

			m_shootChild = CreateChildShootNodeForMortar(context);

			return LoadSuccess;
		}

	protected:
		virtual void OnInitialize(const UpdateContext& context) OVERRIDE
		{
			RuntimeData& runtimeData = GetRuntimeData<RuntimeData>(context);

			runtimeData.fireMode = static_cast<EFireMode>(m_fireMode);
			runtimeData.startTime = gEnv->pTimer->GetFrameStartTime();
			runtimeData.shootingFinished = false;
			runtimeData.shouldSignalAttemptShootingMortar = true;
			runtimeData.canUseMortar = CanUseMortar(context);
			if(runtimeData.canUseMortar)
			{
				// Avoid even starting aiming if we can't use the mortar
				SetHeavyStateBeforeShootinWithMortar(context, runtimeData);
			}
		}
		// ------------------------------------------------------------------------------------------------------------------------

		virtual void OnTerminate(const UpdateContext& context) OVERRIDE
		{
			m_shootChild->Terminate(context);
			ResetHeavyStateAfterShootingWithMortar(context);
		}
		// ------------------------------------------------------------------------------------------------------------------------

		virtual Status Update(const UpdateContext& context) OVERRIDE
		{
			RuntimeData& runtimeData = GetRuntimeData<RuntimeData>(context);

			if(!runtimeData.canUseMortar)
				return Failure;

			if(!IsAimingTimeEnded(context, runtimeData))
				return Running;

			if(IsTimeoutReached(runtimeData))
				return Failure;

			if(runtimeData.shootingFinished)
			{
				SendSignal(context.entityId, SIGNALFILTER_GROUPONLY, "OnMortarUsedInGroup");
				return Success;
			}

			if(runtimeData.shouldSignalAttemptShootingMortar)
			{
				SendSignal(context.entityId, SIGNALFILTER_SENDER, "OnAttemptingShootingMortar");
				runtimeData.shouldSignalAttemptShootingMortar = false;
			}

			Status childStatus = m_shootChild->Tick(context);
			return childStatus;
		}

	private:

		bool CanUseMortar(const UpdateContext& context)
		{
			const Agent agent(context.entityId);
			if(agent.IsValid())
			{
				if(const IAIObject* pAttentionTarget = agent.GetAttentionTarget())
				{
					const Vec3 attentionTargetPosition = pAttentionTarget->GetPos();
					const Vec3& heavyPosition = agent.GetEntityPos();
					const float minAllowedDistanceSq = sqr(m_minAllowedDistanceFromTarget);
					if(Distance::Point_PointSq(attentionTargetPosition, heavyPosition) >= minAllowedDistanceSq)
					{
						const Vec3 up(.0f, .0f, 1.0f);
						const Vec3 heavyOffset(.0f, .0f, .5f);
						return !IsClynderCollidingWithWorldInLookingDirection(agent.GetEntity(), 
							agent.GetViewDir(), heavyPosition + heavyOffset, up, 2.0f, 2.0f);
					}
				}
			}

			return false;
		}

		bool IsClynderCollidingWithWorldInLookingDirection(const IEntity* pHeavy, const Vec3& viewDir,
			const Vec3 &pos, const Vec3 &dir, const float cylinderRadius, const float cylinderHeight)
		{
			IPhysicalEntity* pIgnore = NULL;

			primitives::cylinder cylinder;
			cylinder.r = cylinderRadius;
			cylinder.axis = dir;
			cylinder.hh = cylinderHeight;
			cylinder.center = pos + dir.normalized()*cylinder.hh;

#ifdef INCLUDE_HEAVYSHOOTMORTAR_DEBUG_CODE
			static const bool s_debug = false; 
			if(s_debug)
			{
				IPersistantDebug* persistentDebug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
				persistentDebug->Begin("Melee", false);
				persistentDebug->AddCylinder(cylinder.center, cylinder.axis,
					cylinder.r, cylinder.hh, Col_Red, 1.0f);
			}
#endif

			float fIntersectionsNumber = 0.0f;
			geom_contact *contacts;
			intersection_params params;
			params.bStopAtFirstTri = false;
			params.bNoBorder = true;
			params.bNoAreaContacts = true;
			fIntersectionsNumber = gEnv->pPhysicalWorld->PrimitiveWorldIntersection(primitives::cylinder::type, &cylinder, Vec3(ZERO), 
				ent_rigid|ent_sleeping_rigid|ent_independent|ent_static|ent_terrain|ent_water, &contacts, 0,
				geom_colltype_foliage|geom_colltype_player, &params, 0, 0, &pIgnore, pIgnore?1:0);

			int totalIntersections = (int)fIntersectionsNumber;
			geom_contact *currentContact = contacts;

			for (int i = 0; i < totalIntersections; i++)
			{
				geom_contact *contact = currentContact;
				if (contact)
				{
					IPhysicalEntity *pCollider = gEnv->pPhysicalWorld->GetPhysicalEntityById(contact->iPrim[0]);
					if (pCollider)
					{
						IEntity *pEntity = gEnv->pEntitySystem->GetEntityFromPhysics(pCollider);
						if (pEntity == NULL || pEntity == pHeavy)
						{
							++currentContact;
							continue;
						}

						Vec3 directionToCollidedEntity = pos - pEntity->GetPos();
						directionToCollidedEntity.Normalize();
						if(directionToCollidedEntity.dot(viewDir) >= cosf(DEG2RAD(45)))
							return true;
					}
				}
				++currentContact;
			}

			return false;
		}

		bool IsAimingTimeEnded(const UpdateContext& context, const RuntimeData& runtimeData)
		{
			CTimeValue currentTime = gEnv->pTimer->GetFrameStartTime();
			CTimeValue timeDifference = currentTime - runtimeData.startTime;
			const float runningTime = currentTime.GetDifferenceInSeconds(runtimeData.startTime);
			return m_aimingTimeBeforeShooting < runningTime;
		}

		bool IsTimeoutReached(const RuntimeData& runtimeData)
		{
			CTimeValue currentTime = gEnv->pTimer->GetFrameStartTime();
			const float runningTime = currentTime.GetDifferenceInSeconds(runtimeData.startTime);
			return m_timeout < runningTime;
		}

		void SetHeavyStateBeforeShootinWithMortar(const UpdateContext& context, RuntimeData& runtimeData)
		{
			CActor* pHeavy = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(context.entityId);
			IF_UNLIKELY(!pHeavy)
				return;

			SelectHeavyMortar(*pHeavy, runtimeData);
			pHeavy->DisableHitReactions();
			
			Agent agent(context.entityId);
			if (agent.IsValid())
			{
				IPipeUser* pipeUser = CastToIPipeUserSafe(agent.GetAIObject());
				pipeUser->AllowLowerBodyToTurn(false);
				pipeUser->SetFireMode(FIREMODE_AIM);
			}
			ModifySmartObjectStates(context.entityId, "UsingMortar");
		}

		void ResetHeavyStateAfterShootingWithMortar(const UpdateContext& context)
		{
			CActor* pHeavy = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(context.entityId);
			IF_UNLIKELY(!pHeavy)
				return;

			SelectHeavyMinigun(*pHeavy);
			pHeavy->EnableHitReactions();

			IEntity* pEntity = pHeavy->GetEntity();
			assert(pEntity);

			Agent agent(context.entityId);
			if (agent.IsValid())
			{
				IPipeUser* pipeUser = CastToIPipeUserSafe(agent.GetAIObject());
				pipeUser->SetFireMode(FIREMODE_OFF);
				pipeUser->AllowLowerBodyToTurn(true);
			}

			ModifySmartObjectStates(context.entityId, "-UsingMortar");
		}

		void SendSignal(const EntityId entityId, ESignalFilter signalFilter, const char* signalName)
		{
			IF_UNLIKELY(!signalName)
				return;

			if ( IAISystem* pAISystem = gEnv->pAISystem )
			{
				if (IEntity* entity = gEnv->pEntitySystem->GetEntity(entityId))
				{
					if (IAIObject* aiObject = entity->GetAI())
					{
						pAISystem->SendSignal(signalFilter, AISIGNAL_DEFAULT, signalName, aiObject);
					}
				}				
			}
		}

		INodePtr CreateChildShootNodeForMortar(const LoadContext& context)
		{
			stack_string xmlNodeDescription;
			xmlNodeDescription.Format("<Shoot at=\"%s\" fireMode=\"Forced\" stance=\"Stand\" duration=\"9999\"/>",
				s_dictionaries.target.GetFirstRecordName(m_target));
			XmlNodeRef shootChild = gEnv->pSystem->LoadXmlFromBuffer(xmlNodeDescription.c_str(),
				xmlNodeDescription.size());
			return context.nodeFactory.CreateNodeFromXml(shootChild, context);
		}

		void SelectHeavyMortar(CActor& heavy, RuntimeData& runtimeData)
		{
			heavy.SelectItemByName("Heavy_mortar", true);
			
			EntityId mortarId = heavy.GetCurrentItemId();
			CWeapon* pMortar = heavy.GetWeapon(mortarId);
			IF_UNLIKELY(!pMortar)
				return;

			runtimeData.AddWeaponListener(mortarId);
			pMortar->SetCurrentFireMode(s_dictionaries.fireMode.GetFirstRecordName(runtimeData.fireMode));
		}

		void SelectHeavyMinigun(CActor& heavy)
		{			
			heavy.SelectItemByName("Heavy_minigun", true);
		}

		void ModifySmartObjectStates(const EntityId entityId, const char* smartObjectStates)
		{
			if ( IAISystem* pAISystem = gEnv->pAISystem )
			{
				if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId))
				{					
					pAISystem->GetSmartObjectManager()->ModifySmartObjectStates(pEntity, smartObjectStates);
				}
			}
		}

		float        m_timeout;
		float        m_aimingTimeBeforeShooting;
		float        m_minAllowedDistanceFromTarget;
		ETargetType  m_target;
		EFireMode	 m_fireMode;

		INodePtr    m_shootChild;
	};

	HeavyShootMortar::Dictionaries HeavyShootMortar::s_dictionaries;
}

void RegisterHeavyBehaviorTreeNodes()
{
	using namespace BehaviorTree;
	assert( gEnv->pAISystem->GetIBehaviorTreeManager() );

	IBehaviorTreeManager& manager = *gEnv->pAISystem->GetIBehaviorTreeManager();

	REGISTER_BEHAVIOR_TREE_NODE(manager, HeavyShootMortar);
}