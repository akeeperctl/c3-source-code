/*************************************************************************
  Crytek Source File.
  Copyright (C), Crytek Studios, 2011.
 -------------------------------------------------------------------------
  $Id$
  $DateTime$
  Description: Alien tech class (pod / spear)
  
 -------------------------------------------------------------------------
  History:
  - 30:08:2011: Created by Colin Gulliver

*************************************************************************/

#include "StdAfx.h"
#include "AlienTech.h"
#include "AlienTechManager.h"
#include "Player.h"

#ifndef _RELEASE
#include "Utility/CryWatch.h"
#endif

CAlienTech::CAlienTech() : m_bChildrenHighlighted(false), m_bWaitingForClientPlayer(false)
{

}

//------------------------------------------------------------------------
bool CAlienTech::Init(IGameObject *pGameObject)
{
	SetGameObject(pGameObject);

	if (!GetGameObject()->BindToNetwork())
	{
		return false;
	}

	if(gEnv->IsEditor())
		g_pGame->GetAlienTechManager()->InitialiseAlienTech(GetEntityId(), this);
	else
		g_pGame->GetAlienTechManager()->RegisterAlienTech(GetEntity());	

	return true;
}

//------------------------------------------------------------------------
void CAlienTech::SetupAttachChildParamsForChild(SAttachChildParams &ioParams, const SChildData &inChildData)
{
	CryLog("CAlienTech::SetupAttachChildParamsForChild() childEntity=%d (%s); attachedToBone=%d; classIndex=%d; partIndex=%d", inChildData.m_entityId, g_pGame->GetGameRules()->GetEntityName(inChildData.m_entityId), inChildData.m_attachedToBone, inChildData.m_classIndex, inChildData.m_partIndex);
	
	ioParams.m_classIndex = inChildData.m_classIndex;
	ioParams.m_partIndex = inChildData.m_partIndex;
	ioParams.m_childId = inChildData.m_entityId;
	ioParams.m_attachedToBone = inChildData.m_attachedToBone;
	
	if (!inChildData.m_attachedToBone)
	{
		IEntity *pChild = gEnv->pEntitySystem->GetEntity(inChildData.m_entityId);
		Matrix34 localTM = pChild->GetLocalTM();

		Ang3 angles = Ang3(localTM);

		ioParams.m_localAngles = Vec3(angles.x, angles.y, angles.z);
		ioParams.m_localTranslation = localTM.GetTranslation();
	}
}

//------------------------------------------------------------------------
void CAlienTech::InitClient( int channelId )
{
	CryLog("CAlienTech::InitClient() channelId=%d", channelId);

	const int numChildren = m_children.size();
	for (int i = 0; i < numChildren; ++ i)
	{
		const SChildData &childData = m_children[i];
		SAttachChildParams params;

		SetupAttachChildParamsForChild(params, childData);

		GetGameObject()->InvokeRMIWithDependentObject(ClAttachChild(), params, eRMI_ToClientChannel|eRMI_NoLocalCalls, childData.m_entityId, channelId);
	}
}

//------------------------------------------------------------------------
void CAlienTech::Release()
{
	delete this;
}

//------------------------------------------------------------------------
void CAlienTech::GetMemoryUsage(ICrySizer *pSizer) const
{
	pSizer->Add(*this);
}

//------------------------------------------------------------------------
bool CAlienTech::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	ResetGameObject();
	CRY_ASSERT(!"CAlienTech::ReloadExtension not implemented");
	return false;
}

//------------------------------------------------------------------------
bool CAlienTech::GetEntityPoolSignature( TSerialize signature )
{
	CRY_ASSERT(!"CAlienTech::GetEntityPoolSignature not implemented");
	return true;
}

//------------------------------------------------------------------------
const CAlienTech::SChildData *CAlienTech::FindConstChildDataForEntityId(EntityId inEntityId)
{
	const SChildData *pChildData = FindChildDataForEntityId(inEntityId);
	return pChildData;
}

CAlienTech::SChildData *CAlienTech::FindChildDataForEntityId(EntityId inEntityId, int *outIndex/*=NULL*/)
{
	SChildData *data = NULL;

	const int numChildren = m_children.size();
	for (int i = 0; i < numChildren; ++ i)
	{
		SChildData &childData = m_children[i];
		if (childData.m_entityId == inEntityId)
		{
			data = &childData;
			if (outIndex)
			{
				*outIndex = i;
			}
		}
	}

	return data;
}



