#ifndef ___HUD_NOTIFY_SIMPLE_BANNER_MESSAGE___
#define ___HUD_NOTIFY_SIMPLE_BANNER_MESSAGE___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_SimpleBannerMessage : public CHUDNotificationMessageWithBrackets
{
private:
	typedef CHUDNotificationMessageWithBrackets inherited;

public :

	//-------------------------------------------------------------

	CHUD_Notify_SimpleBannerMessage();
	virtual ~CHUD_Notify_SimpleBannerMessage(){}

	// IHUDNofificationMessage
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void StartShow();
	virtual bool UpdateFlash(const int numFrames, const float dt);
	virtual void Update();
	// ~IHUDNofificationMessage

	void SetData(const char* message, const float timeToHoldPauseState );

private :

	virtual bool SetState(EState newState);


	float									m_messageWidth;
	float									m_fullWidth;
	float									m_stageCentreX;
	float									m_titlePos;

	IFlashVariableObject* m_voRootClip;
	IFlashVariableObject* m_voTitleAnim;
	IFlashVariableObject* m_voTitleText;
	IFlashVariableObject* m_voWidthClip;
};

#endif //___HUD_NOTIFY_SIMPLE_BANNER_MESSAGE___
