#ifndef ___HUD_NOTIFY_SIMPLE_SCORE_MESSAGE___
#define ___HUD_NOTIFY_SIMPLE_SCORE_MESSAGE___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_SimpleScoreMessage : public CHUDNotificationMessage
{
public :

	enum EHUDSimpleMessageState
	{
		eMS_Inactive = 0,
		eMS_SimpleScoreMessageScoreInit,
		eMS_SimpleScoreMessageScorePlayingBracketsOpening,     
		eMS_SimpleScoreMessageScorePlayingBracketsPaused,     
		eMS_SimpleScoreMessageScorePlayingBracketsClosing,     
		eMS_Done,
	};

	//-------------------------------------------------------------

	CHUD_Notify_SimpleScoreMessage();
	virtual ~CHUD_Notify_SimpleScoreMessage(){};

	// IHUDNofificationMessage
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void StartShow();
	virtual bool UpdateFlash(const int numFrames, const float dt);
	virtual void Update();
	// ~IHUDNofificationMessage

	void SetDataScoreMessage( SScoreMessage* scoreMessageData );

private :

	void SetState(EHUDSimpleMessageState newState);

	EHUDSimpleMessageState m_curState;
	int                    m_rootCurFrame;
	int										 m_totalFrames;
	int										 m_bracketsCurFrame;

	int										m_bracketsPlayedOpeningTillFrame;
	float									m_messageWidth;
	float									m_fullWidth;
	float									m_titlePos;

	IFlashVariableObject* m_voScoreNotify_Simple;
	IFlashVariableObject* m_voScoreNotify_Simple_Score_Text;
	IFlashVariableObject* m_voScoreNotify_Simple_Title_Anim;
	IFlashVariableObject* m_voScoreNotify_Simple_Title_Text;

	IFlashVariableObject* m_voScoreNotify_Simple_BracketL;
	IFlashVariableObject* m_voScoreNotify_Simple_BracketR;
	IFlashVariableObject* m_voScoreNotify_Simple_BracketLAnim;
	IFlashVariableObject* m_voScoreNotify_Simple_BracketRAnim;
	IFlashVariableObject* m_voScoreNotify_Simple_WidthClip;

};

#endif //___HUD_NOTIFY_SIMPLE_SCORE_MESSAGE___
