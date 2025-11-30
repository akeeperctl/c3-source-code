#ifndef ___HUD_NOTIFY_FANFARE_PERK_MESSAGE___
#define ___HUD_NOTIFY_FANFARE_PERK_MESSAGE___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"
#include "PerkManager.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_FanfarePerkMessage : public CHUDNotificationMessageWithBrackets
{
private :
	typedef CHUDNotificationMessageWithBrackets inherited;

public :

	//-------------------------------------------------------------

	CHUD_Notify_FanfarePerkMessage();
	virtual ~CHUD_Notify_FanfarePerkMessage(){};

	// IHUDNofificationMessage
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void StartShow();
	virtual bool UpdateFlash(const int numFrames, const float dt);
	virtual void Update();
	// ~IHUDNofificationMessage

	void SetData( const EPerks inPerkId, const int tier );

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
	IFlashVariableObject* m_voSubTitleText;
	IFlashVariableObject* m_voIcon1Anim;
	IFlashVariableObject* m_voIcon1;
	IFlashVariableObject* m_voIcon2;
	IFlashVariableObject* m_voWidthClip;


};

#endif //___HUD_NOTIFY_FANFARE_PERK_MESSAGE___