//------------------------------------------------------------------------
void CAlienTech::ProcessEvent( SEntityEvent& details )
{
	switch (details.event)
	{
		case ENTITY_EVENT_DETACH:
		{
			IEntity* pEntity = GetEntity();
			const int childCount = pEntity->GetChildCount();
			EntityId childId = (EntityId) details.nParam[0];

			if (gEnv->bServer)
			{
				SDetachChildParams params;
				params.m_childId = childId;
				GetGameObject()->InvokeRMI(ClDetachChild(), params, eRMI_ToRemoteClients);
			}

			if(m_bChildrenHighlighted)
			{
				CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
				if(pClientPlayer)
				{
					IEntity *pChild = gEnv->pEntitySystem->GetEntity(childId);
					HighlightChild(pClientPlayer, pChild, false);
				}
				m_bChildrenHighlighted = childCount!=0;
			}
			break;
		}
		case 	ENTITY_EVENT_INVISIBLE:
			ShowHideAllChildren(false);
			break;
		case ENTITY_EVENT_VISIBLE:
			ShowHideAllChildren(true);
			break;
	}
}

//------------------------------------------------------------------------
void CAlienTech::ResetAttachments()
{
	const int numChildren = m_children.size();
	for (int i = 0; i < numChildren; ++ i)
	{
		const SChildData &childData = m_children[i];
		SAttachChildParams params;

		SetupAttachChildParamsForChild(params, childData);

		GetGameObject()->InvokeRMIWithDependentObject(ClAttachChild(), params, eRMI_ToRemoteClients, childData.m_entityId);
	}
}

void CAlienTech::SetHighlightChildren( const bool highlightChildren )
{
	if(m_bChildrenHighlighted != highlightChildren)
	{
		CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(pClientPlayer)
		{
			const int childCount = GetEntity()->GetChildCount();
			for(int i = 0; i < childCount; ++i)
			{
				IEntity* pChild = GetEntity()->GetChild(i);
				HighlightChild(pClientPlayer, pChild, highlightChildren);
			}
		}
		else if(!gEnv->IsDedicated()) //Late joiner - client player doesn't exist yet
		{
			m_bWaitingForClientPlayer = true;
			GetGameObject()->SetUpdateSlotEnableCondition(this, 0, eUEC_Always);
			GetGameObject()->EnableUpdateSlot(this, 0);
		}

		m_bChildrenHighlighted = highlightChildren;
	}
}

void CAlienTech::HighlightChild( CPlayer* pClientPlayer, IEntity* pChildEntity, const bool highlight )
{
	CRY_ASSERT(pClientPlayer && pChildEntity);
	const EPlayerPlugInEvent highlightEvent = highlight ? EPE_InteractiveEntityRegister : EPE_InteractiveEntityUnregister;
	pClientPlayer->SendPerkEvent(highlightEvent, pChildEntity);
}

void CAlienTech::Update( SEntityUpdateContext &ctx, int updateSlot )
{
	if(m_bWaitingForClientPlayer)
	{
		CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(pClientPlayer)
		{
			const int childCount = GetEntity()->GetChildCount();
			for(int i = 0; i < childCount; ++i)
			{
				IEntity* pChild = GetEntity()->GetChild(i);
				HighlightChild(pClientPlayer, pChild, m_bChildrenHighlighted);
			}

			m_bWaitingForClientPlayer = false;
			GetGameObject()->SetUpdateSlotEnableCondition(this, 0, eUEC_Never);
			GetGameObject()->DisableUpdateSlot(this, 0);
		}
	}
}

//------------------------------------------------------------------------
IMPLEMENT_RMI(CAlienTech, ClAttachChild)
{
	IEntity *pChild = gEnv->pEntitySystem->GetEntity(params.m_childId);
	if (pChild)
	{
		IEntity *pEntity = GetEntity();

		// this will call back into AttachingChildPartToParent() for us
		g_pGame->GetAlienTechManager()->AttachChildPartToParent(params.m_classIndex, params.m_partIndex, this, pChild);

		if (pEntity->IsHidden())
		{
			pChild->Hide(true);
		}
		else if(m_bChildrenHighlighted) //Attachments are already being highlighted, and we're adding a new one so highlight that as well
		{
			if(CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor()))
			{
				HighlightChild(pClientPlayer, pChild, true);
			}
		}

		if (!params.m_attachedToBone)
		{
			Quat rotation = Quat::CreateRotationXYZ(Ang3(params.m_localAngles));
			pChild->SetLocalTM(Matrix34::Create(pChild->GetScale(), rotation, params.m_localTranslation));
		}
	}
	else
	{
		CryLog("CAlienTech::ClAttachChild() %s (%u) failed to find child entity, id=%u", GetEntity()->GetName(), GetEntityId(), params.m_childId);
	}

	return true;
}

