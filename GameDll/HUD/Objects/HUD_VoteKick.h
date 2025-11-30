#ifndef ___HUD_VOTE_KICK___
#define ___HUD_VOTE_KICK___

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

class CHUD_VoteKick : public CHUDObject
{
private:
	typedef CHUDObject inherited;

public:

	CHUD_VoteKick();
	virtual ~CHUD_VoteKick();

	// IHUDObject
	virtual void Draw(void);
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Init(void);

	void SetVoteText();

	virtual void PreDelete(void);
	virtual void Update(float frameTime);
	virtual void OnFSCommand(const char* command, const char* param);
	virtual void StateActivated(const bool active);
	// ~IHUDObject

#if ENABLE_HUD_EXTRA_DEBUG
	static void CmdVoteKickStart(IConsoleCmdArgs *pArgs);
	static void CmdVoteKickVote(IConsoleCmdArgs *pArgs);
	static void CmdVoteKickEnd(IConsoleCmdArgs *pArgs);
#endif

private:
	enum EVoteState
	{
		eVS_None = 0,
		eVS_Voting,
		eVS_Votee,
		eVS_VotedFor,
		eVS_VotedAgainst,
		eVS_WaitingForEnd,
		eVS_VotePassed,
		eVS_VoteFailed,
	};
	
	IFlashVariableObject* m_pFlashObjRoot;

	// Large version objects
	IFlashVariableObject* m_pFlashObjPlayerName;
	IFlashVariableObject* m_pFlashObjTimeLeft;
	IFlashVariableObject* m_pFlashObjVotesFor;
	IFlashVariableObject* m_pFlashObjVotesAgainst;
	IFlashVariableObject* m_pFlashObjVoteForText;
	IFlashVariableObject* m_pFlashObjVoteAgainstText;
	IFlashVariableObject* m_pFlashObjVotePlayerKicked;

	// Small version objects
	IFlashVariableObject* m_pFlashObjSmallPlayerName;
	IFlashVariableObject* m_pFlashObjSmallTimeLeft;
	IFlashVariableObject* m_pFlashObjSmallVotesFor;
	IFlashVariableObject* m_pFlashObjSmallVotesAgainst;

	IHUDAsset*            m_pAsset;

	EVoteState						m_curState;
	EVoteState						m_nextState;

	EntityId							m_voteEntityId;
	EntityId							m_lastVoterId;

	int										m_votesFor;
	int										m_votesAgainst;
	int										m_totalVotesRequired;
	int										m_voteTimeLeft;
	float									m_voteEndTime;
	float									m_closeTimer;

	bool									m_bUpdateRequired;

#if ENABLE_HUD_EXTRA_DEBUG
	bool m_bHUDDebugVote;
#endif
};

#endif // ___HUD_VOTE_KICK___
