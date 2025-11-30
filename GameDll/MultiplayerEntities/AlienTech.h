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

#ifndef __ALIENTECH_H__
#define __ALIENTECH_H__

#include "PerkManager.h"
#include "Audio/AudioSignalPlayer.h"
#include <CryFixedArray.h>
#include "AlienTechManager.h"
#include "GameRules.h"

#define ALIEN_TECH_MAX_SPAWN_PARTS	16

class CAlienTech : public CGameObjectExtensionHelper<CAlienTech, IGameObjectExtension, 2>
{
public:
	CAlienTech();

	// IGameObjectExtension
	virtual bool Init(IGameObject *pGameObject);
	virtual void InitClient(int channelId);
	virtual void PostInit(IGameObject *pGameObject) {}
	virtual void PostInitClient(int channelId) {}
	virtual void Release();
	virtual void FullSerialize(TSerialize ser) {};
	virtual bool NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags) { return true; }
	virtual void PostSerialize() {}
	virtual void SerializeSpawnInfo(TSerialize ser) {}
	virtual ISerializableInfoPtr GetSpawnInfo() { return 0; }
	virtual void Update(SEntityUpdateContext &ctx, int updateSlot);
	virtual void PostUpdate(float frameTime) {}
	virtual void PostRemoteSpawn() {}
	virtual void HandleEvent(const SGameObjectEvent& details) {}
	virtual void ProcessEvent(SEntityEvent& details);
	virtual void SetChannelId(uint16 id) {}
	virtual void SetAuthority(bool auth) {}
	virtual void GetMemoryUsage(ICrySizer *pSizer) const;
	virtual bool ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params );
	virtual void PostReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params ) {}
	virtual bool GetEntityPoolSignature( TSerialize signature );
	//~IGameObjectExtension

	void ResetAttachments();
	void SetHighlightChildren(const bool highlightChildren);

	struct SAttachChildParams
	{
		SAttachChildParams()
		{
			m_childId=0;
			m_classIndex=0;
			m_partIndex=0;
			m_attachedToBone=false;
		}

		void SerializeWith(TSerialize ser)
		{
			ser.Value("localTranslate", m_localTranslation, 'vHPs');
			ser.Value("localAngles", m_localAngles, 'pHAn');
			ser.Value("childId", m_childId, 'eid');


			if (ser.IsWriting())
			{
				CRY_ASSERT_MESSAGE(m_classIndex <= 15, "class index is only serialised via ui4. This value is out of range!");
				CRY_ASSERT_MESSAGE(m_partIndex <= 15, "part index is only serialised via ui4. This value is out of range!");
				CryLog("SAttachChildParams::SerializeWith() writing child=%s; attachedToBone=%d; classIndex=%d; partIndex=%d", g_pGame->GetGameRules()->GetEntityName(m_childId), m_attachedToBone, m_classIndex, m_partIndex);
			}
			ser.Value("classIndex", m_classIndex, 'ui4');
			ser.Value("partIndex", m_partIndex, 'ui4');
			ser.Value("attachedToBone", m_attachedToBone, 'bool');
				
			if (ser.IsReading())
			{
				CryLog("SAttachChildParams::SerializeWith() reading child=%s; attachedToBone=%d; classIndex=%d; partIndex=%d", g_pGame->GetGameRules()->GetEntityName(m_childId), m_attachedToBone, m_classIndex, m_partIndex);
			}
		}

		Vec3 m_localTranslation;
		Vec3 m_localAngles;
		EntityId m_childId;

		int m_classIndex;
		int m_partIndex;
		bool m_attachedToBone;
	};

	struct SDetachChildParams
	{
		void SerializeWith(TSerialize ser)
		{
			ser.Value("childId", m_childId, 'eid');
		}

		EntityId m_childId;
	};
	
	typedef struct SChildData
	{
		EntityId m_entityId;
		int m_classIndex;
		int m_partIndex;
		bool m_attachedToBone;
		bool m_isAttached;

		SChildData()
		{
			m_entityId=0;
			m_classIndex=-1;
			m_partIndex=-1;
			m_attachedToBone=false;
			m_isAttached=false;
		}
	} SChildData;

	DECLARE_CLIENT_RMI_NOATTACH(ClAttachChild, SAttachChildParams, eNRT_ReliableOrdered);
	DECLARE_CLIENT_RMI_NOATTACH(ClDetachChild, SDetachChildParams, eNRT_ReliableOrdered);

	//void AttachingChildPartToParent(IEntity *inParent, IEntity *inChild, bool inAttachedToBone);
	void AttachingChildPartToParent(IEntity *inParent, IEntity *inChild, int inClassIndex, int inPartIndex, bool inAttachedToBone);
	void DetachingChildPartFromParent(IEntity *inChild);

	void RemoveAllChildren();
	void ShowHideAllChildren(bool bShow);
#ifndef _RELEASE
	void DebugUpdate();
#endif
	const SChildData *FindConstChildDataForEntityId(EntityId inEntityId);
	
private:
	void HighlightChild(CPlayer* pClientPlayer, IEntity* pChildEntity, const bool highlight);

	bool m_bChildrenHighlighted;
	bool m_bWaitingForClientPlayer;

	typedef CryFixedArray<SChildData, ALIEN_TECH_MAX_SPAWN_PARTS> TChildArray;

	TChildArray m_children;

	SChildData *FindChildDataForEntityId(EntityId inEntityId, int *outIndex=NULL);
	void SetupAttachChildParamsForChild(SAttachChildParams &ioParams, const SChildData &inChildData);
};

#endif // __ALIENTECH_H__

