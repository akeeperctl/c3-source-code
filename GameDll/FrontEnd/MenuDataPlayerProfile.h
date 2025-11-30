#ifndef __MENUDATA_PLAYER_PROFILE_H__
#define __MENUDATA_PLAYER_PROFILE_H__

#include "FrontEnd/MenuData.h"

#include "StatsStructures.h"
#include "HUD/Objects/DogTagFlashObject.h"

#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"

class CMPMenuHub;
class CPersistantStats;
class CRemoteStats;

//////////////////////////////////////////////////////////////////////////

class CMenuPlayerProfile: public CMenuObject
{
public:
	CMenuPlayerProfile();
	virtual ~CMenuPlayerProfile();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

private:
	void UpdateDisplay();
	void SendStatsLocal();
	void RequestStatsRemote();
	void SendGeneralStats(float playedTimeNumeric, const char * playedTime, const char * favWeapon, const char * favGameMode);
	void SetPerkIcon(const int index, const char *pPerkName, int perkTier);
	void SetUnlocks(const char *pUnlockName, const int numUnlocked, const int numTotal);
	void SetCompletion(const int numUnlocked, const int numTotal);
	void SetFavouritePerks( bool localStats );

	void UpdateItemList3DModel(const char* weaponName);
#if USE_BLAZE
	static void FinishedDownloadingStats(bool success, CRemoteStats* pStats, void *arg);
	void SendStatsRemote();
	void StatsDataAvailable(CRemoteStats* pStats);
	void ErrorDownloadingStats();
#endif

	CDogTagFlashObject														m_dogtagObject;
	CMenuRender3DModelMgr::TAddedModelIndex				m_weaponModelID;
	SSessionStats																	m_remoteSessionsStats;
	CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH>		m_userName;
	CryUserID																			m_userID;
	IFlashPlayer *																m_pFlashPlayer;
	IFlashVariableObject *												m_pRoot;
	IFlashVariableObject *												m_pCurrentFormXPArray;
	CPadButtonsDisplay *													m_pPadButtonsDisplay;
	CMPMenuHub *																	m_pMPMenu;
	CPersistantStats *														m_pPersistantStats;
	bool																					m_waitingRemoteStats;
};

#endif // ~__MENUDATA_PLAYER_PROFILE_H__
