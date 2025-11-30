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

#include "StdAfx.h"
#include "AlienTechManager.h"
#include "MultiplayerEntities/AlienTech.h"

#include "EntityUtility/EntityScriptCalls.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "ActorManager.h"
#include "Network/Lobby/SessionNames.h"
#include "Network/Lobby/GameLobby.h"
#include "Utility/CryDebugLog.h"
#include "Player.h"
#include "RandomDeck.h"
#include "RecordingSystem.h"

//-------------------------------------------------------------------------
#ifndef _RELEASE
	static int g_alienTechAlwaysSpawnOptionalParts;
	static int g_alienTechSpawnAllEntities;
	static int g_alienTechDebug;
#endif

//-------------------------------------------------------------------------
CAlienTechManager::CAlienTechManager()
 : m_initialisingClassIndex(-1)
 , m_initialisingPartIndex(-1)
 , m_numRemovableEntities(0)
 , m_currentGameMode(0)
 , m_fTimeToCheckForEntityRemoval(0.f)
{
	LoadClasses(true);

#ifndef _RELEASE
	REGISTER_COMMAND("g_reloadAlienTech", CmdReloadXml, 0, "Reload alien tech xml files");
	REGISTER_CVAR(g_alienTechAlwaysSpawnOptionalParts, 0, VF_NULL, "Always spawn optional tech parts regardless of limits");
	REGISTER_CVAR_CB(g_alienTechSpawnAllEntities, 0, VF_NULL, "Spawn all alien tech entities at the start of the game", OnShowAllChanged);
	REGISTER_CVAR(g_alienTechDebug, 0, VF_NULL, "debug the alien tech systems in the level");
#endif
}

