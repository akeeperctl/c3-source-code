#ifndef __HUDSCANNEDENEMIESUPDATER_H__
#define __HUDSCANNEDENEMIESUPDATER_H__

#include "HUD/Objects/HUDObject.h"
#include "NanoSuitDefs.h"


//////////////////////////////////////////////////////////////////////////


class CHUD_ScannedEnemiesUpdater : public CHUDObject
{
private:
	struct STemporaryTagging
	{
		STemporaryTagging()
			: m_entityId(0)
			, m_taggedTime(0.f)
			, m_taggedDuration(0.f)
		{ /*...*/ }

		EntityId	m_entityId;
		float			m_taggedTime;
		float			m_taggedDuration;
	};

	typedef std::vector<STemporaryTagging> TTemporaryTagsVec;

public:

	CHUD_ScannedEnemiesUpdater();
	virtual ~CHUD_ScannedEnemiesUpdater();

	virtual void		Init();
	virtual void		Update(float frameTime);
	virtual void		Draw();

	virtual void		OnHUDEvent( const SHUDEvent& event );

private:

	void						TagEnemy(EntityId entityId, float durationOverride);
	void						RemoveEnemySilhouette(EntityId id);
	void						RemoveTemporaryTag(EntityId id);

	TTemporaryTagsVec	m_temporaryTagsVec;

	bool							m_bVisorActive;
};


//////////////////////////////////////////////////////////////////////////

#endif

