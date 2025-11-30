//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_InterestPoints.h
//  Author           : Jan Neugebauer
//  Description      : Shows usabal items, weapons and enemys on the hud visor
//  Notice           : /
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDINTERESTPOINTS_H__
#define __HUDINTERESTPOINTS_H__

#include "HUD/Objects/HUDObject.h"
#include "TacticalManager.h"
#include "ContextualInfo.h"
#include "NanoSuitDefs.h"
#include "Audio/AudioSignalPlayer.h"
#include <CryFixedArray.h>
#include "HUD/HUDTypes.h"

struct STacticalInformation;

//////////////////////////////////////////////////////////////////////////


class CHUD_InterestPoints : public CHUDObject
{

public:

	enum DirtyFlags
	{
		eDF_None						= 0<<0,
		eDF_Info						= BIT(0),
		eDF_LastShooter			= BIT(1),
		eDF_All							= 0xFFFF
	};

	enum ObjectiveType
	{
		eOT_None = 0,
		eOT_Primary,
		eOT_Secondary
	};

	CHUD_InterestPoints();
	virtual ~CHUD_InterestPoints();

	virtual void		Update	(float frameTime);
	void						Reload();

	virtual void		OnHUDEvent( const SHUDEvent& event );
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		StateActivated(const bool active);
	virtual void		LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);



	struct STacticalInfoDefinition
	{
		string m_primary;
		string m_secondary;
		string m_tertiary;
		uint8		m_iconType;
	};

	struct SInterestPoint
	{

	public:

		enum DirtyFlags
		{
			eDF_None						= 0<<0,
			eDF_PosX						= BIT(0),
			eDF_PosY						= BIT(1),
			eDF_Distance				= BIT(2),
			eDF_Size						= BIT(3),
			eDF_Icon						= BIT(4),
			eDF_Index						= BIT(5),
			eDF_Blinking				= BIT(6),
			eDF_Depth						= BIT(7),
			eDF_All							= 0xFFFF
		};

		SInterestPoint()
			: m_entity(0)
			, m_worldPos(0.0f, 0.0f, 0.0f)
			, m_screenPos(0.5f, 0.5f)
			, m_screenSize(0.1f)
			, m_objective(eOT_None)
			, m_distance(0.0f)
			, m_tacticalInfoClass("")
			, m_dirty(SInterestPoint::eDF_None)
			, m_scanned(CTacticalManager::eScanned_None)
			, m_hackableVisualState(eHackableVisualState_None)
			, m_iconType(eIconType_Usable)
			, m_flashIcon(eOT_Primary)
			, m_secondaryIndex(-1)
			, m_blinking(false)
			, m_raycastID(0)
			, m_depth(-1.0f)
			, m_tagged(false)
		{}

		~SInterestPoint();

		void SetDistance(const float distance)
		{
			if(fabs(m_distance-distance) > FLT_EPSILON)
			{
				m_distance = distance;
				m_dirty |= SInterestPoint::eDF_Distance;
			}
		}

		void SetScreenSize(const float size)
		{
			if(fabs(m_screenSize-size) > FLT_EPSILON)
			{
				m_screenSize = size;
				m_dirty |= SInterestPoint::eDF_Size;
			}
		}

		void SetDepth(const float depth)
		{
			if(fabs(m_depth-depth) > FLT_EPSILON)
			{
				m_depth = depth;
				m_dirty |= SInterestPoint::eDF_Depth;
			}
		}

		void SetIcon(const uint8 icon)
		{
			if(m_flashIcon != icon)
			{
				m_flashIcon = icon;
				m_dirty |= SInterestPoint::eDF_Icon;
			}
		}

		void SetIndex(const uint8 index)
		{
			if(m_secondaryIndex != index)
			{
				m_secondaryIndex = index;
				m_dirty |= SInterestPoint::eDF_Index;
			}
		}

		void SetBlinking(const bool blinking)
		{
			if(m_blinking != blinking)
			{
				m_blinking = blinking;
			}
			m_dirty |= SInterestPoint::eDF_Blinking;
		}

		void SetPos(const Vec3& pos)
		{
			if(fabs(m_screenPos.x-pos.x) > FLT_EPSILON)
			{
				m_dirty |= SInterestPoint::eDF_PosX;
				m_screenPos.x = pos.x;
			}

			if(fabs(m_screenPos.y-pos.y) > FLT_EPSILON)
			{
				m_dirty |= SInterestPoint::eDF_PosY;
				m_screenPos.y = pos.y;
			}
		}

		void SetWorldPos(const Vec3& pos)
		{
			m_worldPos = pos;
		}

		ILINE bool CanRaycast() const { return m_raycastID==0; }

		void DoRaycast();
		void OnRayCastResult(const QueuedRayID& rayID, const RayCastResult& result);

		CryFixedStringT<128>	m_tacticalInfoClass;
		Vec3				m_worldPos;
		Vec2				m_screenPos;
		EntityId		m_entity;

		float				m_distance;
		float				m_screenSize;
		float				m_depth;
		CTacticalManager::TScanningCount	m_scanned;
		EHackableVisualState m_hackableVisualState;

		uint32			m_raycastID;

		uint16			m_dirty;

		uint8				m_iconType;
		uint8				m_objective;
		uint8				m_flashIcon;
		uint8				m_secondaryIndex;

		bool				m_blinking;
		bool				m_tagged;
	};

