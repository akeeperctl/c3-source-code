#ifndef __HUD_RADAR_H__
#define __HUD_RADAR_H__

struct IActor;
#include "HUD/Objects/HUDObject.h"

#include "HUD/HUD.h"
#include "HUD/HUD_RadarIcon.h"
#include "HUD/HUDDefines.h"
#include "HUD/Objects/HUD_Style.h"
#include "Audio/AudioSignalPlayer.h"

//-----------------------------------------------------------------------------------------------------

class CPlayer;
class CMinimapHandler;
struct IFlashPlayer;                                 

class CHUD_Radar : public CHUDObject
{
private :
	typedef CHUDObject inherited;

public :

#if ENABLE_HUD_EXTRA_DEBUG
	friend class CHUDSpammer;
#endif // ENABLE_HUD_EXTRA_DEBUG

	enum ERadarType
	{
		eRT_Off,
		eRT_Normal,
		eRT_ShowAll,
	};

private:

	const static int k_maxFlashIconsSupported = 32;
	const static int k_maxRadarDataSupported = 64;

	enum GlobalDirtyFlags
	{
		eGDF_None				= 0,
		eGDF_Rotation		= BIT(0),
		eGDF_Visor			= BIT(1),
		eGDF_FOV				= BIT(2),
		eGDF_All				= 0xFFFF
	};

  enum ERadarFeedback
  {
    eRFB_EnemyAdded,
    eRFB_EnemyShooting,
    eRFB_AllEnemysGone,
  };

	enum ERadarZoomState
	{
		eZS_ZoomedOut,
		eZS_ZoomingIn,
		eZS_ZoomedIn,
		eZS_ZoomingOut
	};

	struct SHUDLocalInfo
	{
		SHUDLocalInfo()
			: m_size(-1.0f, -1.0f)
			, m_relPos(0.0f, 0.0f)
		{
		}

		void Read(const XmlNodeRef node);

		Vec2 m_size;
		Vec2 m_relPos;
	};



	struct SHUDRadar_FlashData
	{	
		struct SHUD_RadarEntVarObj
		{
			struct SHUD_RadarAlertness
			{
				SHUD_RadarAlertness();
				void Init( IHUDAsset* pAsset, const int i, const int frameNum );
				void Clear();
				bool IsValid() const;
				
				//-----		
			};
			
			//-----
			SHUD_RadarEntVarObj();
			void Init( IHUDAsset* pAsset, const int id );
			void Clear();
			bool IsValid() const;

			//-----
			SHUD_RadarAlertness   m_alertness[4];
			IFlashVariableObject* m_ent;
			IFlashVariableObject* m_icons;
		};

		//-----
		SHUDRadar_FlashData();
		void Init( IHUDAsset* pAsset );
		void Clear();
		bool IsValid() const;
		
		//-----
		SHUD_RadarEntVarObj   m_entReps[k_maxFlashIconsSupported];
		IFlashVariableObject* m_player;
		IFlashVariableObject* m_root;
	};

public:
	CHUD_Radar();
	virtual ~CHUD_Radar();

	virtual void Init();
	virtual void PreDelete();
	virtual void Initialize(const XmlNodeRef object, const char* whichAssetType);

	virtual void Update	(float frameTime);
	virtual void Draw		();

	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void SetVisible( const bool show );
	virtual void SetVisible( const bool show, const bool isTacticalMode );

	virtual void LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);
	virtual void UnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);

	void RemoveScheduledEntities();

