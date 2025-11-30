/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id: ReplayPinger.h$
$DateTime$
Description: A replay pinger spawned during KillCam replay

-------------------------------------------------------------------------
History:
- 09/08/2011 : Created by Colin Gulliver

*************************************************************************/

#include "StdAfx.h"
#include "ReplayPinger.h"
#include "IAnimatedCharacter.h"
#include "Item.h"
#include "GameCVars.h"
#include <CryExtension/CryCreateClassInstance.h>
#include "Weapon.h"
#include "RecordingSystem.h"
#include "VehicleMovementWalker.h"

//------------------------------------------------------------------------
CReplayPinger::CReplayPinger()
	: m_headRotationJointId(0)
	, m_primaryWeaponId(0)
	, m_secondaryWeaponId(0)
	, m_pSkeletonPose(NULL)
	, m_pAnimatedCharacter(NULL)
	, m_weaponJointId(-1)
	, m_headRotation(ZERO)
	, m_headRotationRate(ZERO)
	, m_headRotationTarget(ZERO)
	, m_weaponRotation(ZERO)
	, m_weaponRotationRate(ZERO)
	, m_weaponRotationTarget(ZERO)
	, m_headRotationValid(false)
	, m_weaponRotationValid(false)
	, m_fragmentIdMouth(TAG_ID_INVALID)
	, m_pAnimContext(NULL)
	, m_pActionController(NULL)
	, m_pMouthAction(NULL)
{
	m_ReplayWeaponIds[0] = 0;
	m_ReplayWeaponIds[1] = 0;
}

//------------------------------------------------------------------------
CReplayPinger::~CReplayPinger()
{
}

//------------------------------------------------------------------------
void CReplayPinger::Release()
{
	DeleteActionController();

	IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	if(CWeapon* pWeapon = static_cast<CWeapon*>( pItemSystem->GetItem(m_ReplayWeaponIds[0]) ))
	{
		pWeapon->SetFiringLocator(NULL);
	}

	if(CWeapon* pWeapon = static_cast<CWeapon*>( pItemSystem->GetItem(m_ReplayWeaponIds[1]) ))
	{
		pWeapon->SetFiringLocator(NULL);
	}

	if(m_pAnimatedCharacter)
	{
		GetGameObject()->EnablePrePhysicsUpdate( ePPU_Never );
		GetGameObject()->ReleaseExtension("AnimatedCharacter");
		GetGameObject()->DeactivateExtension("AnimatedCharacter");
	}

	delete this;
}

void CReplayPinger::DeleteActionController()
{
	SAFE_RELEASE(m_pMouthAction);
	SAFE_RELEASE(m_pActionController);
	SAFE_DELETE(m_pAnimContext);
}

//------------------------------------------------------------------------
bool CReplayPinger::Init( IGameObject *pGameObject )
{
	bool bSuccess = CReplayObject::Init(pGameObject);

	CryCreateClassInstance("AnimationPoseModifier_OperatorQueue", m_poseModifierHead);
	CryCreateClassInstance("AnimationPoseModifier_OperatorQueue", m_poseModifierWeapon);

	return bSuccess;
}

//------------------------------------------------------------------------
void CReplayPinger::PostInit(IGameObject *pGameObject)
{
	RegisterEvent( ENTITY_EVENT_PREPHYSICSUPDATE, true );

	CReplayObject::PostInit(pGameObject);
}
//------------------------------------------------------------------------
void CReplayPinger::ProcessEvent(SEntityEvent &event)
{
	switch (event.event)
	{
	case ENTITY_EVENT_PREPHYSICSUPDATE:
		{
			if(m_pActionController && m_pAnimatedCharacter)
			{
				const float frameTime = event.fParam[0];
				IEntity* pEntity = GetEntity();

				if(pEntity->IsHidden())
					return;

				// Update Move Requests.
				SCharacterMoveRequest request;
				request.type = eCMT_Normal;
				request.velocity = m_playbackData.vel;
				if(fabs_tpl(m_playbackData.travelAngle)>0.001f)
					request.prediction.SetParam(eMotionParamID_TravelAngle, m_playbackData.travelAngle);
				if(fabs_tpl(m_playbackData.turnAngle)>0.001f)
					request.prediction.SetParam(eMotionParamID_TurnAngle, m_playbackData.turnAngle);

				// Apply Move Request.
				m_pAnimatedCharacter->AddMovement(request);

				m_pActionController->Update(frameTime);
			}
		}
		break;
	case ENTITY_EVENT_DONE:
		{
			DeleteActionController();
		}
		break;
	case ENTITY_EVENT_RETURNING_TO_POOL:
		{
			DeleteActionController();
		}
		break;
	}
}