private:

	void UpdateAllIcons();
	void UpdateWeaponLockonIcons();
	void UpdateLastShooterIcon();

	void QueryMissionObjectives();
	void QueryAllInterestPoints();
	void QueryInterestPointsType(const CTacticalManager::ETacticalEntityType type, const float distance, const bool showOutOfVisor = false);
	bool QueryInterestPoint(SInterestPoint& outPoint, const CTacticalManager::STacticalInterestPoint &inEntry, IEntity* pEntity, const Vec3& clientPos, const float distanceSq);

	void UpdateAllInterestPoints();
	void UpdateResolutionDependentData(const float width, const float height);

	int GetNearestToCenter();

	void OnItemPickUp(const EntityId pickedUp);
	void SetSuitMode(const ENanoSuitMode mode);

	void PlayScannedAnim();
	void PlayTaggedAnim();

	SInterestPoint* GetInterestPoint(const EntityId entityId);

	static const int k_maxFlashIconsSupported = 8;

	typedef std::vector<SInterestPoint> Points;
	Points	m_interestPoints;

	typedef std::map<EntityId, float> TDepths;
	TDepths m_lastValidDepths;

	typedef std::map<string, STacticalInfoDefinition> TacticalInfoDefinitions;
	TacticalInfoDefinitions m_infoDefinitions;

	SInterestPoint	m_lastShooterIcon;

	IFlashVariableObject* m_icons[k_maxFlashIconsSupported];
	IFlashVariableObject* m_arrows[k_maxFlashIconsSupported];
	IFlashVariableObject* m_innerIcons[k_maxFlashIconsSupported];

	CryFixedArray<IEntityClass*, 7> m_ignoreClasses;

	CContextualInfo	m_contextualInfo;

	CAudioSignalPlayer		m_tagSweepSound;
	CAudioSignalPlayer    m_tagSweepWithSensorSound;

	Vec2		m_edge;
	Vec2		m_sizeRatio;
	Vec2		m_maxDistanceToCenter;

	const STacticalInformation* m_nearestToCenterTacticalInfo;

	ITexture* m_pIcons[eIconType_NumIcons];
	ITexture* m_pIconsScanned[eIconType_NumIcons];

	ITexture* m_pHackableIcon;
	ITexture* m_pNotHackableIcon;

	IFlashVariableObject* m_attentionObject;
	IFlashVariableObject* m_videoObject;
	IFlashVariableObject* m_hackingObject;
	IFlashVariableObject* m_lastShooterObject;

	float		m_queryTimer;
	float		m_xOffset;

	float		m_highlightPrimaryObjectives;

	int			m_lastFrameCount;
	int			m_lastFrameNearestToCenter;

	EntityId m_nearestEntityToCenter;
	EntityId m_nearestScannableEntityToCenter;
	EntityId m_lookAt;

	EntityId		m_lastShooter;
	CTimeValue	m_lastShooterTime;
	CTimeValue	m_lastShooterAnimationTime;


	uint16	m_dirty;

	uint8		m_secondaryObjectiveCount;

	bool		m_visorActive;
	bool		m_turretSatelliteActive;

	bool		m_attentionVisible;
	bool		m_bIsObjective;
};


//////////////////////////////////////////////////////////////////////////

#endif