private:

	void UpdateClientStats(const IActor* pClientActor);
	void UpdateClientMatrices( float worldAngle, Vec3 worldPos, const Vec3& mapCenter, float mapRange);

	void UpdateEntityStats(CHUD_RadarIcon* pEntry, IEntity* pEntity);
	void UpdateEdgeEntity(CHUD_RadarIcon* pEntry);
	void UpdateRadarEntities(const float frameTime);

	void SwitchTeam(EntityId id);
	void RescanActors(const bool updatingTeamRadar = false);
	void UpdateRadarPerks(const int perkId, const bool bActive);

	void AddEntity(const ERadarDataType dataType, const EntityId id, const float temporary, const bool firing, const bool teamRadar = false, const EGameRulesMissionObjectives objectiveType=EGRMO_Unknown, const bool forceNoUpdatingPos=false);
	void RemoveEntity(EntityId id);

	CHUD_RadarIcon* AddRadarData(ERadarDataType dataType);
	void RemoveAllRadarData();

	bool ShouldAppearOnRadar(CHUD_RadarIcon* pEntry, IActor* pActor);

	bool SetRadarIconVisiblity(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor* pClientActor, IActorSystem* pActorSystem);
	bool SetRadarIconVisiblitySP(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor* pClientActor, IActorSystem* pActorSystem);
	bool SetRadarIconVisiblityMP(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor * pClientActor, IActorSystem* pActorSystem);
	void SetRadarIconVisiblityTeamRadar(CHUD_RadarIcon* pEntry, IActor *pActor);
	void SetRadarIconVisiblityMapDeployment(CHUD_RadarIcon* pEntry, IActor *pActor);

	bool ShouldBeAddedOnRadar(const EntityId entity, const bool noEnemies, const bool onlyHuman = false, const bool spotted = false, const bool shooting = false, const bool exploding = false, const bool allowVehicles = false);
	void SetupEntity(CHUD_RadarIcon* pRadarData, const EntityId entityId, const float time, const bool firing, const bool friendly, const bool teamRadar, const EGameRulesMissionObjectives objectiveType, const bool exploding = false, const bool forceNoUpdatingPos=false);
	CHUD_RadarIcon::EIcon GetIconFromEntity(EntityId id, const bool friendly, const EGameRulesMissionObjectives objectiveType );

	bool IsTeamRadarActive(EntityId clientId) const;
	bool AllowOnTeamRadar(IActor* pActor) const;
	void OnActivateRadarSweepCount(const int count);
	void OnTeamRadarChanged(const bool activate);
	void OnMaxSuitRadarChanged(const bool activate);
	void UpdateRadarActivation();
	void OnMapDeploymentChanged(const bool isActive);

	bool IsFriendlyToClient(const EntityId id, CPlayer* pLocalPlayer = NULL ) const;

	void ToggleMap(bool enable, IFlashPlayer* pPlayer, const char* pPath);

  void ChangeHudFeedback(ERadarFeedback feedback);

	void SetRadarSweeping(const bool isActive);
	void UpdateRadarSweeping(const float frameTime);
	const float GetRadarSweepPosition() const;
	const float GetDistanceToSweep(const float posX) const;

	const bool ShouldHaveEdgeIcon(const CHUD_RadarIcon::EIcon icon, const bool exploding);
	const bool ShouldHaveNoUpdatingPos(const EntityId entityId, const bool friendly, const bool exploding, const bool alreadyOnTeamRadar, const EGameRulesMissionObjectives objectiveType);

	void ShowSoundWaveFromActivity(const EntityId id, const bool bExploding);
	CHUD_RadarIcon* GetCorrespondingRadarIcon(const EntityId id);

	void UpdateFOV(const float fFov);

	int GetNumEnemiesData();

	ERadarDataType GetRadarDataType(EntityId id);
	void InitRadarData(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath);
	void PreDeleteRadarData(const bool isMenu);
	void UpdateRadarOffset(const bool isMenu = false);
	void UpdateEdgeOffset();

	CHUD_RadarIcon* GetNextFreeRadarData();
	CHUD_RadarIcon::SFlashData* GetNextFreeFlashData();
	CHUD_RadarIcon* GetLowestPriorityData();
	CHUD_RadarIcon* GetLowestPriorityDataWithIcon();
	void UpdateStoredData();
	bool RemoveRadarData(CHUD_RadarIcon* pData);

	void ClearRadarData();

	void SetToIgnoreECMFilter();

	bool IsAlwaysUpdateEntityClass(const EntityId entityId) const;

	typedef std::vector<Vec2>	TEdgeData;

	// Keep separate type defs to make it easy to support priority queue
	typedef std::vector<CHUD_RadarIcon*>	TRadarData;

	CHUD_RadarIcon::SFlashData			m_flashData[k_maxFlashIconsSupported];
	CHUD_RadarIcon					m_entries[k_maxRadarDataSupported];

	TEdgeData								m_edgeData;

	TRadarData							m_activeData;
	TRadarData							m_allData;
	TRadarData							m_storedData;
	TRadarData							m_scheduledRemoveData;

	CAudioSignalPlayer			m_enemyStateSound;
	CAudioSignalPlayer			m_enemyAddedSound;

	CMinimapHandler	*				m_mapHandler;

	SHUDLocalInfo						m_mapInfo;
	SHUDLocalInfo						m_radarInfo;

	Matrix33								m_worldRotationMat;
	Matrix33								m_worldTranslationMat;
	Matrix33								m_screenPointMat;

	const CHUD_RadarIcon*		m_pClientEntry;
	IHUDAsset*							m_radar;

	IFlashVariableObject*		m_compass;
	IFlashVariableObject*		m_player;
	IFlashVariableObject*		m_root;
  IFlashVariableObject*   m_rings;
  IFlashVariableObject*   m_innerRings;
  IFlashVariableObject*   m_clearStage;
	IFlashVariableObject*   m_fovLineLeft;
	IFlashVariableObject*   m_fovLineRight;

	TAudioSignalID					m_radarSweepSignal;

	float										m_levelSpecificCompassRotation;
	float										m_clientRotation;
	float										m_clientHeight;
	float										m_mapRotation;
	float										m_mapScale;
	float										m_radarSweep;
	float										m_currentFOV;
	float										m_visorTimer;
	float										m_radarRange;

	ERadarFeedback					m_currentRadarFeedback;
	ERadarZoomState					m_currentVisorZoomState;

	uint16									m_globalDirty;
	uint16									m_radarSweepCount;

	EHUDStyle								m_hudStyle;

	bool										m_useMenuMap;
	bool                    m_showMenuMapNextFrame;
	bool                    m_transitioningBetweenMaps;
	bool                    m_blind;
	bool										m_radarIsSweeping;
	bool										m_visorEnabled;
	bool										m_mapDeploymentActive;
	bool										m_forceZoomedInRadar;
	bool										m_bIsTeamRadarActive;
	bool										m_bIsMaxSuitRadarActive;

	bool										m_isMenuRadar;

#if ENABLE_HUD_EXTRA_DEBUG
	void debugRadar(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor* client);
#endif // ENABLE_HUD_EXTRA_DEBUG

};


#endif

