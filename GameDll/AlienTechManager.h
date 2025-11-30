/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Manager to control the alien tech entities - pod / spear

-------------------------------------------------------------------------
History:
- 30/08/2011 : Created by Colin Gulliver

*************************************************************************/

#ifndef __ALIENTECH_MANAGER_H__
#define __ALIENTECH_MANAGER_H__

#if _MSC_VER > 1000
# pragma once
#endif

#include "CryFixedString.h"
#include <vector>

class CAlienTech;

class CAlienTechManager : public IEntityEventListener
{
public:
	typedef CryFixedStringT<32> TFixedString32;
	typedef CryFixedStringT<64> TFixedString64;
	typedef CryFixedStringT<128> TFixedString128;

	enum EPartType
	{
		ePT_Invalid,
		ePT_Geometry,
		ePT_Character,
		ePT_Entity,
	};

	struct SPart
	{
		SPart()
			: m_pClass(NULL)
			, m_attachPos(ZERO)
			, m_attachAngles(Quat::CreateIdentity())
			, m_type(ePT_Invalid)
			, m_setupFunc(NULL)
			, m_spawnMaxPerGame(0)
			, m_spawnWeighting(0)
			, m_spawnCountThisGame(0)
		{}

		IEntityClass *m_pClass;
		Vec3 m_attachPos;
		Quat m_attachAngles;
		TFixedString128 m_path;
		TFixedString32 m_helperName;
		EPartType m_type;
		HSCRIPTFUNCTION m_setupFunc;
		uint8 m_spawnMaxPerGame;
		uint8 m_spawnWeighting;
		uint8 m_spawnCountThisGame;
	};

	typedef std::vector<SPart> TPartVec;

	enum eTechInstanceState
	{
		eTIS_Hidden,
		eTIS_Active,
		eTIS_Detached,		//All child entities has been detached, but the last one detached still exists in the game world
		eTIS_Reset,				//The last detached child has been destroyed, and we are now waiting to reset the alien tech
		eTIS_Removed,
	};

	struct SInstance
	{
		SInstance() : m_entityId(0), m_state(eTIS_Hidden)	{	}

		AABB m_spawnExclusionAABB;
		float m_fResetStartTime;
		EntityId m_entityId;
		EntityId m_lastRemovedChildEntityId;
		uint16 m_spawnWeighting;
		bool m_bCanBeRemovedOrReset;	//Removed if m_fResetStartTime == 0.f, otherwise reset to initial state
		eTechInstanceState m_state;
	};
	typedef std::vector<SInstance> TInstanceVec;

	struct STechEntityClass
	{
		TPartVec m_parts;
		TInstanceVec m_instances;
		IEntityClass *m_pClass;
		TBitfield m_gameModesExclusionList;
		float m_resetAttachmentsTime;
		uint32 m_instanceSpawnWeighting;
		uint16 m_totalSpawnWeighting;
		uint8 m_spawnMinOptionalParts;
		uint8 m_spawnMaxOptionalParts;
		bool m_bGameModeClass;
		bool m_bHighlightChildren;
		bool m_bResetOnceUsed; //Rather than being removed once used up, the alien tech will be queued to be reset
		bool m_bDeadCeph;
		bool m_bActive;
	};

	typedef std::vector<STechEntityClass> TTechEntityVec;
	typedef std::vector<IMaterial*> TCachedMaterialList;

	struct SSpawnWaveParameters
	{
		SSpawnWaveParameters() : m_minTime(0.f), m_maxTime(0.f), m_timeRemaining(0.f), m_minCount(0), m_maxCount(0), m_spawnCount(0) {}

		float m_minTime;
		float m_maxTime;
		float m_timeRemaining;
		uint8 m_minCount;
		uint8 m_maxCount;
		uint8 m_spawnCount;
	};

	CAlienTechManager();