//-------------------------------------------------------------------------
void CAlienTechManager::LoadClasses(bool bRegisterClasses)
{
	m_techEntityTypes.clear();

	ICryPak *pack = gEnv->pCryPak;  
	_finddata_t fd;
	int res;
	intptr_t handle;  
  
	const char* pXmlPath = "Scripts/Entities/AlienTech/Xml/";
	TFixedString64 mask;
	mask.Format("%s%s", pXmlPath, "*.xml");

	if ((handle = pack->FindFirst( mask.c_str(), &fd )) != -1)
	{ 
		TFixedString64 path;
		do
		{
			path.Format("%s%s", pXmlPath, fd.name);
			XmlNodeRef root = GetISystem()->LoadXmlFromFile( path.c_str());
			if (root)
			{
				LoadFromXml(root, bRegisterClasses);
			}
			res = pack->FindNext( handle,&fd );
		}
		while (res >= 0);
		pack->FindClose(handle);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::LoadFromXml( XmlNodeRef xmlRoot, bool bRegisterClass )
{
	const char *pName = "";
	if (xmlRoot->getAttr("name", &pName))
	{
		m_techEntityTypes.push_back(STechEntityClass());
		STechEntityClass &entity = m_techEntityTypes[m_techEntityTypes.size() - 1];

		entity.m_totalSpawnWeighting = 0;
		entity.m_instanceSpawnWeighting = 0;

		const int numChildren = xmlRoot->getChildCount();
		entity.m_parts.reserve(numChildren);
		for (int i = 0; i < numChildren; ++ i)
		{
			XmlNodeRef rootChild = xmlRoot->getChild(i);
			if (!stricmp(rootChild->getTag(), "Parts"))
			{
				const int numParts = rootChild->getChildCount();
				for (int j = 0; j < numParts; ++ j)
				{
					XmlNodeRef xmlPart = rootChild->getChild(j);
					const char *pString = xmlPart->getTag();
					if (!stricmp(pString, "Part"))
					{
						entity.m_parts.push_back(SPart());
						SPart &part = entity.m_parts[entity.m_parts.size() - 1];
						LoadPart(xmlPart, part);
						entity.m_totalSpawnWeighting += (uint16) part.m_spawnWeighting;
					}
				}
			}
		}

		entity.m_spawnMinOptionalParts = 0;
		entity.m_spawnMaxOptionalParts = 0;
		xmlRoot->getAttr("minOptionalParts", entity.m_spawnMinOptionalParts);
		xmlRoot->getAttr("maxOptionalParts", entity.m_spawnMaxOptionalParts);

		int gameModeClass = 0;
		xmlRoot->getAttr("isGameModeClass", gameModeClass);
		entity.m_bGameModeClass = (gameModeClass != 0);
		if (!entity.m_bGameModeClass)
		{
			entity.m_instances.reserve(8);
		}

		entity.m_bHighlightChildren = false;
		xmlRoot->getAttr("highlightChildren", entity.m_bHighlightChildren);

		entity.m_bResetOnceUsed = false;
		xmlRoot->getAttr("resetOnceUsed", entity.m_bResetOnceUsed);

		entity.m_bDeadCeph = false;
		xmlRoot->getAttr("deadCeph", entity.m_bDeadCeph);

		entity.m_resetAttachmentsTime = 30.f;
		xmlRoot->getAttr("resetAttachmentsTime", entity.m_resetAttachmentsTime);

		entity.m_bActive = true;


		if (bRegisterClass)
		{
			const char *pScript;
			if (!xmlRoot->getAttr("script", &pScript))
			{
				pScript = "Scripts/Entities/AlienTech/AlienTech.lua";
			}

			IEntityClassRegistry::SEntityClassDesc techClass;
			techClass.sName = pName;
			techClass.sScriptFile = pScript;
	    
			static IGameFramework::CGameObjectExtensionCreator<CAlienTech> entityCreator;
			g_pGame->GetIGameFramework()->GetIGameObjectSystem()->RegisterExtension(pName, &entityCreator, &techClass);
		}

		entity.m_pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pName);
		CRY_ASSERT(entity.m_pClass);

		entity.m_gameModesExclusionList = 0;
		const char *pGameModes;
		if (xmlRoot->getAttr("excludeFromGameModes", &pGameModes))
		{
			entity.m_gameModesExclusionList = AutoEnum_GetBitfieldFromString(pGameModes, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES);
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::LoadPart( XmlNodeRef xmlRoot, SPart &outPart )
{
	const char *pString = NULL;
	// Load common bits
	const int numChildren = xmlRoot->getChildCount();
	for (int i = 0; i < numChildren; ++ i)
	{
		XmlNodeRef xmlChild = xmlRoot->getChild(i);
		pString = xmlChild->getTag();
		if (!stricmp(pString, "Attach"))
		{
			if (xmlChild->getAttr("helper", &pString))
			{
				outPart.m_helperName = pString;
			}
			else
			{
				xmlChild->getAttr("x", outPart.m_attachPos.x);
				xmlChild->getAttr("y", outPart.m_attachPos.y);
				xmlChild->getAttr("z", outPart.m_attachPos.z);
			}
		}
		else if (!stricmp(pString, "Angles"))
		{
			Ang3 angles;
			xmlChild->getAttr("x", angles.x);
			xmlChild->getAttr("y", angles.y);
			xmlChild->getAttr("z", angles.z);
			outPart.m_attachAngles.SetRotationXYZ(angles);
		}
		else if (!stricmp(pString, "Spawn"))
		{
			xmlChild->getAttr("weighting", outPart.m_spawnWeighting);
			xmlChild->getAttr("maxPerGame", outPart.m_spawnMaxPerGame);
		}
	}

	// Load type specific bits
	if (xmlRoot->getAttr("type", &pString))
	{
		if (!stricmp(pString, "Geometry"))
		{
			LoadPart_Geometry(xmlRoot, outPart);
		}
		else if (!stricmp(pString, "Character"))
		{
			LoadPart_Character(xmlRoot, outPart);
		}
		else if (!stricmp	(pString, "Entity"))
		{
			LoadPart_Entity(xmlRoot, outPart);
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::LoadPart_Geometry( XmlNodeRef xmlRoot, SPart &outPart )
{
	outPart.m_type = ePT_Geometry;
	const char *pString = NULL;
	if (xmlRoot->getAttr("path", &pString))
	{
		outPart.m_path = pString;
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::LoadPart_Character( XmlNodeRef xmlRoot, SPart &outPart )
{
	outPart.m_type = ePT_Character;
	const char *pString = NULL;
	if (xmlRoot->getAttr("path", &pString))
	{
		outPart.m_path = pString;
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::LoadPart_Entity( XmlNodeRef xmlRoot, SPart &outPart )
{
	outPart.m_type = ePT_Entity;
	const char *pString = NULL;
	if (xmlRoot->getAttr("class", &pString))
	{
		outPart.m_pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pString);
		CRY_ASSERT(outPart.m_pClass);

		if (xmlRoot->getAttr("config", &pString))
		{
			TFixedString128 path;
			path.Format("Scripts/Entities/AlienTech/%s", pString);
			if (gEnv->pScriptSystem->ExecuteFile(path.c_str()))
			{
				if (xmlRoot->getAttr("configFunc", &pString))
				{
					gEnv->pScriptSystem->GetGlobalValue(pString, outPart.m_setupFunc);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::AttachChildPartToParent(SPart *inPart, IEntity *inParent, IEntity *inChild)
{
	bool parentIsHidden = inParent->IsHidden();
	CryLog("CAlienTechManager::AttachChildPartToParent() inParent=%s; inChild=%s; parentIsHidden=%d; helperName=%s", inParent->GetName(), inChild->GetName(), parentIsHidden, inPart->m_helperName.c_str());

	if (inPart->m_helperName.empty())
	{
		inParent->AttachChild(inChild, IEntity::ATTACHMENT_KEEP_TRANSFORMATION);
		
		inChild->SetLocalTM(Matrix34(Vec3(1.f, 1.f, 1.f), inPart->m_attachAngles, inPart->m_attachPos));
		if (parentIsHidden)
		{
			inChild->Hide(true);
		}
	}
	else
	{
		CryLog("CAlienTechManager::AttachChildPartToParent() attaching to helper");
		ICharacterInstance *pCharacter = inParent->GetCharacter(0);
		if (pCharacter)
		{
			CryLog("CAlienTechManager::AttachChildPartToParent() attaching to helper - has character");
			IAttachmentManager *pAttachmentManager = pCharacter->GetIAttachmentManager();
			IAttachment *pAttachment = pAttachmentManager->GetInterfaceByName(inPart->m_helperName.c_str());

			if (!pAttachment)
			{
				CryLog("CAlienTechManager::AttachChildPartToParent() attaching to helper - couldn't find attachment, creating it");
				pAttachment = pAttachmentManager->CreateAttachment(inPart->m_helperName.c_str(), CA_BONE, inPart->m_helperName.c_str());
			}

			if (pAttachment)
			{
				CryLog("CAlienTechManager::AttachChildPartToParent() attaching to helper - we have attachement setting it up");
				CEntityAttachment *pEntityAttachment = new CEntityAttachment();
				pEntityAttachment->SetEntityId(inChild->GetId());

				pAttachment->SetAttRelativeDefault(QuatT(IDENTITY));

				pAttachment->AddBinding(pEntityAttachment);

				if (parentIsHidden)	 // only if parent is hidden?
				{
					pAttachment->HideAttachment(0);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
// Only called by clients
void CAlienTechManager::AttachChildPartToParent(int inClassIndex, int inPartIndex, CAlienTech *inParentAlienTech, IEntity *inChild)
{
	CRY_ASSERT(!gEnv->bServer);

	IEntity *pParent = inParentAlienTech->GetEntity();
	SPart *pPart = GetPartFromClassAndPartIndex(inParentAlienTech, inClassIndex, inPartIndex);
	CRY_ASSERT(pPart);

	inParentAlienTech->AttachingChildPartToParent(pParent, inChild, inClassIndex, inPartIndex, !pPart->m_helperName.empty());	// let the alien tech remember its children
	AttachChildPartToParent(pPart, pParent, inChild);
}

void CAlienTechManager::DetachChildPartFromParent(CAlienTech *inParentAlienTech, IEntity *inChild)
{
	const CAlienTech::SChildData *pChildData = inParentAlienTech->FindConstChildDataForEntityId(inChild->GetId());
	if (pChildData)
	{
		if (pChildData->m_attachedToBone)
		{
			CryLog("CAlienTechManager::DetachChildPartFromParent() classIndex=%d; partIndex=%d", pChildData->m_classIndex, pChildData->m_partIndex);

			SPart *pPart = GetPartFromClassAndPartIndex(inParentAlienTech, pChildData->m_classIndex, pChildData->m_partIndex);
			CRY_ASSERT(pPart);

			IEntity *pParent = inParentAlienTech->GetEntity();
			ICharacterInstance *pCharacter = pParent->GetCharacter(0);
			if (pCharacter)
			{
				IAttachmentManager *pAttachmentManager = pCharacter->GetIAttachmentManager();
				IAttachment *pAttachment = pAttachmentManager->GetInterfaceByName(pPart->m_helperName.c_str());

				CRY_ASSERT_MESSAGE(pAttachment, string().Format("failed to find attachment for helpername=%s", pPart->m_helperName.c_str()).c_str());
				pAttachment->ClearBinding();
			}
		}
		else
		{
			inChild->DetachThis(IEntity::ATTACHMENT_KEEP_TRANSFORMATION);
		}

		inParentAlienTech->DetachingChildPartFromParent(inChild);
	}
}


//-------------------------------------------------------------------------
int	CAlienTechManager::GetTechClassIdx(const IEntity * pEntity) const
{
	IEntityClass * pEntityClass = pEntity->GetClass();

	int idx = -1;

	for (int i = 0, numClasses = m_techEntityTypes.size(); i < numClasses; ++ i)
	{
		if(m_techEntityTypes[i].m_pClass == pEntityClass)
		{
			idx = i;
			break;
		}
	}

#if !defined(_RELEASE)
	if(idx >= 0)
	{
		CryLog("[ALIENTECH] Found alien tech class for entity '%s' of class '%s'", pEntity->GetName(), pEntityClass->GetName());
	}
	else
	{
		CryLog("[ALIENTECH] [ERROR] FAILED to find alien tech class for entity '%s' of class '%s'", pEntity->GetName(), pEntityClass->GetName());
	}
#endif

	return idx;
}

//-------------------------------------------------------------------------
void CAlienTechManager::InitialiseAlienTech( EntityId entityId, CAlienTech *inAlienTechParent )
{
	if(IEntity * pEntity = gEnv->pEntitySystem->GetEntity(entityId))
	{
		int classIdx = GetTechClassIdx(pEntity);

		InitialiseAlienTech(pEntity, classIdx, inAlienTechParent);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::InitialiseAlienTech( IEntity *pEntity, int classIdx, CAlienTech *inAlienTechParent )
{
	STechEntityClass& techClass = m_techEntityTypes[classIdx];
	const Matrix34 &worldTM = pEntity->GetWorldTM();
	Vec3 entityPosition = worldTM.GetTranslation();
	Quat entityRotation(worldTM);
	Vec3 entityScale(1.f, 1.f, 1.f);
	uint32 entityFlags = pEntity->GetFlags()&~ENTITY_FLAG_UNREMOVABLE;

	bool parentIsHidden = pEntity->IsHidden();

	m_initialisingClassIndex = classIdx;

	const int numParts = techClass.m_parts.size();

	CryLog("CAlienTechManager::InitialiseAlienTech() pEntity=%s, classIdx=%d, AlienTechParent=%s", pEntity->GetName(), classIdx, inAlienTechParent ? inAlienTechParent->GetEntity()->GetName() : "NULL");

	// Determine which of the optional parts we should be spawning
	CRY_ASSERT(techClass.m_spawnMaxOptionalParts < ALIEN_TECH_MAX_SPAWN_PARTS);
	float fNumComponents = (g_pGame->GetRandomFloat() * (float) (techClass.m_spawnMaxOptionalParts - techClass.m_spawnMinOptionalParts)) + (float) techClass.m_spawnMinOptionalParts;
	int numOptionalComponents = (int) ((fNumComponents - floor(fNumComponents) < 0.5f) ? floor(fNumComponents) : ceil(fNumComponents));
	bool spawnPartsAllowed[ALIEN_TECH_MAX_SPAWN_PARTS] = {false};
	if(techClass.m_totalSpawnWeighting)
	{
		int remainingWeight = techClass.m_totalSpawnWeighting;
		for (int j = 0; j < numOptionalComponents; ++ j)
		{
			int randomWeight = g_pGame->GetRandomNumber() % remainingWeight;
			for (int k = 0; k < numParts; ++ k)
			{
				SPart &part = techClass.m_parts[k];
				if (part.m_spawnWeighting > 0)
				{
					bool bAllowedPart = (part.m_spawnMaxPerGame == 0) || ((part.m_spawnCountThisGame < part.m_spawnMaxPerGame) && (spawnPartsAllowed[k] == false));
					if (bAllowedPart)
					{
						randomWeight -= (int) part.m_spawnWeighting;
						if (randomWeight < 0)
						{
							spawnPartsAllowed[k] = true;
							remainingWeight -= (int) part.m_spawnWeighting;
							++ part.m_spawnCountThisGame;
							break;
						}
					}
				}
			}
		}
	}

	CRecordingSystem* pRecSys = g_pGame->GetRecordingSystem();

	// Now spawn the parts
	for (int j = 0; j < numParts; ++ j)
	{
		m_initialisingPartIndex = j;
		SPart &part = techClass.m_parts[j];

		bool bShouldSpawn = true;
		if (part.m_spawnWeighting > 0)
		{
			bShouldSpawn = spawnPartsAllowed[j];
		}

		if (bShouldSpawn
#ifndef _RELEASE
			|| g_alienTechAlwaysSpawnOptionalParts
#endif
			)
		{
			switch (part.m_type)
			{
			case ePT_Geometry:
				{
					int slot = pEntity->LoadGeometry(-1, part.m_path, NULL, IEntity::EF_AUTO_PHYSICALIZE);
					pEntity->SetSlotLocalTM(slot, Matrix34::Create(entityScale, part.m_attachAngles, part.m_attachPos));
					break;
				}
			case ePT_Character:
				{
					int slot = pEntity->LoadCharacter(-1, part.m_path);
					pEntity->SetSlotLocalTM(slot, Matrix34::Create(entityScale, part.m_attachAngles, part.m_attachPos));
					{
						ICharacterInstance *pCharacter = pEntity->GetCharacter(slot);
						if (pCharacter)
							pCharacter->SetFlags(pCharacter->GetFlags() | CS_FLAG_UPDATE);

						//Physicalize as articulated so that animated parts physics behave and wake up other entities as they move through them
						SEntityPhysicalizeParams params;
						params.nSlot = slot;
						params.type = PE_ARTICULATED;
						pEntity->Physicalize( params );
					}
					break;
				}
			case ePT_Entity:
				{
					if (gEnv->bServer)
					{
						TFixedString64 name;
						name.Format("%s_part_%d", pEntity->GetName(), j);

						SEntitySpawnParams params;
						params.pClass = part.m_pClass;
						params.qRotation = entityRotation;
						params.vPosition = entityPosition;
						params.vScale = entityScale;
						params.nFlags = entityFlags|ENTITY_FLAG_NEVER_NETWORK_STATIC;
						params.sName = name.c_str();

						IEntity *pSpawnedEntity = gEnv->pEntitySystem->SpawnEntity(params, false);
						if (pSpawnedEntity)
						{
							ConfigureEntityPart(pSpawnedEntity, part.m_setupFunc);

							if (gEnv->pEntitySystem->InitEntity(pSpawnedEntity, params))
							{
								CAlienTech *pAlienTech = NULL;

								if (inAlienTechParent)
								{
									pAlienTech = inAlienTechParent;
								}
								else
								{
									pAlienTech = static_cast<CAlienTech*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(pEntity->GetId(), techClass.m_pClass->GetName()));
									CRY_ASSERT_MESSAGE(pAlienTech, "we weren't passed in an alienTech pointer and we've failed to query our own!!");
								}

								if (pAlienTech)
								{
									pAlienTech->AttachingChildPartToParent(pEntity, pSpawnedEntity, m_initialisingClassIndex, m_initialisingPartIndex, !part.m_helperName.empty());	// let the alien tech remember its children
								}
								AttachChildPartToParent(&part, pEntity, pSpawnedEntity);
							}
						}
					}
					break;
				}
			}

			// We inform RecSys of the new geometry by ReRecording.
			if(pRecSys)
			{
				pRecSys->ReRecord(pEntity->GetId());
			}
		}
	}

	m_initialisingClassIndex = -1;

	if (gEnv->bMultiplayer && !gEnv->IsEditor() && (!techClass.m_bGameModeClass || techClass.m_bDeadCeph))
	{
#ifndef _RELEASE
		if (g_alienTechSpawnAllEntities == 0)
#endif
		{
			// Entity will be unhidden by spawning code or by the server
			pEntity->Hide(true);

			Vec3 worldPos = pEntity->GetWorldPos();

			AABB spawnExclusionAABB(AABB::RESET);
			int spawnWeighting = 1;

			SmartScriptTable props;
			IScriptTable* pScriptTable = pEntity->GetScriptTable();
			if (pScriptTable && pScriptTable->GetValue("Properties", props))
			{
				props->GetValue("SpawnExcludeBoxNegX", spawnExclusionAABB.min.x);
				props->GetValue("SpawnExcludeBoxNegY", spawnExclusionAABB.min.y);
				props->GetValue("SpawnExcludeBoxNegZ", spawnExclusionAABB.min.z);

				props->GetValue("SpawnExcludeBoxX", spawnExclusionAABB.max.x);
				props->GetValue("SpawnExcludeBoxY", spawnExclusionAABB.max.y);
				props->GetValue("SpawnExcludeBoxZ", spawnExclusionAABB.max.z);

				props->GetValue("SpawnWeighting", spawnWeighting);
			}

			spawnExclusionAABB.min = worldPos - spawnExclusionAABB.min;
			spawnExclusionAABB.max += worldPos;

			for(int k = 0, size = techClass.m_instances.size(); k < size; k++)
			{
				SInstance& instance = techClass.m_instances[k];
				if(instance.m_entityId == pEntity->GetId())
				{
					instance.m_spawnExclusionAABB = spawnExclusionAABB;
					instance.m_state = eTIS_Hidden;
					instance.m_spawnWeighting = (uint16) max(spawnWeighting, 1);

					techClass.m_instanceSpawnWeighting += spawnWeighting;

					SetEntityState(pEntity, &techClass, &instance, techClass.m_bHighlightChildren, eTIS_Active);

					break;
				}
			}					
		}
	}
}

void CAlienTechManager::RegisterAlienTech(IEntity * pEntity)
{
	int classIdx = GetTechClassIdx(pEntity);

	if(classIdx >= 0)
	{
		SInstance instance;

		instance.m_entityId = pEntity->GetId();
		instance.m_bCanBeRemovedOrReset = false;
		instance.m_fResetStartTime = 0.f;
		instance.m_lastRemovedChildEntityId = 0;

		m_techEntityTypes[classIdx].m_instances.push_back(instance);
	}
}

//-------------------------------------------------------------------------
bool CAlienTechManager::GetInitialisingClassAndPart( int &classIndex, int &partIndex )
{
	if (m_initialisingClassIndex != -1)
	{
		classIndex = m_initialisingClassIndex;
		partIndex = m_initialisingPartIndex;
		return true;
	}
	return false;
}

//-------------------------------------------------------------------------
void CAlienTechManager::InitialiseFromClassAndPart( IEntity *pEntity, int classIndex, int partIndex )
{
	const int numClasses = m_techEntityTypes.size();
	CRY_ASSERT(classIndex < numClasses);
	if (classIndex < numClasses)
	{
		STechEntityClass &techClass = m_techEntityTypes[classIndex];
		const int numParts = techClass.m_parts.size();
		CRY_ASSERT(partIndex < numParts);
		if (partIndex < numParts)
		{
			SPart &part = techClass.m_parts[partIndex];
			switch (part.m_type)
			{
				case ePT_Entity:
				{
					ConfigureEntityPart(pEntity, part.m_setupFunc);
					break;
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::ScheduleEntityRemovalOrReset( IEntity *pEntity, EntityId childId )
{
	STechEntityClass *pTechClass = NULL;
	SInstance *pInstance = NULL;
	bool highlightChildren = false;
	if (FindEntityDetails(pEntity, &pTechClass, &pInstance, highlightChildren))
	{
		if(pTechClass->m_bResetOnceUsed)
		{
			//We only start the reset timer once the final detached child entity has been deleted
			gEnv->pEntitySystem->AddEntityEventListener(childId, ENTITY_EVENT_DONE, this);

			EntityScripts::CallScriptFunction(pEntity, pEntity->GetScriptTable(), "OnResetScheduled");
			pInstance->m_state = eTIS_Detached;
			pInstance->m_lastRemovedChildEntityId = childId;
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::ResetEntity( EntityId entityId )
{
	IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entityId);

	if (pEntity)
	{
		int classIdx = GetTechClassIdx(pEntity);

		ResetEntity(pEntity, classIdx);
	}
}


//-------------------------------------------------------------------------
void CAlienTechManager::ResetEntity( IEntity *pEntity, int classIdx )
{
	CryLog("CAlienTechManager::ResetEntity() pEntity=%s, classIdx=%d", pEntity->GetName(), classIdx);
	const int numSlots = pEntity->GetSlotCount();
	for (int i = 0; i < numSlots; ++i)
	{
		pEntity->FreeSlot(i);
	}

	CAlienTech* pAlienTech = static_cast<CAlienTech*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(pEntity->GetId(), pEntity->GetClass()->GetName()));
	CRY_ASSERT_MESSAGE(pAlienTech, "failed to find the alien tech extension whilst resetting the entity. Cannot manage this entities children!");
	if (pAlienTech)
	{
		pAlienTech->RemoveAllChildren();
	}

	InitialiseAlienTech(pEntity, classIdx, pAlienTech);

	if(pAlienTech)
	{
		pAlienTech->ResetAttachments();
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnLoadingLevel()
{
	const int numClasses = m_techEntityTypes.size();
	for (int i = 0; i < numClasses; ++ i)
	{
		STechEntityClass &techClass = m_techEntityTypes[i];
		const int numParts = techClass.m_parts.size();
		for (int j = 0; j < numParts; ++ j)
		{
			techClass.m_parts[j].m_spawnCountThisGame = 0;
		}
		techClass.m_instances.clear();
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnUnloadLevel()
{
	const int numClasses = m_techEntityTypes.size();
	for (int i = 0; i < numClasses; ++ i)
	{
		STechEntityClass &techClass = m_techEntityTypes[i];
		const int numParts = techClass.m_parts.size();
		for (int j = 0; j < numParts; ++ j)
		{
			techClass.m_parts[j].m_spawnCountThisGame = 0;
		}
		stl::free_container(techClass.m_instances);
	}

	ClearCachedMaterials();
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnGameRulesSetup( const char *pGameRulesName )
{
	m_currentGameMode = AutoEnum_GetBitfieldFromString(pGameRulesName, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES);
	m_fTimeToCheckForEntityRemoval = 0.f;
	m_numRemovableEntities = 0;
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnInGameUpdate( float fFrameTime )
{
	CGameRules* pGameRules = g_pGame->GetGameRules();

#ifndef _RELEASE
	if (g_alienTechDebug)
	{
		const int numClasses = m_techEntityTypes.size();
		for (int i = 0; i < numClasses; ++ i)
		{
			STechEntityClass &techClass = m_techEntityTypes[i];
			if(techClass.m_bActive || techClass.m_bGameModeClass)
			{
				int numInstances = techClass.m_instances.size();
				for (int j = 0; j < numInstances; ++ j)
				{
					SInstance &techInstance = techClass.m_instances[j];
					IEntity *pEntity = gEnv->pEntitySystem->GetEntity(techInstance.m_entityId);
					CAlienTech* pAlienTech = static_cast<CAlienTech*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(pEntity->GetId(), techClass.m_pClass->GetName()));
					CRY_ASSERT(pAlienTech);
					pAlienTech->DebugUpdate();
				}
			}
		}
	}
#endif

#if USE_PC_PREMATCH
	if(pGameRules->GetPrematchState() != CGameRules::ePS_Match)
		return; //Don't start spawning logic in pre-match
#endif

	if(g_pGameCVars->g_mpNoAlienWeapons)
		return;

	if (gEnv->bServer && m_numRemovableEntities > 0)
	{
		float timeToCheck = m_fTimeToCheckForEntityRemoval;
		timeToCheck -= fFrameTime;
		m_fTimeToCheckForEntityRemoval = timeToCheck;
		if (timeToCheck < 0.f)
		{
			const float currGameTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();
			const CActorManager *pActorManager = CActorManager::GetActorManager();
			const int numClasses = m_techEntityTypes.size();
			for (int i = 0; i < numClasses; ++ i)
			{
				STechEntityClass &techClass = m_techEntityTypes[i];
				if(techClass.m_bActive || techClass.m_bGameModeClass)
				{
					int numInstances = techClass.m_instances.size();
					for (int j = 0; j < numInstances; ++ j)
					{
						SInstance &instance = techClass.m_instances[j];
						if (instance.m_bCanBeRemovedOrReset && (instance.m_fResetStartTime ? currGameTime - instance.m_fResetStartTime >= techClass.m_resetAttachmentsTime : !pActorManager->AnyActorWithinAABB(instance.m_spawnExclusionAABB)))
						{
							IEntity *pEntity = gEnv->pEntitySystem->GetEntity(instance.m_entityId);
							if (pEntity)
							{
								if(instance.m_fResetStartTime)
								{
									ResetEntity(pEntity, i);
									-- m_numRemovableEntities;
									CRY_ASSERT(m_numRemovableEntities >= 0);
									SetEntityState(pEntity, &techClass, &instance, techClass.m_bHighlightChildren, eTIS_Active);
								}
								else
								{
									RemoveEntity(pEntity, &instance, techClass.m_bHighlightChildren);
								}
							}
							instance.m_bCanBeRemovedOrReset = false;
						}
					}
				}
			}
			m_fTimeToCheckForEntityRemoval = 1.f;			// Only check once a second
		}
	}
}

//-------------------------------------------------------------------------
bool CAlienTechManager::FindEntityDetails( IEntity *pEntity, STechEntityClass **pOutClass, SInstance **pOutInstance, bool& outHighlightChildren )
{
	const EntityId entityId = pEntity->GetId();

	int classIdx = GetTechClassIdx(pEntity);

	if(classIdx >= 0)
	{
		STechEntityClass& techClass = m_techEntityTypes[classIdx];

		int numInstances = techClass.m_instances.size();
		for (int j = 0; j < numInstances; ++ j)
		{
			SInstance &instance = techClass.m_instances[j];
			if (instance.m_entityId == entityId)
			{
				*pOutClass = &techClass;
				*pOutInstance = &instance;
				outHighlightChildren = techClass.m_bHighlightChildren;
				return true;
			}
		}
	}
			
	return false;
}

//-------------------------------------------------------------------------
bool CAlienTechManager::FindResettableParentEntityDetails( IEntity *pChildEntity, SInstance **pOutInstance )
{
	const EntityId childEntityId = pChildEntity->GetId();

	const int numClasses = m_techEntityTypes.size();
	for (int i = 0; i < numClasses; ++ i)
	{
		STechEntityClass &techClass = m_techEntityTypes[i];
		if (techClass.m_resetAttachmentsTime)
		{
			int numInstances = techClass.m_instances.size();
			for (int j = 0; j < numInstances; ++ j)
			{
				SInstance &instance = techClass.m_instances[j];
				if (instance.m_lastRemovedChildEntityId == childEntityId)
				{
					*pOutInstance = &instance;
					return true;
				}
			}
		}
	}
	return false;
}

//-------------------------------------------------------------------------
void CAlienTechManager::SetEntityState( EntityId entityId, const eTechInstanceState newState )
{
	STechEntityClass *pTechClass = NULL;
	SInstance *pInstance = NULL;
	bool highlightChildren = false;
	IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (pEntity && FindEntityDetails(pEntity, &pTechClass, &pInstance, highlightChildren))
	{
		SetEntityState(pEntity, pTechClass, pInstance, highlightChildren, newState);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::SetEntityState( IEntity *pEntity, STechEntityClass *pClass, SInstance *pInstance, const bool highlightChildren, const eTechInstanceState newState )
{
	EntityId entityId = pInstance->m_entityId;
	pEntity->Hide(false);
	pInstance->m_state = newState;
	pClass->m_instanceSpawnWeighting -= pInstance->m_spawnWeighting;

	if (gEnv->bServer)
	{
		g_pGame->GetGameRules()->GetGameObject()->InvokeRMIWithDependentObject(CGameRules::ClUpdateAlienTech(), CGameRules::SAlienTechParams(entityId, (uint8) pInstance->m_state), eRMI_ToRemoteClients, entityId);
	}

	if(newState == eTIS_Detached || newState == eTIS_Reset)
	{
		EntityScripts::CallScriptFunction(pEntity, pEntity->GetScriptTable(), "OnResetScheduled");

		if(newState == eTIS_Reset)
		{
			OnDetachedResettableEntityRemoved(pEntity);
		}
	}
	else if(newState == eTIS_Active)
	{
		EntityScripts::CallScriptFunction(pEntity, pEntity->GetScriptTable(), "OnResetComplete");

		if(highlightChildren)
		{
			HighlightChildren(pEntity, true);
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::RemoveEntity( EntityId entityId )
{
	STechEntityClass *pTechClass = NULL;
	SInstance *pInstance = NULL;
	bool highlightChildren = false;
	IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (pEntity && FindEntityDetails(pEntity, &pTechClass, &pInstance, highlightChildren))
	{
		RemoveEntity(pEntity, pInstance, highlightChildren);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::RemoveEntity( IEntity *pEntity, SInstance *pInstance, const bool highlightChildren )
{
	EntityId entityId = pInstance->m_entityId;
	pEntity->Hide(true);
	pInstance->m_state = eTIS_Removed;
	-- m_numRemovableEntities;

	if (gEnv->bServer)
	{
		g_pGame->GetGameRules()->GetGameObject()->InvokeRMIWithDependentObject(CGameRules::ClUpdateAlienTech(), CGameRules::SAlienTechParams(entityId, (uint8)eTIS_Removed), eRMI_ToRemoteClients, entityId);
	}

	if(highlightChildren)
	{
		HighlightChildren(pEntity, false);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::ForceActivateEntity( EntityId entityId )
{
	if (gEnv->bServer && !g_pGameCVars->g_mpNoAlienWeapons)
	{
		SetEntityState(entityId, eTIS_Active);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::ConfigureEntityPart( IEntity *pEntity, HSCRIPTFUNCTION configFunc )
{
	if (configFunc)
	{
		IScriptTable *pScript = pEntity->GetScriptTable();
		if (pScript)
		{
			Script::Call(gEnv->pScriptSystem, configFunc, pScript);
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::InitClient( int channelId )
{
	IGameObject *pGameRulesObject = g_pGame->GetGameRules()->GetGameObject();
	const int numClasses = m_techEntityTypes.size();
	for (int i = 0; i < numClasses; ++ i)
	{
		STechEntityClass &techClass = m_techEntityTypes[i];
		if (!techClass.m_bGameModeClass)
		{
			const int numInstances = techClass.m_instances.size();
			for (int j = 0; j < numInstances; ++ j)
			{
				const SInstance &instance = techClass.m_instances[j];
				if (instance.m_state != eTIS_Hidden)
				{
					const EntityId entityId = instance.m_entityId;
					pGameRulesObject->InvokeRMIWithDependentObject(CGameRules::ClUpdateAlienTech(), CGameRules::SAlienTechParams(entityId, (uint8) instance.m_state), eRMI_ToClientChannel|eRMI_NoLocalCalls, entityId, channelId);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::ClUpdateEntity( EntityId entityId, uint8 state )
{
	CRY_ASSERT(!gEnv->bServer);
	eTechInstanceState eState = (eTechInstanceState)state;
	if (eState == eTIS_Active || eState == eTIS_Reset || eState == eTIS_Detached)
	{
		SetEntityState(entityId, eState);
	}
	else if (eState == eTIS_Removed)
	{
		RemoveEntity(entityId);
	}
}

//-------------------------------------------------------------------------
bool CAlienTechManager::IsTechEntity( IEntity* pEntity ) const
{
	if(pEntity)
	{
		return (GetTechClassIdx(pEntity) >= 0);
	}

	return false;
}

//-------------------------------------------------------------------------
void CAlienTechManager::SelectAndPrecacheTech()
{
	if(!g_pGameCVars->g_mpNoAlienWeapons)
	{
		const uint8 randomSeed = g_pGame->GetGameLobby()->GetRandomSeed();
		CryLog("Lobby random seed = %i", randomSeed);

		CGameSharedParametersStorage* pGameParamsStorage = g_pGame->GetGameSharedParametersStorage();

		std::vector<int> choiceIndices;

		const int numClasses = m_techEntityTypes.size();
		for (int i = 0; i < numClasses; ++ i)
		{
			if(m_techEntityTypes[i].m_bDeadCeph)
			{
				if((m_currentGameMode & m_techEntityTypes[i].m_gameModesExclusionList) == 0)
				{
					choiceIndices.push_back(i);
				}
			}

			if(!m_techEntityTypes[i].m_bGameModeClass)
			{
				m_techEntityTypes[i].m_bActive = false;
			}
		}

		CRandomNumberDeck choices;
		choices.Init(randomSeed, choiceIndices.size()-1);

		const int numberAllowed = 3;
		for(int i = 0; i < numberAllowed; ++i)
		{
			if(choices.Empty())
				break;

			const uint8 choice = choices.DealNext();

			IEntityClass* pChoiceClass(NULL);
			STechEntityClass& techClass = m_techEntityTypes[choiceIndices[choice]];
			for(unsigned int p = 0; p < techClass.m_parts.size(); ++p)
			{
				if(pChoiceClass = techClass.m_parts[p].m_pClass)
				{
					CItemSharedParams *pSharedParams = pGameParamsStorage->GetItemSharedParameters(pChoiceClass->GetName(), false);
					if(pSharedParams)
					{
						CryLog("Precaching Alien Weapon - %s", pChoiceClass->GetName());
						pSharedParams->CacheResourcesForLevelStartMP(pGameParamsStorage->GetItemResourceCache(), pChoiceClass);

						techClass.m_bActive = true; //Successfully cached so enable this weapon for use

						const int numInstances = techClass.m_instances.size();
						for (int j = 0; j < numInstances; ++ j)
						{
							SInstance &instance = techClass.m_instances[j];
							if(IEntity *pEntity = gEnv->pEntitySystem->GetEntity(instance.m_entityId))
							{
								instance.m_state = eTIS_Active;

								if( j == 0 )
								{
									SmartScriptTable props, pScriptTable = pEntity->GetScriptTable();

									if (pScriptTable && pScriptTable->GetValue("Properties", props))
									{
										CacheMaterial("szActivatedMaterial", props);
										CacheMaterial("szDeactivatedMaterial", props);
									}
								}
								
								pEntity->Hide(false);
								if(techClass.m_bHighlightChildren)
								{
									HighlightChildren(pEntity, true);
								}

								if(gEnv->bServer)
								{
									EntityScripts::CallScriptFunction(pEntity, pEntity->GetScriptTable(), "OnResetComplete");
								}
							}
						}
					}

					break;
				}
			}
		}
	}

	for(int i = 0, size = m_techEntityTypes.size(); i < size; ++i)
	{
		STechEntityClass& techClass = m_techEntityTypes[i];

		if((techClass.m_bActive && !g_pGameCVars->g_mpNoAlienWeapons) || techClass.m_bGameModeClass)
		{
			for (int j = 0, numInstances = techClass.m_instances.size(); j < numInstances; ++ j)
			{
				SInstance &instance = techClass.m_instances[j];
				if(IEntity *pEntity = gEnv->pEntitySystem->GetEntity(instance.m_entityId))
				{
					InitialiseAlienTech(pEntity, i, NULL);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::CacheMaterial(const char * pMaterialName, IScriptTable * pProperties)
{
	const char * pInternalMaterialName = NULL;
	if(pProperties->GetValue(pMaterialName,		pInternalMaterialName))
	{
		if(IMaterial *pMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial( pInternalMaterialName ))
		{
			pMaterial->AddRef();

			m_cachedMaterials.push_back(pMaterial);
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::ClearCachedMaterials()
{
	for(TCachedMaterialList::const_iterator iter = m_cachedMaterials.begin(), end = m_cachedMaterials.end(); iter != end; ++iter)
	{
		(*iter)->Release();
	}

	stl::free_container(m_cachedMaterials);
}

//-------------------------------------------------------------------------
CAlienTechManager::SPart *CAlienTechManager::GetPartFromClassAndPartIndex(CAlienTech *inParentAlienTech, int inClassIndex, int inPartIndex)
{
	SPart *pRetPart = NULL;
	const int numClasses = m_techEntityTypes.size();

	if (inClassIndex >= 0 && inClassIndex < numClasses)
	{
		STechEntityClass &techClass = m_techEntityTypes[inClassIndex];

		IEntity *pParent = inParentAlienTech->GetEntity();
		const IEntityClass *pEntityClass = pParent->GetClass();
		if (pEntityClass == techClass.m_pClass)
		{
			const int numParts = techClass.m_parts.size();
			if (inPartIndex >= 0 && inPartIndex < numParts)
			{
				pRetPart = &techClass.m_parts[inPartIndex];
			}
		}
		else
		{
			CryLog("CAlienTechManager::GetPartFromClassAndPartIndex() has a mismatch where a parent %s who's class %s doesn't match what we expect %s from its class index %d", pParent->GetName(), pEntityClass->GetName(), techClass.m_pClass->GetName(), inClassIndex);
		}
	}

	return pRetPart;
}



//-------------------------------------------------------------------------
void CAlienTechManager::HighlightChildren( IEntity *pEntity, const bool highlight )
{
	CAlienTech* pAlienTech = static_cast<CAlienTech*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(pEntity->GetId(), pEntity->GetClass()->GetName()));
	if(pAlienTech)
	{
		pAlienTech->SetHighlightChildren(highlight);
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnDetachedResettableEntityRemoved( IEntity* pEntity )
{
	SInstance *pInstance = NULL;
	if (FindResettableParentEntityDetails(pEntity, &pInstance))
	{
		pInstance->m_fResetStartTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();
		pInstance->m_state = eTIS_Reset;
		pInstance->m_bCanBeRemovedOrReset = true;
		++ m_numRemovableEntities;

		if (gEnv->bServer)
		{
			if(CGameRules* pGameRules = g_pGame->GetGameRules())
			{
				pGameRules->GetGameObject()->InvokeRMIWithDependentObject(CGameRules::ClUpdateAlienTech(), CGameRules::SAlienTechParams(pInstance->m_entityId, (uint8) pInstance->m_state), eRMI_ToRemoteClients, pInstance->m_entityId);
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnEntityEvent( IEntity *pEntity,SEntityEvent &event )
{
	if(event.event == ENTITY_EVENT_DONE)
	{
		gEnv->pEntitySystem->RemoveEntityEventListener(pEntity->GetId(), ENTITY_EVENT_DONE, this);
		if(gEnv->bServer)
		{
			OnDetachedResettableEntityRemoved(pEntity);
		}
	}
}

// TODO - speed this up
CAlienTech *CAlienTechManager::FindParentAlienTechFromChildEntity( IEntity *pChildEntity )
{
	CAlienTech *pParentAlienTech = NULL;
	EntityId childId = pChildEntity->GetId();

	const int numClasses = m_techEntityTypes.size();
	for (int i=0; i<numClasses; ++ i)
	{
		STechEntityClass &techClass = m_techEntityTypes[i];

		const int numInstances = techClass.m_instances.size();
		for (int j=0; j<numInstances; ++j)
		{
			SInstance *pInstance = &techClass.m_instances[j];		
			IEntity *pEntity = gEnv->pEntitySystem->GetEntity(pInstance->m_entityId);
			CAlienTech* pAlienTech = static_cast<CAlienTech*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(pEntity->GetId(), techClass.m_pClass->GetName()));
			
			if (const CAlienTech::SChildData *pChildData = pAlienTech->FindConstChildDataForEntityId(childId))
			{
				pParentAlienTech = pAlienTech;
				break;
			}
		}
	}

	return pParentAlienTech;
}

#ifndef _RELEASE
//-------------------------------------------------------------------------
void CAlienTechManager::CmdReloadXml( IConsoleCmdArgs *pArgs )
{
	g_pGame->GetAlienTechManager()->LoadClasses(false);
}

//-------------------------------------------------------------------------
void CAlienTechManager::OnShowAllChanged( ICVar *pCVar )
{
	if ((pCVar->GetIVal() != 0) && gEnv->bServer)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			IGameObject *pGameRulesObject = pGameRules->GetGameObject();
			CAlienTechManager *pThis = g_pGame->GetAlienTechManager();
			const int numClasses = pThis->m_techEntityTypes.size();
			for (int i = 0; i < numClasses; ++ i)
			{
				STechEntityClass &techClass = pThis->m_techEntityTypes[i];
				if (!techClass.m_bGameModeClass && ((pThis->m_currentGameMode & techClass.m_gameModesExclusionList) == 0))
				{
					int numInstances = techClass.m_instances.size();
					for (int j = 0; j < numInstances; ++ j)
					{
						SInstance &instance = techClass.m_instances[j];
						if (instance.m_state == eTIS_Hidden)
						{
							EntityId entityId = instance.m_entityId;
							IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entityId);
							if (pEntity)
							{
								pThis->SetEntityState(pEntity, &techClass, &instance, techClass.m_bHighlightChildren, eTIS_Active);
							}
						}
					}
					techClass.m_instanceSpawnWeighting = 0;
				}
			}
		}
	}
}

#endif
