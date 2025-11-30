/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id: ReplayHologram.cpp$
$DateTime$
Description: A replay entity spawned during KillCam replay

-------------------------------------------------------------------------
History:
- 03/19/2010 09:15:00: Created by Martin Sherburn

*************************************************************************/

#include "StdAfx.h"
#include "ReplayHologram.h"
#include "RecordingSystem.h"
#include "HUD/HUDEventWrapper.h"
#include "GameRules.h"
#include "TeamVisualizationManager.h"

//------------------------------------------------------------------------
CReplayHologram::CReplayHologram()
	: m_pAnimContext(NULL)
	, m_pActionController(NULL)
	, m_pAnimDB(NULL)
{
}

//------------------------------------------------------------------------
CReplayHologram::~CReplayHologram()
{
}

//------------------------------------------------------------------------
void CReplayHologram::PostInit(IGameObject *pGameObject)
{
	RegisterEvent( ENTITY_EVENT_PREPHYSICSUPDATE, true );

	GetGameObject()->EnableUpdateSlot(this, 0);
}

//------------------------------------------------------------------------
void CReplayHologram::Release()
{
	GetGameObject()->EnablePrePhysicsUpdate( ePPU_Never );
	DeleteActionController();
	m_hologramGameEffect.Release();
	SHUDEventWrapper::OnRemoveObjective(GetEntityId());
	delete this;
}

//------------------------------------------------------------------------
void CReplayHologram::Update(SEntityUpdateContext& ctx, int updateSlot)
{
}

//------------------------------------------------------------------------
void CReplayHologram::ShowHologramIcon()
{
	// NOTE: This isn't currently working in KillCam because the HUD is hidden...
	SHUDEventWrapper::OnNewObjective(GetEntityId(), EGRMO_FriendlyHolo);
}

//------------------------------------------------------------------------
void CReplayHologram::Initialise()
{
	REPLAY_EVENT_GUARD

	GetGameObject()->EnablePrePhysicsUpdate( ePPU_Always );
	
	SHologramGameEffectParams hologramInitParams;
	hologramInitParams.entityId = GetEntityId();
	hologramInitParams.replay = true;

	m_hologramGameEffect.Initialise(&hologramInitParams);
	m_hologramGameEffect.SetActive(true);

	float shutdownTime = m_hologramGameEffect.GetShutdownMaxTime();
	if (m_timeSinceSpawn < shutdownTime)
	{
		float frac = m_timeSinceSpawn / shutdownTime;
		m_hologramGameEffect.Startup(frac);
	}

	InitActionController();

	// Disable First Person Slot.
	GetGameObject()->DisableUpdateSlot(this, 0);
}

//------------------------------------------------------------------------
void CReplayHologram::InitiateFlicker()
{
	m_hologramGameEffect.ApplyInterference();
}

//------------------------------------------------------------------------
void CReplayHologram::ShutdownEffect()
{
	m_hologramGameEffect.Shutdown();
}

//------------------------------------------------------------------------
void CReplayHologram::SetTeam(const int8 team, const bool isFriendly)
{
	m_hologramGameEffect.SetTeamNum(team);

	if(isFriendly)
	{
		// Only show the icon if the hologram is friendly
		ShowHologramIcon();
	}

	if(CTeamVisualizationManager* pTeamVisManager = g_pGame->GetGameRules()->GetTeamVisualizationManager())
	{
		pTeamVisManager->RefreshTeamMaterial(GetEntity(), true, isFriendly);
	}
}

void CReplayHologram::SetModel(const char* pModelName)
{
	bool bNeedsToLoad = true;
	if(ICharacterInstance* pCharInst = GetEntity()->GetCharacter(0))
	{
		bNeedsToLoad = (strcmp(pCharInst->GetFilePath(),pModelName)!=0);
	}
	if(bNeedsToLoad)
	{
		GetEntity()->LoadCharacter(0, pModelName);
	}
	UpdateCharacter();
}

void CReplayHologram::ProcessEvent( SEntityEvent &event )
{
	switch (event.event)
	{
	case ENTITY_EVENT_DONE:
	case ENTITY_EVENT_RETURNING_TO_POOL:
		{
			DeleteActionController();
		}
		break;
	case ENTITY_EVENT_PREPHYSICSUPDATE:
		{
			if (m_pActionController)
			{
				const float frameTime = gEnv->pTimer->GetFrameTime();
				m_pActionController->Update(frameTime);
			}
		}
		break;
	}
}

IComponent::ComponentEventPriority CReplayHologram::GetEventPriority(const int eventID) const
{
	return ENTITY_PROXY_USER;
}

void CReplayHologram::InitActionController()
{
	if(!m_pActionController)
	{
		IMannequin& mannSys = gEnv->pGame->GetIGameFramework()->GetMannequinInterface();
		IAnimationDatabaseManager& adbManager = mannSys.GetAnimationDatabaseManager();
		if(m_pAnimDB = adbManager.Load("Animations/Mannequin/ADB/playerAnims3P.adb"))
		{
			if(const SControllerDef *pContDef = adbManager.LoadControllerDef("Animations/Mannequin/ADB/PlayerControllerDefs.xml"))
			{
				DeleteActionController();

				m_pAnimContext = new SAnimationContext(*pContDef);
				m_pActionController = mannSys.CreateActionController(GetEntity(), *m_pAnimContext);

				UpdateCharacter();
			}
		}
	}
}

void CReplayHologram::DeleteActionController()
{
	SAFE_RELEASE(m_pActionController);
	SAFE_DELETE(m_pAnimContext);
	m_itemList.OnActionControllerDeleted();
}

void CReplayHologram::ApplyMannequinEvent( const struct SMannHistoryItem &mannEvent, float animTime )
{
	switch(mannEvent.type)
	{
	case SMannHistoryItem::Fragment:
		{
			if(m_pActionController)
			{
				m_pActionController->Queue(*new CReplayObjectAction(mannEvent.fragment, mannEvent.tagState, mannEvent.optionIdx, mannEvent.trumpsPrevious, 3));
			}
		}
		break;
	case SMannHistoryItem::Tag:
		{
			if(m_pAnimContext)
			{
				m_pAnimContext->state = mannEvent.tagState;
			}
		}
		break;
	}
}

void CReplayHologram::UpdateCharacter()
{
	if(	ICharacterInstance* pCharacter = GetEntity()->GetCharacter(0))
	{
		ISkeletonAnim* pSkeletonAnim = pCharacter->GetISkeletonAnim();
		if(pSkeletonAnim)
		{
			pSkeletonAnim->SetAnimationDrivenMotion(1);
		}

		if(m_pActionController)
		{
			// Update the Scope Contexts for 1P and 3P.
			const int scopeContext1P = m_pActionController->GetContext().controllerDef.m_scopeContexts.Find("Char1P");
			if(scopeContext1P>=0)
			{
				m_pActionController->ClearScopeContext(scopeContext1P);
			}
			const int scopeContext3P = m_pActionController->GetContext().controllerDef.m_scopeContexts.Find("Char3P");
			if(scopeContext3P>=0 && m_pAnimDB)
			{
				m_pActionController->SetScopeContext(scopeContext3P, *GetEntity(), pCharacter, m_pAnimDB);
			}
		}
	}
}

void CReplayHologram::AddItem( const EntityId itemId )
{
	m_itemList.AddItem(itemId);
}

