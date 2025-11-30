#ifndef ___HUD_NOTIFY_FANFARE_RANK_MESSAGE___
#define ___HUD_NOTIFY_FANFARE_RANK_MESSAGE___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_FanfareRankMessage : public CHUDNotificationMessageWithBrackets
{
private :
	typedef CHUDNotificationMessageWithBrackets inherited;

public :


	//-------------------------------------------------------------

	CHUD_Notify_FanfareRankMessage();
	virtual ~CHUD_Notify_FanfareRankMessage(){};

	// IHUDNofificationMessage
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void StartShow();
	virtual bool UpdateFlash(const int numFrames, const float dt);
	virtual void Update();
	// ~IHUDNofificationMessage

	void SetData( const int inRank, const int inPoints );

protected :

	virtual bool SetState(EState newState);
	

	float									m_messageWidth;
	float									m_messageWidthForBrackets;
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
	IFlashVariableObject* m_voPoints;
	IFlashVariableObject* m_voWidthClip;


};

#endif //___HUD_NOTIFY_FANFARE_RANK_MESSAGE___
