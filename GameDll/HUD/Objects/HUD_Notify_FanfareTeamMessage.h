#ifndef ___HUD_NOTIFY_FANFARE_TEAM_MESSAGE___
#define ___HUD_NOTIFY_FANFARE_TEAM_MESSAGE___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_FanfareTeamMessage : public CHUDNotificationMessageWithBrackets
{
private:
	typedef CHUDNotificationMessageWithBrackets inherited;

public :

	//-------------------------------------------------------------

	CHUD_Notify_FanfareTeamMessage();
	virtual ~CHUD_Notify_FanfareTeamMessage(){};

	// IHUDNofificationMessage
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void StartShow();
	virtual bool UpdateFlash(const int numFrames, const float dt);
	virtual void Update();
	// ~IHUDNofificationMessage

	void SetData( const char *inMessage, const int inTeam, const bool bShowTeamName, const bool bShowTeamIcon, const char* customHeader, float timeToHoldPause );
	void ForceFlashToFrame(const int frameNum);

protected :

	virtual bool SetState(EState newState);
	

	float									m_messageWidth;
	float									m_fullWidth;
	float									m_stageCentreX;
	float									m_titlePos;
	float									m_icon1Pos;

	IFlashVariableObject* m_voRootClip;
	IFlashVariableObject* m_voTitleAnim;
	IFlashVariableObject* m_voTitleText;
	IFlashVariableObject* m_voSubTitle;
	IFlashVariableObject* m_voIcon1Anim;
	IFlashVariableObject* m_voIcon1;
	IFlashVariableObject* m_voIcon2;
	IFlashVariableObject* m_voWidthClip;


	bool									m_showTeamName;
};

#endif //___HUD_NOTIFY_FANFARE_TEAM_MESSAGE___
