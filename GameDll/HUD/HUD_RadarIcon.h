#ifndef __HUD_RADARICON_H__
#define __HUD_RADARICON_H__

#include "AutoEnum.h"
#include "GameRulesTypes.h"
#include "HUD/HUDDefines.h"

/* //////////////////////////////////////////////////////////////////////// */   \


struct IFlashVariableObject;
struct IFlashPlayer;


/* //////////////////////////////////////////////////////////////////////// */   \

enum ERadarDataType // Also order of priority in which items are shown if radar is full
{
	eRadarDataType_LocalPlayer = 0,
	eRadarDataType_Objective,
	eRadarDataType_Enemy,
	eRadarDataType_Friendly,
	eRadarDataType_ScannedItem,
	eRadarDataType_GrenadeExplosion,
	eRadarDataType_None, // Items with no type should have lowest priority
};


/* //////////////////////////////////////////////////////////////////////// */   \



class CHUD_RadarIcon
{

public:

	enum DirtyFlags
	{
		eDF_None						= 0,
		eDF_PosX						= BIT(0),
		eDF_PosY						= BIT(1),
		eDF_Rot							= BIT(2),
		eDF_Icon						= BIT(3),
		eDF_Height					= BIT(4),
		eDF_Alertness				= BIT(5),
		eDF_Firing					= BIT(6),
		eDF_Alpha						= BIT(7),
		eDF_ResetObjRot     = BIT(8),                  //Reset the rotation if it's an objective 
		eDF_All							= 0xFFFF ^ eDF_Firing,		/*  Don't update firing, it would trigger the firing animation */   \
	};

	enum RepresentationFlags
	{
		eRF_None						= 0,
		eRF_NoRot						= BIT(0),
		eRF_Edge						= BIT(1),
		eRF_HasEdge					= BIT(2),
		eRF_NoUpdatingPos		= BIT(3),
		eRF_HasAlpha				= BIT(4),
		eRF_HasAlertness		= BIT(5),
	};

