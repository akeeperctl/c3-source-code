#ifndef __MENUDATA_MP_CHALLENGES_H__
#define __MENUDATA_MP_CHALLENGES_H__

#include "FrontEnd/MenuData.h"
#include "Challenges/ChallengeEnums.h"
#include "Multiplayer/ChallengesBarPopulator.h"
//////////////////////////////////////////////////////////////////////////

// Forward decls
class CPlayerChallengeCard; 
class CChallenge;
struct SSelectableArray;
class CMPMenuHub;

// MP Challenge Bar.
class CMenuMPChallengeBar: public CMenuObject
{
public:
	CMenuMPChallengeBar();
	virtual ~CMenuMPChallengeBar();

	// CMenuObject
	void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

private:

	CChallengesBarPopulator m_challengesBarPopulator;
	CryFixedStringT<32>    m_pLoaderPath;
	CryFixedStringT<32>    m_pChallengeFlashPath;

	IFlashPlayer*          m_pFlashPlayer;
	IFlashVariableObject*  m_pRoot;
	IFlashVariableObject*  m_pChallengesArr;
	CMPMenuHub*						 m_pMPMenu;

	bool                   m_bSelectable;
	bool                   m_bCompactVersion;
	bool                   m_bShowProgress;
	bool                   m_bShowLobbyNullTask;
	bool                   m_bUseDarkBG;

	bool                   m_bUpdateNextFrame;
};

#endif // ~__MENUDATA_MP_CHALLENGES_H__