IComponent::ComponentEventPriority CReplayPinger::GetEventPriority(const int eventID) const
{
	return( ENTITY_PROXY_USER );
}

//------------------------------------------------------------------------
void CReplayPinger::SetupActionController(const char *controllerDef, const char *animDB)
{
	if(controllerDef && animDB)
	{
		IMannequin& mannequinSys = gEnv->pGame->GetIGameFramework()->GetMannequinInterface();
		if(const IAnimationDatabase* pAnimDB = mannequinSys.GetAnimationDatabaseManager().Load(animDB))
		{
			if(const SControllerDef *pContDef = mannequinSys.GetAnimationDatabaseManager().LoadControllerDef(controllerDef))
			{
				DeleteActionController();

				m_pAnimContext = new SAnimationContext(*pContDef);
				m_pActionController = mannequinSys.CreateActionController(GetEntity(), *m_pAnimContext);
				m_fragmentIdMouth = pContDef->m_fragmentIDs.Find("PingerMouth");

				const int scopeContext = pContDef->m_scopeContexts.Find("Char3P");
				if(scopeContext>=0)
				{
					ICharacterInstance *pCharacter = GetEntity()->GetCharacter(0);
					m_pActionController->SetScopeContext(scopeContext, *GetEntity(), pCharacter, pAnimDB);
				}
			}
		}
	}
}

//------------------------------------------------------------------------
void CReplayPinger::ApplyMannequinEvent( const SMannHistoryItem &mannEvent, float animTime )
{
	switch(mannEvent.type)
	{
	case SMannHistoryItem::Fragment:
		{
			if(m_pActionController)
			{
				IAction* pAction = new CReplayObjectAction(mannEvent.fragment, mannEvent.tagState, mannEvent.optionIdx, mannEvent.trumpsPrevious, 3);
				if(mannEvent.fragment==m_fragmentIdMouth && !m_pMouthAction)
				{
					m_pMouthAction = pAction;
					m_pMouthAction->AddRef();
				}
				m_pActionController->Queue(*pAction);
			}
		}
		break;
	case SMannHistoryItem::Tag:
		if(m_pAnimContext)
		{
			m_pAnimContext->state = mannEvent.tagState;
		}
		break;
	}
}

//------------------------------------------------------------------------
void CReplayPinger::UpdateAimTarget( const Vec3 &aimTarget )
{
	m_headRotationTarget.Set(aimTarget.x, aimTarget.y, aimTarget.z);
	if(!m_headRotationValid)
	{
		m_headRotation = m_headRotationTarget;
		m_headRotationValid = true;
	}
}

//------------------------------------------------------------------------
void CReplayPinger::UpdateWeaponDirection( const Vec3& weaponDirection )
{
	m_weaponRotationTarget.Set(weaponDirection.x, weaponDirection.y, weaponDirection.z);
	if(!m_weaponRotationValid)
	{
		m_weaponRotation = m_weaponRotationTarget;
		m_weaponRotationValid = true;
	}
}

//------------------------------------------------------------------------
void CReplayPinger::UpdateAimTarget( const float dt )
{
	if(m_headRotationValid || m_weaponRotationValid)
	{
		static float rotBlendTime = 0.01f;

		IEntity& entity = *GetEntity();
		ISkeletonAnim& skel = *(entity.GetCharacter(0)->GetISkeletonAnim());

		// Set the final orientation of the head.
		if(m_headRotationValid)
		{
			IAnimationPoseModifierPtr modPtrHead = m_poseModifierHead;
			skel.PushPoseModifier(2, modPtrHead, "ReplayPinger");
			m_headRotation.z += (float)__fsel((m_headRotationTarget.z-m_headRotation.z)-gf_PI,gf_PI2,0.f);
			m_headRotation.z -= (float)__fsel((m_headRotation.z-m_headRotationTarget.z)-gf_PI,gf_PI2,0.f);
			SmoothCD(m_headRotation, m_headRotationRate, dt, m_headRotationTarget, rotBlendTime );
			m_poseModifierHead->PushOrientation(m_headRotationJointId, IAnimationOperatorQueue::eOp_Override, Quat::CreateRotationXYZ(m_headRotation));
		}

		// Set the final orientation of the weapon.
		if(m_weaponRotationValid)
		{
			IAnimationPoseModifierPtr modPtrWeapon = m_poseModifierWeapon;
			skel.PushPoseModifier(3, modPtrWeapon, "ReplayPinger");
			m_weaponRotation.z += (float)__fsel((m_weaponRotationTarget.z-m_weaponRotation.z)-gf_PI,gf_PI2,0.f);
			m_weaponRotation.z -= (float)__fsel((m_weaponRotation.z-m_weaponRotationTarget.z)-gf_PI,gf_PI2,0.f);
			SmoothCD(m_weaponRotation, m_weaponRotationRate, dt, m_weaponRotationTarget, rotBlendTime );
			m_poseModifierWeapon->PushOrientation(m_weaponJointId, IAnimationOperatorQueue::eOp_Override, Quat(entity.GetWorldTM()).GetInverted()*Quat::CreateRotationXYZ(m_weaponRotation));
		}
	}

}