	enum EHeightDisplay
	{
		eHD_Even		= 1,
		eHD_Above		= 2,
		eHD_Below		= 3
	};

#define AEIconFrameList(f)		        \
	f(eIcon_None)						/* Frame: */   \
	f(eIcon_EnemyArrow)					/* 1 */   \
	f(eIcon_EnemyArrowEdge)			/* 2 */   \
	f(eIcon_EnemyNoArrow)				/* 3 */   \
	f(eIcon_EnemyNoArrowEdge)		/* 4 */   \
	f(eIcon_FriendlyArrow)			/* 5 */   \
	f(eIcon_FriendlyArrowEdge)	/* 6 */   \
	f(eIcon_Flag)								/* 7 */   \
	f(eIcon_FlagEdge)						/* 8 */   \
	f(eIcon_Objective)					/* 9 */   \
	f(eIcon_ObjectiveEdge)			/* 10 */   \
	f(eIcon_LocalPlayer)				/* 11 */   \
	f(eIcon_LocalPlayerEdge)		/* 12 */   \
	f(eIcon_Big)								/* 13 */   \
	f(eIcon_BigEdge)						/* 14 */   \
	f(eIcon_Weapon)							/* 15 */   \
	f(eIcon_WeaponEdge)					/* 16 */   \
	f(eIcon_Ammo)								/* 17 */   \
	f(eIcon_AmmoEdge)						/* 18 */   \
	f(eIcon_EMPTY1)						  /* 19 */   \
	f(eIcon_CTF_Base_with_flag_blue) /* 20 */   \
	f(eIcon_CTF_Flag_carried_blue)   /* 21 */   \
	f(eIcon_CTF_Base_no_flag_blue)   /* 22 */   \
	f(eIcon_CTF_Flag_dropped_blue)   /* 23 */   \
	f(eIcon_CTF_Base_with_flag_red)  /* 24 */   \
	f(eIcon_CTF_Flag_carried_red)    /* 25 */   \
	f(eIcon_CTF_Base_no_flag_red)    /* 26 */   \
	f(eIcon_CTF_Flag_dropped_red)    /* 27 */   \
	f(eIcon_EnemyFlagAtBase)		/* 28 */   \
	f(eIcon_EnemyFlagAtBase1)		/* 29 */   \
	f(eIcon_EnemyFlag)					/* 30 */   \
	f(eIcon_EnemyFlag1)					/* 31 */   \
	f(eIcon_EnemyEmptyBase)			/* 32 */   \
	f(eIcon_EnemyEmptyBase1)		/* 33 */   \
	f(eIcon_EnemyFlagDropped)   /* 34 */   \
	f(eIcon_EnemyFlagDropped1)  /* 35 */   \
	f(eIcon_EnemyTick)					/* 36 */   \
	f(eIcon_EnemyTick1)					/* 37 */   \
	f(eIcon_FriendlyTick)				/* 38 */   \
	f(eIcon_FriendlyTick1)			/* 39 */   \
	f(eIcon_EnemyHelicopter)		/* 40 */   \
	f(eIcon_EnemyHelicopter1)		/* 41 */   \
	f(eIcon_FriendlyHelicopter)	/* 42 */   \
	f(eIcon_FriendlyHelicopter1)/* 43 */   \
	f(eIcon_EnemyTerminal)			/* 44 */   \
	f(eIcon_EnemyTerminal1)			/* 45 */   \
	f(eIcon_FriendlyTerminal)		/* 46 */   \
	f(eIcon_FriendlyTerminal1)	/* 47 */   \
	f(eIcon_FriendlyAlienGunship)		 /* 48 */   \
	f(eIcon_FriendlyAlienGunship1)		 /* 49 */   \
	f(eIcon_EnemyAlienGunship)	/* 50 */   \
	f(eIcon_EnemyAlienGunship1)	/* 51 */   \
	f(eIcon_SecObjective)				/* 52 */   \
	f(eIcon_SecObjectiveEdge)		/* 53 */   \
	f(eIcon_FriendlySquadArrow)	    		/* 54 */   \
	f(eIcon_FriendlySquadArrowEdge)			/* 55 */   \
	f(eIcon_FriendlyMicrowaveBeam)			/* 56 */		\
	f(eIcon_FriendlyMicrowaveBeamEdge)	/* 57 */		\
	f(eIcon_EnemyMicrowaveBeam)					/* 58 */		\
	f(eIcon_EnemyMicrowaveBeamEdge)			/* 59 */		\
	f(eIcon_EnemyMicrowaveBeamEdge2)		/* 60 */		\
	f(eIcon_NeutralSpear)								/* 61 */		\
	f(eIcon_NeutralSpearEdge)						/* 62 */		\
	f(eIcon_FriendlySpear)							/* 63 */		\
	f(eIcon_FriendlySpearEdge)					/* 64 */		\
	f(eIcon_EnemySpear)									/* 65 */		\
	f(eIcon_EnemySpearEdge)							/* 66 */		\
	f(eIcon_ContendedSpear)							/* 67 */		\
	f(eIcon_ContendedSpearEdge)					/* 68 */		\
	f(eIcon_Drone)											/* 69 */		\
	f(eIcon_DroneEdge)									/* 70 */		\
	f(eIcon_Nothing1)										/* 71 */		\
	f(eIcon_Nothing2)										/* 72 */		\
	f(eIcon_Nothing3)										/* 73 */		\
	f(eIcon_Nothing4)										/* 74 */		\
	f(eIcon_VTOL)												/* 75 */		\
	f(eIcon_VTOL1)											/* 76 */		\
	f(eIcon_PingerFriendly)							/* 77 */		\
	f(eIcon_PingerFriendly1)						/* 78 */		\
	f(eIcon_PingerEnemy)								/* 79 */		\
	f(eIcon_PingerEnemy1)								/* 80 */		\

	AUTOENUM_BUILDENUMWITHTYPE_WITHNUM(EIcon, AEIconFrameList, eIcon_End);

	enum EAlertness
	{
		eAlertness_MP = 0,
		eAlertness_Idle,
		eAlertness_Alerted,
		eAlertness_Combat,
		eAlertness_End
	};