//------------------------------------------------------------------------
IMPLEMENT_RMI(CAlienTech, ClDetachChild)
{
	IEntity *pChild = gEnv->pEntitySystem->GetEntity(params.m_childId);
	if (pChild)
	{
		g_pGame->GetAlienTechManager()->DetachChildPartFromParent(this, pChild);

		if(m_bChildrenHighlighted)
		{
			CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
			HighlightChild(pClientPlayer, pChild, false);
		}
	}
	else
	{
		CryLog("CAlienTech::ClDetachChild() %s (%u) failed to find child entity, id=%u", GetEntity()->GetName(), GetEntityId(), params.m_childId);
	}

	if(GetEntity()->GetChildCount() == 0)
	{
		m_bChildrenHighlighted = false;
	}

	return true;
}

//------------------------------------------------------------------------
void CAlienTech::AttachingChildPartToParent(IEntity *inParent, IEntity *inChild, int inClassIndex, int inPartIndex, bool inAttachedToBone)
{
	CryLog("CAlienTech::AttachingChildPartToParent() inParent=%s; inChild=%s; inClassIndex=%d; inPartIndex=%d; inAttachedToBone=%d", inParent->GetName(), inChild->GetName(), inClassIndex, inPartIndex, inAttachedToBone);

	SChildData newData;
	newData.m_entityId = inChild->GetId();
	newData.m_attachedToBone = inAttachedToBone; 
	newData.m_classIndex = inClassIndex; 
	newData.m_partIndex = inPartIndex;
	newData.m_isAttached = true;

	m_children.push_back(newData);
}

//------------------------------------------------------------------------
void CAlienTech::DetachingChildPartFromParent(IEntity *inChild)
{
	EntityId childId = inChild->GetId();
	int childIndex=-1;
	CAlienTech::SChildData *pChildData = FindChildDataForEntityId(childId, &childIndex);
	CRY_ASSERT_MESSAGE(pChildData, "failed to find child data for child");
	if (pChildData)
	{
		pChildData->m_isAttached=false;

		// this has to be called for other players doing this action on the server then..
		if (gEnv->bServer && pChildData->m_attachedToBone)	// normally attached entities already call this RMI when picking up on the detached event.. perhaps could unify them all to here?
		{
			SDetachChildParams params;
			params.m_childId = pChildData->m_entityId;
			GetGameObject()->InvokeRMI(ClDetachChild(), params, eRMI_ToRemoteClients);
		}

		m_children.removeAt(childIndex);
	}

	int numChildrenAttached=0;
	int numChildren=m_children.size();
	for (int i=0; i<numChildren; i++)
	{
		if (m_children[i].m_isAttached)
		{
			numChildrenAttached++;
		}
	}
			
	if (numChildrenAttached == 0)
	{
		IEntity* pEntity = GetEntity();
		g_pGame->GetAlienTechManager()->ScheduleEntityRemovalOrReset(GetEntity(), childId);
	}
}

//------------------------------------------------------------------------
void CAlienTech::RemoveAllChildren()
{
	CryLog("CAlienTech::RemoveAllChildren()");

	const int numChildren = m_children.size();
	for (int i = 0; i < numChildren; ++ i)
	{
		const SChildData &childData = m_children[i];
		gEnv->pEntitySystem->RemoveEntity(childData.m_entityId);
	}
	
	// do we need to process all the bone attached children and detach them, or will the removeEntity handle this?
	GetEntity()->DetachAll();

	m_children.clear();
}

//------------------------------------------------------------------------
void CAlienTech::ShowHideAllChildren(bool bShow)
{
	CryLog("CAlienTech::ShowHideAllChildren() bShow=%d; Parent=%s", bShow, GetEntity()->GetName());

	const int numChildren = m_children.size();
	for (int i = 0; i < numChildren; ++ i)
	{
		const SChildData &childData = m_children[i];

		// only bone attached as normal entity attached entities seem to already reflect the visibility of their parent
		if (childData.m_attachedToBone)
		{
			IEntity *pChild = gEnv->pEntitySystem->GetEntity(childData.m_entityId);

			CryLog("CAlienTech::ShowHideAllChildren() %s child %s", bShow ? "showing" : "hiding", pChild ? pChild->GetName() : "NULL");
			if (pChild)
			{
				pChild->Invisible(!bShow);
			}
		}
	}
}

#ifndef _RELEASE
//------------------------------------------------------------------------
void CAlienTech::DebugUpdate()
{
	CGameRules *pGameRules = g_pGame->GetGameRules();

	int numChildren = m_children.size();
	for (int i=0; i<numChildren; i++)
	{
		SChildData &child = m_children[i];
		
		CryWatch("Parent: %s; Child: %s; attached=%d; toBone=%d classIndex=%d; partIndex=%d", GetEntity()->GetName(), pGameRules->GetEntityName(child.m_entityId), child.m_isAttached, child.m_attachedToBone, child.m_classIndex, child.m_partIndex);
	}
}
#endif
