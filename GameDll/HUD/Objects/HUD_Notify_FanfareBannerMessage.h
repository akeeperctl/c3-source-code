#ifndef ___HUD_NOTIFY_FANFARE_BANNER_MESSAGE___
#define ___HUD_NOTIFY_FANFARE_BANNER_MESSAGE___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"
#include "GameRulesTypes.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_FanfareBannerMessage : public CHUDNotificationMessageWithBrackets
{
private:
	typedef CHUDNotificationMessageWithBrackets inherited;

public :

	//-------------------------------------------------------------

	CHUD_Notify_FanfareBannerMessage();
	virtual ~CHUD_Notify_FanfareBannerMessage(){};

	// IHUDNofificationMessage
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void StartShow();
	virtual bool UpdateFlash(const int numFrames, const float dt);
	virtual void Update();
	// ~IHUDNofificationMessage

	void SetData( const char* message );

protected :
	virtual bool SetState(EState newState);


	float									m_messageWidth;
	float									m_fullWidth;
	float									m_stageCentreX;
	float									m_titlePos;

	EPPType								 m_type;
	int										 m_points;
	
	IFlashVariableObject* m_voRootClip;
	IFlashVariableObject* m_voTitleAnim;
	IFlashVariableObject* m_voTitleText;
	IFlashVariableObject* m_voWidthClip;


};

#endif //___HUD_NOTIFY_FANFARE_BANNER_MESSAGE___
