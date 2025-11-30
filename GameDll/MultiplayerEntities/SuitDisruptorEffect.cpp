/*************************************************************************
  Crytek Source File.
  Copyright (C), Crytek Studios, 2010.
 -------------------------------------------------------------------------
  $Id$
  $DateTime$
  Description: Version of the suit disruptor that can be placed in the editor
  
 -------------------------------------------------------------------------
  History:
  - 06:05:2010: Created by Colin Gulliver

*************************************************************************/

#include "StdAfx.h"
#include "SuitDisruptorEffect.h"
#include "GameRules.h"
#include "Player.h"
#include "Effects/GameEffects/HudInterferenceGameEffect.h"

namespace SDE
{
	void RegisterEvent( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		const int eventID = eCGE_SetTeam;
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		gameObject.RegisterExtForEvents(&goExt, &eventID, 1);
	}
}

//------------------------------------------------------------------------
CSuitDisruptorEffect::CSuitDisruptorEffect()
{
	m_disruptorParams.m_fEffectTimerLength = 0.5f;
	m_disruptorParams.m_fRangeSqr = 150.f;
	m_disruptorParams.m_fMaxDrainAmount = 30.f;
	m_disruptorParams.m_fMaxSpeedMultiplier = 0.7f;
	m_disruptorParams.m_fMaxInterferenceMultiplier = 1.f;

	m_bAffectAllTeams = false;

	m_suitDisruptorPlayer.SetSignal("SuitDisruptorPulse");
}

//------------------------------------------------------------------------
bool CSuitDisruptorEffect::Init(IGameObject *pGameObject)
{
	SetGameObject(pGameObject);
  
	if (!GetGameObject()->BindToNetwork())
	{
		return false;
	}

	m_disruptorParams.m_pRadiusEffect = gEnv->pParticleManager->FindEffect("perk_fx.suit_disruptor.area_effect", "CSuitDisruptorEffect::Init");
	if (m_disruptorParams.m_pRadiusEffect)
	{
		m_disruptorParams.m_pRadiusEffect->AddRef();
	}

  m_suitDisruptorPlayer.Play(GetEntityId());

	return true;
}

//------------------------------------------------------------------------
void CSuitDisruptorEffect::PostInit(IGameObject *pGameObject) 
{
  Reset();
	SDE::RegisterEvent( *this, *pGameObject );
  GetGameObject()->ForceUpdate(true);
  GetGameObject()->ForceUpdateExtension(this, 0);
  GetGameObject()->EnableUpdateSlot(this, 0);
}

//------------------------------------------------------------------------
void CSuitDisruptorEffect::Release()
{
	m_suitDisruptorPlayer.Stop(GetEntityId());

	CPlayer *pLocalActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if (pLocalActor)
	{
		SuitDisruptorUtils::ResetSuitDisruptor(m_disruptorParams, pLocalActor);
	}

	SAFE_RELEASE(m_disruptorParams.m_pRadiusEffect);

	delete this;
}

//------------------------------------------------------------------------
bool CSuitDisruptorEffect::Reset()
{
  SmartScriptTable props;
  IScriptTable* pScriptTable = GetEntity()->GetScriptTable();
  if(!pScriptTable || !pScriptTable->GetValue("Properties", props))
    return false;

  props->GetValue("fPulseInterval", m_disruptorParams.m_fEffectTimerLength);
  props->GetValue("fDrainRange", m_disruptorParams.m_fRangeSqr);
  props->GetValue("fDrainMultiplier", m_disruptorParams.m_fMaxDrainAmount);
  props->GetValue("fSpeedMultiplier", m_disruptorParams.m_fMaxSpeedMultiplier);
  props->GetValue("fInterferenceMultiplier", m_disruptorParams.m_fMaxInterferenceMultiplier);
  props->GetValue("bAffectAllTeams", m_bAffectAllTeams);

  m_disruptorParams.m_fRangeSqr *= m_disruptorParams.m_fRangeSqr;

  return true;
}

//------------------------------------------------------------------------
bool CSuitDisruptorEffect::NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags )
{
	if (aspect == eEA_GameServerStatic)
	{
		ser.Value("teamId", m_disruptorParams.m_teamId, 'team');
    GetGameObject()->EnableUpdateSlot(this, 0);
	}

	return true;
}

//------------------------------------------------------------------------
void CSuitDisruptorEffect::ProcessEvent(SEntityEvent& event)
{
  switch(event.event)
  {
    case ENTITY_EVENT_XFORM:
    case ENTITY_EVENT_LEVEL_LOADED : 
    case ENTITY_EVENT_RESET : Reset();
      break;
  }
}

//------------------------------------------------------------------------
void CSuitDisruptorEffect::HandleEvent(const SGameObjectEvent& event)
{
	if (!m_bAffectAllTeams)
	{
	  switch (event.event)
	  {
	    case eCGE_SetTeam:
			{
				const STeamChangeInfo * teamChangeInfo = (const STeamChangeInfo *)event.param;
				m_disruptorParams.m_teamId = teamChangeInfo->newTeamNum;
				CHANGED_NETWORK_STATE(this, eEA_GameServerStatic);
		    break;
			}
		}
  }
}

//------------------------------------------------------------------------
void CSuitDisruptorEffect::Update(SEntityUpdateContext &ctx, int updateSlot)
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_GAME);

	const Matrix34 &worldTM = GetEntity()->GetWorldTM();

	if (gEnv->bServer)
	{
		const Vec3 worldPos = worldTM.GetTranslation();
		IActorIteratorPtr actorIt = g_pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
		while (IActor *pActor = actorIt->Next())
		{
			if (pActor->IsPlayer())
			{
				CPlayer *pPlayer = static_cast<CPlayer*>(pActor);
				SuitDisruptorUtils::UpdateSuitDisruptor(m_disruptorParams, pPlayer, ctx.fFrameTime, worldPos);
			}
		}
	}
	else
	{
		CPlayer *pLocalActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (pLocalActor)
		{
			SuitDisruptorUtils::UpdateSuitDisruptor(m_disruptorParams, pLocalActor, ctx.fFrameTime, worldTM.GetTranslation());
		}
	}
	SuitDisruptorUtils::UpdatePulse(m_disruptorParams, ctx.fFrameTime, worldTM);
}

//------------------------------------------------------------------------
void CSuitDisruptorEffect::GetMemoryUsage(ICrySizer *pSizer) const
{
	pSizer->Add(*this);
}

//------------------------------------------------------------------------
bool CSuitDisruptorEffect::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	SDE::RegisterEvent( *this, *pGameObject );
	ResetGameObject();
	CRY_ASSERT_MESSAGE(false, "CSuitDisruptorEffect::ReloadExtension not implemented");
	
	return false;
}
