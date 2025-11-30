#ifndef __MATCHINVITEPOPUPWIDGET__
#define __MATCHINVITEPOPUPWIDGET__


//---------------------------------------------------------------------------

#include "FrontEnd/FlashFrontEnd.h"
#include "Network/Lobby/SessionNames.h"
#include <queue>

//---------------------------------------------------------------------------

struct IFlashPlayer;
struct IFlashVariableObject;

//---------------------------------------------------------------------------

class CMatchInvitePopupWidget
{
public:

	CMatchInvitePopupWidget();
	~CMatchInvitePopupWidget();

	void Init();
	void PreDelete();
	void Update( const float fTime );
	void Draw(bool bAllowLockless);
	bool IsActive() { return m_animating; }
	IFlashPlayer* GetPopupFlashPlayer() const { return m_pPopupFlashPlayer; }

	void AddPopupMessage(const char *inMessage, const char * inMessage2=NULL );

private :

	static const int k_maxPopupMessageLength=256;
	static const int k_maxNumPopupMessages=10;

	struct SPopupMessageData
	{
		SPopupMessageData(const char *inMessage, const char *inMessage2) :
			m_message(inMessage) 
		{
			if (inMessage2)
			{
				m_message2 = inMessage2;
			}
		}

		CryFixedStringT<k_maxPopupMessageLength> m_message;
		CryFixedStringT<k_maxPopupMessageLength> m_message2;
	};

	//typedef CryFixedQueue<SPopupMessageData, k_maxNumPopupMessages> TPopupMessages; // if only!
	typedef std::queue<SPopupMessageData> TPopupMessages;

	void SetDataAndStartAnim( );
	void AddNewInvitesToQueue();
	const bool ShouldBeSeen() const;
	const bool IsValidOnMenu(CFlashFrontEnd::EFlashMenus menu) const;
	const int GetFrame(float frameTime);

	TPopupMessages m_messageQueue;

	IFlashPlayer*					m_pPopupFlashPlayer;
	IFlashVariableObject* m_pRootMC;
	IFlashVariableObject* m_pMessageText;
	IFlashVariableObject* m_pMessageText2;
	IFlashVariableObject* m_pMessage;

	float m_frameAdvanceRemainder;
	int m_curFrame;
	int m_totalFrames;

	bool m_initialised;
	bool m_animating;
};


//---------------------------------------------------------------------------

#endif // __MATCHINVITEPOPUPWIDGET__
