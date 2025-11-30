#ifndef __MENUDATA_MP_XP_PROGRESSION_H__
#define __MENUDATA_MP_XP_PROGRESSION_H__

#include "FrontEnd/MenuData.h"

#include "SkillAssessments.h"
#include "DLCManager.h"

//////////////////////////////////////////////////////////////////////////

// MP C3 Aftermatch XP Progression element
class CMenuMPXPProgression: public CMenuObject
{
public:
	typedef std::vector<const CSkillAssessments::SSet *> TAsessmentsSetVector;

public:
	CMenuMPXPProgression();
	virtual ~CMenuMPXPProgression();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

private:

	// This enum matches Flash Actionscript code, so must be kept in sync
	enum EConveryorObjectType
	{
		eCOT_MatchScore = 0,
		eCOT_MatchBonus,
		eCOT_SkillKills,
		eCOT_SkillAssessment,
		eCOT_SkillAssessmentWeapon,
		eCOT_SkillAssessmentPerk,
		eCOT_Challenge,
		eCOT_AfterMatchAward,
	};

	void UpdateDisplay();
	void UpdateRankInformation();

	int SendMatchObjects();
	int SendSkillAssessmentObjects();
	int SendChallengeObjects();
	void SendAwardObjects();
#if	defined (EVENT_ENTITLE_DOGTAG )
	void SendEventDogtagObject();
#endif

	IFlashVariableObject* CreateConveyorFlashObject(const EConveryorObjectType conveyorType);

	bool ShouldSendAssessmentSet( const char * setToAddName, TAsessmentsSetVector & assessmentSetsSent, const CSkillAssessments::SSet * &pSetToSend );
	const CSkillAssessments::SReward * UnlockReward( const CSkillAssessments::SRewards * const m_pAssessment );

private:
	IFlashPlayer*          m_pFlashPlayer;
	IFlashVariableObject*  m_pRoot;

	IFlashVariableObject*  m_pRankInfoArray;
	IFlashVariableObject*  m_pConveyorObjects;

	bool m_firstTimeShown;
	bool m_rankedGame;
};

#endif // ~__MENUDATA_MP_XP_PROGRESSION_H__
