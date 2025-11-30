/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Dogtags that are dropped by players

-------------------------------------------------------------------------
History:
- 04:12:2009   10:30 : Created by Ben Parbury

*************************************************************************/
#ifndef __DOGTAG_H__
#define __DOGTAG_H__

#if _MSC_VER > 1000
# pragma once
#endif

#include "Item.h"
#include "AutoEnum.h"
#include "Network/Lobby/SessionNames.h"

class CDogtag: public CItem
{
public:
	struct SStyle
	{
		#define AEAutoEnum(f)\
			f(general)\
			f(nanosuit)\
			f(weapons)\
			f(challenges)\
			f(social1)\
			f(social2)\
			f(levels) \
			f(special)

		AUTOENUM_BUILDENUMWITHTYPE_WITHINVALID_WITHNUM(EEnum, AEAutoEnum, INVALID, NUM);
	};

	struct STagInfo
	{
		char  m_ownerName[CRYLOBBY_USER_NAME_LENGTH];	// dogtag owner's name
		char  m_clanName[CLAN_TAG_LENGTH]; // dogtag owner's clantag, if set
		EntityId	m_ownerId;				// nb. won't always resolve, eg. the owner might've rage quit after being killed
		uint32  m_xp;								// 32 bits, highest rank xp now over 1.5 million)
		int8  m_currentSkinStyle;		// 3 bits, tag skin style (max 7)
		int8  m_currentSkin;				// 6 bits, tag skin (max 63) (FOR NOW!!)
		int8  m_rank;								// 7 bits, rank (max 80)
		int8  m_reincarnations;			// num reincarnations (max 10)
		int8	m_special;						// 4 bits, Dogtag Frame (max 16)
		int8	m_timesCollected;			// num of times collected from other players - only use for display at match end 
		bool  m_localPlayer;				// is the local player's dogtag - only valid in the menus, may not be correct for world pickups.

		STagInfo()
		{
			Clear();
		}

		void Clear();
		void AssignFromEntity(EntityId eid);
		string GetTexturePath( const bool forFlash ) const;

#ifndef _RELEASE
		void OutputLog();
#endif
	};

public:
	CDogtag();
	virtual ~CDogtag();

	virtual void PostInit( IGameObject * pGameObject );

	virtual bool IsPickable() const { return true; }
	virtual bool CanPickUp(EntityId userId) const { return true;}
	virtual bool CanUse(EntityId userId) const { return false; }
	virtual bool CanDrop() const { return false; }

	virtual void PickUp(EntityId pickerId, bool sound=true, bool select=false, bool keepHistory=true, const char *setup=0);
	virtual void PickUpAmmo(EntityId pickerId);

	virtual void Update( SEntityUpdateContext& ctx, int );

	static void SetSpawnParams(SEntitySpawnParams* pOutParams, Vec3* pOutImpulse, IEntity* pSpawnAtEntity, const bool dbgDrawImpulse);
	static void SpawnDogtag(EntityId shooterId, EntityId victimId);
	static void CacheDogtagGeometry();

	void GetMemoryUsage(ICrySizer *pSizer )const
	{
		pSizer->AddObject(this, sizeof(*this));
		CItem::GetInternalMemoryUsage(pSizer); // collect memory of parent class
	}

	static const char* GetStyleName(int style) { return GetStyleName((SStyle::EEnum) style); }
	static const char* GetStyleName(SStyle::EEnum style);

#ifndef _RELEASE
	static void DbgDrawDogtagImpulse(IEntity* pSpawnAtEntity);
#endif

protected:
	static bool ShouldSpawnDogtag(const EntityId clientId, const EntityId shooterId, const EntityId victimId);
	static bool ShouldAutoCollectDogtag(const EntityId clientId);
	static void AutoCollectDogtag(CDogtag* pDogtag, const EntityId clientId);

public:
	STagInfo  m_info;
	int				m_inairFxSlot;
	int				m_ongroundFxSlot;
	float			m_timer;
	bool			m_pickedUp;
};


#endif //__DOGTAG_H__