	struct SFlashData
	{
		struct SFlashIcon
		{

			struct SFlashAlertness
			{
				private :
#					if ENABLE_HUD_EXTRA_DEBUG
						// sanity checks for Radar
						enum EHRMT{
							eHRMT_INVALID = -1,
							eHRMT_HUD = 2,
							eHRMT_MENU = 3
						};
#					endif //ENABLE_HUD_EXTRA_DEBUG
				
				public :
				
					SFlashAlertness();

					void Init(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index);
					void PreDelete(const bool isMenu);
					void SetHeightIcon(const EHeightDisplay heightFlag);

				private :
				
					IFlashVariableObject* m_up;
					IFlashVariableObject* m_down;			
					IFlashVariableObject* m_even;

#					if ENABLE_HUD_EXTRA_DEBUG
						EHRMT m_allocsId; // -1, not init
#					endif //ENABLE_HUD_EXTRA_DEBUG
			};

			SFlashIcon();

			void Init(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index);
			void PreDelete(const bool isMenu);

			SFlashAlertness					m_alertnessStates[eAlertness_End];
			IFlashVariableObject*		m_alertnessObject;
			IFlashVariableObject*		m_firing;			
		};

		SFlashData();

		void Init(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index);
		void PreDelete(const bool isMenu);
		void SetIconVisible(const bool visible, const bool force = false);
		bool IsVisible() const { return m_bVisible; }
		void SetCurrentlyUtilized(const bool bUtilized) { m_bCurrentlyUtilized = bUtilized; }
		bool IsCurrentlyUtilized() const { return m_bCurrentlyUtilized; }

		void InitHatsAndBoots(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath, const int index);
		void UpdateHatBootGroupRot( float rotInDegrees );
		void OnSetHeightIcon( const EHeightDisplay heightFlag ); 

		SFlashIcon							m_iconStates[eIcon_End];
		IFlashVariableObject*		m_object;
		IFlashVariableObject*		m_icon;
		IFlashVariableObject*		m_soundIcon;
		bool										m_bVisible;
		bool										m_bCurrentlyUtilized;


		// MP Specific
		IFlashVariableObject* m_hat;
		IFlashVariableObject* m_boot;
		IFlashVariableObject* m_hatBootGroup; 
	};

	Vec3									m_noUpdatingPos;
	Vec2									m_offset;

	EntityId							      m_entityId;
	EGameRulesMissionObjectives m_objectiveType;

	SFlashData*	m_pFlashData;

	float									m_posX;
	float									m_posY;
	float									m_initialTimeVisible;
	float									m_timeVisible;
	float									m_alpha;
	float									m_rotation;
	float									m_timeUntilPosUpdate;
	int										m_alertnessValue;

	EIcon									m_icon;
	EIcon									m_tempIcon;

	EHeightDisplay				m_heightDisplay;

	uint32								m_dirty;	//These have been changed from 16 bit numbers to avoid Load Hit Stores
	uint32								m_flags;	//	when writing to one and reading from the other

	bool									m_bUsesEntity;
	bool									m_bFriendlyToClient;
	bool									m_permanent;

	CHUD_RadarIcon();
	virtual ~CHUD_RadarIcon();

	void PreDelete();
	void Update();
	ILINE void TickTime ( const float dt ) { m_timeVisible = max(m_timeVisible-dt, 0.f); m_timeUntilPosUpdate = max(m_timeUntilPosUpdate-dt, 0.f); }
	void Clear();
	void SetCurrentlyUtilized(const bool bUtilized) { m_bCurrentlyUtilized = bUtilized; }
	bool IsCurrentlyUtilized() const { return m_bCurrentlyUtilized; }
	bool SetFlashData(SFlashData* pFlashData);
	SFlashData* GetFlashData() { return m_pFlashData; };
	void SetDataType(const ERadarDataType type) { m_dataType = type; }
	ERadarDataType GetDataType() const { return m_dataType; }

private:
	ERadarDataType				m_dataType;
	bool									m_bCurrentlyUtilized;
};


/* //////////////////////////////////////////////////////////////////////// */   \


#endif

