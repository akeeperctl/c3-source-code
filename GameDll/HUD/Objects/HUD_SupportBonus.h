#ifndef ___HUD_SUPPORTBONUS___
#define ___HUD_SUPPORTBONUS___

#include "HUD/Objects/HUDObject.h"
#include "HUD/Containers/HUDMessageQueue.h"
#include "HUD/MessageTypes/MessageFlash_DogTagCollected.h"

#include "Dogtag.h"
#include "PerkManager.h"

//----------------------------------------------------------------------------------------------

struct SHUDMessageGenericData;
struct SMessageFlash_DogtagCollected;

//----------------------------------------------------------------------------------------------

struct SDogtagCollectedInfo
{
	EPerks perkId;
	int numcollected;
	int target;
};

class CHUD_SupportBonus : public CHUDObject
{
	enum ESupportBonusStates
	{
		eSBS_empty = 0,
		eSBS_showingDogTag,
		eSBS_supportBonusRequested,
		eSBS_supportBonusShowing,
		eSBS_supportBonusAndDogTagShowing,
	};

private : // types
public  : // interface
	CHUD_SupportBonus();
	virtual ~CHUD_SupportBonus();

	virtual void Init();
	virtual void PreDelete();
	virtual void Update(float frameTime);
	virtual void Draw();
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void SetVisible( const bool show );

private :

	void NewDogTagCollected(const EPerks perkTarget, const int numberCollected, const int numberToCollect);
	void TeamPerkAwarded(const EPerks perkTarget);
	void TeamPerkUsed(const EPerks perkTarget);

private : // data

	typedef std::queue<SDogtagCollectedInfo> TQueueType;
	TQueueType m_dts;
	SMessageFlash_DogtagCollected m_top;
	SMessageFlash_DogtagCollected m_bot;

	IHUDAsset* m_pAsset;

	ESupportBonusStates m_state;
	EPerks m_supportBonusId;

	static void CmdFakeDogTagCollected( IConsoleCmdArgs *pArgs );
	static void CmdFakeBonusAwarded( IConsoleCmdArgs *pArgs );
	static void CmdFakeBonusUsed( IConsoleCmdArgs *pArgs );
};

#endif // ___HUD_SUPPORTBONUS___
