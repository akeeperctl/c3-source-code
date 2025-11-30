#ifndef __MENUDATASTATS_H__
#define __MENUDATASTATS_H__

#include "FrontEnd/MenuData.h"
#include "WarningsManager.h"
#include "StatsStructures.h"

//////////////////////////////////////////////////////////////////////////

//Pre-declarations
struct IFlashPlayer;
class CPersistantStats;

typedef CryFixedStringT<64> TStatName;

//////////////////////////////////////////////////////////////////////////


class CMenuStats	: public CMenuObject
{
public:

	CMenuStats();
	virtual ~CMenuStats();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();

private:

};


//////////////////////////////////////////////////////////////////////////


class CMenuCampaignStats	: public CMenuObject
{
public:

	CMenuCampaignStats();
	virtual ~CMenuCampaignStats();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();

private:

	int CountAttachments(CPersistantStats* pStats) const;
};


//////////////////////////////////////////////////////////////////////////


class CMenuLevelStats	: public CMenuObject
{
public:

	CMenuLevelStats();
	virtual ~CMenuLevelStats();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);

private:

	void CountCollectibles(CPersistantStats* pStats, int& max, int& num, const char* levelName, const char* xmlTag) const;
	void PushData(const char* levelName);

	IFlashVariableObject* m_object;

};


//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATASTATS_H__