//------------------------------------------------------------------------
void CReplayPinger::InitCharacterParams()
{
	if(!m_pActionController)
		return;

	m_pSkeletonPose = GetEntity()->GetCharacter(0)->GetISkeletonPose();

	if(m_pAnimatedCharacter = static_cast<IAnimatedCharacter*>(GetGameObject()->AcquireExtension("AnimatedCharacter")))
	{
		GetGameObject()->EnablePrePhysicsUpdate( ePPU_Always );

		m_pAnimatedCharacter->ResetState();
		m_pAnimatedCharacter->UpdateCharacterPtrs();
		m_pAnimatedCharacter->RequestPhysicalColliderMode(eColliderMode_Disabled, eColliderModeLayer_Game, "CVehicle::AttachPassengerScope");
	}
}


//------------------------------------------------------------------------
void CReplayPinger::SetBoneIds( int headBone, int weaponBone )
{
	m_headRotationJointId = headBone;
	m_weaponJointId = weaponBone;
}


//------------------------------------------------------------------------
void CReplayPinger::SetWeaponIds( EntityId primaryWeaponId, EntityId secondaryWeaponId )
{
	m_primaryWeaponId = primaryWeaponId;
	m_secondaryWeaponId = secondaryWeaponId;
}

//------------------------------------------------------------------------
bool CReplayPinger::IsOwnedWeapon( EntityId weaponId ) const
{
	return ((weaponId == m_primaryWeaponId) || (weaponId == m_secondaryWeaponId));
}

//------------------------------------------------------------------------
CReplayPinger * CReplayPinger::GetReplayPinger( IEntity* pEntity )
{
	if (pEntity)
	{
		if (CGameObject * pGameObject = (CGameObject*)pEntity->GetProxy(ENTITY_PROXY_USER))
		{
			return (CReplayPinger*)pGameObject->QueryExtension("ReplayPinger");
		}
	}
	return NULL;
}

bool CReplayPinger::GetFiringPos( EntityId weaponId, const IFireMode* pFireMode, Vec3& pos )
{
	const QuatT& boneLocal = m_pSkeletonPose->GetAbsJointByID(m_weaponJointId);

	QuatT entLoc(GetEntity()->GetWorldTM());
	QuatT boneWorld = entLoc * boneLocal;

	pos = boneWorld.t;
	return true;
}

bool CReplayPinger::GetFiringDir( EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos )
{
	const QuatT& boneLocal = m_pSkeletonPose->GetAbsJointByID(m_weaponJointId);

	QuatT entLoc(GetEntity()->GetWorldTM());
	QuatT boneWorld = entLoc * boneLocal;

	dir = boneWorld.GetColumn1();
	return true;
}

bool CReplayPinger::GetActualWeaponDir( EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos )
{
	return GetFiringDir(weaponId, pFireMode, dir, probableHit, firingPos);
}

bool CReplayPinger::GetFiringVelocity( EntityId weaponId, const IFireMode* pFireMode, Vec3& vel, const Vec3& firingDir )
{
	vel.zero();
	return true;
}

bool CReplayPinger::GetProbableHit( EntityId weaponId, const IFireMode* pFireMode, Vec3& hit )
{
	Vec3 pos;
	GetFiringPos(weaponId, pFireMode, pos);

	Vec3 dir;
	GetFiringDir(weaponId, pFireMode, dir, Vec3(), pos);

	hit = pos + (20.f * dir);
	return true;
}

void CReplayPinger::SetFiringLocator( EntityId weaponId )
{
	if(!m_ReplayWeaponIds[0])
	{
		m_ReplayWeaponIds[0] = weaponId;
		return;
	}
	else if(!m_ReplayWeaponIds[1])
	{
		m_ReplayWeaponIds[1] = weaponId;
		return;
	}
}

void CReplayPinger::UpdateLocation( IEntity& entity, const QuatT& location )
{
	entity.SetPosRotScale(location.t, location.q, entity.GetScale());
}

void CReplayPinger::UpdateMovementParams( const SRecording_PingerMovement::Data& movementData )
{
	if(!movementData.driver && m_playbackData.driver)
	{
		// Someone left the Pinger.
		if(m_pMouthAction)
		{
			m_pMouthAction->Stop();
			SAFE_RELEASE(m_pMouthAction);
		}
	}
	m_playbackData = movementData;
}