	void AttachChildPartToParent(SPart *inPart, IEntity *inParent, IEntity *inChild);
	void AttachChildPartToParent(int inClassIndex, int inPartIndex, CAlienTech *inParentAlienTech, IEntity *inChild);
	void DetachChildPartFromParent(CAlienTech *inParentAlienTech, IEntity *inChild);
	void InitialiseAlienTech( EntityId entityId, CAlienTech *inAlienTechParent );
	void InitialiseAlienTech(IEntity *pEntity, int classIdx, CAlienTech *inAlienTechParent);
	void RegisterAlienTech(IEntity *pEntity);
	bool GetInitialisingClassAndPart(int &classIndex, int &partIndex);
	void InitialiseFromClassAndPart(IEntity *pEntity, int classIndex, int partIndex);
	void ScheduleEntityRemovalOrReset(IEntity *pEntity, EntityId childId);
	void ResetEntity(EntityId entityId);

	void OnLoadingLevel();
	void OnUnloadLevel();
	void OnGameRulesSetup(const char *pGameRulesName);
	void OnInGameUpdate( float fFrameTime );
	void InitClient(int channelId);

	const TTechEntityVec *GetClassTypes() const { return &m_techEntityTypes; }
	void SelectAndPrecacheTech();
	void ForceActivateEntity(EntityId entityId);

	void ClUpdateEntity(EntityId entityId, uint8 state);

	bool IsTechEntity(IEntity* pEntity) const;

	// IEntityEventListener
	virtual void OnEntityEvent( IEntity *pEntity,SEntityEvent &event );
	// ~IEntityEventListener

	CAlienTech *FindParentAlienTechFromChildEntity( IEntity *pChildEntity );

private:
	void ResetEntity(IEntity *pEntity, int classIdx);

	int	 GetTechClassIdx(const IEntity * pEntity) const;

	void LoadClasses(bool bRegisterClasses);
	void LoadFromXml(XmlNodeRef xmlRoot, bool bRegisterClass);
	void LoadPart(XmlNodeRef xmlRoot, SPart &outPart);
	void LoadPart_Geometry(XmlNodeRef xmlRoot, SPart &outPart);
	void LoadPart_Character( XmlNodeRef xmlRoot, SPart &outPart );
	void LoadPart_Entity(XmlNodeRef xmlRoot, SPart &outPart);
	void ConfigureEntityPart(IEntity *pEntity, HSCRIPTFUNCTION configFunc);

	bool FindEntityDetails(IEntity *pEntity, STechEntityClass **pOutClass, SInstance **pOutInstance, bool& outHighlightChildren);
	bool FindResettableParentEntityDetails(IEntity *pChildEntity, SInstance **pOutInstance);

	void SetEntityState(EntityId entityId, const eTechInstanceState newState);
	void SetEntityState(IEntity *pEntity, STechEntityClass *pClass, SInstance *pInstance, const bool highlightChildren, const eTechInstanceState newState);

	void RemoveEntity(EntityId entityId);
	void RemoveEntity(IEntity *pEntity, SInstance *pInstance, const bool highlightChildren);

	void HighlightChildren(IEntity *pEntity, const bool highlight);
	void OnDetachedResettableEntityRemoved(IEntity* pEntity);

	void CacheMaterial(const char * pMaterialName, IScriptTable * pProperties);
	void ClearCachedMaterials();
	SPart *GetPartFromClassAndPartIndex(CAlienTech *inParentAlienTech, int inClassIndex, int inPartIndex);

#ifndef _RELEASE
	static void CmdReloadXml(IConsoleCmdArgs *pArgs);
	static void OnShowAllChanged(ICVar *pCVar);
#endif

	TTechEntityVec m_techEntityTypes;
	TCachedMaterialList m_cachedMaterials;

	int m_initialisingClassIndex;
	int m_initialisingPartIndex;
	int m_numRemovableEntities;
	TBitfield m_currentGameMode;

	float m_fTimeToCheckForEntityRemoval;
};

#endif //__ALIENTECH_MANAGER_H__
