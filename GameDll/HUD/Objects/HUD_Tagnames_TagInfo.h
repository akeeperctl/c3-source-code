#ifndef __HUD_TAGNAMES_INFO_H__
#define __HUD_TAGNAMES_INFO_H__

//////////////////////////////////////////////////////////////////////////

struct IHUDAsset;

//////////////////////////////////////////////////////////////////////////

#include "HUD/HUDDefines.h"
#include "HUD/Objects/HUD_Tagnames_TagInfoFlash.h"

//////////////////////////////////////////////////////////////////////////

#define HUDTN_ORIGWIDTH  (1280.0f)
#define HUDTN_ORIGHEIGHT (720.0f)
#define HUDTN_ORIGASPECT (HUDTN_ORIGWIDTH/HUDTN_ORIGHEIGHT)
#define HUDTN_INVORIGASPECT (1.0f/HUDTN_ORIGASPECT)
#define HUD_MAX_VEHICLE_TAGNAMES 2
#define HUD_MAX_TAGNAMES (MAX_PLAYER_LIMIT-1+HUD_MAX_VEHICLE_TAGNAMES)

//////////////////////////////////////////////////////////////////////////

class CHUDCVars;

//////////////////////////////////////////////////////////////////////////

typedef int32 TTNZType;
typedef CryFixedArray<TTNZType,HUD_MAX_TAGNAMES> TTNZIndexVec;

//////////////////////////////////////////////////////////////////////////

struct STagInfo
{
	typedef CryFixedStringT<DISPLAY_NAME_LENGTH> TPlayerDisplayName;

	typedef int8 TCanSeeState;
	enum ECanSeeState{
		eTCSS_No    = 0,
		eTCSS_Yes   = 1,
		eTCSS_Arrow = 2,
	};

	enum EEntityType
	{
		eET_Actor,
		eET_Replay,
		eET_Vehicle,
		eET_FakedPlayer, // Used by intro sequences - effectively use the entity position to render the name of a given player
	};

	// ----

	STagInfo();
	void PreDelete( void );

	void Init(IHUDAsset* pAsset, const int tagidx);
	void Clear( void );
	void ForceShow( const float forceLockDuration, const int throughGeom );

	const bool Update( const float frameDeltaTime, const EntityId lookingAt,
	                   const bool bVisorActive, const CActor * pClientActor, const int idx, const bool bAlwaysShowHealth );

	void PostZSortUpdate( const CHUDCVars* const pCvars, STagInfo* tagInfoArray, const TTNZIndexVec& sortedTagInfoArray, int index );
	void SetVisible( const TCanSeeState visible );

	// Swap out the references to the flash objects used for rendering
	// for faked Z-depths in flash.
	// NB: It may be faster to use flash itself to do this; '_depth' or similar.
	void ZSwapWith(STagInfo& inout_ti);

	void HideUntilReviveNextRound(){m_bHidden = true;m_bWaitingNewRound=true;}
	void NewRoundStart(){m_bWaitingNewRound=false;}

private :
	STagInfo::TCanSeeState CanSee( void );
	void UpdateLocks( const float frameDelatTime, const EntityId lookingAt, const IActor* pActor );
	void ConvertScreenToFlashSpace( Vec3& inout_pos ) const;
	void AdjustInY(const float invRtAspectRatio, Vec3& inout_pos ) const;
	void AdjustInX(const float renderTargetWidth, const float renderTargetHeight, Vec3& inout_pos ) const;
	const bool GetIsSpeaking(IActor* pActor);

	void UpdateOcclusionStatus( const CHUDCVars* const pCvars, const STagInfo* const tagInfoArray, const TTNZIndexVec& sortedTagInfoArray, const int& index );
	void DoEntityDotProdOcclusion( const CHUDCVars* const pCvars, const STagInfo* const tagInfoArray, const TTNZIndexVec& sortedTagInfoArray, const int& index );
	const bool Do2DBoxOcclusionTest(const STagInfo& tagInfo) const;
	// ----

	void DeferredFlashUpdate(const CHUDCVars* const pCvars);

	void SetIsSpeaking( const bool isSpeaking );
	void SetRank(const int newRankId, const int newReincarnationsNum);
	void SetAlpha(const CHUDCVars* const pCvars, const bool isFriendly, const EntityId lookingAt );
	void SetHealth(const int newHealth);
	void SetVehicleHealth(const int newHealth);
	void SetPosition(const Vec3& drawPos, const float scale, const CHUDCVars* const pCvars);

public :
	STagInfoFlashRep      m_flash;

	Vec3                  m_pos;      // pos in flash-screen space.
	Vec3                  m_prevWorldPosition;	// Used for replay actors to avoid tag names being 1 frame ahead
	float                 m_prevWorldDistance;	// Used for replay actors to avoid tag names being 1 frame ahead
	EntityId              m_entityId; // Entity begin tracked. Owns this data
	EntityId							m_ownerId;
	float                 m_distance; // distance of entity from locl player.
	float                 m_timeUntilIgnoreEnds;
	int                   m_health;
	int                   m_vehicleHealth;
	int                   m_rankId;
	int                   m_reincarnationsNum;
	float                 m_timeUntilLock;      // i.e. only just seen.
	float                 m_timeUntilLockLost;  // i.e. started and ticked whenever the tracked enitity not look at.
	int                   m_throughGeomOveride;
#if ENABLE_HUD_EXTRA_DEBUG
	float                 m_alpha;
	float                 m_scale; 
#endif // ENABLE_HUD_EXTRA_DEBUG

	// Used for deferred updating of flash movie
	bool									m_newDrawStatus;
	int										m_newHealth;
	int										m_newRankId;
	int										m_newReincarnationsNum;
	Vec3									m_newDrawPos;
	float									m_newScale;

	TCanSeeState m_canSee;						// can see player.

	EEntityType m_entityType;

	CRY_TODO( 11, 02, 2010, "HUD: Flagise or bit compress these bools" );
	bool     m_friendly;
	bool     m_dead;
	bool     m_ignore;         // carrying an objective
	bool     m_locked;         // enemy has been identified draw.
	bool     m_drawStatus;     // draw health bars etc.
	bool     m_isSquadMate;
	bool     m_isSpeaking;
	bool		 m_isOccluded;
	bool		 m_onScreen;
	bool		 m_alwaysShowHealth;	//Irrelevant of friendly/enemy/visor/etc
	bool		 m_bHidden;
	bool		 m_bWaitingNewRound;
};

#endif // __HUD_TAGNAMES_INFO_H__
