#ifndef __HUD_TAGNAMES_H__
#define __HUD_TAGNAMES_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/Objects/HUD_Tagnames_TagInfo.h"

#include <CryFixedArray.h>
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CHUD_Tagnames : public CHUDObject
{

public :

	CHUD_Tagnames();
	~CHUD_Tagnames();

private :

	//CHUDObject
	virtual void PreDelete( void );
	virtual void Init( void );
	virtual void Update( float frameTime );
	virtual void Draw( );
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

	//CTagnameCommon
	virtual void ZSort( void );
	virtual void IgnoreEntity( EntityId entity_id, bool ignore, float time );
	//~CTagnameCommon

	void ReaddressTaginfoFlashReps();

	void      RecalcScaleFactor( void );
	const bool GetTagIdxForEntity( const EntityId entityId, int* outIndex );

	void      UntrackAll();
	void      TrackActors( const bool bCheckForRealActor );
	void      TrackEntity( const EntityId entityId, const int sessionNameIdxToTrack );
	void      TrackEntity( const EntityId remotePlayerId, STagInfo::EEntityType entityType );
	void      TrackEntity( const EntityId entityId, const EntityId nameId, STagInfo::EEntityType entityType, bool alwaysShowHealth );
	void      UntrackEntity( const EntityId remotePlayerId );
	void      UpdateLookAtOrHit( const EntityId lookingAtOrJustHit );
	void      ForceTagnameLock( const EntityId enemyId, const float timeToLock, const int throughGeomOveride );
	void      SetEntitySquad( const EntityId remotePlayerID );
	void      SetEntitySquad( const EntityId remotePlayerID, STagInfo& outPlayerTagInfo );
	void			SetEntitySquad( const SSessionNames::SSessionName& sessionName, STagInfo& playerTagInfo ) const;
	void			ResetVehicleDriver(EntityId vehicleId);

	void      UpdateName( const EntityId remotePlayerId, const bool isReplay );
	STagInfo::TPlayerDisplayName GetPlayerDisplayName( const EntityId playerId );

	static bool ZSortCmp( const int a, const int b );

protected :

	static STagInfo* sm_ptrSortRef;

	STagInfo              m_tagInfo[HUD_MAX_TAGNAMES];
	TTNZIndexVec          m_zsortedTagInfos;
	TTNZIndexVec          m_zsortedTagInfosPrev;
	EntityId              m_ignoreEnts[HUD_MAX_TAGNAMES];
	IFlashVariableObject* m_tagnamesRoot;
	int                   m_tagsCount;

	EntityId              m_lookAt;
	EntityId              m_enemyToLockOnTo;

	float                 m_scaleFactor;
	float									m_alpha;
};

#endif // __HUD_TAGNAMES_H__
